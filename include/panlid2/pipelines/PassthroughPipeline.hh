#pragma once

#include "panlid2/pipelines/PipelineDescription.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct PassthroughVertex {
    glm::vec2 Position;
    glm::vec2 Uv;
    glm::vec4 Color;
};

static_assert(sizeof(PassthroughVertex) == 32);

PipelineDescription GetPassthroughPipeline();

} // namespace panlid2
