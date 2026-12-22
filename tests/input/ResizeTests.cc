#include "InputManager.hh"
#include "TestAccess.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/input/RawInputEvents.hh"
#include <catch2/catch_test_macros.hpp>
#include <glm/vec2.hpp>

using namespace panlid2;

namespace {

void Resize(InputManager& im, glm::vec2 size) {
    im.EnqueueEvent(RawWindowResize{.NewDimension = size});
    TestAccess::UpdateTree(im);
}

} // namespace

TEST_CASE("A window resize event sets the root size", "[Input][Resize]") {
    InputManager input;
    input.Size = {800, 600};
    TestAccess::LoadTree(input);

    Resize(input, {1000, 500});

    REQUIRE(input.Size.x == 1000.0F);
    REQUIRE(input.Size.y == 500.0F);
}

TEST_CASE("Relative children follow a window resize", "[Input][Resize]") {
    InputManager input;
    input.Size = {800, 600};
    auto& child = input.Add<Drawable>();
    child.XSizing = SizingMode::Relative;
    child.YSizing = SizingMode::Relative;
    child.Size = {1, 1};
    TestAccess::LoadTree(input);

    REQUIRE(child.GetDrawSize().x == 800.0F);

    Resize(input, {1000, 500});

    REQUIRE(child.GetDrawSize().x == 1000.0F);
    REQUIRE(child.GetDrawSize().y == 500.0F);
}

TEST_CASE("Only the latest of several resize events in one frame counts", "[Input][Resize]") {
    InputManager input;
    input.Size = {800, 600};
    TestAccess::LoadTree(input);

    input.EnqueueEvent(RawWindowResize{.NewDimension = {900, 700}});
    input.EnqueueEvent(RawWindowResize{.NewDimension = {1000, 500}});
    TestAccess::UpdateTree(input);

    REQUIRE(input.Size.x == 1000.0F);
    REQUIRE(input.Size.y == 500.0F);
}
