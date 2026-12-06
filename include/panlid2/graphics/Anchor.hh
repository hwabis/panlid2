#pragma once

#include <cstdint>
#include <glm/vec2.hpp>
#include <utility>

namespace panlid2 {

enum class Anchor : uint8_t {
    TopLeft,
    TopCenter,
    TopRight,
    CenterLeft,
    Center,
    CenterRight,
    BottomLeft,
    BottomCenter,
    BottomRight,
};

constexpr glm::vec2 GetAnchorFactor(Anchor anchor) {
    switch (anchor) {
    case Anchor::TopLeft:
        return {0.0F, 0.0F};
    case Anchor::TopCenter:
        return {0.5F, 0.0F};
    case Anchor::TopRight:
        return {1.0F, 0.0F};
    case Anchor::CenterLeft:
        return {0.0F, 0.5F};
    case Anchor::Center:
        return {0.5F, 0.5F};
    case Anchor::CenterRight:
        return {1.0F, 0.5F};
    case Anchor::BottomLeft:
        return {0.0F, 1.0F};
    case Anchor::BottomCenter:
        return {0.5F, 1.0F};
    case Anchor::BottomRight:
        return {1.0F, 1.0F};
    }

    std::unreachable();
}

} // namespace panlid2
