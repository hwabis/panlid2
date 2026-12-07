#include "panlid2/GameHost.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/ManualClock.hh"
#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <stdexcept>

using namespace panlid2;

TEST_CASE("GameHost can be built with its default clock", "[GameHost]") {
    REQUIRE_NOTHROW([] { GameHost host{GameHostConfig{}}; }());
}

TEST_CASE("GameHost accepts a custom clock", "[GameHost]") {
    ManualClock source;
    auto clock = std::make_shared<FramedClock>(&source);

    REQUIRE_NOTHROW([&] { GameHost host{GameHostConfig{}, clock}; }());
}

TEST_CASE("GameHost rejects a null custom clock", "[GameHost]") {
    REQUIRE_THROWS_AS(([] { GameHost host{GameHostConfig{}, nullptr}; }()), std::runtime_error);
}
