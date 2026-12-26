#include "TextureStore.hh"
#include "panlid2/textures/text/FontMetrics.hh"
#include "panlid2/textures/text/FontStore.hh"
#include "panlid2/textures/text/FontUsage.hh"
#include "panlid2/textures/text/Glyph.hh"
#include <catch2/catch_test_macros.hpp>
#include <glm/glm.hpp>

using namespace panlid2;

TEST_CASE("A baked glyph has pixels, sits above the baseline and has an advance", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const Glyph a = fonts.Get(FontUsage{}, 'A');

    CHECK(a.Tex.PixelSize.x > 0);
    CHECK(a.Tex.PixelSize.y > 0);
    CHECK(a.Offset.y < 0.0F);
    CHECK(a.Advance > 0.0F);

    const glm::vec4& uv = a.Tex.UvRect;
    CHECK(uv.x >= 0.0F);
    CHECK(uv.y >= 0.0F);
    CHECK(uv.z <= 1.0F);
    CHECK(uv.w <= 1.0F);
    CHECK(uv.x < uv.z);
    CHECK(uv.y < uv.w);
}

TEST_CASE("The space glyph has an advance but nothing to draw", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const Glyph space = fonts.Get(FontUsage{}, ' ');

    CHECK(space.Advance > 0.0F);
    CHECK((space.Tex.PixelSize.x == 0 || space.Tex.PixelSize.y == 0));
}

TEST_CASE("Distinct glyphs have distinct atlas rectangles", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const Glyph a = fonts.Get(FontUsage{}, 'A');
    const Glyph b = fonts.Get(FontUsage{}, 'B');

    CHECK(a.Tex.UvRect != b.Tex.UvRect);
}

TEST_CASE("Wider letters advance further", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    CHECK(fonts.Get(FontUsage{}, 'W').Advance > fonts.Get(FontUsage{}, 'i').Advance);
}

TEST_CASE("One font and size share one atlas texture; another size gets its own", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const FontUsage small{.Size = 20.0F};
    const FontUsage big{.Size = 32.0F};

    CHECK(fonts.Get(small, 'A').Tex.Key.Key == fonts.Get(small, 'B').Tex.Key.Key);
    CHECK(fonts.Get(small, 'A').Tex.Key.Key != fonts.Get(big, 'A').Tex.Key.Key);
}

TEST_CASE("Baking is cached: asking again returns the same glyph", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const Glyph first = fonts.Get(FontUsage{}, 'A');
    const Glyph second = fonts.Get(FontUsage{}, 'A');

    CHECK(first.Tex.Key.Key == second.Tex.Key.Key);
    CHECK(first.Tex.UvRect == second.Tex.UvRect);
}

TEST_CASE("Metrics grow with the font size", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const FontMetrics small = fonts.GetMetrics(FontUsage{.Size = 20.0F});
    const FontMetrics big = fonts.GetMetrics(FontUsage{.Size = 40.0F});

    CHECK(small.Ascent > 0.0F);
    CHECK(small.Descent > 0.0F);
    CHECK(big.Ascent > small.Ascent);
    CHECK(big.Descent > small.Descent);
}

TEST_CASE("Characters outside printable ASCII use the question mark glyph", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};

    const Glyph question = fonts.Get(FontUsage{}, '?');

    CHECK(fonts.Get(FontUsage{}, '\n').Tex.UvRect == question.Tex.UvRect);
    CHECK(fonts.Get(FontUsage{}, static_cast<char>(200)).Tex.UvRect == question.Tex.UvRect);
}

TEST_CASE("A missing font does not throw and gives magenta boxes with real sizes", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};
    const FontUsage missing{.Path = "assets/fonts/does_not_exist.ttf", .Size = 20.0F};

    REQUIRE_NOTHROW(fonts.Get(missing, 'A'));

    const Glyph a = fonts.Get(missing, 'A');
    CHECK(a.Tex.Key.Key > 1); // its own magenta texture
    CHECK(a.Tex.PixelSize.x > 0);
    CHECK(a.Tex.PixelSize.y > 0);
    CHECK(a.Advance > 0.0F);

    const FontMetrics metrics = fonts.GetMetrics(missing);
    CHECK(metrics.Ascent > 0.0F);
    CHECK(metrics.Descent > 0.0F);
}

TEST_CASE("A failed font is cached: it makes one texture, not one per request", "[FontStore]") {
    TextureStore textures{nullptr};
    FontStore fonts{textures};
    const FontUsage missing{.Path = "assets/fonts/does_not_exist.ttf"};

    CHECK(fonts.Get(missing, 'A').Tex.Key.Key == fonts.Get(missing, 'B').Tex.Key.Key);
}
