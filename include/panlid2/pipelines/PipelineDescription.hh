#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace panlid2 {

enum class VertexFormat : uint8_t {
    Float,
    Float2,
    Float3,
    Float4,
};

struct VertexAttribute {
    int Location;
    VertexFormat Format;
    size_t Offset;
};

struct PipelineDescription {
    // Pipelines with the same name are cached to the same key
    std::string Name;
    std::span<const uint8_t> ShaderBytecode;
    std::string VertFuncName = "VertMain";
    std::string FragFuncName = "FragMain";
    size_t SizeofVertex;
    // todo figure out SDL_GPU_VERTEXINPUTRATE_INSTANCE
    std::vector<VertexAttribute> VertexAttributes;
};

} // namespace panlid2
