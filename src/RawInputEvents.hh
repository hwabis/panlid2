#pragma once

#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include <cstdint>
#include <glm/vec2.hpp>
#include <magic_enum/magic_enum.hpp>
#include <magic_enum/magic_enum_bitwise.hpp>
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

enum class KeyModifiers : uint8_t {
    None = 0,
    Ctrl = 1 << 0,
    Alt = 1 << 1,
    Shift = 1 << 2,
    Super = 1 << 3,
};
MAGIC_ENUM_DEFINE_BITWISE_OPERATORS(KeyModifiers);

struct RawKey {
    KeyboardKey Key{};
    bool Down = false;
    bool Repeat = false;
    KeyModifiers Modifiers = KeyModifiers::None;
};

struct RawMouseLeave {};

struct RawWindowResize {
    glm::vec2 NewDimension{};
};

struct RawQuit {};

using RawInputEvent =
    std::variant<RawMouseMove, RawMouseButton, RawKey, RawMouseLeave, RawWindowResize, RawQuit>;

} // namespace panlid2
