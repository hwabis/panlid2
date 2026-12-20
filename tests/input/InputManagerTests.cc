#include "InputManager.hh"
#include "TestAccess.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include "panlid2/input/RawInputEvents.hh"
#include <catch2/catch_test_macros.hpp>
#include <glm/vec2.hpp>
#include <string>
#include <utility>
#include <vector>

using namespace panlid2;

namespace {

using Log = std::vector<std::string>;

class Probe : public Drawable {
  public:
    Probe(std::string name, Log* log, bool handles = true)
        : name_(std::move(name)), log_(log), handles_(handles) {}

    bool OnMouseDown(const MouseButtonEvent& /*e*/) override {
        log_->push_back(name_ + ":down");
        return handles_;
    }

    void OnMouseUp(const MouseButtonEvent& /*e*/) override { log_->push_back(name_ + ":up"); }

    bool OnKeyDown(const KeyEvent& e) override {
        log_->push_back(name_ + (e.Repeat ? ":keyrepeat" : ":keydown"));
        return handles_;
    }

    void OnKeyUp(const KeyEvent& /*e*/) override { log_->push_back(name_ + ":keyup"); }

  private:
    std::string name_;
    Log* log_;
    bool handles_;
};

void Place(Drawable& d, glm::vec2 position, glm::vec2 size) {
    d.Position = position;
    d.Size = size;
}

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

void KeyDown(InputManager& im, bool repeat = false) {
    Feed(im, RawKey{.Key = KeyboardKey::A, .Down = true, .Repeat = repeat});
}

void KeyUp(InputManager& im) {
    Feed(im, RawKey{.Key = KeyboardKey::A, .Down = false, .Repeat = false});
}

// 800x600 root with "back" (0,0 200x200) and a smaller "front" (50,50 100x100) on top
struct Scene {
    Log Calls;
    InputManager Input;
    Probe* Back;
    Probe* Front;

    explicit Scene(bool frontHandles = true) {
        Input.Size = {800, 600};
        Back = &Input.Add<Probe>("back", &Calls);
        Place(*Back, {0, 0}, {200, 200});
        Front = &Input.Add<Probe>("front", &Calls, frontHandles);
        Place(*Front, {50, 50}, {100, 100});
        TestAccess::LoadTree(Input);
    }
};

} // namespace

TEST_CASE("The front-most drawable under the cursor gets the press", "[Input][Mouse]") {
    Scene s;

    Press(s.Input, {100, 100});
    REQUIRE(s.Calls == Log{"front:down"});

    s.Calls.clear();
    Press(s.Input, {10, 10});
    REQUIRE(s.Calls == Log{"back:down"});
}

TEST_CASE("A drawable that does not handle the press lets it fall through", "[Input][Mouse]") {
    Scene s{/*frontHandles=*/false};

    Press(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:down", "back:down"});
}

TEST_CASE("A press outside every drawable reaches nobody", "[Input][Mouse]") {
    Scene s;

    Press(s.Input, {700, 500});

    REQUIRE(s.Calls.empty());
}

TEST_CASE("The release goes to the drawable that took the press, even after the mouse moved away",
          "[Input][Mouse]") {
    Scene s;

    Press(s.Input, {100, 100});
    Feed(s.Input, RawMouseMove{.ScreenPos = {700, 500}});
    Release(s.Input, {700, 500});

    REQUIRE(s.Calls == Log{"front:down", "front:up"});
}

TEST_CASE("A release without a handled press reaches nobody", "[Input][Mouse]") {
    Scene s;

    Release(s.Input, {100, 100});

    REQUIRE(s.Calls.empty());
}

TEST_CASE("Key down, repeat and up all go to the same target", "[Input][Keyboard]") {
    Scene s;

    KeyDown(s.Input);
    KeyDown(s.Input, /*repeat=*/true);
    KeyUp(s.Input);

    REQUIRE(s.Calls == Log{"front:keydown", "front:keyrepeat", "front:keyup"});
}

TEST_CASE("A key reaches a handler even if the mouse has never moved", "[Input][Keyboard]") {
    // Used to read a hit chain that only mouse events filled
    Scene s;

    KeyDown(s.Input);

    REQUIRE(s.Calls == Log{"front:keydown"});
}

TEST_CASE("A key falls through drawables that do not handle it", "[Input][Keyboard]") {
    Scene s{/*frontHandles=*/false};

    KeyDown(s.Input);

    REQUIRE(s.Calls == Log{"front:keydown", "back:keydown"});
}

TEST_CASE("Removing the pressed drawable before the release does not call it", "[Input][Removal]") {
    Scene s;

    Press(s.Input, {100, 100});
    s.Front->Destroy();
    TestAccess::UpdateTree(s.Input);
    Release(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:down"});
}

TEST_CASE("Removing an ancestor of the pressed drawable before the release does not call it",
          "[Input][Removal]") {
    Log calls;
    InputManager input;
    input.Size = {800, 600};
    auto& panel = input.Add<Container>();
    Place(panel, {0, 0}, {200, 200});
    auto& button = panel.Add<Probe>("button", &calls);
    Place(button, {10, 10}, {50, 50});
    TestAccess::LoadTree(input);

    Press(input, {20, 20});
    panel.Destroy();
    TestAccess::UpdateTree(input);
    Release(input, {20, 20});

    REQUIRE(calls == Log{"button:down"});
}

TEST_CASE("Removing the drawable that took a key before the key is released does not call it",
          "[Input][Removal]") {
    Scene s;

    KeyDown(s.Input);
    s.Front->Destroy();
    TestAccess::UpdateTree(s.Input);
    KeyUp(s.Input);

    REQUIRE(s.Calls == Log{"front:keydown"});
}

TEST_CASE("Removing the drawable that took a key does not stop later key presses",
          "[Input][Removal]") {
    Scene s;

    KeyDown(s.Input);
    s.Front->Destroy();
    TestAccess::UpdateTree(s.Input);
    s.Calls.clear();

    KeyDown(s.Input);

    REQUIRE(s.Calls == Log{"back:keydown"});
}
