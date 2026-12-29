#include "TestAccess.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace panlid2;
using namespace std::chrono_literals;

namespace {

class Probe : public Drawable {
  public:
    std::function<void()> OnUpdate;

  protected:
    void Update() override {
        if (OnUpdate) {
            OnUpdate();
        }
    }
};

struct Tree {
    ManualClock Source;
    std::shared_ptr<FramedClock> Clock = std::make_shared<FramedClock>(Source);
    Container Root;

    Tree() { Root.SetClock(Clock); }

    void Load() { TestAccess::LoadTree(Root); }

    void Tick(std::chrono::milliseconds dt) {
        Source.Advance(dt);
        Clock->ProcessFrame();
        TestAccess::UpdateTree(Root);
    }
};

} // namespace

TEST_CASE("A drawable's scheduled task runs before its Update in the same frame",
          "[Drawable][Scheduler]") {
    Tree tree;
    std::vector<std::string> log;
    auto& child = tree.Root.Add<Probe>();
    child.OnUpdate = [&] { log.emplace_back("update"); };
    child.GetScheduler().Add([&] { log.emplace_back("task"); });
    tree.Load();

    tree.Tick(0ms);

    REQUIRE(log == std::vector<std::string>{"task", "update"});
}

TEST_CASE("A container's own scheduler runs too", "[Drawable][Scheduler]") {
    Tree tree;
    int runs = 0;
    tree.Root.Add<Probe>();
    tree.Root.GetScheduler().Add([&] { ++runs; });
    tree.Load();

    tree.Tick(0ms);

    REQUIRE(runs == 1);
}

TEST_CASE("A drawable's scheduler follows the clock it inherits", "[Drawable][Scheduler]") {
    Tree tree;
    int runs = 0;
    auto& child = tree.Root.Add<Probe>();
    child.GetScheduler().AddDelayed([&] { ++runs; }, 100ms);
    tree.Load();

    tree.Tick(0ms);
    tree.Tick(99ms);
    REQUIRE(runs == 0);

    tree.Tick(1ms);
    REQUIRE(runs == 1);
}

TEST_CASE("A drawable's own clock drives its scheduler instead of the inherited one",
          "[Drawable][Scheduler]") {
    Tree tree;
    ManualClock frozenSource;
    auto frozen = std::make_shared<FramedClock>(frozenSource);
    int runs = 0;
    auto& child = tree.Root.Add<Probe>();
    child.SetClock(frozen);
    child.GetScheduler().AddDelayed([&] { ++runs; }, 100ms);
    tree.Load();

    tree.Tick(0ms);
    tree.Tick(1000ms); // the tree's clock moves on, the child's does not

    REQUIRE(runs == 0);

    frozenSource.Advance(100ms);
    frozen->ProcessFrame();
    tree.Tick(0ms);

    REQUIRE(runs == 1);
}

TEST_CASE("Scheduled tasks wait until the drawable has a clock", "[Drawable][Scheduler]") {
    Container root;
    int runs = 0;
    root.GetScheduler().Add([&] { ++runs; });
    TestAccess::LoadTree(root);

    REQUIRE_NOTHROW(TestAccess::UpdateTree(root));
    REQUIRE(runs == 0);

    ManualClock source;
    root.SetClock(std::make_shared<FramedClock>(source));
    TestAccess::UpdateTree(root);

    REQUIRE(runs == 1);
}

TEST_CASE("A task can Destroy its own drawable", "[Drawable][Scheduler]") {
    Tree tree;
    auto& child = tree.Root.Add<Probe>();
    child.GetScheduler().Add([&child] { child.Destroy(); });
    tree.Load();

    REQUIRE_NOTHROW(tree.Tick(0ms));

    REQUIRE(tree.Root.GetChildrenCount() == 0);
}

TEST_CASE("Destroy cancels the drawable's other scheduled tasks", "[Drawable][Scheduler]") {
    Tree tree;
    int laterRuns = 0;
    int repeatRuns = 0;
    auto& child = tree.Root.Add<Probe>();
    child.GetScheduler().Add([&child] { child.Destroy(); });
    child.GetScheduler().Add([&] { ++laterRuns; });
    child.GetScheduler().AddRepeated([&] { ++repeatRuns; }, 10ms, 10ms);
    tree.Load();

    tree.Tick(0ms);
    tree.Tick(100ms);

    REQUIRE(laterRuns == 0);
    REQUIRE(repeatRuns == 0);
}

TEST_CASE("A removed child's scheduled tasks never run", "[Drawable][Scheduler]") {
    Tree tree;
    int runs = 0;
    auto& child = tree.Root.Add<Probe>();
    child.GetScheduler().AddDelayed([&] { ++runs; }, 50ms);
    tree.Load();
    tree.Tick(0ms);

    child.Destroy();
    tree.Tick(100ms);

    REQUIRE(runs == 0);
}
