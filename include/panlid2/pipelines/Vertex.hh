#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

enum class VertexFormat : uint8_t {
    Float,
    Float2,
    Float3,
    Float4,
};

struct VertexAttribute {
    uint32_t Location;
    VertexFormat Format;
    size_t Offset;
};

struct Vertex {
    glm::vec2 Position;
    glm::vec2 Uv;
    glm::vec4 Color;

    static constexpr std::array<VertexAttribute, 3> GetAttributes() {
        return {{
            {.Location = 0, .Format = VertexFormat::Float2, .Offset = offsetof(Vertex, Position)},
            {.Location = 1, .Format = VertexFormat::Float2, .Offset = offsetof(Vertex, Uv)},
            {.Location = 2, .Format = VertexFormat::Float4, .Offset = offsetof(Vertex, Color)},
        }};
    }
};

} // namespace panlid2
