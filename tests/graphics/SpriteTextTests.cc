#include "TestAccess.hh"
#include "TextureStore.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/graphics/drawables/SpriteText.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/textures/text/FontMetrics.hh"
#include "panlid2/textures/text/FontStore.hh"
#include "panlid2/textures/text/FontUsage.hh"
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <string>
#include <vector>

using namespace panlid2;
using Catch::Matchers::WithinAbs;

namespace {

struct TextEnv {
    TextureStore Textures{nullptr};
    FontStore Fonts{Textures};
    DependencyContainer Deps;

    TextEnv() { Deps.Cache<FontStore>(Fonts); }
};

float ExpectedWidth(FontStore& fonts, const std::string& text, const FontUsage& font = {}) {
    float width = 0.0F;
    for (const char c : text) {
        width += fonts.Get(font, c).Advance;
    }
    return std::ceil(width);
}

float ExpectedHeight(FontStore& fonts, const FontUsage& font = {}) {
    const FontMetrics m = fonts.GetMetrics(font);
    return std::ceil(m.Ascent + m.Descent);
}

std::vector<DrawInfo> DrawAll(Container& root) {
    std::vector<DrawInfo> info;
    TestAccess::DrawTree(root, info);
    return info;
}

} // namespace

TEST_CASE("SpriteText is as wide as its advances and as tall as ascent plus descent",
          "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("Hello");
    TestAccess::LoadTree(root, env.Deps);

    const glm::vec2 size = text.GetDrawSize();

    CHECK_THAT(size.x, WithinAbs(ExpectedWidth(env.Fonts, "Hello"), 1e-4));
    CHECK_THAT(size.y, WithinAbs(ExpectedHeight(env.Fonts), 1e-4));
}

TEST_CASE("The text box is a whole number of pixels", "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("hi BYE 123 !? ...");
    TestAccess::LoadTree(root, env.Deps);

    const glm::vec2 size = text.GetDrawSize();

    CHECK(size.x == std::floor(size.x));
    CHECK(size.y == std::floor(size.y));
}

TEST_CASE("Empty text has no width, still has a height, and draws nothing", "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("");
    TestAccess::LoadTree(root, env.Deps);

    CHECK(text.GetDrawSize().x == 0.0F);
    CHECK(text.GetDrawSize().y > 0.0F);
    CHECK(DrawAll(root).empty());
}

TEST_CASE("Each visible character is one quad; spaces draw nothing but still advance",
          "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& tight = root.Add<SpriteText>("AB");
    auto& spaced = root.Add<SpriteText>("A B");
    TestAccess::LoadTree(root, env.Deps);

    const float tightWidth = tight.GetDrawSize().x;
    const float spacedWidth = spaced.GetDrawSize().x;
    const float space = env.Fonts.Get(FontUsage{}, ' ').Advance;

    CHECK(DrawAll(root).size() == 4);                            // A, B, A, B
    CHECK_THAT(spacedWidth - tightWidth, WithinAbs(space, 1.0)); // ceil can add up to 1
}

TEST_CASE("All characters of one font share one atlas texture", "[SpriteText]") {
    TextEnv env;
    Container root;
    root.Add<SpriteText>("hi BYE 123");
    TestAccess::LoadTree(root, env.Deps);

    const std::vector<DrawInfo> info = DrawAll(root);

    REQUIRE_FALSE(info.empty());
    for (const DrawInfo& d : info) {
        CHECK(d.TexKey == info.front().TexKey);
    }
}

TEST_CASE("The Color tint reaches every character", "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("abc");
    text.Color = {1.0F, 0.0F, 0.0F, 1.0F};
    TestAccess::LoadTree(root, env.Deps);

    for (const DrawInfo& d : DrawAll(root)) {
        CHECK(d.Color == glm::vec4{1.0F, 0.0F, 0.0F, 1.0F});
    }
}

TEST_CASE("Changing the text updates the size and the quads", "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("Hi");
    TestAccess::LoadTree(root, env.Deps);
    const float before = text.GetDrawSize().x;

    text.SetText("Hi there");

    CHECK(text.GetDrawSize().x > before);
    CHECK_THAT(text.GetDrawSize().x, WithinAbs(ExpectedWidth(env.Fonts, "Hi there"), 1e-4));
    CHECK(DrawAll(root).size() == 7); // the space draws nothing
}

TEST_CASE("Text set before the tree loads is laid out when it loads", "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("Hello"); // root is not loaded, so the child is not either

    CHECK(text.GetDrawSize().x == 0.0F); // no font store yet, nothing to lay out with

    TestAccess::LoadTree(root, env.Deps);

    CHECK_THAT(text.GetDrawSize().x, WithinAbs(ExpectedWidth(env.Fonts, "Hello"), 1e-4));
}

TEST_CASE("An Auto container wraps its text", "[SpriteText]") {
    TextEnv env;
    Container box;
    box.XSizing = SizingMode::Auto;
    box.YSizing = SizingMode::Auto;
    auto& text = box.Add<SpriteText>("Hello");
    TestAccess::LoadTree(box, env.Deps);

    CHECK(box.GetDrawSize() == text.GetDrawSize());
    CHECK(box.GetDrawSize().x > 0.0F);
}

TEST_CASE("Right-anchored text lands on whole pixels, so it is not resampled", "[SpriteText]") {
    TextEnv env;

    for (const std::string str : {"hi BYE 123 !? ...", "Hello, world", "iii", "WWW", "fps: 59.9"}) {
        Container root;
        root.Size = {1280, 720};
        auto& text = root.Add<SpriteText>(str);
        text.Anchor = Anchor::TopRight;
        text.Origin = Anchor::TopRight;
        text.Position = {-20, 20};
        TestAccess::LoadTree(root, env.Deps);

        for (const DrawInfo& d : DrawAll(root)) {
            for (const glm::vec2& corner : d.Quad) {
                INFO("text: " << str);
                CHECK_THAT(corner.x, WithinAbs(std::round(corner.x), 1e-3));
                CHECK_THAT(corner.y, WithinAbs(std::round(corner.y), 1e-3));
            }
        }
    }
}

TEST_CASE("A missing font draws a magenta box per character instead of nothing", "[SpriteText]") {
    TextEnv env;
    Container root;
    auto& text = root.Add<SpriteText>("abc");
    TestAccess::LoadTree(root, env.Deps);

    text.SetFont(FontUsage{.Path = "assets/fonts/does_not_exist.ttf"});

    CHECK(text.GetDrawSize().x > 0.0F);
    CHECK(DrawAll(root).size() == 3);
}
