#pragma once

#include "panlid2/PipelineDescription.hh"
#include <cstddef>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2::pipelines {

// todo oop-ify all this?

struct PassthroughVertex {
    glm::vec2 TopLeft;
    glm::vec4 ColorRgba;
};

struct PassthroughUniform {
    glm::vec2 WindowSize;
};

PipelineDescription GetPassthroughPipeline() {
    return {.SpvVertFragPath = "./Passthrough.spv",
            .SizeofVertex = sizeof(PassthroughVertex),
            .VertexAttributes =
                {
                    {.Location = 0,
                     .Format = VertexFormat::Float2,
                     .Offset = offsetof(PassthroughVertex, TopLeft)},
                    {.Location = 1,
                     .Format = VertexFormat::Float4,
                     .Offset = offsetof(PassthroughVertex, ColorRgba)},
                },
            .SizeofVertUniforms = {sizeof(PassthroughUniform)}};
}

} // namespace panlid2::pipelines
