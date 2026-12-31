#include "HostControl.hh"
#include "InputManager.hh"
#include "RawInputEvents.hh"
#include "TestAccess.hh"
#include "panlid2/IHostControl.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/input/KeyboardKey.hh"
#include <catch2/catch_test_macros.hpp>

using namespace panlid2;

namespace {

class FakeHost final : public IHostControl {
  public:
    void RequestQuit() override { ++Quits; }
    void RequestToggleThreading() override { ++Toggles; }
    void RequestCycleFrameLimit() override { ++Cycles; }

    int Quits = 0;
    int Toggles = 0;
    int Cycles = 0;
};

class KeyProbe : public Drawable {
  public:
    int KeyDowns = 0;

    bool OnKeyDown(const KeyEvent& /*e*/) override {
        ++KeyDowns;
        return true;
    }
};

struct Scene {
    FakeHost Host;
    InputManager Input{&Host};
    KeyProbe* Game;

    Scene() {
        Game = &Input.Add<KeyProbe>();
        TestAccess::LoadTree(Input);
    }
};

void Feed(InputManager& im, const RawInputEvent& event) {
    im.EnqueueEvent(event);
    TestAccess::UpdateTree(im);
}

void KeyDown(InputManager& im, KeyboardKey key, KeyModifiers mods = KeyModifiers::None,
             bool repeat = false) {
    Feed(im, RawKey{.Key = key, .Down = true, .Repeat = repeat, .Modifiers = mods});
}

void KeyUp(InputManager& im, KeyboardKey key, KeyModifiers mods = KeyModifiers::None) {
    Feed(im, RawKey{.Key = key, .Down = false, .Repeat = false, .Modifiers = mods});
}

} // namespace

TEST_CASE("Ctrl+F7 cycles the frame limit", "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl);

    REQUIRE(s.Host.Cycles == 1);
    REQUIRE(s.Host.Toggles == 0);
}

TEST_CASE("Ctrl+Alt+F7 toggles the threading mode", "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl | KeyModifiers::Alt);

    REQUIRE(s.Host.Toggles == 1);
    REQUIRE(s.Host.Cycles == 0);
}

TEST_CASE("A hotkey is consumed and does not reach the game", "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl);
    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl | KeyModifiers::Alt);

    REQUIRE(s.Game->KeyDowns == 0);
}

TEST_CASE("F7 without Ctrl reaches the game and does nothing to the host",
          "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::F7);
    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Alt);

    REQUIRE(s.Game->KeyDowns == 2);
    REQUIRE(s.Host.Cycles == 0);
    REQUIRE(s.Host.Toggles == 0);
}

TEST_CASE("The modifiers must match exactly", "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl | KeyModifiers::Shift);
    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl | KeyModifiers::Alt | KeyModifiers::Shift);

    REQUIRE(s.Host.Cycles == 0);
    REQUIRE(s.Host.Toggles == 0);
    REQUIRE(s.Game->KeyDowns == 2);
}

TEST_CASE("A hotkey on release does nothing", "[HostControl][Hotkeys]") {
    Scene s;

    KeyUp(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl);

    REQUIRE(s.Host.Cycles == 0);
    REQUIRE(s.Host.Toggles == 0);
}

TEST_CASE("A held hotkey does not repeat", "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl);
    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl, /*repeat=*/true);
    KeyDown(s.Input, KeyboardKey::F7, KeyModifiers::Ctrl, /*repeat=*/true);

    REQUIRE(s.Host.Cycles == 1);
}

TEST_CASE("Other keys with Ctrl still reach the game", "[HostControl][Hotkeys]") {
    Scene s;

    KeyDown(s.Input, KeyboardKey::A, KeyModifiers::Ctrl);

    REQUIRE(s.Game->KeyDowns == 1);
    REQUIRE(s.Host.Cycles == 0);
}

TEST_CASE("A quit event asks the host to quit", "[HostControl][Quit]") {
    Scene s;

    Feed(s.Input, RawQuit{});

    REQUIRE(s.Host.Quits == 1);
}

TEST_CASE("Without a host control, hotkeys reach the game and quit does not crash",
          "[HostControl]") {
    InputManager input;
    auto& game = input.Add<KeyProbe>();
    TestAccess::LoadTree(input);

    KeyDown(input, KeyboardKey::F7, KeyModifiers::Ctrl);

    REQUIRE(game.KeyDowns == 1);
    REQUIRE_NOTHROW(Feed(input, RawQuit{}));
}

TEST_CASE("HostControl reports each request once", "[HostControl]") {
    HostControl host;

    host.RequestQuit();

    REQUIRE(host.ConsumeQuit());
    REQUIRE_FALSE(host.ConsumeQuit());
}

TEST_CASE("HostControl requests are independent", "[HostControl]") {
    HostControl host;

    host.RequestToggleThreading();

    REQUIRE_FALSE(host.ConsumeQuit());
    REQUIRE_FALSE(host.ConsumeCycleFrameLimit());
    REQUIRE(host.ConsumeToggleThreading());
}

TEST_CASE("Repeated requests before they are consumed count once", "[HostControl]") {
    HostControl host;

    host.RequestCycleFrameLimit();
    host.RequestCycleFrameLimit();

    REQUIRE(host.ConsumeCycleFrameLimit());
    REQUIRE_FALSE(host.ConsumeCycleFrameLimit());
}

TEST_CASE("HostControl has nothing pending at the start", "[HostControl]") {
    HostControl host;

    REQUIRE_FALSE(host.ConsumeQuit());
    REQUIRE_FALSE(host.ConsumeToggleThreading());
    REQUIRE_FALSE(host.ConsumeCycleFrameLimit());
}
