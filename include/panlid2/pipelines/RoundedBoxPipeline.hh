#pragma once

#include "panlid2/pipelines/PipelineDescription.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

// Needs to stay in sync w/ slang version of this struct
struct RoundedUniforms {
    glm::vec4 BorderColor;
    glm::vec2 UvOrigin; // UV of the top-left vertex
    glm::vec2 UvExtent; // UV of the bottom-right vertex - UvOrigin
    glm::vec2 Size;
    float CornerRadius;
    float BorderWidth;
};

PipelineDescription GetRoundedBoxPipeline();

} // namespace panlid2
