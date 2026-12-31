#pragma once

#include "RawInputEvents.hh"
#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>
#include <optional>
#include <vector>

namespace panlid2 {

[[nodiscard]] constexpr std::optional<KeyboardKey> ToKey(SDL_Scancode scancode) noexcept {
    switch (scancode) {
    case SDL_SCANCODE_A:
        return KeyboardKey::A;
    case SDL_SCANCODE_B:
        return KeyboardKey::B;
    case SDL_SCANCODE_C:
        return KeyboardKey::C;
    case SDL_SCANCODE_D:
        return KeyboardKey::D;
    case SDL_SCANCODE_E:
        return KeyboardKey::E;
    case SDL_SCANCODE_F:
        return KeyboardKey::F;
    case SDL_SCANCODE_G:
        return KeyboardKey::G;
    case SDL_SCANCODE_H:
        return KeyboardKey::H;
    case SDL_SCANCODE_I:
        return KeyboardKey::I;
    case SDL_SCANCODE_J:
        return KeyboardKey::J;
    case SDL_SCANCODE_K:
        return KeyboardKey::K;
    case SDL_SCANCODE_L:
        return KeyboardKey::L;
    case SDL_SCANCODE_M:
        return KeyboardKey::M;
    case SDL_SCANCODE_N:
        return KeyboardKey::N;
    case SDL_SCANCODE_O:
        return KeyboardKey::O;
    case SDL_SCANCODE_P:
        return KeyboardKey::P;
    case SDL_SCANCODE_Q:
        return KeyboardKey::Q;
    case SDL_SCANCODE_R:
        return KeyboardKey::R;
    case SDL_SCANCODE_S:
        return KeyboardKey::S;
    case SDL_SCANCODE_T:
        return KeyboardKey::T;
    case SDL_SCANCODE_U:
        return KeyboardKey::U;
    case SDL_SCANCODE_V:
        return KeyboardKey::V;
    case SDL_SCANCODE_W:
        return KeyboardKey::W;
    case SDL_SCANCODE_X:
        return KeyboardKey::X;
    case SDL_SCANCODE_Y:
        return KeyboardKey::Y;
    case SDL_SCANCODE_Z:
        return KeyboardKey::Z;

    case SDL_SCANCODE_0:
        return KeyboardKey::Num0;
    case SDL_SCANCODE_1:
        return KeyboardKey::Num1;
    case SDL_SCANCODE_2:
        return KeyboardKey::Num2;
    case SDL_SCANCODE_3:
        return KeyboardKey::Num3;
    case SDL_SCANCODE_4:
        return KeyboardKey::Num4;
    case SDL_SCANCODE_5:
        return KeyboardKey::Num5;
    case SDL_SCANCODE_6:
        return KeyboardKey::Num6;
    case SDL_SCANCODE_7:
        return KeyboardKey::Num7;
    case SDL_SCANCODE_8:
        return KeyboardKey::Num8;
    case SDL_SCANCODE_9:
        return KeyboardKey::Num9;

    case SDL_SCANCODE_F1:
        return KeyboardKey::F1;
    case SDL_SCANCODE_F2:
        return KeyboardKey::F2;
    case SDL_SCANCODE_F3:
        return KeyboardKey::F3;
    case SDL_SCANCODE_F4:
        return KeyboardKey::F4;
    case SDL_SCANCODE_F5:
        return KeyboardKey::F5;
    case SDL_SCANCODE_F6:
        return KeyboardKey::F6;
    case SDL_SCANCODE_F7:
        return KeyboardKey::F7;
    case SDL_SCANCODE_F8:
        return KeyboardKey::F8;
    case SDL_SCANCODE_F9:
        return KeyboardKey::F9;
    case SDL_SCANCODE_F10:
        return KeyboardKey::F10;
    case SDL_SCANCODE_F11:
        return KeyboardKey::F11;
    case SDL_SCANCODE_F12:
        return KeyboardKey::F12;

    case SDL_SCANCODE_ESCAPE:
        return KeyboardKey::Escape;
    case SDL_SCANCODE_TAB:
        return KeyboardKey::Tab;
    case SDL_SCANCODE_CAPSLOCK:
        return KeyboardKey::CapsLock;
    case SDL_SCANCODE_SPACE:
        return KeyboardKey::Space;
    case SDL_SCANCODE_RETURN:
        return KeyboardKey::Enter;
    case SDL_SCANCODE_BACKSPACE:
        return KeyboardKey::Backspace;
    case SDL_SCANCODE_INSERT:
        return KeyboardKey::Insert;
    case SDL_SCANCODE_DELETE:
        return KeyboardKey::Delete;
    case SDL_SCANCODE_HOME:
        return KeyboardKey::Home;
    case SDL_SCANCODE_END:
        return KeyboardKey::End;
    case SDL_SCANCODE_PAGEUP:
        return KeyboardKey::PageUp;
    case SDL_SCANCODE_PAGEDOWN:
        return KeyboardKey::PageDown;
    case SDL_SCANCODE_LEFT:
        return KeyboardKey::Left;
    case SDL_SCANCODE_RIGHT:
        return KeyboardKey::Right;
    case SDL_SCANCODE_UP:
        return KeyboardKey::Up;
    case SDL_SCANCODE_DOWN:
        return KeyboardKey::Down;

    case SDL_SCANCODE_LSHIFT:
        return KeyboardKey::LeftShift;
    case SDL_SCANCODE_RSHIFT:
        return KeyboardKey::RightShift;
    case SDL_SCANCODE_LCTRL:
        return KeyboardKey::LeftControl;
    case SDL_SCANCODE_RCTRL:
        return KeyboardKey::RightControl;
    case SDL_SCANCODE_LALT:
        return KeyboardKey::LeftAlt;
    case SDL_SCANCODE_RALT:
        return KeyboardKey::RightAlt;
    case SDL_SCANCODE_LGUI:
        return KeyboardKey::LeftSuper;
    case SDL_SCANCODE_RGUI:
        return KeyboardKey::RightSuper;

    case SDL_SCANCODE_MINUS:
        return KeyboardKey::Minus;
    case SDL_SCANCODE_EQUALS:
        return KeyboardKey::Equals;
    case SDL_SCANCODE_LEFTBRACKET:
        return KeyboardKey::LeftBracket;
    case SDL_SCANCODE_RIGHTBRACKET:
        return KeyboardKey::RightBracket;
    case SDL_SCANCODE_BACKSLASH:
        return KeyboardKey::Backslash;
    case SDL_SCANCODE_SEMICOLON:
        return KeyboardKey::Semicolon;
    case SDL_SCANCODE_APOSTROPHE:
        return KeyboardKey::Apostrophe;
    case SDL_SCANCODE_GRAVE:
        return KeyboardKey::Grave;
    case SDL_SCANCODE_COMMA:
        return KeyboardKey::Comma;
    case SDL_SCANCODE_PERIOD:
        return KeyboardKey::Period;
    case SDL_SCANCODE_SLASH:
        return KeyboardKey::Slash;

    case SDL_SCANCODE_KP_0:
        return KeyboardKey::Keypad0;
    case SDL_SCANCODE_KP_1:
        return KeyboardKey::Keypad1;
    case SDL_SCANCODE_KP_2:
        return KeyboardKey::Keypad2;
    case SDL_SCANCODE_KP_3:
        return KeyboardKey::Keypad3;
    case SDL_SCANCODE_KP_4:
        return KeyboardKey::Keypad4;
    case SDL_SCANCODE_KP_5:
        return KeyboardKey::Keypad5;
    case SDL_SCANCODE_KP_6:
        return KeyboardKey::Keypad6;
    case SDL_SCANCODE_KP_7:
        return KeyboardKey::Keypad7;
    case SDL_SCANCODE_KP_8:
        return KeyboardKey::Keypad8;
    case SDL_SCANCODE_KP_9:
        return KeyboardKey::Keypad9;
    case SDL_SCANCODE_KP_PERIOD:
        return KeyboardKey::KeypadDecimal;
    case SDL_SCANCODE_KP_DIVIDE:
        return KeyboardKey::KeypadDivide;
    case SDL_SCANCODE_KP_MULTIPLY:
        return KeyboardKey::KeypadMultiply;
    case SDL_SCANCODE_KP_MINUS:
        return KeyboardKey::KeypadMinus;
    case SDL_SCANCODE_KP_PLUS:
        return KeyboardKey::KeypadPlus;
    case SDL_SCANCODE_KP_ENTER:
        return KeyboardKey::KeypadEnter;

    default:
        return std::nullopt;
    }
}

constexpr std::vector<KeyModifiers> ToModifiers(SDL_Keymod mod) {
    std::vector<KeyModifiers> result;
    if ((mod & SDL_KMOD_CTRL) != 0) {
        result.push_back(KeyModifiers::Ctrl);
    }
    if ((mod & SDL_KMOD_SHIFT) != 0) {
        result.push_back(KeyModifiers::Shift);
    }
    if ((mod & SDL_KMOD_ALT) != 0) {
        result.push_back(KeyModifiers::Alt);
    }
    if ((mod & SDL_KMOD_GUI) != 0) {
        result.push_back(KeyModifiers::Super);
    }
    return result;
}

[[nodiscard]] constexpr std::optional<MouseButton> ToMouseButton(Uint8 button) noexcept {
    switch (button) {
    case SDL_BUTTON_LEFT:
        return MouseButton::Left;
    case SDL_BUTTON_RIGHT:
        return MouseButton::Right;
    case SDL_BUTTON_MIDDLE:
        return MouseButton::Middle;
    default:
        return std::nullopt;
    }
}

[[nodiscard]] inline std::optional<RawInputEvent>
ToRawInputEvent(const SDL_Event& event, glm::vec2 coordScale = {1.0F, 1.0F}) noexcept {
    switch (event.type) {
    case SDL_EVENT_MOUSE_MOTION:
        return RawMouseMove{
            .ScreenPos = glm::vec2{event.motion.x, event.motion.y} * coordScale,
        };

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        const auto btn = ToMouseButton(event.button.button);
        if (!btn) {
            return std::nullopt;
        }
        return RawMouseButton{
            .ScreenPos = glm::vec2{event.button.x, event.button.y} * coordScale,
            .Button = *btn,
            .Down = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN),
        };
    }

    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        const auto key = ToKey(event.key.scancode);
        if (!key) {
            return std::nullopt;
        }
        return RawKey{
            .Key = *key,
            .Down = (event.type == SDL_EVENT_KEY_DOWN),
            .Repeat = event.key.repeat,
            .Modifiers = ToModifiers(event.key.mod),
        };
    }

    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        return RawMouseLeave{};

    case SDL_EVENT_QUIT:
        return RawQuit{};

    default:
        return std::nullopt;
    }
}

} // namespace panlid2
