#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/threading/Scheduler.hh"
#include "panlid2/timing/ManualClock.hh"
#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace panlid2;
using namespace std::chrono_literals;

namespace {

// A task's delay counts from the first Update that picks it up, so most
// tests call Update once at the current time to "register" what they added.
struct Fixture {
    Scheduler Sched;
    ManualClock Clock;

    void UpdateAt(std::chrono::milliseconds time) {
        Clock.SetTime(time);
        Sched.Update(Clock);
    }
};

} // namespace

TEST_CASE("Scheduler Add runs on the next Update, not before", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.Add([&] { ++runs; });

    REQUIRE(runs == 0);

    f.UpdateAt(0ms);

    REQUIRE(runs == 1);
}

TEST_CASE("Scheduler runs a one-shot task only once", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.Add([&] { ++runs; });
    f.UpdateAt(0ms);
    f.UpdateAt(100ms);
    f.UpdateAt(200ms);

    REQUIRE(runs == 1);
}

TEST_CASE("Scheduler runs tasks due at the same time in the order they were added", "[Scheduler]") {
    Fixture f;
    std::vector<int> order;

    f.Sched.Add([&] { order.push_back(1); });
    f.Sched.Add([&] { order.push_back(2); });
    f.Sched.Add([&] { order.push_back(3); });
    f.UpdateAt(0ms);

    REQUIRE(order == std::vector<int>{1, 2, 3});
}

TEST_CASE("Scheduler AddDelayed waits for the delay", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.AddDelayed([&] { ++runs; }, 100ms);
    f.UpdateAt(0ms);
    REQUIRE(runs == 0);

    f.UpdateAt(99ms);
    REQUIRE(runs == 0);

    f.UpdateAt(100ms);
    REQUIRE(runs == 1);
}

TEST_CASE("Scheduler runs tasks in due-time order, not insertion order", "[Scheduler]") {
    Fixture f;
    std::vector<int> order;

    f.Sched.AddDelayed([&] { order.push_back(200); }, 200ms);
    f.Sched.AddDelayed([&] { order.push_back(100); }, 100ms);
    f.UpdateAt(0ms);
    f.UpdateAt(500ms);

    REQUIRE(order == std::vector<int>{100, 200});
}

TEST_CASE("Scheduler treats a negative delay as zero", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.AddDelayed([&] { ++runs; }, -50ms);
    f.UpdateAt(0ms);

    REQUIRE(runs == 1);
}

TEST_CASE("Scheduler Cancel before the task is picked up stops it", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    const auto key = f.Sched.Add([&] { ++runs; });

    REQUIRE(f.Sched.Cancel(key));

    f.UpdateAt(0ms);

    REQUIRE(runs == 0);
}

TEST_CASE("Scheduler Cancel after pick-up but before it is due stops it", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    const auto key = f.Sched.AddDelayed([&] { ++runs; }, 100ms);
    f.UpdateAt(0ms);

    REQUIRE(f.Sched.Cancel(key));

    f.UpdateAt(500ms);

    REQUIRE(runs == 0);
}

TEST_CASE("Scheduler Cancel keeps the other tasks working", "[Scheduler]") {
    Fixture f;
    std::vector<int> order;

    f.Sched.AddDelayed([&] { order.push_back(1); }, 100ms);
    const auto cancelled = f.Sched.AddDelayed([&] { order.push_back(2); }, 200ms);
    f.Sched.AddDelayed([&] { order.push_back(3); }, 300ms);
    f.UpdateAt(0ms);

    f.Sched.Cancel(cancelled);
    f.UpdateAt(1000ms);

    REQUIRE(order == std::vector<int>{1, 3});
}

TEST_CASE("Scheduler Cancel returns false for a task that already ran", "[Scheduler]") {
    Fixture f;

    const auto key = f.Sched.Add([] {});
    f.UpdateAt(0ms);

    REQUIRE_FALSE(f.Sched.Cancel(key));
}

TEST_CASE("Scheduler Cancel returns false for a null key", "[Scheduler]") {
    Scheduler scheduler;

    REQUIRE_FALSE(scheduler.Cancel(ScheduledTaskKey{}));
}

TEST_CASE("Scheduler Cancel returns false for a key it never issued", "[Scheduler]") {
    Scheduler other;
    ScheduledTaskKey foreign;
    for (int i = 0; i < 5; ++i) {
        foreign = other.Add([] {});
    }

    Scheduler scheduler;
    scheduler.Add([] {});

    REQUIRE_FALSE(scheduler.Cancel(foreign));
}

TEST_CASE("Scheduler Cancel twice only succeeds once", "[Scheduler]") {
    Scheduler scheduler;

    const auto key = scheduler.Add([] {});

    REQUIRE(scheduler.Cancel(key));
    REQUIRE_FALSE(scheduler.Cancel(key));
}

TEST_CASE("Scheduler CancelAll drops everything", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.Add([&] { ++runs; });
    f.Sched.AddDelayed([&] { ++runs; }, 100ms);
    f.Sched.AddRepeated([&] { ++runs; }, 50ms);
    f.UpdateAt(0ms); // picks up all three (and runs the first and third)
    runs = 0;

    f.Sched.CancelAll();
    f.UpdateAt(1000ms);

    REQUIRE(runs == 0);
    REQUIRE_FALSE(f.Sched.HasPendingTasks());
}

TEST_CASE("Scheduler HasPendingTasks tracks queued work", "[Scheduler]") {
    Fixture f;

    REQUIRE_FALSE(f.Sched.HasPendingTasks());

    f.Sched.Add([] {});
    REQUIRE(f.Sched.HasPendingTasks());

    f.UpdateAt(0ms);
    REQUIRE_FALSE(f.Sched.HasPendingTasks());

    f.Sched.AddRepeated([] {}, 100ms);
    f.UpdateAt(0ms);
    REQUIRE(f.Sched.HasPendingTasks());
}

TEST_CASE("Scheduler repeated task runs once per interval", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.AddRepeated([&] { ++runs; }, 100ms);

    f.UpdateAt(0ms);
    REQUIRE(runs == 1);

    f.UpdateAt(99ms);
    REQUIRE(runs == 1);

    f.UpdateAt(100ms);
    REQUIRE(runs == 2);

    f.UpdateAt(200ms);
    REQUIRE(runs == 3);
}

TEST_CASE("Scheduler repeated task honours its initial delay", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.AddRepeated([&] { ++runs; }, 100ms, 300ms);

    f.UpdateAt(0ms);
    f.UpdateAt(299ms);
    REQUIRE(runs == 0);

    f.UpdateAt(300ms);
    REQUIRE(runs == 1);

    f.UpdateAt(400ms);
    REQUIRE(runs == 2);
}

TEST_CASE("Scheduler repeated task does not drift on 16 ms frames", "[Scheduler]") {
    constexpr auto kInterval = 100ms;
    constexpr auto kFrame = 16ms;
    constexpr auto kDuration = 1600ms;
    constexpr int kExpectedRuns = kDuration / kInterval + 1;

    Fixture f;
    int runs = 0;

    f.Sched.AddRepeated([&] { ++runs; }, kInterval);

    for (auto time = 0ms; time <= kDuration; time += kFrame) {
        f.UpdateAt(time);
    }

    REQUIRE(runs == kExpectedRuns);
}

TEST_CASE("Scheduler repeated task does not burst after a long stall", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.AddRepeated([&] { ++runs; }, 100ms);
    f.UpdateAt(0ms);
    REQUIRE(runs == 1);

    f.UpdateAt(1000ms);
    REQUIRE(runs == 2);

    f.UpdateAt(1099ms);
    REQUIRE(runs == 2);

    f.UpdateAt(1100ms);
    REQUIRE(runs == 3);
}

TEST_CASE("Scheduler repeated task with a zero interval runs once per Update", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    f.Sched.AddRepeated([&] { ++runs; }, 0ms);

    f.UpdateAt(0ms);
    REQUIRE(runs == 1);

    f.UpdateAt(0ms);
    REQUIRE(runs == 2);
}

TEST_CASE("Scheduler repeated task can cancel itself from its own callback", "[Scheduler]") {
    Fixture f;
    int runs = 0;
    ScheduledTaskKey key;

    key = f.Sched.AddRepeated(
        [&] {
            ++runs;
            if (runs == 2) {
                f.Sched.Cancel(key);
            }
        },
        100ms);

    f.UpdateAt(0ms);
    f.UpdateAt(100ms);
    f.UpdateAt(200ms);
    f.UpdateAt(300ms);

    REQUIRE(runs == 2);
}

TEST_CASE("Scheduler repeated task can be cancelled between runs", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    const auto key = f.Sched.AddRepeated([&] { ++runs; }, 100ms);
    f.UpdateAt(0ms);
    f.UpdateAt(100ms);
    REQUIRE(runs == 2);

    REQUIRE(f.Sched.Cancel(key));

    f.UpdateAt(500ms);
    REQUIRE(runs == 2);
}

TEST_CASE("Scheduler task added from a callback runs on the next Update", "[Scheduler]") {
    Fixture f;
    std::vector<int> order;

    f.Sched.Add([&] {
        order.push_back(1);
        f.Sched.Add([&] { order.push_back(2); });
    });

    f.UpdateAt(0ms);
    REQUIRE(order == std::vector<int>{1});

    f.UpdateAt(0ms);
    REQUIRE(order == std::vector<int>{1, 2});
}

TEST_CASE("Scheduler task can cancel another task from a callback", "[Scheduler]") {
    Fixture f;
    int victimRuns = 0;

    const auto victim = f.Sched.AddDelayed([&] { ++victimRuns; }, 100ms);
    f.Sched.AddDelayed([&] { f.Sched.Cancel(victim); }, 50ms);

    f.UpdateAt(0ms);
    f.UpdateAt(1000ms);

    REQUIRE(victimRuns == 0);
}

TEST_CASE("Scheduler propagates an exception from a callback", "[Scheduler]") {
    Fixture f;

    f.Sched.Add([] { throw std::runtime_error("boom"); });

    REQUIRE_THROWS_AS(f.UpdateAt(0ms), std::runtime_error);
}

TEST_CASE("Scheduler drops a repeated task whose callback threw", "[Scheduler]") {
    Fixture f;
    int runs = 0;

    const auto key = f.Sched.AddRepeated(
        [&] {
            ++runs;
            throw std::runtime_error("boom");
        },
        100ms);

    REQUIRE_THROWS(f.UpdateAt(0ms));
    REQUIRE(runs == 1);

    // The failed task is gone: it is not rescheduled and Cancel does not claim it.
    REQUIRE_NOTHROW(f.UpdateAt(1000ms));
    REQUIRE(runs == 1);
    REQUIRE_FALSE(f.Sched.Cancel(key));
}

TEST_CASE("Scheduler still runs the other due tasks after one throws", "[Scheduler]") {
    Fixture f;
    int laterRuns = 0;

    f.Sched.Add([] { throw std::runtime_error("boom"); });
    f.Sched.Add([&] { ++laterRuns; });

    REQUIRE_THROWS(f.UpdateAt(0ms));
    REQUIRE(laterRuns == 0);

    f.UpdateAt(0ms);
    REQUIRE(laterRuns == 1);
}

TEST_CASE("Scheduler Add is safe from other threads", "[Scheduler]") {
    Fixture f;
    constexpr int kThreads = 4;
    constexpr int kPerThread = 500;
    int runs = 0; // only touched by callbacks, which run on this thread

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&] {
            for (int i = 0; i < kPerThread; ++i) {
                f.Sched.Add([&] { ++runs; });
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    f.UpdateAt(0ms);

    REQUIRE(runs == kThreads * kPerThread);
}

TEST_CASE("Scheduler Add and Cancel from another thread while Update runs", "[Scheduler]") {
    Fixture f;
    std::atomic<bool> stop{false};
    int runs = 0;

    std::thread producer([&] {
        while (!stop) {
            const auto key = f.Sched.AddDelayed([&] { ++runs; }, 1ms);
            f.Sched.Cancel(key);
        }
    });

    for (int frame = 0; frame < 2000; ++frame) {
        f.UpdateAt(std::chrono::milliseconds{frame});
    }

    stop = true;
    producer.join();

    SUCCEED();
}
