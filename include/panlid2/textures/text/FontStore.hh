#pragma once

#include "panlid2/textures/ITextureStore.hh"
#include "panlid2/textures/text/FontMetrics.hh"
#include "panlid2/textures/text/FontUsage.hh"
#include "panlid2/textures/text/Glyph.hh"
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace panlid2 {

class FontStore {
  public:
    explicit FontStore(ITextureStore& textures);

    Glyph Get(const FontUsage& font, char c);
    FontMetrics GetMetrics(const FontUsage& font);

  private:
    static constexpr int kCharCount = 95;

    struct BakedFont {
        FontMetrics Metrics{};
        std::array<Glyph, kCharCount> Glyphs{};
    };

    const BakedFont& getOrBake(const FontUsage& font);
    BakedFont makeFailedFont(const FontUsage& font);

    ITextureStore* textures_;
    std::string basePath_;

    // key: full path to ttf
    std::unordered_map<std::string, std::vector<uint8_t>> fontBytesCache_;
    std::unordered_map<FontUsage, BakedFont> bakedCache_;
};

} // namespace panlid2
