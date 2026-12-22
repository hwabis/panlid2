#include "InputManager.hh"
#include "TestAccess.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/input/RawInputEvents.hh"
#include <catch2/catch_test_macros.hpp>
#include <glm/vec2.hpp>
#include <string>
#include <utility>
#include <vector>

using namespace panlid2;

namespace {

using Log = std::vector<std::string>;

class HoverProbe : public Drawable {
  public:
    HoverProbe(std::string name, Log* log, bool handles = true)
        : name_(std::move(name)), log_(log), handles_(handles) {}

    bool OnHover(const HoverEvent& /*e*/) override {
        log_->push_back(name_ + ":hover");
        return handles_;
    }

    void OnHoverLost() override { log_->push_back(name_ + ":lost"); }

  private:
    std::string name_;
    Log* log_;
    bool handles_;
};

void Place(Drawable& d, glm::vec2 position, glm::vec2 size) {
    d.Position = position;
    d.Size = size;
}

void MoveTo(InputManager& im, glm::vec2 pos) {
    im.EnqueueEvent(RawMouseMove{.ScreenPos = pos});
    TestAccess::UpdateTree(im);
}

void Leave(InputManager& im) {
    im.EnqueueEvent(RawMouseLeave{});
    TestAccess::UpdateTree(im);
}

// 800x600 root with "back" (0,0 200x200) and a smaller "front" (50,50 100x100) on top
struct Scene {
    Log Calls;
    InputManager Input;
    HoverProbe* Back;
    HoverProbe* Front;

    explicit Scene(bool frontHandles = true) {
        Input.Size = {800, 600};
        Back = &Input.Add<HoverProbe>("back", &Calls);
        Place(*Back, {0, 0}, {200, 200});
        Front = &Input.Add<HoverProbe>("front", &Calls, frontHandles);
        Place(*Front, {50, 50}, {100, 100});
        TestAccess::LoadTree(Input);
    }
};

} // namespace

TEST_CASE("Hover fires once while the mouse stays over a drawable", "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    MoveTo(s.Input, {110, 110});
    MoveTo(s.Input, {120, 90});

    REQUIRE(s.Calls == Log{"front:hover"});
    REQUIRE(s.Front->IsHovered());
}

TEST_CASE("Hover is lost when the mouse moves off", "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    MoveTo(s.Input, {700, 500});

    REQUIRE(s.Calls == Log{"front:hover", "front:lost"});
    REQUIRE_FALSE(s.Front->IsHovered());
}

TEST_CASE("A handled hover blocks the drawables behind it", "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    MoveTo(s.Input, {105, 105});

    REQUIRE(s.Calls == Log{"front:hover"});
    REQUIRE_FALSE(s.Back->IsHovered());
}

TEST_CASE("A drawable that returns false is still hovered, and so is the one behind it",
          "[Input][Hover]") {
    Scene s{false};

    MoveTo(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:hover", "back:hover"});
    REQUIRE(s.Front->IsHovered());
    REQUIRE(s.Back->IsHovered());

    s.Calls.clear();
    MoveTo(s.Input, {700, 500});

    REQUIRE(s.Calls == Log{"front:lost", "back:lost"});
    REQUIRE_FALSE(s.Front->IsHovered());
    REQUIRE_FALSE(s.Back->IsHovered());
}

TEST_CASE("Moving from the front drawable onto the one behind it hands the hover over",
          "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    s.Calls.clear();
    MoveTo(s.Input, {10, 10});

    REQUIRE(s.Calls == Log{"back:hover", "front:lost"});
}

TEST_CASE("Hover moves between siblings: the new one is hovered before the old one is lost",
          "[Input][Hover]") {
    Log calls;
    InputManager input;
    input.Size = {800, 600};
    auto& left = input.Add<HoverProbe>("left", &calls);
    Place(left, {0, 0}, {100, 100});
    auto& right = input.Add<HoverProbe>("right", &calls);
    Place(right, {200, 0}, {100, 100});
    TestAccess::LoadTree(input);

    MoveTo(input, {50, 50});
    MoveTo(input, {250, 50});

    REQUIRE(calls == Log{"left:hover", "right:hover", "left:lost"});
}

TEST_CASE("A hovered drawable that is removed is dropped without OnHoverLost", "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    s.Front->Destroy();
    TestAccess::UpdateTree(s.Input);
    MoveTo(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:hover", "back:hover"});
}

TEST_CASE("Removing an ancestor of the hovered drawable does not crash later moves",
          "[Input][Hover]") {
    Log calls;
    InputManager input;
    input.Size = {800, 600};
    auto& panel = input.Add<Container>();
    Place(panel, {0, 0}, {200, 200});
    auto& child = panel.Add<HoverProbe>("child", &calls);
    Place(child, {10, 10}, {50, 50});
    TestAccess::LoadTree(input);

    MoveTo(input, {20, 20});
    panel.Destroy();
    TestAccess::UpdateTree(input);
    MoveTo(input, {20, 20});
    MoveTo(input, {700, 500});

    REQUIRE(calls == Log{"child:hover"});
}

TEST_CASE("Hover is lost when the mouse leaves the window", "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    Leave(s.Input);

    REQUIRE(s.Calls == Log{"front:hover", "front:lost"});
    REQUIRE_FALSE(s.Front->IsHovered());
}

TEST_CASE("Hover is gained again when the mouse comes back", "[Input][Hover]") {
    Scene s;

    MoveTo(s.Input, {100, 100});
    Leave(s.Input);
    MoveTo(s.Input, {100, 100});

    REQUIRE(s.Calls == Log{"front:hover", "front:lost", "front:hover"});
}

TEST_CASE("Leaving before the mouse ever moved does nothing", "[Input][Hover]") {
    Scene s;

    Leave(s.Input);

    REQUIRE(s.Calls.empty());
}
