#pragma once

#include <cstddef>
#include <cstdint>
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
    std::string SpvVertFragPath;
    std::string VertFuncName = "VertMain";
    std::string FragFuncName = "FragMain";
    size_t SizeofVertex;
    // todo is VertexDescription needed here?
    // todo figure out SDL_GPU_VERTEXINPUTRATE_INSTANCE
    std::vector<VertexAttribute> VertexAttributes;
    std::vector<uint32_t> SizeofVertUniforms;
    std::vector<uint32_t> SizeofFragUniforms;
};

} // namespace panlid2
