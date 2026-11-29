#pragma once

#include <glm/vec2.hpp>

namespace panlid2 {

struct DrawInfo {
    // todo anchors and stuff... for now for a box this means top left corner
    glm::vec2 Position;
    float Width;
    float Height;
};

} // namespace panlid2
