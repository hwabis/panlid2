#include "panlid2/textures/text/FontStore.hh"
#include "panlid2/textures/ITextureStore.hh"
#include "panlid2/textures/Texture.hh"
#include "panlid2/textures/text/FontMetrics.hh"
#include "panlid2/textures/text/FontUsage.hh"
#include "panlid2/textures/text/Glyph.hh"
#include "panlid2/threading/ThreadSafety.hh"
#include <SDL3/SDL_filesystem.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <ios>
#include <iterator>
#include <spdlog/spdlog.h>
#include <stb_truetype.h>
#include <string>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

constexpr int kFirstChar = 32;

} // namespace

FontStore::FontStore(ITextureStore& textures) : textures_(&textures) {
    const char* base = SDL_GetBasePath();
    basePath_ = (base != nullptr) ? base : "";
}

Glyph FontStore::Get(const FontUsage& font, char c) {
    EnsureUpdateThread();

    const BakedFont& baked = getOrBake(font);
    const auto uc = static_cast<unsigned char>(c);
    const int index =
        (uc >= kFirstChar && uc < kFirstChar + kCharCount) ? (uc - kFirstChar) : ('?' - kFirstChar);
    return baked.Glyphs[static_cast<size_t>(index)];
}

FontMetrics FontStore::GetMetrics(const FontUsage& font) {
    EnsureUpdateThread();
    return getOrBake(font).Metrics;
}

const FontStore::BakedFont& FontStore::getOrBake(const FontUsage& font) {
    if (auto it = bakedCache_.find(font); it != bakedCache_.end()) {
        return it->second;
    }

    std::string fullPath = basePath_ + font.Path;
    auto bytesIt = fontBytesCache_.find(fullPath);

    if (bytesIt == fontBytesCache_.end()) {
        std::ifstream file{fullPath, std::ios::binary};
        std::vector<uint8_t> loaded{std::istreambuf_iterator<char>{file},
                                    std::istreambuf_iterator<char>{}};
        bytesIt = fontBytesCache_.emplace(std::move(fullPath), std::move(loaded)).first;
    }

    const std::vector<uint8_t>& fontBytes = bytesIt->second;
    stbtt_fontinfo info{};
    if (fontBytes.empty() || stbtt_InitFont(&info, fontBytes.data(), 0) == 0) {
        spdlog::error("Failed to load font: {}", font.Path);
        return bakedCache_.emplace(font, makeFailedFont(font)).first->second;
    }

    int rawAscent = 0;
    int rawDescent = 0;
    int rawLineGap = 0;
    stbtt_GetFontVMetrics(&info, &rawAscent, &rawDescent, &rawLineGap);
    const float scale = stbtt_ScaleForPixelHeight(&info, font.Size);

    FontMetrics metrics{
        .Ascent = static_cast<float>(rawAscent) * scale,
        .Descent = static_cast<float>(-rawDescent) * scale,
    };

    constexpr int kMaxAtlasSize = 2048;
    int atlasSize = 128;
    std::vector<uint8_t> coverage;
    std::array<stbtt_packedchar, kCharCount> chars{};
    for (;; atlasSize *= 2) {
        if (atlasSize > kMaxAtlasSize) {
            spdlog::error("Font does not fit an atlas: {} at {}", font.Path, font.Size);
            return bakedCache_.emplace(font, makeFailedFont(font)).first->second;
        }
        coverage.assign(static_cast<size_t>(atlasSize) * atlasSize, 0);
        stbtt_pack_context pack{};
        if (stbtt_PackBegin(&pack, coverage.data(), atlasSize, atlasSize, 0, 1, nullptr) == 0) {
            continue;
        }
        const int fit = stbtt_PackFontRange(&pack, fontBytes.data(), 0, font.Size, kFirstChar,
                                            kCharCount, chars.data());
        stbtt_PackEnd(&pack);
        if (fit != 0) {
            break;
        }
    }

    std::vector<uint8_t> rgba(coverage.size() * 4);

    for (size_t i = 0; i < coverage.size(); ++i) {
        rgba[(i * 4) + 0] = 255;
        rgba[(i * 4) + 1] = 255;
        rgba[(i * 4) + 2] = 255;
        rgba[(i * 4) + 3] = coverage[i];
    }

    const Texture atlasTex = textures_->Create(rgba, {atlasSize, atlasSize});
    const float invAtlas = 1.0F / static_cast<float>(atlasSize);
    std::array<Glyph, kCharCount> glyphs{};

    for (size_t i = 0; i < kCharCount; ++i) {
        const stbtt_packedchar& pc = chars[i];
        Glyph& g = glyphs[i];
        g.Tex = atlasTex;
        g.Tex.PixelSize = {pc.x1 - pc.x0, pc.y1 - pc.y0};
        g.Tex.UvRect = {static_cast<float>(pc.x0) * invAtlas, static_cast<float>(pc.y0) * invAtlas,
                        static_cast<float>(pc.x1) * invAtlas, static_cast<float>(pc.y1) * invAtlas};
        g.Offset = {pc.xoff, pc.yoff};
        g.Advance = pc.xadvance;
    }

    return bakedCache_
        .emplace(font,
                 BakedFont{
                     .Metrics = metrics,
                     .Glyphs = glyphs,
                 })
        .first->second;
}

FontStore::BakedFont FontStore::makeFailedFont(const FontUsage& font) {
    const std::array<uint8_t, 4> magentaPixel{255, 0, 255, 255};
    const Texture magenta = textures_->Create(magentaPixel, {1, 1});

    FontStore::BakedFont failed;
    failed.Metrics = {.Ascent = font.Size * 0.8F, .Descent = font.Size * 0.2F};

    for (Glyph& g : failed.Glyphs) {
        g.Tex = magenta;
        g.Tex.PixelSize = {static_cast<int>(font.Size * 0.5F), static_cast<int>(font.Size * 0.7F)};
        g.Offset = {0.0F, -font.Size * 0.7F};
        g.Advance = font.Size * 0.6F;
    }
    return failed;
}

} // namespace panlid2
