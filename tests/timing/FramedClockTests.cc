#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <memory>

using namespace panlid2;
using namespace std::chrono_literals;

TEST_CASE("FramedClock rejects a null source", "[FramedClock]") {
    REQUIRE_THROWS(FramedClock{nullptr});
}

TEST_CASE("FramedClock starts at the source's time with no delta", "[FramedClock]") {
    auto source = std::make_shared<ManualClock>();
    source->SetTime(1000ms);

    FramedClock framed{source};

    REQUIRE(framed.GetTime() == 1000ms);
    REQUIRE(framed.GetDeltaTime() == 0ms);
}

TEST_CASE("FramedClock time is frozen until ProcessFrame", "[FramedClock]") {
    auto source = std::make_shared<ManualClock>();
    FramedClock framed{source};

    source->Advance(16ms);

    REQUIRE(framed.GetTime() == 0ms);
    REQUIRE(framed.GetDeltaTime() == 0ms);

    framed.ProcessFrame();

    REQUIRE(framed.GetTime() == 16ms);
    REQUIRE(framed.GetDeltaTime() == 16ms);
}

TEST_CASE("FramedClock delta is the time since the previous frame", "[FramedClock]") {
    auto source = std::make_shared<ManualClock>();
    FramedClock framed{source};

    source->Advance(16ms);
    framed.ProcessFrame();
    source->Advance(20ms);
    framed.ProcessFrame();

    REQUIRE(framed.GetTime() == 36ms);
    REQUIRE(framed.GetDeltaTime() == 20ms);
}

TEST_CASE("FramedClock delta is zero when the source did not move", "[FramedClock]") {
    auto source = std::make_shared<ManualClock>();
    FramedClock framed{source};

    source->Advance(16ms);
    framed.ProcessFrame();
    framed.ProcessFrame();

    REQUIRE(framed.GetTime() == 16ms);
    REQUIRE(framed.GetDeltaTime() == 0ms);
}

TEST_CASE("FramedClock delta is negative after the source seeks backwards", "[FramedClock]") {
    auto source = std::make_shared<ManualClock>();
    FramedClock framed{source};

    source->SetTime(100ms);
    framed.ProcessFrame();
    source->SetTime(40ms);
    framed.ProcessFrame();

    REQUIRE(framed.GetTime() == 40ms);
    REQUIRE(framed.GetDeltaTime() == -60ms);
}

TEST_CASE("FramedClock ChangeSource resets the delta", "[FramedClock]") {
    auto first = std::make_shared<ManualClock>();
    FramedClock framed{first};
    first->Advance(500ms);
    framed.ProcessFrame();

    auto second = std::make_shared<ManualClock>();
    second->SetTime(1000ms);
    framed.ChangeSource(second);

    REQUIRE(framed.GetTime() == 1000ms);
    REQUIRE(framed.GetDeltaTime() == 0ms);
}

TEST_CASE("FramedClock forwards rate and running state from the source", "[FramedClock]") {
    auto source = std::make_shared<ManualClock>();
    FramedClock framed{source};

    source->SetRate(2.0);
    source->SetRunning(true);

    REQUIRE(framed.GetRate() == 2.0);
    REQUIRE(framed.IsRunning());

    source->SetRunning(false);
    REQUIRE_FALSE(framed.IsRunning());
}
