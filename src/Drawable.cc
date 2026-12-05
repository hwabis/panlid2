#include "panlid2/Drawable.hh"
#include "panlid2/Anchor.hh"
#include "panlid2/Container.hh"
#include "panlid2/DrawInfo.hh"
#include <vector>

namespace panlid2 {

/// @param localPos Top left corner, regardless of Origin
[[nodiscard]] glm::vec2 Drawable::ToScreenSpace(glm::vec2 localPos) const {
    glm::vec2 inParent = Position + localPos - (Size * GetAnchorFactor(Origin));

    if (parent_ != nullptr) {
        inParent += parent_->Size * GetAnchorFactor(Anchor);
        return parent_->ToScreenSpace(inParent);
    }

    return inParent;
}

[[nodiscard]] glm::vec2 Drawable::ToLocalSpace(glm::vec2 screenPos) const {
    return screenPos - ToScreenSpace({0.0F, 0.0F});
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
