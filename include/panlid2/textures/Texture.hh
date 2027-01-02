#pragma once

#include "panlid2/resources/ResourceKeys.hh"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <optional>

namespace panlid2 {

struct Texture {
    std::optional<TextureKey> Key;
    glm::vec4 UvRect{0.0F, 0.0F, 1.0F, 1.0F}; // u0v0, u1v1
    glm::ivec2 PixelSize{};                   // pixels in the UV
};

} // namespace panlid2
