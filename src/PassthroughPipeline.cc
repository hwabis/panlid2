#include "panlid2/pipelines/PassthroughPipeline.hh"
#include "Passthrough.spv.h"
#include "panlid2/pipelines/PipelineDescription.hh"
#include <cstddef>

namespace panlid2 {

PipelineDescription GetPassthroughPipeline() {
    return {
        .ShaderBytecode = Passthrough_spv,
        .SizeofVertex = sizeof(PassthroughVertex),
        .VertexAttributes =
            {
                {.Location = 0,
                 .Format = VertexFormat::Float2,
                 .Offset = offsetof(PassthroughVertex, Position)},
                {.Location = 1,
                 .Format = VertexFormat::Float2,
                 .Offset = offsetof(PassthroughVertex, Uv)},
                {.Location = 2,
                 .Format = VertexFormat::Float4,
                 .Offset = offsetof(PassthroughVertex, Color)},
            },
    };
}

} // namespace panlid2
