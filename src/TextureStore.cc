#include "TextureStore.hh"
#include "SdlHandles.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/textures/Texture.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <format>
#include <mutex>
#include <optional>
#include <span>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace panlid2 {

TextureStore::TextureStore(SDL_GPUDevice* device) : device_(device) {
    auto enqueueColor = [&](uint32_t color) {
        SDL_Surface* raw = SDL_CreateSurface(1, 1, SDL_PIXELFORMAT_RGBA32);
        if (raw == nullptr) {
            throw std::runtime_error(SDL_GetError());
        }
        *static_cast<uint32_t*>(raw->pixels) = color;

        return enqueueSurface(SdlSurfaceHandle{raw});
    };

    defaultWhite_ = enqueueColor(0xFFFFFFFF);
    defaultMagenta_ = enqueueColor(0xFFFF00FF);

    const char* base = SDL_GetBasePath();
    basePath_ = (base != nullptr) ? base : "";
}

Texture TextureStore::Get(std::string path) {
    {
        std::scoped_lock lock{cacheMut_};
        if (auto it = cachedPaths_.find(path); it != cachedPaths_.end()) {
            return it->second;
        }
    }

    auto loadRgba = [&]() -> std::optional<SdlSurfaceHandle> {
        std::string full = basePath_ + path;
        SdlSurfaceHandle raw{IMG_Load(full.c_str())};
        if (raw == nullptr) {
            spdlog::error("Failed to load texture '{}': {}", full, SDL_GetError());
            return std::nullopt;
        }

        SdlSurfaceHandle rgba{SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32)};
        if (rgba == nullptr) {
            spdlog::error("Failed to convert texture '{}': {}", full, SDL_GetError());
            return std::nullopt;
        }

        return rgba;
    };

    Texture ret = defaultMagenta_;

    if (auto surface = loadRgba()) {
        ret = enqueueSurface(std::move(*surface));
    }

    std::scoped_lock lock{cacheMut_};
    auto [it, _] = cachedPaths_.try_emplace(std::move(path), ret);
    return it->second;
}

Texture TextureStore::Create(std::span<const uint8_t> rgbaPixels, glm::ivec2 size) {
    if (size.x <= 0 || size.y <= 0) {
        spdlog::error("Cannot create texture with size {}x{}", size.x, size.y);
        return defaultMagenta_;
    }

    const size_t rowBytes = static_cast<size_t>(size.x) * 4;
    const size_t expectedBytes = rowBytes * static_cast<size_t>(size.y);
    if (rgbaPixels.size() != expectedBytes) {
        spdlog::error("TextureStore::Create expected {} bytes, got {}", expectedBytes,
                      rgbaPixels.size());
        return defaultMagenta_;
    }

    SdlSurfaceHandle surface{SDL_CreateSurface(size.x, size.y, SDL_PIXELFORMAT_RGBA32)};
    if (surface == nullptr) {
        spdlog::error("Failed to create RGBA surface: {}", SDL_GetError());
        return defaultMagenta_;
    }

    auto* dstBytes = static_cast<uint8_t*>(surface->pixels);
    const uint8_t* srcBytes = rgbaPixels.data();
    for (int y = 0; y < size.y; ++y) {
        std::memcpy(dstBytes + (static_cast<size_t>(y) * surface->pitch),
                    srcBytes + (static_cast<size_t>(y) * rowBytes), rowBytes);
    }

    return enqueueSurface(std::move(surface));
}

void TextureStore::UploadPendingTextures() {
    std::vector<SdlSurfaceHandle> toUpload;
    {
        std::scoped_lock lock{pendingMut_};
        if (pending_.empty()) {
            return;
        }

        std::swap(toUpload, pending_);
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
    SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(cmd);

    for (const auto& surface : toUpload) {
        const auto width = static_cast<uint32_t>(surface->w);
        const auto height = static_cast<uint32_t>(surface->h);
        const uint32_t rowBytes = width * 4;
        const uint32_t totalBytes = rowBytes * height;

        SDL_GPUTextureCreateInfo texInfo{
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = width,
            .height = height,
            .layer_count_or_depth = 1,
            .num_levels = 1,
        };

        SDL_GPUTexture* rawTex = SDL_CreateGPUTexture(device_, &texInfo);
        if (rawTex == nullptr) {
            spdlog::error("Failed to create GPU texture: {}", SDL_GetError());
            uploaded_.push_back({}); // keep indices aligned
            continue;
        }

        SDL_GPUTransferBufferCreateInfo transferInfo{
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = totalBytes,
        };
        SDL_GPUTransferBuffer* transferBuf = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
        if (transferBuf == nullptr) {
            throw std::runtime_error(
                std::format("Failed to create transfer buffer: {}", SDL_GetError()));
        }

        auto* dstBytes =
            static_cast<uint8_t*>(SDL_MapGPUTransferBuffer(device_, transferBuf, false));
        const auto* srcBytes = static_cast<const uint8_t*>(surface->pixels);
        for (uint32_t y = 0; y < height; ++y) {
            std::memcpy(dstBytes + (static_cast<size_t>(y * rowBytes)),
                        srcBytes + (static_cast<size_t>(y * surface->pitch)), rowBytes);
        }
        SDL_UnmapGPUTransferBuffer(device_, transferBuf);

        SDL_GPUTextureTransferInfo src{
            .transfer_buffer = transferBuf,
            .offset = 0,
        };
        SDL_GPUTextureRegion dst{
            .texture = rawTex,
            .w = width,
            .h = height,
            .d = 1,
        };
        SDL_UploadToGPUTexture(copyPass, &src, &dst, false);

        SDL_ReleaseGPUTransferBuffer(device_, transferBuf);

        uploaded_.push_back({.Handle = SdlGpuTextureHandle{device_, rawTex}});
    }

    SDL_EndGPUCopyPass(copyPass);
    SDL_SubmitGPUCommandBuffer(cmd);
}

Texture TextureStore::enqueueSurface(SdlSurfaceHandle surface) {
    std::scoped_lock lock{pendingMut_};

    const glm::ivec2 pixelSize{surface->w, surface->h};
    pending_.push_back(std::move(surface));

    return Texture{
        .Key = TextureKey{nextKey_++},
        .UvRect = {0.0F, 0.0F, 1.0F, 1.0F},
        .PixelSize = pixelSize,
    };
}

const GpuTexture* TextureStore::Resolve(TextureKey key) const {
    if (key.GetValue() >= uploaded_.size()) {
        static std::once_flag logged;
        std::call_once(logged, [&] {
            spdlog::error("Failed to resolve texture. Key out of range ({})", key.GetValue());
        });
        return nullptr;
    }

    const auto& tex = uploaded_[key.GetValue()];

    if (tex.Handle == nullptr) {
        return nullptr;
    }

    return &tex;
}

} // namespace panlid2
