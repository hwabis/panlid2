#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace panlid2 {

struct PipelineDescription {
    // Pipelines with the same name are cached to the same key
    std::string Name;
    // .spv bytes containing both vertex and fragment shaders
    std::span<const uint8_t> ShaderBytecode;
    std::string VertFuncName = "VertMain";
    std::string FragFuncName = "FragMain";
    uint32_t NumFragSamplers = 1;
    uint32_t NumFragUniformBuffers = 0;
};

} // namespace panlid2
