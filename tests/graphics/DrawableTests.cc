#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <chrono>
#include <glm/vec2.hpp>
#include <memory>
#include <panlid2/graphics/Angle.hh>
#include <panlid2/graphics/Box.hh>
#include <panlid2/graphics/Container.hh>

using namespace panlid2;
using namespace std::chrono_literals;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kEps = 1e-4;

void RequireNear(glm::vec2 actual, glm::vec2 expected) {
    REQUIRE_THAT(actual.x, WithinAbs(expected.x, kEps));
    REQUIRE_THAT(actual.y, WithinAbs(expected.y, kEps));
}

} // namespace

TEST_CASE("Quad points move with size", "[Drawable][Transform]") {
    Drawable d;
    d.Position = {10, 20};
    d.Size = {40, 30};

    auto quad = d.GetScreenSpaceDrawQuad();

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

    auto quad = d.GetScreenSpaceDrawQuad();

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

    auto quad = d.GetScreenSpaceDrawQuad();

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

    auto quad = d.GetScreenSpaceDrawQuad();

    RequireNear(quad[0], {90, 90});
    RequireNear(quad[2], {110, 110});
}

TEST_CASE("Positive Shear.x slides the bottom edge to the right", "[Drawable][Transform]") {
    Drawable d;
    d.Size = {10, 10};
    d.Shear = {0.5F, 0.0F};

    auto quad = d.GetScreenSpaceDrawQuad();

    RequireNear(quad[0], {0, 0});
    RequireNear(quad[1], {10, 0});
    RequireNear(quad[2], {15, 10});
    RequireNear(quad[3], {5, 10});
}

TEST_CASE("Children inherit the parent's rotation", "[Drawable][Transform]") {
    Container parent;
    parent.Position = {100, 0};
    parent.Rotation = Angle::FromDegrees(90);

    auto* child = parent.Add<Box>([](Box& b) {
        b.Position = {10, 0};
        b.Size = {1, 1};
    });

    RequireNear(child->ToScreenSpace(), {100, 10});
}

TEST_CASE("ToLocalSpace undoes ToScreenSpace", "[Drawable][Transform]") {
    Container parent;
    parent.Position = {30, 40};
    parent.Rotation = Angle::FromDegrees(33);
    parent.Scale = {1.5F, 0.75F};

    auto* child = parent.Add<Drawable>([](Drawable& d) {
        d.Position = {7, 9};
        d.Size = {20, 10};
        d.Origin = Anchor::Center;
        d.Rotation = Angle::FromDegrees(-20);
        d.Shear = {0.2F, 0.1F};
    });

    glm::vec2 local{3.0F, 4.0F};
    RequireNear(child->ToLocalSpace(child->ToScreenSpace(local)), local);
}

TEST_CASE("Anchor offsets by the parent's size", "[Drawable][Transform]") {
    Container parent;
    parent.Size = {100, 100};

    auto* child = parent.Add<Drawable>([](Drawable& d) {
        d.Size = {10, 10};
        d.Anchor = Anchor::BottomRight;
        d.Origin = Anchor::BottomRight;
    });

    auto quad = child->GetScreenSpaceDrawQuad();
    RequireNear(quad[0], {90, 90});
    RequireNear(quad[2], {100, 100});
}

TEST_CASE("A drawable that is not attached to anything has no clock", "[Drawable][Clock]") {
    Drawable d;

    REQUIRE(d.GetClock() == nullptr);
}

TEST_CASE("A drawable uses a clock set directly on it", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(&source);
    Drawable d;

    d.SetClock(clock);

    REQUIRE(d.GetClock() == clock.get());
}

TEST_CASE("Descendants inherit the clock of their ancestors", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(&source);

    Container root;
    root.SetClock(clock);
    auto* child = root.Add<Container>();
    auto* grandchild = child->Add<Drawable>();

    REQUIRE(child->GetClock() == clock.get());
    REQUIRE(grandchild->GetClock() == clock.get());
}

TEST_CASE("A clock set on the parent after the children were added is still seen by them",
          "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(&source);

    Container root;
    auto* child = root.Add<Drawable>();
    REQUIRE(child->GetClock() == nullptr);

    root.SetClock(clock);

    REQUIRE(child->GetClock() == clock.get());
}

TEST_CASE("A drawable's own clock replaces the inherited one for its whole subtree",
          "[Drawable][Clock]") {
    ManualClock hostSource;
    ManualClock ownSource;
    auto hostClock = std::make_shared<FramedClock>(&hostSource);
    auto ownClock = std::make_shared<FramedClock>(&ownSource);

    Container root;
    root.SetClock(hostClock);
    auto* slowed = root.Add<Container>();
    auto* inside = slowed->Add<Drawable>();
    auto* sibling = root.Add<Drawable>();

    slowed->SetClock(ownClock);

    REQUIRE(slowed->GetClock() == ownClock.get());
    REQUIRE(inside->GetClock() == ownClock.get());
    REQUIRE(sibling->GetClock() == hostClock.get());
    REQUIRE(root.GetClock() == hostClock.get());
}

TEST_CASE("The clock is available inside the configure lambda", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(&source);

    Container root;
    root.SetClock(clock);

    IFrameBasedClock* seen = nullptr;
    root.Add<Drawable>([&](Drawable& d) { seen = d.GetClock(); });

    REQUIRE(seen == clock.get());
}

TEST_CASE("A descendant sees the frame time of the host clock", "[Drawable][Clock]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(&source);

    Container root;
    root.SetClock(clock);
    auto* child = root.Add<Container>();
    auto* grandchild = child->Add<Drawable>();

    source.Advance(16ms);
    clock->ProcessFrame();

    REQUIRE(grandchild->GetClock()->GetTime() == 16ms);
    REQUIRE(grandchild->GetClock()->GetDeltaTime() == 16ms);
}
