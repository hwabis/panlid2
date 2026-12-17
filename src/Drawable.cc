#include "panlid2/graphics/Drawable.hh"
#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include <array>
#include <cstdlib>
#include <glm/gtx/matrix_transform_2d.hpp>
#include <glm/matrix.hpp>
#include <optional>
#include <stdexcept>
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
        parent_ != nullptr ? parent_->GetDrawSize() * GetAnchorFactor(Anchor) : glm::vec2{0.0F};
    mat = glm::translate(mat, Position + anchorOffset);
    mat = glm::rotate(mat, Rotation.Radians);
    glm::mat3 shear{1.0F};
    shear[1][0] = Shear.x;
    shear[0][1] = Shear.y;
    mat *= shear;
    mat = glm::scale(mat, Scale);
    mat = glm::translate(mat, -GetDrawSize() * GetAnchorFactor(Origin));

    return mat;
}

glm::mat3 Drawable::GetWorldMatrix() const {
    // todo calculate only on invalidation
    return parent_ != nullptr ? parent_->GetWorldMatrix() * GetLocalMatrix() : GetLocalMatrix();
}

std::array<glm::vec2, 4> Drawable::GetScreenSpaceDrawQuad() const {
    const glm::mat3 worldMat = GetWorldMatrix();
    const glm::vec2 drawSize = GetDrawSize();

    return {
        worldMat * glm::vec3{0.0F, 0.0F, 1.0F},
        worldMat * glm::vec3{drawSize.x, 0.0F, 1.0F},
        worldMat * glm::vec3{drawSize.x, drawSize.y, 1.0F},
        worldMat * glm::vec3{0.0F, drawSize.y, 1.0F},
    };
}

bool Drawable::Contains(glm::vec2 screenPos) const {
    const auto local = ToLocalSpace(screenPos);
    const glm::vec2 drawSize = GetDrawSize();

    return local.has_value() && local->x >= 0.0F && local->x < drawSize.x && local->y >= 0.0F &&
           local->y < drawSize.y;
}

glm::vec2 Drawable::GetDrawSize() const {
    // todo this check should happen immediately when we set axes to auto
    if (XSizing == SizingMode::Auto || YSizing == SizingMode::Auto) {
        throw std::runtime_error("Axes cannot be Auto in a Drawable without children");
    }

    return GetBaseDrawSize();
}

glm::vec2 Drawable::GetBaseDrawSize() const {
    const bool needsParent = XSizing == SizingMode::Relative || YSizing == SizingMode::Relative;

    const glm::vec2 parentSize =
        (needsParent && parent_ != nullptr) ? parent_->GetBaseDrawSize() : glm::vec2{0.0F};

    return {
        XSizing == SizingMode::Relative ? Size.x * parentSize.x : Size.x,
        YSizing == SizingMode::Relative ? Size.y * parentSize.y : Size.y,
    };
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
