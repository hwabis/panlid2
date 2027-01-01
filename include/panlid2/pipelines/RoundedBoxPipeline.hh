#pragma once

#include "panlid2/pipelines/PipelineDescription.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct RoundedUniforms {
    glm::vec4 BorderColor{0.0F, 0.0F, 0.0F, 0.0F};
    glm::vec2 Size{};
    float CornerRadius = 0.0F;
    float BorderWidth = 0.0F;
};
static_assert(sizeof(RoundedUniforms) == 32);

PipelineDescription GetRoundedBoxPipeline();

} // namespace panlid2
