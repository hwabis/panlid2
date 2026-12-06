#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <chrono>

using namespace panlid2;
using namespace std::chrono_literals;

TEST_CASE("ManualClock reports exactly what it was told", "[ManualClock]") {
    ManualClock clock;

    REQUIRE(clock.GetTime() == 0ms);
    REQUIRE(clock.GetRate() == 1.0);

    clock.SetTime(250ms);
    clock.SetRate(0.5);
    clock.SetRunning(true);

    REQUIRE(clock.GetTime() == 250ms);
    REQUIRE(clock.GetRate() == 0.5);
    REQUIRE(clock.IsRunning());
}

TEST_CASE("ManualClock Advance accumulates", "[ManualClock]") {
    ManualClock clock;

    clock.Advance(16ms);
    clock.Advance(20ms);

    REQUIRE(clock.GetTime() == 36ms);
}
