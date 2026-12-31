#pragma once

#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include <cstdint>
#include <glm/vec2.hpp>
#include <variant>
#include <vector>

namespace panlid2 {

struct RawMouseMove {
    glm::vec2 ScreenPos{};
};

struct RawMouseButton {
    glm::vec2 ScreenPos{};
    MouseButton Button{};
    bool Down = false;
};

// todo flags-ify this
enum class KeyModifiers : uint8_t {
    Ctrl,
    Alt,
    Shift,
    Super,
};

struct RawKey {
    KeyboardKey Key{};
    bool Down = false;
    bool Repeat = false;
    std::vector<KeyModifiers> Modifiers{};
};

struct RawMouseLeave {};

struct RawWindowResize {
    glm::vec2 NewDimension{};
};

struct RawQuit {};

using RawInputEvent =
    std::variant<RawMouseMove, RawMouseButton, RawKey, RawMouseLeave, RawWindowResize, RawQuit>;

} // namespace panlid2
