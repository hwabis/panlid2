#pragma once

#include <cstdint>
namespace panlid2 {

enum class SizingMode : uint8_t {
    Absolute, // Size is in pixels
    Relative, // Size is a multiplier of parent's draw size (e.g. 0.5F = 50%)
    Auto,     // Size wraps children's bounding box (for Containers)
};

}
