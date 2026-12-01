#pragma once

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct DrawInfo {
    glm::vec2 TopLeft{};
    glm::vec2 Size{}; // width, height
    glm::vec4 ColorRgba{1.0F, 1.0F, 1.0F, 1.0F};
};

} // namespace panlid2
