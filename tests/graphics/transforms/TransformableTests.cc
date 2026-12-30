#include "TestAccess.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/transforms/Easing.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <chrono>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <memory>

using namespace panlid2;
using namespace std::chrono_literals;
using Catch::Matchers::WithinAbs;

namespace {

class Probe : public Drawable {
  public:
    float A = 0.0F;
    float B = 0.0F;
    float C = 0.0F;
    glm::vec4 Tint{0.0F};
};

struct Tree {
    ManualClock Source;
    std::shared_ptr<FramedClock> Clock = std::make_shared<FramedClock>(Source);
    Container Root;

    Tree() { Root.SetClock(Clock); }

    void Tick(std::chrono::milliseconds dt) {
        Source.Advance(dt);
        Clock->ProcessFrame();
        TestAccess::UpdateTree(Root);
    }
};

void RequireNear(float actual, double expected) {
    constexpr double kEps = 1e-4;
    REQUIRE_THAT(actual, WithinAbs(expected, kEps));
}

} // namespace

TEST_CASE("A transform moves a value from its start to its end", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    RequireNear(p.A, 0.0);

    tree.Tick(50ms);
    RequireNear(p.A, 5.0);

    tree.Tick(50ms);
    REQUIRE(p.A == 10.0F);
}

TEST_CASE("A finished transform stops writing to the field", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);
    tree.Tick(0ms);
    tree.Tick(100ms);

    p.A = 3.0F;
    tree.Tick(16ms);

    REQUIRE(p.A == 3.0F);
}

TEST_CASE("The easing shapes the progress", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::OutQuad);

    tree.Tick(0ms);
    tree.Tick(50ms);

    RequireNear(p.A, 7.5);
}

TEST_CASE("The start value is read when the transform starts, not when it was added",
          "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);
    p.A = 4.0F;

    tree.Tick(0ms);
    RequireNear(p.A, 4.0);

    tree.Tick(50ms);
    RequireNear(p.A, 7.0);
}

TEST_CASE("A zero length transform sets the end value on the next update", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 7.0F);

    tree.Tick(0ms);

    REQUIRE(p.A == 7.0F);
}

TEST_CASE("Transforms wait until the drawable has a clock", "[Transformable]") {
    Container root;
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(source);
    auto& p = root.Add<Probe>();
    p.A = 1.0F;
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);

    TestAccess::UpdateTree(root);
    REQUIRE(p.A == 1.0F);

    root.SetClock(clock);
    TestAccess::UpdateTree(root); // start time is fixed here
    source.Advance(100ms);
    clock->ProcessFrame();
    TestAccess::UpdateTree(root);

    REQUIRE(p.A == 10.0F);
}

TEST_CASE("Then starts the next transform when the previous one ends",
          "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None)
        .Then()
        .AddTransform(p.B, 10.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(100ms);
    REQUIRE(p.A == 10.0F);
    RequireNear(p.B, 0.0);

    tree.Tick(50ms);
    RequireNear(p.B, 5.0);

    tree.Tick(50ms);
    REQUIRE(p.B == 10.0F);
}

TEST_CASE("Transforms without Then run side by side", "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None).AddTransform(p.B, 20.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(50ms);

    RequireNear(p.A, 5.0);
    RequireNear(p.B, 10.0);
}

TEST_CASE("Then waits for the longest transform of the step", "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 200ms, Easing::None)
        .AddTransform(p.B, 10.0F, 100ms, Easing::None)
        .Then()
        .AddTransform(p.C, 10.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(100ms); // B is done, A is not, so C has not started
    RequireNear(p.A, 5.0);
    REQUIRE(p.B == 10.0F);
    RequireNear(p.C, 0.0);

    tree.Tick(100ms); // A ends, C starts
    REQUIRE(p.A == 10.0F);
    RequireNear(p.C, 0.0);

    tree.Tick(50ms);
    RequireNear(p.C, 5.0);
}

TEST_CASE("Delay shifts the transforms added after it", "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None)
        .Delay(50ms)
        .AddTransform(p.B, 10.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(50ms);
    RequireNear(p.A, 5.0);
    RequireNear(p.B, 0.0);

    tree.Tick(50ms);
    REQUIRE(p.A == 10.0F);
    RequireNear(p.B, 5.0);
}

TEST_CASE("Delay does not make Then forget a longer earlier transform",
          "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 500ms, Easing::None)
        .Delay(100ms)
        .AddTransform(p.B, 10.0F, 100ms, Easing::None)
        .Then()
        .AddTransform(p.C, 10.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(250ms); // B is long finished, but A runs until 500
    RequireNear(p.C, 0.0);

    tree.Tick(250ms); // t = 500: C starts
    RequireNear(p.C, 0.0);

    tree.Tick(50ms);
    RequireNear(p.C, 5.0);
}

TEST_CASE("Separate statements do not share a sequence", "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 500ms, Easing::None);
    p.AddTransform(p.B, 10.0F, 100ms, Easing::None)
        .Then()
        .AddTransform(p.C, 10.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(100ms); // C starts after B (100 ms), not after A (500 ms)
    RequireNear(p.C, 0.0);

    tree.Tick(50ms);
    RequireNear(p.C, 5.0);
}

TEST_CASE("A new transform on the same property replaces the old one", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);
    tree.Tick(0ms);
    tree.Tick(50ms);
    RequireNear(p.A, 5.0);

    p.AddTransform(p.A, 0.0F, 100ms, Easing::None); // starts from the current 5
    tree.Tick(0ms);
    RequireNear(p.A, 5.0);

    tree.Tick(50ms);
    RequireNear(p.A, 2.5);
}

TEST_CASE("Transforms of a sequence on the same property run one after the other",
          "[Transformable][Sequence]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None)
        .Then()
        .AddTransform(p.A, 0.0F, 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(100ms);
    REQUIRE(p.A == 10.0F);

    tree.Tick(50ms);
    RequireNear(p.A, 5.0);

    tree.Tick(50ms);
    REQUIRE(p.A == 0.0F);
}

TEST_CASE("Back easing overshoots the end value on the way", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 1.0F, 100ms, Easing::OutBack);

    tree.Tick(0ms);
    float highest = p.A;
    for (int i = 0; i < 20; ++i) {
        tree.Tick(5ms);
        highest = std::max(highest, p.A);
    }

    REQUIRE(highest > 1.0F);
    REQUIRE(p.A == 1.0F); // and it still lands exactly on the end value
}

TEST_CASE("FinishTransforms jumps to the end values", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None)
        .Then()
        .AddTransform(p.B, 20.0F, 100ms, Easing::None);

    p.FinishTransforms();

    REQUIRE(p.A == 10.0F);
    REQUIRE(p.B == 20.0F);

    p.A = 3.0F;
    tree.Tick(0ms);
    tree.Tick(500ms);
    REQUIRE(p.A == 3.0F); // nothing is left to run
}

TEST_CASE("ClearTransforms stops everything where it is", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);
    tree.Tick(0ms);
    tree.Tick(50ms);

    p.ClearTransforms();
    tree.Tick(100ms);

    RequireNear(p.A, 5.0);
}

TEST_CASE("Vectors, colours and angles are interpolated too", "[Transformable]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    p.Position = {0.0F, 0.0F};
    p.Rotation = Angle::FromDegrees(0.0F);
    p.AddTransform(p.Position, glm::vec2{100.0F, 50.0F}, 100ms, Easing::None);
    p.AddTransform(p.Tint, glm::vec4{1.0F, 0.5F, 0.0F, 1.0F}, 100ms, Easing::None);
    p.AddTransform(p.Rotation, Angle::FromDegrees(90.0F), 100ms, Easing::None);

    tree.Tick(0ms);
    tree.Tick(50ms);

    RequireNear(p.Position.x, 50.0);
    RequireNear(p.Position.y, 25.0);
    RequireNear(p.Tint.x, 0.5);
    RequireNear(p.Tint.y, 0.25);
    RequireNear(p.Rotation.AsDegrees(), 45.0);
}
