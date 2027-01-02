#include "panlid2/pipelines/PassthroughPipeline.hh"
#include "Passthrough.spv.h"
#include "panlid2/pipelines/PipelineDescription.hh"

namespace panlid2 {

PipelineDescription GetPassthroughPipeline() {
    return {
        .FragShaderBytecode = Passthrough_spv,
    };
}

} // namespace panlid2
