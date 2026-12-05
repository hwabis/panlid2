#include "panlid2/Drawable.hh"
#include "panlid2/Anchor.hh"
#include "panlid2/Container.hh"
#include "panlid2/DrawInfo.hh"
#include <array>
#include <glm/gtx/matrix_transform_2d.hpp>
#include <glm/matrix.hpp>
#include <vector>

namespace panlid2 {

/// @param localPos Top left corner, regardless of Origin
[[nodiscard]] glm::vec2 Drawable::ToScreenSpace(glm::vec2 localPos) const {
    glm::vec2 inParent = GetLocalMatrix() * glm::vec3{localPos, 1.0F};

    if (parent_ != nullptr) {
        return parent_->ToScreenSpace(inParent);
    }

    return inParent;
}

[[nodiscard]] glm::vec2 Drawable::ToLocalSpace(glm::vec2 screenPos) const {
    glm::vec2 inParent = parent_ != nullptr ? parent_->ToLocalSpace(screenPos) : screenPos;
    // todo GetLocalMatrix return optional, check nullopt here
    return glm::inverse(GetLocalMatrix()) * glm::vec3{inParent, 1.0F};
}

[[nodiscard]] glm::mat3 Drawable::GetLocalMatrix() const {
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

std::array<glm::vec2, 4> Drawable::GetScreenSpaceDrawQuad() const {
    return {
        ToScreenSpace({0.0F, 0.0F}),
        ToScreenSpace({Size.x, 0.0F}),
        ToScreenSpace(Size),
        ToScreenSpace({0.0F, Size.y}),
    };
}

void Drawable::Destroy() {
    if (parent_ != nullptr) {
        parent_->Remove(this);
    }
}

void Drawable::loadTree() {
    if (!isLoaded_) {
        Load();
        isLoaded_ = true;
    }
}

void Drawable::updateTree() { Update(); }

std::vector<DrawInfo> Drawable::drawTree() {
    auto ret = CreateDrawInfo();

    if (ret) {
        return {*ret};
    }

    return {};
}

} // namespace panlid2
