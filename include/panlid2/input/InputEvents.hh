#pragma once

#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include <glm/vec2.hpp>

namespace panlid2 {

struct MouseMoveEvent {
    glm::vec2 ScreenPos{};
    glm::vec2 Delta{};
};

struct HoverEvent {
    glm::vec2 ScreenPos{};
};

struct MouseButtonEvent {
    glm::vec2 ScreenPos{};
    MouseButton Button = MouseButton::Left;
};

struct ClickEvent {
    glm::vec2 ScreenPos{};
    MouseButton Button = MouseButton::Left;
};

struct KeyEvent {
    KeyboardKey Key{};
    bool Repeat = false;
};

} // namespace panlid2
