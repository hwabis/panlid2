#include "panlid2/timing/StopwatchClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <thread>

using namespace panlid2;
using namespace std::chrono_literals;

TEST_CASE("Stopwatch starts paused at zero", "[StopwatchClock]") {
    StopwatchClock clock;

    REQUIRE_FALSE(clock.IsRunning());
    REQUIRE(clock.GetTime() == 0ms);

    std::this_thread::sleep_for(10ms);
    REQUIRE(clock.GetTime() == 0ms);
}

TEST_CASE("Stopwatch constructed with start runs immediately", "[StopwatchClock]") {
    StopwatchClock clock{true};

    REQUIRE(clock.IsRunning());
    std::this_thread::sleep_for(20ms);
    REQUIRE(clock.GetTime() >= 20ms);
}

TEST_CASE("Stopwatch time advances while running and freezes on pause", "[StopwatchClock]") {
    StopwatchClock clock;

    clock.Resume();
    std::this_thread::sleep_for(20ms);
    clock.Pause();

    const auto frozen = clock.GetTime();
    REQUIRE(frozen >= 20ms);

    std::this_thread::sleep_for(20ms);
    REQUIRE(clock.GetTime() == frozen);
}

TEST_CASE("Stopwatch resumes from where it paused", "[StopwatchClock]") {
    StopwatchClock clock;

    clock.Resume();
    std::this_thread::sleep_for(20ms);
    clock.Pause();
    const auto paused = clock.GetTime();

    clock.Resume();
    std::this_thread::sleep_for(20ms);

    REQUIRE(clock.GetTime() >= paused + 20ms);
}

TEST_CASE("Stopwatch Resume while running does not restart the measurement", "[StopwatchClock]") {
    StopwatchClock clock;

    clock.Resume();
    std::this_thread::sleep_for(20ms);
    clock.Resume();

    REQUIRE(clock.GetTime() >= 20ms);
}

TEST_CASE("Stopwatch Pause while paused changes nothing", "[StopwatchClock]") {
    StopwatchClock clock;

    clock.Resume();
    std::this_thread::sleep_for(20ms);
    clock.Pause();
    const auto frozen = clock.GetTime();

    clock.Pause();
    REQUIRE(clock.GetTime() == frozen);
}

TEST_CASE("Stopwatch Reset zeroes the time and pauses", "[StopwatchClock]") {
    StopwatchClock clock{true};
    std::this_thread::sleep_for(10ms);

    clock.Reset();

    REQUIRE_FALSE(clock.IsRunning());
    REQUIRE(clock.GetTime() == 0ms);
}

TEST_CASE("Stopwatch Seek sets the time exactly while paused", "[StopwatchClock]") {
    StopwatchClock clock;

    REQUIRE(clock.Seek(500ms));
    REQUIRE(clock.GetTime() == 500ms);
}

TEST_CASE("Stopwatch continues from the sought time while running", "[StopwatchClock]") {
    StopwatchClock clock;

    clock.Resume();
    clock.Seek(1000ms);
    std::this_thread::sleep_for(20ms);

    REQUIRE(clock.GetTime() >= 1020ms);
}

TEST_CASE("Stopwatch rate scales how fast time passes", "[StopwatchClock]") {
    StopwatchClock clock;
    clock.SetRate(2.0);

    clock.Resume();
    std::this_thread::sleep_for(20ms);

    REQUIRE(clock.GetRate() == 2.0);
    REQUIRE(clock.GetTime() >= 40ms);
}

TEST_CASE("Stopwatch rate change does not rewrite elapsed time", "[StopwatchClock]") {
    StopwatchClock clock;

    clock.Resume();
    std::this_thread::sleep_for(20ms);

    clock.SetRate(0.0);
    const auto frozen = clock.GetTime();
    REQUIRE(frozen >= 20ms);

    std::this_thread::sleep_for(20ms);
    REQUIRE(clock.GetTime() == frozen);
}

TEST_CASE("Stopwatch rate change while paused does not move the time", "[StopwatchClock]") {
    StopwatchClock clock;
    clock.Seek(300ms);

    clock.SetRate(4.0);

    REQUIRE(clock.GetTime() == 300ms);
}

TEST_CASE("Stopwatch ResetSpeedAdjustments restores rate 1", "[StopwatchClock]") {
    StopwatchClock clock;
    clock.SetRate(3.0);

    clock.ResetSpeedAdjustments();

    REQUIRE(clock.GetRate() == 1.0);
}
