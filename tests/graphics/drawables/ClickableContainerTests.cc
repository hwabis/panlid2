#include "InputManager.hh"
#include "RawInputEvents.hh"
#include "TestAccess.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/drawables/Box.hh"
#include "panlid2/graphics/drawables/ClickableContainer.hh"
#include "panlid2/input/MouseButton.hh"
#include <catch2/catch_test_macros.hpp>
#include <glm/vec2.hpp>

using namespace panlid2;

namespace {

void Feed(InputManager& im, const RawInputEvent& event) {
    im.EnqueueEvent(event);
    TestAccess::UpdateTree(im);
}

void Press(InputManager& im, glm::vec2 pos) {
    Feed(im, RawMouseButton{.ScreenPos = pos, .Button = MouseButton::Left, .Down = true});
}

void Release(InputManager& im, glm::vec2 pos) {
    Feed(im, RawMouseButton{.ScreenPos = pos, .Button = MouseButton::Left, .Down = false});
}

void Click(InputManager& im, glm::vec2 pos) {
    Press(im, pos);
    Release(im, pos);
}

void Place(Drawable& d, glm::vec2 position, glm::vec2 size) {
    d.Position = position;
    d.Size = size;
}

struct Scene {
    InputManager Input;
    ClickableContainer* Button;
    int Actions = 0;

    Scene() {
        Input.Size = {800, 600};
        Button = &Input.Add<ClickableContainer>();
        Place(*Button, {0, 0}, {200, 200});
        Button->Action = [this] { ++Actions; };
        TestAccess::LoadTree(Input);
    }
};

} // namespace

TEST_CASE("A click runs the action once", "[ClickableContainer]") {
    Scene s;

    Click(s.Input, {100, 100});

    REQUIRE(s.Actions == 1);
}

TEST_CASE("Each click runs the action again", "[ClickableContainer]") {
    Scene s;

    Click(s.Input, {100, 100});
    Click(s.Input, {100, 100});
    Click(s.Input, {100, 100});

    REQUIRE(s.Actions == 3);
}

TEST_CASE("A press alone does not run the action", "[ClickableContainer]") {
    Scene s;

    Press(s.Input, {100, 100});

    REQUIRE(s.Actions == 0);
}

TEST_CASE("Releasing outside the container does not run the action", "[ClickableContainer]") {
    Scene s;

    Press(s.Input, {100, 100});
    Release(s.Input, {700, 500});

    REQUIRE(s.Actions == 0);
}

TEST_CASE("A click outside the container does nothing", "[ClickableContainer]") {
    Scene s;

    Click(s.Input, {700, 500});

    REQUIRE(s.Actions == 0);
}

TEST_CASE("A click without an action does not crash", "[ClickableContainer]") {
    Scene s;
    s.Button->Action = nullptr;

    REQUIRE_NOTHROW(Click(s.Input, {100, 100}));
}

TEST_CASE("A disabled container does not run the action", "[ClickableContainer]") {
    Scene s;
    s.Button->Enabled = false;

    Click(s.Input, {100, 100});

    REQUIRE(s.Actions == 0);
}

TEST_CASE("Enabling a container again makes it clickable", "[ClickableContainer]") {
    Scene s;
    s.Button->Enabled = false;
    Click(s.Input, {100, 100});

    s.Button->Enabled = true;
    Click(s.Input, {100, 100});

    REQUIRE(s.Actions == 1);
}

TEST_CASE("A disabled container still takes the press, so nothing behind it is clicked",
          "[ClickableContainer]") {
    InputManager input;
    input.Size = {800, 600};
    int behind = 0;
    auto& back = input.Add<ClickableContainer>();
    Place(back, {0, 0}, {200, 200});
    back.Action = [&behind] { ++behind; };
    auto& front = input.Add<ClickableContainer>();
    Place(front, {50, 50}, {100, 100});
    front.Enabled = false;
    TestAccess::LoadTree(input);

    Click(input, {100, 100});

    REQUIRE(behind == 0);
}

TEST_CASE("A click on a child that ignores presses reaches the container", "[ClickableContainer]") {
    InputManager input;
    input.Size = {800, 600};
    int actions = 0;
    auto& button = input.Add<ClickableContainer>();
    Place(button, {0, 0}, {200, 200});
    button.Action = [&actions] { ++actions; };
    auto& child = button.Add<Box>();
    Place(child, {50, 50}, {100, 100});
    TestAccess::LoadTree(input);

    Click(input, {100, 100});

    REQUIRE(actions == 1);
}

TEST_CASE("The action can destroy its own container", "[ClickableContainer]") {
    Scene s;
    s.Button->Action = [&s] {
        ++s.Actions;
        s.Button->Destroy();
    };

    REQUIRE_NOTHROW(Click(s.Input, {100, 100}));
    TestAccess::UpdateTree(s.Input);

    REQUIRE(s.Actions == 1);

    Click(s.Input, {100, 100});
    REQUIRE(s.Actions == 1);
}
