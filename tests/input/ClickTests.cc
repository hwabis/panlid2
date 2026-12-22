#include "InputManager.hh"
#include "TestAccess.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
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

class ClickProbe : public Drawable {
  public:
    ClickProbe(std::string name, Log* log, bool handlesPress = true)
        : name_(std::move(name)), log_(log), handlesPress_(handlesPress) {}

    bool OnMouseDown(const MouseButtonEvent& /*e*/) override {
        log_->push_back(name_ + ":down");
        return handlesPress_;
    }

    void OnMouseUp(const MouseButtonEvent& /*e*/) override { log_->push_back(name_ + ":up"); }

    bool OnClick(const ClickEvent& e) override {
        log_->push_back(name_ + ":click");
        LastClick = e;
        return true;
    }

    ClickEvent LastClick;

  private:
    std::string name_;
    Log* log_;
    bool handlesPress_;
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

// 800x600 root with "back" (0,0 200x200) and a smaller "front" (50,50 100x100) on top
struct Scene {
    Log Calls;
    InputManager Input;
    ClickProbe* Back;
    ClickProbe* Front;

    Scene() {
        Input.Size = {800, 600};
        Back = &Input.Add<ClickProbe>("back", &Calls);
        Place(*Back, {0, 0}, {200, 200});
        Front = &Input.Add<ClickProbe>("front", &Calls);
        Place(*Front, {50, 50}, {100, 100});
        TestAccess::LoadTree(Input);
    }
};

} // namespace

TEST_CASE("Press and release on the same drawable is a click", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100});
    Release(s.Input, {110, 90});

    REQUIRE(s.Calls == Log{"front:down", "front:up", "front:click"});
}

TEST_CASE("The click carries the release position and the button", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100});
    Release(s.Input, {110, 90});

    REQUIRE(s.Front->LastClick.ScreenPos.x == 110.0F);
    REQUIRE(s.Front->LastClick.ScreenPos.y == 90.0F);
    REQUIRE(s.Front->LastClick.Button == MouseButton::Left);
}

TEST_CASE("Releasing outside the pressed drawable is not a click", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100});
    Release(s.Input, {700, 500});

    REQUIRE(s.Calls == Log{"front:down", "front:up"});
}

TEST_CASE("Pressing one drawable and releasing over another clicks neither", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100}); // front
    Release(s.Input, {10, 10}); // back only

    REQUIRE(s.Calls == Log{"front:down", "front:up"});
}

TEST_CASE("A press nobody handled never becomes a click", "[Input][Click]") {
    Log calls;
    InputManager input;
    input.Size = {800, 600};
    auto& probe = input.Add<ClickProbe>("p", &calls, false);
    Place(probe, {0, 0}, {200, 200});
    TestAccess::LoadTree(input);

    Press(input, {100, 100});
    Release(input, {100, 100});

    REQUIRE(calls == Log{"p:down"});
}

TEST_CASE("Each press and release pair clicks once", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100});
    Release(s.Input, {100, 100});
    Press(s.Input, {100, 100});
    Release(s.Input, {100, 100});

    REQUIRE(s.Calls ==
            Log{"front:down", "front:up", "front:click", "front:down", "front:up", "front:click"});
}

TEST_CASE("Removing the pressed drawable before the release gives no click", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100});
    s.Front->Destroy();
    TestAccess::UpdateTree(s.Input);
    Release(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:down"});
}

TEST_CASE("A press survives the cursor leaving the window", "[Input][Click]") {
    Scene s;

    Press(s.Input, {100, 100});
    Feed(s.Input, RawMouseLeave{});
    Release(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:down", "front:up", "front:click"});
}
