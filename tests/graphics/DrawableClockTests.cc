#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <chrono>
#include <memory>

using namespace panlid2;
using namespace std::chrono_literals;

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
