#pragma once

#include "panlid2/textures/Texture.hh"
#include <glm/vec2.hpp>

namespace panlid2 {

struct Glyph {
    Texture Tex{};
    glm::vec2 Offset{}; // top-left relative to 0,0 baseline
    float Advance{};
};

} // namespace panlid2
