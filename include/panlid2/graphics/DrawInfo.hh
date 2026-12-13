#pragma once

#include "panlid2/pipelines/PipelineKey.hh"
#include "panlid2/textures/TextureKey.hh"
#include <array>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2 {

struct DrawInfo {
    // Vertices starting from top-left going clockwise
    std::array<glm::vec2, 4> Quad{};
    std::array<glm::vec2, 4> Uv{
        glm::vec2{0.0F, 0.0F},
        glm::vec2{1.0F, 0.0F},
        glm::vec2{1.0F, 1.0F},
        glm::vec2{0.0F, 1.0F},
    };
    glm::vec4 Color{1.0F, 1.0F, 1.0F, 1.0F};
    PipelineKey PipeKey{};
    TextureKey TexKey{};
};

} // namespace panlid2
