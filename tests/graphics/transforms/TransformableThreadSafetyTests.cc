#include "TestAccess.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/transforms/Easing.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>

using namespace panlid2;
using namespace std::chrono_literals;
using Catch::Matchers::ContainsSubstring;

namespace {

class Probe : public Drawable {
  public:
    float A = 0.0F;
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

std::optional<std::string> RunOnFreshThread(const std::function<void()>& body) {
    std::optional<std::string> error;

    std::thread thread([&] {
        try {
            body();
        } catch (const std::exception& e) {
            error = e.what();
        }
    });
    thread.join();

    return error;
}

} // namespace

TEST_CASE("A loaded drawable takes transforms on the update thread",
          "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    TestAccess::LoadTree(tree.Root);

    p.AddTransform(p.A, 10.0F, 100ms, Easing::None);
    tree.Tick(0ms);
    tree.Tick(100ms);

    REQUIRE(p.A == 10.0F);
}

TEST_CASE("AddTransform on a loaded drawable from another thread throws",
          "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    TestAccess::LoadTree(tree.Root);

    const auto error = RunOnFreshThread([&] { p.AddTransform(p.A, 10.0F, 100ms, Easing::None); });

    REQUIRE(error.has_value());
    REQUIRE_THAT(*error, ContainsSubstring("update thread"));
}

TEST_CASE("A rejected AddTransform leaves nothing behind", "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    TestAccess::LoadTree(tree.Root);

    REQUIRE(RunOnFreshThread([&] { p.AddTransform(p.A, 10.0F, 100ms, Easing::None); }));

    tree.Tick(0ms);
    tree.Tick(100ms);

    REQUIRE(p.A == 0.0F);
}

TEST_CASE("ClearTransforms on a loaded drawable from another thread throws",
          "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    TestAccess::LoadTree(tree.Root);

    REQUIRE(RunOnFreshThread([&] { p.ClearTransforms(); }));
}

TEST_CASE("FinishTransforms on a loaded drawable from another thread throws",
          "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    TestAccess::LoadTree(tree.Root);

    REQUIRE(RunOnFreshThread([&] { p.FinishTransforms(); }));
}

TEST_CASE("A drawable that is not loaded yet accepts transforms from any thread",
          "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();

    REQUIRE_FALSE(RunOnFreshThread([&] {
        p.AddTransform(p.A, 10.0F, 100ms, Easing::None);
        p.ClearTransforms();
        p.FinishTransforms();
    }));
}

TEST_CASE("A transform started on another thread through the scheduler works",
          "[Transformable][ThreadSafety]") {
    Tree tree;
    auto& p = tree.Root.Add<Probe>();
    TestAccess::LoadTree(tree.Root);

    std::thread other(
        [&] { p.GetScheduler().Add([&] { p.AddTransform(p.A, 10.0F, 100ms, Easing::None); }); });
    other.join();

    tree.Tick(0ms); // the scheduler runs the task, which adds the transform
    tree.Tick(0ms); // the transform starts
    tree.Tick(100ms);

    REQUIRE(p.A == 10.0F);
}
