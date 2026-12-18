#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Box.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <chrono>
#include <glm/vec2.hpp>
#include <memory>

using namespace panlid2;
using namespace std::chrono_literals;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kEps = 1e-4;

void RequireNear(glm::vec2 actual, glm::vec2 expected) {
    REQUIRE_THAT(actual.x, WithinAbs(expected.x, kEps));
    REQUIRE_THAT(actual.y, WithinAbs(expected.y, kEps));
}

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

TEST_CASE("Quad points move with size", "[Drawable][Transform]") {
    Drawable d;
    d.Position = {10, 20};
    d.Size = {40, 30};

    auto quad = ComputeScreenSpaceDrawQuad(d.GetWorldMatrix(), d.GetDrawSize());

    RequireNear(quad[0], {10, 20});
    RequireNear(quad[1], {50, 20});
    RequireNear(quad[2], {50, 50});
    RequireNear(quad[3], {10, 50});
}

TEST_CASE("Rotation pivots around center origin", "[Drawable][Transform]") {
    Drawable d;
    d.Position = {100, 100};
    d.Size = {40, 20};
    d.Origin = Anchor::Center;
    d.Rotation = Angle::FromDegrees(90);

    auto quad = ComputeScreenSpaceDrawQuad(d.GetWorldMatrix(), d.GetDrawSize());

    RequireNear(quad[0], {110, 80});
    RequireNear(quad[1], {110, 120});
    RequireNear(quad[2], {90, 120});
    RequireNear(quad[3], {90, 80});
}

TEST_CASE("Rotation pivots around top-left origin", "[Drawable][Transform]") {
    Drawable d;
    d.Position = {10, 10};
    d.Size = {40, 20};
    d.Rotation = Angle::FromDegrees(90);

    auto quad = ComputeScreenSpaceDrawQuad(d.GetWorldMatrix(), d.GetDrawSize());

    RequireNear(quad[0], {10, 10});
    RequireNear(quad[1], {10, 50});
    RequireNear(quad[2], {-10, 50});
    RequireNear(quad[3], {-10, 10});
}

TEST_CASE("Scale expands around center origin", "[Drawable][Transform]") {
    Drawable d;
    d.Position = {100, 100};
    d.Size = {10, 10};
    d.Origin = Anchor::Center;
    d.Scale = {2, 2};

    auto quad = ComputeScreenSpaceDrawQuad(d.GetWorldMatrix(), d.GetDrawSize());

    RequireNear(quad[0], {90, 90});
    RequireNear(quad[2], {110, 110});
}

TEST_CASE("Positive Shear.x slides the bottom edge to the right", "[Drawable][Transform]") {
    Drawable d;
    d.Size = {10, 10};
    d.Shear = {0.5F, 0.0F};

    auto quad = ComputeScreenSpaceDrawQuad(d.GetWorldMatrix(), d.GetDrawSize());

    RequireNear(quad[0], {0, 0});
    RequireNear(quad[1], {10, 0});
    RequireNear(quad[2], {15, 10});
    RequireNear(quad[3], {5, 10});
}

TEST_CASE("Children inherit the parent's rotation", "[Drawable][Transform]") {
    Container parent;
    parent.Position = {100, 0};
    parent.Rotation = Angle::FromDegrees(90);

    auto& child = parent.Add<Box>([](Box& b) {
        b.Position = {10, 0};
        b.Size = {1, 1};
    });

    RequireNear(child.ToScreenSpace(), {100, 10});
}

TEST_CASE("ToLocalSpace undoes ToScreenSpace", "[Drawable][Transform]") {
    Container parent;
    parent.Position = {30, 40};
    parent.Rotation = Angle::FromDegrees(33);
    parent.Scale = {1.5F, 0.75F};

    auto& child = parent.Add<Drawable>([](Drawable& d) {
        d.Position = {7, 9};
        d.Size = {20, 10};
        d.Origin = Anchor::Center;
        d.Rotation = Angle::FromDegrees(-20);
        d.Shear = {0.2F, 0.1F};
    });

    glm::vec2 local{3.0F, 4.0F};
    RequireNear(*child.ToLocalSpace(child.ToScreenSpace(local)), local);
}

TEST_CASE("Anchor offsets by the parent's size", "[Drawable][Transform]") {
    Container parent;
    parent.Size = {100, 100};

    auto& child = parent.Add<Drawable>([](Drawable& d) {
        d.Size = {10, 10};
        d.Anchor = Anchor::BottomRight;
        d.Origin = Anchor::BottomRight;
    });

    auto quad = ComputeScreenSpaceDrawQuad(child.GetWorldMatrix(), child.GetDrawSize());
    RequireNear(quad[0], {90, 90});
    RequireNear(quad[2], {100, 100});
}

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

TEST_CASE("A drawable that is not attached to anything has no clock", "[Drawable][Clock]") {
    Drawable d;

    REQUIRE(d.GetClock() == nullptr);
}

TEST_CASE("A drawable uses a clock set directly on it", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(source);
    Drawable d;

    d.SetClock(clock);

    REQUIRE(d.GetClock() == clock.get());
}

TEST_CASE("Descendants inherit the clock of their ancestors", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(source);

    Container root;
    root.SetClock(clock);
    auto& child = root.Add<Container>();
    auto& grandchild = child.Add<Drawable>();

    REQUIRE(child.GetClock() == clock.get());
    REQUIRE(grandchild.GetClock() == clock.get());
}

TEST_CASE("A clock set on the parent after the children were added is still seen by them",
          "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(source);

    Container root;
    auto& child = root.Add<Drawable>();
    REQUIRE(child.GetClock() == nullptr);

    root.SetClock(clock);

    REQUIRE(child.GetClock() == clock.get());
}

TEST_CASE("A drawable's own clock replaces the inherited one for its whole subtree",
          "[Drawable][Clock]") {
    ManualClock hostSource;
    ManualClock ownSource;
    auto hostClock = std::make_shared<FramedClock>(hostSource);
    auto ownClock = std::make_shared<FramedClock>(ownSource);

    Container root;
    root.SetClock(hostClock);
    auto& slowed = root.Add<Container>();
    auto& inside = slowed.Add<Drawable>();
    auto& sibling = root.Add<Drawable>();

    slowed.SetClock(ownClock);

    REQUIRE(slowed.GetClock() == ownClock.get());
    REQUIRE(inside.GetClock() == ownClock.get());
    REQUIRE(sibling.GetClock() == hostClock.get());
    REQUIRE(root.GetClock() == hostClock.get());
}

TEST_CASE("The clock is available inside the configure lambda", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(source);

    Container root;
    root.SetClock(clock);

    IFrameBasedClock* seen = nullptr;
    root.Add<Drawable>([&](Drawable& d) { seen = d.GetClock(); });

    REQUIRE(seen == clock.get());
}

TEST_CASE("A descendant sees the frame time of the host clock", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(source);

    Container root;
    root.SetClock(clock);
    auto& child = root.Add<Container>();
    auto& grandchild = child.Add<Drawable>();

    source.Advance(16ms);
    clock->ProcessFrame();

    REQUIRE(grandchild.GetClock()->GetTime() == 16ms);
    REQUIRE(grandchild.GetClock()->GetDeltaTime() == 16ms);
}
