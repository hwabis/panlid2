#include "Renderer.hh"
#include "PipelineStore.hh"
#include "SdlHandles.hh"
#include "ViewUniforms.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/pipelines/Vertex.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <array>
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
#include <unordered_map>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

constexpr int kVerticesPerDrawInfo = 6;

struct DrawInstructions {
    PipelineKey PipeKey;
    TextureKey TexKey;
    size_t FirstIndex{};
    int NumVertices{};
    std::array<std::byte, 64> FragUniforms{};
    uint8_t FragUniformSize = 0;

    [[nodiscard]] bool CanMergeWith(PipelineKey pipelineKey, TextureKey textureKey,
                                    const DrawInfo& info) const {
        return PipeKey == pipelineKey && TexKey == textureKey &&
               FragUniformSize == info.FragUniformSize &&
               std::memcmp(FragUniforms.data(), info.FragUniforms.data(), FragUniformSize) == 0;
    }
};

struct VerticesToDraw {
    std::unordered_map<PipelineKey, std::vector<Vertex>> Vertices;
    std::vector<DrawInstructions> Draws;
};

VerticesToDraw GetVerticesToDraw(std::span<const DrawInfo> drawInfo, PipelineKey defaultPipelineKey,
                                 TextureKey defaultTextureKey) {
    VerticesToDraw ret;

    for (const auto& info : drawInfo) {
        const PipelineKey pipeKey = info.CustomPipelineKey.value_or(defaultPipelineKey);
        const TextureKey texKey = info.TexKey.value_or(defaultTextureKey);

        auto& vertices = ret.Vertices[pipeKey];

        // todo knowing about PipelineStore::kMaxVertexBufferSize is a little awkward
        if ((vertices.size() + kVerticesPerDrawInfo) * sizeof(vertices[0]) >
            PipelineStore::kMaxVertexBufferSize) {
            static std::once_flag logged;
            std::call_once(logged, [&] {
                spdlog::error("This pipeline cannot fit any more vertices into the vertex buffer");
            });
            continue;
        }

        size_t firstIndex = vertices.size();

        constexpr std::array<size_t, 6> kQuadIndices{0, 2, 3, 0, 1, 2};
        for (size_t i : kQuadIndices) {
            vertices.push_back({
                .Position = info.Quad[i],
                .Uv = info.Uv[i],
                .Color = info.Color,
            });
        }

        if (ret.Draws.empty() || !ret.Draws.back().CanMergeWith(pipeKey, texKey, info)) {
            ret.Draws.push_back({
                .PipeKey = pipeKey,
                .TexKey = texKey,
                .FirstIndex = firstIndex,
                .NumVertices = 0,
                .FragUniforms = info.FragUniforms,
                .FragUniformSize = info.FragUniformSize,
            });
        }
        ret.Draws.back().NumVertices += kVerticesPerDrawInfo;
    }

    return ret;
}

SdlGpuSamplerHandle CreateDefaultSampler(SDL_GPUDevice* device) {
    SDL_GPUSamplerCreateInfo samplerInfo{
        .min_filter = SDL_GPU_FILTER_LINEAR,
        .mag_filter = SDL_GPU_FILTER_LINEAR,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
    };

    SDL_GPUSampler* raw = SDL_CreateGPUSampler(device, &samplerInfo);
    if (raw == nullptr) {
        throw std::runtime_error(SDL_GetError());
    }

    return {device, raw};
}

SDL_GPUPresentMode PickPresentMode(SDL_GPUDevice* device, SDL_Window* window, FrameLimit limit) {
    if (limit == FrameLimit::VSync) {
        return SDL_GPU_PRESENTMODE_VSYNC;
    }

    // Note: on Windows (windowed, 60 Hz) the mailbox modes top out at ~120 fps even for
    // Refresh4x. But it properly goes to 240 when minimized or covered. todo try directx
    // instead
    for (SDL_GPUPresentMode mode : {SDL_GPU_PRESENTMODE_MAILBOX, SDL_GPU_PRESENTMODE_IMMEDIATE}) {
        if (SDL_WindowSupportsGPUPresentMode(device, window, mode)) {
            return mode;
        }
    }

    return SDL_GPU_PRESENTMODE_VSYNC;
}

} // namespace

Renderer::Renderer(SDL_Window* window, SDL_GPUDevice* device)
    : window_(window), device_(device), windowClaim_(device, window),
      pipelines_(device, SDL_GetGPUSwapchainTextureFormat(device, window)), textures_(device),
      defaultSampler_(CreateDefaultSampler(device)) {
    if (!windowClaim_) {
        throw std::runtime_error(std::format("GPU device window claim failed: {}", SDL_GetError()));
    }

    constexpr Uint32 kFramesInFlight = 2;
    SDL_SetGPUAllowedFramesInFlight(device_, kFramesInFlight);

    const SDL_DisplayMode* display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    spdlog::info("Renderer starting. Display {:.2f} Hz",
                 display != nullptr ? display->refresh_rate : 0.0F);
}

Renderer::~Renderer() { SDL_WaitForGPUIdle(device_); }

void Renderer::Render(std::span<const DrawInfo> drawInfo) {
    SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device_);

    SDL_GPUTexture* texture = nullptr;
    Uint32 w;
    Uint32 h;
    SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window_, &texture, &w, &h);
    if (texture == nullptr) {
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return;
    }

    pipelines_.BuildPendingPipelines();
    textures_.UploadPendingTextures();

    auto toDraw =
        GetVerticesToDraw(drawInfo, pipelines_.GetPassthroughKey(), textures_.GetWhiteKey());

    SDL_GPUCommandBuffer* copyCommandBuffer = SDL_AcquireGPUCommandBuffer(device_);
    auto* copyPass = SDL_BeginGPUCopyPass(copyCommandBuffer);

    for (const auto& [pipelineKey, vertices] : toDraw.Vertices) {
        const GpuPipeline* pipeline = pipelines_.Resolve(pipelineKey);
        if (pipeline == nullptr) {
            static std::once_flag logged;
            std::call_once(logged, [&] {
                spdlog::error("Tried to get an unloaded pipeline (key {})", pipelineKey.GetValue());
            });
            pipeline = pipelines_.Resolve(pipelines_.GetPassthroughKey());
        }

        const auto byteCount = static_cast<Uint32>(vertices.size() * sizeof(vertices[0]));

        void* mapped = SDL_MapGPUTransferBuffer(device_, pipeline->TransferBuffer, true);
        std::memcpy(mapped, vertices.data(), byteCount);
        SDL_UnmapGPUTransferBuffer(device_, pipeline->TransferBuffer);

        SDL_GPUTransferBufferLocation srcTransfer{
            .transfer_buffer = pipeline->TransferBuffer,
        };
        SDL_GPUBufferRegion dstTransfer{
            .buffer = pipeline->VertexBuffer,
            .size = byteCount,
        };

        SDL_UploadToGPUBuffer(copyPass, &srcTransfer, &dstTransfer, true);
    }

    SDL_EndGPUCopyPass(copyPass);
    SDL_SubmitGPUCommandBuffer(copyCommandBuffer);

    SDL_GPUColorTargetInfo target{
        .texture = texture,
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_STORE,
    };
    SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commandBuffer, &target, 1, nullptr);

    std::optional<PipelineKey> prevPipeKey;

    for (const auto& draw : toDraw.Draws) {
        const GpuPipeline* pipeline = pipelines_.Resolve(draw.PipeKey);
        if (pipeline == nullptr) {
            static std::once_flag logged;
            std::call_once(logged, [&] {
                spdlog::error("Tried to get an unloaded pipeline (key {})",
                              draw.PipeKey.GetValue());
            });
            pipeline = pipelines_.Resolve(pipelines_.GetPassthroughKey());
        }

        if (prevPipeKey != draw.PipeKey) {
            SDL_BindGPUGraphicsPipeline(renderPass, pipeline->Pipeline);
        }
        prevPipeKey = draw.PipeKey;

        SDL_GPUBufferBinding vertexBinding{
            .buffer = pipeline->VertexBuffer,
        };
        SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);

        ViewUniforms viewUniforms{
            .WindowSize = {w, h},
        };
        SDL_PushGPUVertexUniformData(commandBuffer, 0, &viewUniforms, sizeof(viewUniforms));

        if (pipeline->Desc.UsesFragTexture) {
            const auto* tex = textures_.Resolve(draw.TexKey);
            if (tex == nullptr) {
                continue;
            }

            SDL_GPUTextureSamplerBinding binding{
                .texture = tex->Handle,
                .sampler = defaultSampler_,
            };
            SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);
        }

        const bool expectsUniforms = pipeline->Desc.UsesFragUniforms;
        const bool hasUniforms = draw.FragUniformSize > 0;

        if (expectsUniforms != hasUniforms) {
            static std::once_flag logged;
            std::call_once(logged, [&] {
                spdlog::error("Pipeline '{}' {} fragment uniforms, but draw provided {} bytes",
                              pipeline->Desc.Name,
                              pipeline->Desc.UsesFragUniforms ? "expects" : "does not expect",
                              draw.FragUniformSize);
            });
            continue;
        }

        if (hasUniforms) {
            SDL_PushGPUFragmentUniformData(commandBuffer, 0, draw.FragUniforms.data(),
                                           draw.FragUniformSize);
        }

        SDL_DrawGPUPrimitives(renderPass, draw.NumVertices, 1, draw.FirstIndex, 0);
    }

    SDL_EndGPURenderPass(renderPass);
    SDL_SubmitGPUCommandBuffer(commandBuffer);
}

FrameLimit Renderer::SetFrameLimit(FrameLimit limit) {
    const SDL_GPUPresentMode mode = PickPresentMode(device_, window_, limit);

    if (!SDL_SetGPUSwapchainParameters(device_, window_, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode)) {
        spdlog::error("Failed to set present mode: {}", SDL_GetError());
        return currentLimit_;
    }

    if (limit != FrameLimit::VSync && mode == SDL_GPU_PRESENTMODE_VSYNC) {
        spdlog::warn("Present mode for the requested limit is unsupported, using VSync");
    }

    currentLimit_ = (mode == SDL_GPU_PRESENTMODE_VSYNC) ? FrameLimit::VSync : limit;
    return currentLimit_;
}

} // namespace panlid2
