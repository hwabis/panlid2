#include "RawInputEvents.hh"
#include "SdlInputMap.hh"
#include "panlid2/input/KeyboardKey.hh"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_scancode.h>
#include <catch2/catch_test_macros.hpp>
#include <variant>

using namespace panlid2;

namespace {

SDL_Keymod Mod(unsigned int bits) { return static_cast<SDL_Keymod>(bits); }

SDL_Event KeyEvent(SDL_EventType type, SDL_Scancode scancode, SDL_Keycode key, SDL_Keymod mod,
                   bool repeat = false) {
    SDL_Event event{};
    event.type = type;
    event.key.type = type;
    event.key.scancode = scancode;
    event.key.key = key;
    event.key.mod = mod;
    event.key.down = (type == SDL_EVENT_KEY_DOWN);
    event.key.repeat = repeat;
    return event;
}

} // namespace

TEST_CASE("KeyModifiers combine as flags", "[SdlInputMap][Modifiers]") {
    const KeyModifiers both = KeyModifiers::Ctrl | KeyModifiers::Alt;

    REQUIRE(both != KeyModifiers::Ctrl);
    REQUIRE(both != KeyModifiers::Alt);
    REQUIRE((both & KeyModifiers::Ctrl) == KeyModifiers::Ctrl);
    REQUIRE((both & KeyModifiers::Shift) == KeyModifiers::None);
}

TEST_CASE("No SDL modifiers map to None", "[SdlInputMap][Modifiers]") {
    REQUIRE(ToModifiers(Mod(SDL_KMOD_NONE)) == KeyModifiers::None);
}

TEST_CASE("Left and right modifier keys map to the same flag", "[SdlInputMap][Modifiers]") {
    REQUIRE(ToModifiers(Mod(SDL_KMOD_LCTRL)) == KeyModifiers::Ctrl);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_RCTRL)) == KeyModifiers::Ctrl);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_LALT)) == KeyModifiers::Alt);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_RALT)) == KeyModifiers::Alt);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_LSHIFT)) == KeyModifiers::Shift);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_RSHIFT)) == KeyModifiers::Shift);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_LGUI)) == KeyModifiers::Super);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_RGUI)) == KeyModifiers::Super);
}

TEST_CASE("Several SDL modifiers map to several flags", "[SdlInputMap][Modifiers]") {
    REQUIRE(ToModifiers(Mod(SDL_KMOD_LCTRL | SDL_KMOD_RALT)) ==
            (KeyModifiers::Ctrl | KeyModifiers::Alt));
    REQUIRE(ToModifiers(Mod(SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT | SDL_KMOD_LALT | SDL_KMOD_LGUI)) ==
            (KeyModifiers::Ctrl | KeyModifiers::Shift | KeyModifiers::Alt | KeyModifiers::Super));
}

TEST_CASE("Lock states are not modifiers", "[SdlInputMap][Modifiers]") {
    REQUIRE(ToModifiers(Mod(SDL_KMOD_CAPS | SDL_KMOD_NUM)) == KeyModifiers::None);
    REQUIRE(ToModifiers(Mod(SDL_KMOD_CAPS | SDL_KMOD_LCTRL)) == KeyModifiers::Ctrl);
}

TEST_CASE("A key event carries its modifiers", "[SdlInputMap][Modifiers]") {
    const SDL_Event event =
        KeyEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_F7, SDLK_F7, Mod(SDL_KMOD_LCTRL | SDL_KMOD_LALT));

    const auto raw = ToRawInputEvent(event);

    REQUIRE(raw.has_value());
    const auto* key = std::get_if<RawKey>(&*raw);
    REQUIRE(key != nullptr);
    REQUIRE(key->Key == KeyboardKey::F7);
    REQUIRE(key->Down);
    REQUIRE_FALSE(key->Repeat);
    REQUIRE(key->Modifiers == (KeyModifiers::Ctrl | KeyModifiers::Alt));
}

TEST_CASE("A key event without modifiers has none", "[SdlInputMap][Modifiers]") {
    const SDL_Event event =
        KeyEvent(SDL_EVENT_KEY_UP, SDL_SCANCODE_F7, SDLK_F7, Mod(SDL_KMOD_NONE));

    const auto raw = ToRawInputEvent(event);

    REQUIRE(raw.has_value());
    const auto* key = std::get_if<RawKey>(&*raw);
    REQUIRE(key != nullptr);
    REQUIRE_FALSE(key->Down);
    REQUIRE(key->Modifiers == KeyModifiers::None);
}

TEST_CASE("A repeated key event is marked as a repeat", "[SdlInputMap]") {
    const SDL_Event event =
        KeyEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_F7, SDLK_F7, Mod(SDL_KMOD_NONE), true);

    const auto raw = ToRawInputEvent(event);

    REQUIRE(raw.has_value());
    REQUIRE(std::get<RawKey>(*raw).Repeat);
}

TEST_CASE("SDL quit maps to a quit event", "[SdlInputMap][Quit]") {
    SDL_Event event{};
    event.type = SDL_EVENT_QUIT;

    const auto raw = ToRawInputEvent(event);

    REQUIRE(raw.has_value());
    REQUIRE(std::holds_alternative<RawQuit>(*raw));
}
