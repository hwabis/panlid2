#include "panlid2/graphics/Drawable.hh"
#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include <array>
#include <cstdlib>
#include <glm/gtx/matrix_transform_2d.hpp>
#include <glm/matrix.hpp>
#include <optional>
#include <vector>

namespace panlid2 {

/// @param localPos Position relative to top left corner of Drawable
glm::vec2 Drawable::ToScreenSpace(glm::vec2 localPos) const {
    return GetWorldMatrix() * glm::vec3{localPos, 1.0F};
}

/// @return Position relative to top left corner of Drawable
std::optional<glm::vec2> Drawable::ToLocalSpace(glm::vec2 screenPos) const {
    const glm::mat3 world = GetWorldMatrix();

    constexpr float kMinDeterminant = 1e-12F;
    if (!(std::abs(glm::determinant(world)) > kMinDeterminant)) {
        return std::nullopt;
    }

    return glm::inverse(world) * glm::vec3{screenPos, 1.0F};
}

glm::mat3 Drawable::GetLocalMatrix() const {
    // todo calculate only on invalidation
    glm::mat3 mat{1.0F};

    glm::vec2 anchorOffset =
        parent_ != nullptr ? parent_->Size * GetAnchorFactor(Anchor) : glm::vec2{0.0F};
    mat = glm::translate(mat, Position + anchorOffset);
    mat = glm::rotate(mat, Rotation.Radians);
    glm::mat3 shear{1.0F};
    shear[1][0] = Shear.x;
    shear[0][1] = Shear.y;
    mat *= shear;
    mat = glm::scale(mat, Scale);
    mat = glm::translate(mat, -Size * GetAnchorFactor(Origin));

    return mat;
}

glm::mat3 Drawable::GetWorldMatrix() const {
    // todo calculate only on invalidation
    return parent_ != nullptr ? parent_->GetWorldMatrix() * GetLocalMatrix() : GetLocalMatrix();
}

std::array<glm::vec2, 4> Drawable::GetScreenSpaceDrawQuad() const {
    glm::mat3 worldMat = GetWorldMatrix();

    return {
        worldMat * glm::vec3{0.0F, 0.0F, 1.0F},
        worldMat * glm::vec3{Size.x, 0.0F, 1.0F},
        worldMat * glm::vec3{Size.x, Size.y, 1.0F},
        worldMat * glm::vec3{0.0F, Size.y, 1.0F},
    };
}

bool Drawable::Contains(glm::vec2 screenPos) const {
    auto local = ToLocalSpace(screenPos);
    return local.has_value() && local->x >= 0 && local->x < Size.x && local->y >= 0 &&
           local->y < Size.y;
}

IFrameBasedClock* Drawable::GetClock() const {
    if (clock_ != nullptr) {
        return clock_.get();
    }

    if (parent_ != nullptr) {
        return parent_->GetClock();
    }

    return nullptr;
}

void Drawable::Destroy() {
    if (parent_ != nullptr) {
        parent_->Remove(*this);
    }
}

void Drawable::loadTree(const DependencyContainer& deps) {
    if (!isLoaded_) {
        Load(deps);
        isLoaded_ = true;
    }
}

void Drawable::updateTree() { Update(); }

void Drawable::drawTree(std::vector<DrawInfo>& total) {
    auto info = CreateDrawInfo();

    if (info) {
        total.push_back(*info);
    }
}

} // namespace panlid2
