#pragma once

#include "panlid2/pipelines/PipelineDescription.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2::pipelines {

struct PassthroughVertex {
    glm::vec2 Position;
    glm::vec4 Color;
};

PipelineDescription GetPassthroughPipeline();

} // namespace panlid2::pipelines
