#pragma once

#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include <glm/vec2.hpp>
#include <variant>

namespace panlid2 {

struct RawMouseMove {
    glm::vec2 ScreenPos{};
};

struct RawMouseButton {
    glm::vec2 ScreenPos{};
    MouseButton Button{};
    bool Down = false;
};

struct RawKey {
    KeyboardKey Key{};
    bool Down = false;
    bool Repeat = false;
};

struct RawMouseLeave {};

struct RawWindowResize {
    glm::vec2 NewDimension{};
};

using RawInputEvent =
    std::variant<RawMouseMove, RawMouseButton, RawKey, RawMouseLeave, RawWindowResize>;

} // namespace panlid2
