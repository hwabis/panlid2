#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

using namespace panlid2;

namespace {

class Circle : public Drawable {
  public:
    [[nodiscard]] bool Contains(glm::vec2 screenPos) const override {
        auto local = ToLocalSpace(screenPos);
        if (!local.has_value()) {
            return false;
        }

        return glm::distance(*local, Size / 2.0F) <= Size.x / 2.0F;
    }
};

} // namespace

TEST_CASE("Contains uses half-open bounds: left and top edges are in, right and bottom are out",
          "[Drawable][HitTest]") {
    Drawable d;
    d.Position = {100, 100};
    d.Size = {50, 50};

    REQUIRE(d.Contains({120, 130}));

    REQUIRE(d.Contains({100, 120}));
    REQUIRE(d.Contains({120, 100}));
    REQUIRE_FALSE(d.Contains({150, 120}));
    REQUIRE_FALSE(d.Contains({120, 150}));
    REQUIRE_FALSE(d.Contains({150, 150}));

    REQUIRE_FALSE(d.Contains({99, 120}));
    REQUIRE_FALSE(d.Contains({120, 99}));
    REQUIRE_FALSE(d.Contains({160, 130}));
}

TEST_CASE("Contains follows the origin", "[Drawable][HitTest]") {
    Drawable d;
    d.Position = {100, 100};
    d.Size = {40, 20};
    d.Origin = Anchor::Center;

    REQUIRE(d.Contains({100, 100}));
    REQUIRE(d.Contains({81, 91}));
    REQUIRE_FALSE(d.Contains({79, 100}));
    REQUIRE_FALSE(d.Contains({100, 111}));
}

TEST_CASE("Contains accounts for rotation", "[Drawable][HitTest]") {
    Drawable d;
    d.Position = {100, 100};
    d.Size = {40, 20};
    d.Origin = Anchor::Center;
    d.Rotation = Angle::FromDegrees(90);

    // After a quarter turn the box covers x 90..110 and y 80..120
    REQUIRE(d.Contains({100, 115}));
    REQUIRE_FALSE(d.Contains({115, 100}));
}

TEST_CASE("Contains treats a box turned 45 degrees as a diamond", "[Drawable][HitTest]") {
    Drawable d;
    d.Position = {200, 200};
    d.Size = {100, 100};
    d.Origin = Anchor::Center;
    d.Rotation = Angle::FromDegrees(45);

    REQUIRE(d.Contains({260, 200}));
    REQUIRE_FALSE(d.Contains({280, 200}));

    // A corner of the unrotated square, now outside the diamond
    REQUIRE_FALSE(d.Contains({250, 250}));
}

TEST_CASE("Contains accounts for shear", "[Drawable][HitTest]") {
    Drawable d;
    d.Size = {10, 10};
    d.Shear = {0.5F, 0.0F};

    // The bottom edge has slid right by 5, so x 12 is inside at y 8 and x 3 is outside
    REQUIRE(d.Contains({12, 8}));
    REQUIRE_FALSE(d.Contains({3, 8}));
}

TEST_CASE("Contains accounts for a scaled parent", "[Drawable][HitTest]") {
    Container parent;
    parent.Position = {100, 100};
    parent.Scale = {2, 2};

    auto& child = parent.Add<Drawable>([](Drawable& d) {
        d.Position = {10, 10};
        d.Size = {10, 10};
    });

    // The child covers x 120..140 and y 120..140 on screen
    REQUIRE(child.Contains({130, 130}));
    REQUIRE_FALSE(child.Contains({115, 130}));
    REQUIRE_FALSE(child.Contains({145, 130}));
}

TEST_CASE("A drawable squashed to zero width contains nothing", "[Drawable][HitTest]") {
    Drawable d;
    d.Position = {100, 100};
    d.Size = {50, 50};
    d.Scale = {0, 1};

    REQUIRE_FALSE(d.Contains({100, 120}));
    REQUIRE_FALSE(d.Contains({120, 120}));
}

TEST_CASE("ToLocalSpace has no answer for a flattened drawable", "[Drawable][HitTest]") {
    Drawable d;
    d.Size = {50, 50};

    REQUIRE(d.ToLocalSpace({1, 1}).has_value());

    d.Scale = {1, 0};
    REQUIRE_FALSE(d.ToLocalSpace({1, 1}).has_value());
}

TEST_CASE("An overridden Contains is used through the base class", "[Drawable][HitTest]") {
    Circle circle;
    circle.Size = {100, 100};
    const Drawable& asBase = circle;

    REQUIRE(asBase.Contains({50, 50}));
    REQUIRE(asBase.Contains({95, 50}));

    // Inside the bounding rectangle but outside the circle
    REQUIRE_FALSE(asBase.Contains({5, 5}));
    REQUIRE_FALSE(asBase.Contains({99, 99}));
}
