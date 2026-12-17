#include "panlid2/graphics/Container.hh"
#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/SizingMode.hh"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

namespace panlid2 {

bool Container::Remove(Drawable& child) {
    if (child.parent_ != this || child.isPendingRemoval_) {
        return false;
    }

    child.isPendingRemoval_ = true;
    hasPendingRemovals_ = true;

    return true;
}

void Container::Clear() {
    hasPendingRemovals_ = true;

    for (auto& child : children_) {
        child->isPendingRemoval_ = true;
    }
}

glm::vec2 Container::GetDrawSize() const {
    glm::vec2 size = Drawable::GetBaseDrawSize();

    if (XSizing != SizingMode::Auto && YSizing != SizingMode::Auto) {
        return size;
    }

    glm::vec2 maxExtent{0.0F, 0.0F};

    for (const auto& child : children_) {
        if (child->isPendingRemoval_) {
            continue;
        }

        if ((XSizing == SizingMode::Auto && child->XSizing == SizingMode::Relative) ||
            (YSizing == SizingMode::Auto && (child->YSizing == SizingMode::Relative))) {
            throw std::runtime_error(
                "Container with Auto sizing cannot have Relative child on the same axis");
        }

        const glm::vec2 childAnchor = GetAnchorFactor(child->Anchor);

        if ((XSizing == SizingMode::Auto && childAnchor.x != 0.0F) ||
            (YSizing == SizingMode::Auto && childAnchor.y != 0.0F)) {
            throw std::runtime_error("Container with Auto sizing cannot have non-TopLeft-anchored "
                                     "child on the same axis");
        }

        const glm::vec2 scaled = child->GetDrawSize() * child->Scale;
        const glm::vec2 bottomRight =
            child->Position - GetAnchorFactor(child->Origin) * scaled + scaled;

        if (XSizing == SizingMode::Auto) {
            maxExtent.x = std::max(maxExtent.x, bottomRight.x);
        }

        if (YSizing == SizingMode::Auto) {
            maxExtent.y = std::max(maxExtent.y, bottomRight.y);
        }
    }

    if (XSizing == SizingMode::Auto) {
        size.x = maxExtent.x;
    }

    if (YSizing == SizingMode::Auto) {
        size.y = maxExtent.y;
    }

    return size;
}

void Container::loadTree(const DependencyContainer& deps) {
    Drawable::loadTree(deps);

    childDeps_.emplace(&deps);
    ConfigureChildDependencies(*childDeps_);

    // Don't use range-based loop in case children_.push_back occurs during update
    // NOLINTNEXTLINE(modernize-loop-convert)
    for (size_t i = 0; i < children_.size(); ++i) {
        if (children_[i]->isPendingRemoval_) {
            continue;
        }

        children_[i]->loadTree(*childDeps_);
    }
}

void Container::updateTree() {
    Drawable::updateTree();

    // Don't use range-based loop in case children_.push_back occurs during update
    // NOLINTNEXTLINE(modernize-loop-convert)
    for (size_t i = 0; i < children_.size(); ++i) {
        if (children_[i]->isPendingRemoval_) {
            continue;
        }

        children_[i]->updateTree();
    }

    if (hasPendingRemovals_) {
        std::erase_if(children_, [](const auto& child) { return child->isPendingRemoval_; });
        hasPendingRemovals_ = false;
    }
}

void Container::drawTree(std::vector<DrawInfo>& total) {
    Drawable::drawTree(total);

    for (auto& child : children_) {
        if (child->isPendingRemoval_) {
            continue;
        }

        child->drawTree(total);
    }
}

} // namespace panlid2
