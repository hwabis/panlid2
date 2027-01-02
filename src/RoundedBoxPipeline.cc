#include "panlid2/pipelines/RoundedBoxPipeline.hh"
#include "RoundedBox.spv.h"
#include "panlid2/pipelines/PipelineDescription.hh"

namespace panlid2 {

PipelineDescription GetRoundedBoxPipeline() {
    return {
        .Name = "RoundedBox",
        .FragShaderBytecode = RoundedBox_spv,
        .UsesFragTexture = true,
        .UsesFragUniforms = true,
    };
}

} // namespace panlid2
