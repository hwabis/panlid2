#pragma once

#include "panlid2/pipelines/PipelineKey.hh"
#include <array>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct DrawInfo {
    // Vertices starting from top-left going clockwise
    std::array<glm::vec2, 4> Quad{};
    glm::vec4 Color{1.0F, 1.0F, 1.0F, 1.0F};
    PipelineKey PipeKey;
};

} // namespace panlid2
