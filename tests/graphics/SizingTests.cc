#include "TextureStore.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/graphics/drawables/Sprite.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <glm/vec2.hpp>
#include <stdexcept>

using namespace panlid2;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kEps = 1e-4;

void RequireSize(const Drawable& d, float w, float h) {
    const glm::vec2 size = d.GetDrawSize();
    REQUIRE_THAT(size.x, WithinAbs(w, kEps));
    REQUIRE_THAT(size.y, WithinAbs(h, kEps));
}

} // namespace

TEST_CASE("Absolute sizing returns Size", "[Sizing]") {
    Drawable d;
    d.Size = {30, 40};

    RequireSize(d, 30, 40);
}

TEST_CASE("Relative sizing multiplies the parent's draw size", "[Sizing][Relative]") {
    Container parent;
    parent.Size = {200, 100};

    auto& child = parent.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.YSizing = SizingMode::Relative;
    child.Size = {0.5F, 0.25F};

    RequireSize(child, 100, 25);
}

TEST_CASE("Each axis picks its own mode", "[Sizing][Relative]") {
    Container parent;
    parent.Size = {200, 100};

    auto& child = parent.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.Size = {0.5F, 70};

    RequireSize(child, 100, 70);
}

TEST_CASE("Relative sizes nest", "[Sizing][Relative]") {
    Container grandparent;
    grandparent.Size = {400, 200};

    auto& parent = grandparent.Add<Container>();
    parent.XSizing = SizingMode::Relative;
    parent.YSizing = SizingMode::Relative;
    parent.Size = {0.5F, 0.5F};

    auto& child = parent.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.YSizing = SizingMode::Relative;
    child.Size = {0.5F, 0.5F};

    RequireSize(parent, 200, 100);
    RequireSize(child, 100, 50);
}

TEST_CASE("A root with a Relative axis has size 0 on that axis", "[Sizing][Relative]") {
    Drawable d;
    d.XSizing = SizingMode::Relative;
    d.Size = {0.5F, 70};

    RequireSize(d, 0, 70);
}

TEST_CASE("Auto sizing wraps the children's bounding box", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& a = c.Add<Drawable>();
    a.Position = {10, 20};
    a.Size = {30, 40};

    auto& b = c.Add<Drawable>();
    b.Position = {50, 0};
    b.Size = {20, 20};

    // a ends at (40, 60), b ends at (70, 20)
    RequireSize(c, 70, 60);
}

TEST_CASE("Auto sizing with no children is zero", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;
    c.Size = {123, 456}; // ignored on Auto axes

    RequireSize(c, 0, 0);
}

TEST_CASE("Auto on one axis leaves the other axis alone", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.Size = {999, 80};

    auto& child = c.Add<Drawable>();
    child.Size = {30, 500};

    RequireSize(c, 30, 80);
}

TEST_CASE("Auto sizing counts the child's Scale", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& child = c.Add<Drawable>();
    child.Size = {50, 10};
    child.Scale = {2, 3};

    RequireSize(c, 100, 30);
}

TEST_CASE("Auto sizing counts the child's Origin", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& child = c.Add<Drawable>();
    child.Position = {100, 100};
    child.Size = {50, 50};
    child.Origin = Anchor::Center;

    // The child covers 75..125 on both axes
    RequireSize(c, 125, 125);
}

TEST_CASE("Auto sizing nests", "[Sizing][Auto]") {
    Container outer;
    outer.XSizing = SizingMode::Auto;
    outer.YSizing = SizingMode::Auto;

    auto& inner = outer.Add<Container>();
    inner.Position = {10, 10};
    inner.XSizing = SizingMode::Auto;
    inner.YSizing = SizingMode::Auto;

    auto& leaf = inner.Add<Drawable>();
    leaf.Size = {30, 20};

    RequireSize(inner, 30, 20);
    RequireSize(outer, 40, 30);
}

TEST_CASE("Relative children fill an Auto parent made by their siblings",
          "[Sizing][Auto][Relative]") {
    // A label with a background that fills the container
    Container c;
    c.Size = {300, 0};
    c.YSizing = SizingMode::Auto;

    auto& background = c.Add<Drawable>();
    background.XSizing = SizingMode::Relative;
    background.YSizing = SizingMode::Relative;
    background.Size = {1, 1};

    auto& label = c.Add<Drawable>();
    label.Size = {100, 40};

    RequireSize(c, 300, 40);
    RequireSize(background, 300, 40);
}

TEST_CASE("An Auto parent of only Relative children has size 0", "[Sizing][Auto][Relative]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& child = c.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.YSizing = SizingMode::Relative;
    child.Size = {1, 1};

    RequireSize(c, 0, 0);
    RequireSize(child, 0, 0);
}

TEST_CASE("A child Relative on the other axis does not loop", "[Sizing][Auto][Relative]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.Size = {0, 100};

    auto& child = c.Add<Drawable>();
    child.YSizing = SizingMode::Relative;
    child.Size = {60, 0.5F};

    RequireSize(c, 60, 100);
    RequireSize(child, 60, 50);
}

TEST_CASE("A non-TopLeft anchor on an Auto axis is an error", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;

    auto& child = c.Add<Drawable>();
    child.Size = {10, 10};
    child.Anchor = Anchor::CenterRight;

    REQUIRE_THROWS_AS(c.GetDrawSize(), std::runtime_error);
}

TEST_CASE("An anchor on the other axis is fine", "[Sizing][Auto]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.Size = {0, 100};

    auto& child = c.Add<Drawable>();
    child.Size = {10, 10};
    child.Anchor = Anchor::BottomLeft;

    REQUIRE_NOTHROW(c.GetDrawSize());
    RequireSize(c, 10, 100);
}

TEST_CASE("A Relative child may use any anchor in an Auto parent", "[Sizing][Auto][Relative]") {
    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& label = c.Add<Drawable>();
    label.Size = {50, 20};

    auto& filler = c.Add<Drawable>();
    filler.XSizing = SizingMode::Relative;
    filler.YSizing = SizingMode::Relative;
    filler.Size = {1, 1};
    filler.Anchor = Anchor::Center;

    REQUIRE_NOTHROW(c.GetDrawSize());
    RequireSize(c, 50, 20);
}

TEST_CASE("Auto on a plain drawable is an error", "[Sizing][Auto]") {
    Drawable d;
    d.XSizing = SizingMode::Auto;

    REQUIRE_THROWS_AS(d.GetDrawSize(), std::runtime_error);
}

TEST_CASE("Screen space quad uses the draw size", "[Sizing][Relative]") {
    Container parent;
    parent.Position = {10, 20};
    parent.Size = {200, 100};

    auto& child = parent.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.YSizing = SizingMode::Relative;
    child.Size = {0.5F, 0.5F};

    const auto quad = ComputeScreenSpaceDrawQuad(child.GetWorldMatrix(), child.GetDrawSize());

    REQUIRE_THAT(quad[0].x, WithinAbs(10, kEps));
    REQUIRE_THAT(quad[0].y, WithinAbs(20, kEps));
    REQUIRE_THAT(quad[2].x, WithinAbs(110, kEps));
    REQUIRE_THAT(quad[2].y, WithinAbs(70, kEps));
}

TEST_CASE("Contains uses the draw size", "[Sizing][Relative]") {
    Container parent;
    parent.Size = {200, 100};

    auto& child = parent.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.YSizing = SizingMode::Relative;
    child.Size = {0.5F, 0.5F};

    REQUIRE(child.Contains({50, 25}));
    REQUIRE_FALSE(child.Contains({150, 25}));
    REQUIRE_FALSE(child.Contains({50, 75}));
}

TEST_CASE("An Auto container is placed using its measured size", "[Sizing][Auto]") {
    Container parent;
    parent.Size = {200, 100};

    auto& autoBox = parent.Add<Container>();
    autoBox.XSizing = SizingMode::Auto;
    autoBox.YSizing = SizingMode::Auto;
    autoBox.Anchor = Anchor::Center;
    autoBox.Origin = Anchor::Center;

    auto& inner = autoBox.Add<Drawable>();
    inner.Size = {40, 20};

    const auto quad = ComputeScreenSpaceDrawQuad(autoBox.GetWorldMatrix(), autoBox.GetDrawSize());
    REQUIRE_THAT(quad[0].x, WithinAbs(80, kEps));
    REQUIRE_THAT(quad[0].y, WithinAbs(40, kEps));
    REQUIRE_THAT(quad[2].x, WithinAbs(120, kEps));
    REQUIRE_THAT(quad[2].y, WithinAbs(60, kEps));
}

TEST_CASE("An Auto sprite is as big as its texture", "[Sizing][Sprite]") {
    TextureStore store{nullptr};

    Sprite s;
    s.Tex = store.Get("assets/textures/pixel4x2.png");
    s.XSizing = SizingMode::Auto;
    s.YSizing = SizingMode::Auto;

    RequireSize(s, 4, 2);
}

TEST_CASE("A sprite is Absolute by default and ignores its texture size", "[Sizing][Sprite]") {
    TextureStore store{nullptr};

    Sprite s;
    s.Tex = store.Get("assets/textures/pixel4x2.png");
    s.Size = {10, 20};

    RequireSize(s, 10, 20);
}

TEST_CASE("A sprite can be Auto on one axis only", "[Sizing][Sprite]") {
    TextureStore store{nullptr};

    Sprite s;
    s.Tex = store.Get("assets/textures/pixel4x2.png");
    s.XSizing = SizingMode::Auto;
    s.Size = {999, 50};

    RequireSize(s, 4, 50);
}

TEST_CASE("An Auto sprite with the placeholder texture is 1x1", "[Sizing][Sprite]") {
    TextureStore store{nullptr};

    Sprite s;
    s.Tex = store.Get("assets/textures/does_not_exist.png");
    s.XSizing = SizingMode::Auto;
    s.YSizing = SizingMode::Auto;

    RequireSize(s, 1, 1);
}

TEST_CASE("An Auto container wraps an Auto sprite", "[Sizing][Sprite][Auto]") {
    TextureStore store{nullptr};

    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& s = c.Add<Sprite>();
    s.Tex = store.Get("assets/textures/pixel4x2.png");
    s.XSizing = SizingMode::Auto;
    s.YSizing = SizingMode::Auto;
    s.Position = {10, 10};

    RequireSize(c, 14, 12);
}

TEST_CASE("A Relative background fills a container wrapped around an Auto sprite",
          "[Sizing][Sprite][Auto][Relative]") {
    TextureStore store{nullptr};

    Container c;
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;

    auto& background = c.Add<Sprite>();
    background.XSizing = SizingMode::Relative;
    background.YSizing = SizingMode::Relative;
    background.Size = {1, 1};

    auto& s = c.Add<Sprite>();
    s.Tex = store.Get("assets/textures/pixel4x2.png");
    s.XSizing = SizingMode::Auto;
    s.YSizing = SizingMode::Auto;

    RequireSize(c, 4, 2);
    RequireSize(background, 4, 2);
}
