#pragma once

#include "panlid2/PipelineKey.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct DrawInfo {
    glm::vec2 TopLeft{};
    glm::vec2 Size{100.0F, 100.0F};
    // todo scale, rotation
    glm::vec4 Color{1.0F, 1.0F, 1.0F, 1.0F};
    PipelineKey PipeKey;
};

} // namespace panlid2
