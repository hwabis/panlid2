#pragma once

#include "panlid2/PipelineHandle.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct DrawInfo {
    glm::vec2 TopLeft{};
    glm::vec2 Size{100.0F, 100.0F};
    glm::vec4 ColorRgba{1.0F, 1.0F, 1.0F, 1.0F};
    PipelineHandle Pipeline;
};

} // namespace panlid2
