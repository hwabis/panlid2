#pragma once

#include <array>
#include <glm/mat3x3.hpp>
#include <glm/vec2.hpp>

namespace panlid2 {

[[nodiscard]] inline std::array<glm::vec2, 4> ComputeScreenSpaceDrawQuad(const glm::mat3& world,
                                                                         glm::vec2 drawSize) {
    return {
        glm::vec2{world * glm::vec3{0.0F, 0.0F, 1.0F}},
        glm::vec2{world * glm::vec3{drawSize.x, 0.0F, 1.0F}},
        glm::vec2{world * glm::vec3{drawSize.x, drawSize.y, 1.0F}},
        glm::vec2{world * glm::vec3{0.0F, drawSize.y, 1.0F}},
    };
}

} // namespace panlid2
