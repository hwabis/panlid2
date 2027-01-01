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
    // When true, the fragment shader samples DrawInfo::TexKey at [[vk::binding(0, 2)]]
    bool UsesFragTexture = true;
    // When true, the fragment shader reads DrawInfo::FragUniforms at [[vk::binding(0, 3)]]
    bool UsesFragUniforms = false;
};

} // namespace panlid2
