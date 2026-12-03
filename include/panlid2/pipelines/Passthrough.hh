#pragma once

#include "panlid2/PipelineDescription.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2::pipelines {

struct PassthroughVertex {
    glm::vec2 TopLeft;
    glm::vec4 ColorRgba;
};

PipelineDescription GetPassthroughPipeline();

} // namespace panlid2::pipelines
