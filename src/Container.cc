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

float Container::GetDrawSizeOnAxis(int axis) const {
    const SizingMode axisMode = axis == 0 ? XSizing : YSizing;

    if (axisMode != SizingMode::Auto) {
        return Drawable::GetDrawSizeOnAxis(axis);
    }

    float maxExtent = 0.0F;

    for (const auto& child : children_) {
        if (child->isPendingRemoval_) {
            continue;
        }

        const SizingMode childMode = axis == 0 ? child->XSizing : child->YSizing;

        // Relative children fill whatever the others make, so they don't take part
        if (childMode == SizingMode::Relative) {
            continue;
        }

        if (GetAnchorFactor(child->Anchor)[axis] != 0.0F) {
            throw std::runtime_error("Container with Auto sizing cannot have non-TopLeft-anchored "
                                     "child on the same axis");
        }

        const float scaledSize = child->GetDrawSizeOnAxis(axis) * child->Scale[axis];
        const float start =
            child->Position[axis] - GetAnchorFactor(child->Origin)[axis] * scaledSize;

        maxExtent = std::max(maxExtent, start + scaledSize);
    }

    return maxExtent;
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
        for (const auto& child : children_) {
            if (!child->isPendingRemoval_) {
                continue;
            }

            for (Container* c = this; c != nullptr; c = c->parent_) {
                c->onDescendantRemoved(*child);
            }
        }

        std::erase_if(children_, [](const auto& child) { return child->isPendingRemoval_; });
        hasPendingRemovals_ = false;
    }
}

void Container::drawTree(std::vector<DrawInfo>& total, const glm::mat3& parentWorld,
                         glm::vec2 parentDrawSize) {
    const glm::vec2 drawSize = GetDrawSize();
    const glm::mat3 world = parentWorld * getLocalMatrix(parentDrawSize, drawSize);

    if (auto info = CreateDrawInfo(world, drawSize)) {
        total.push_back(*info);
    }

    for (auto& child : children_) {
        if (!child->isPendingRemoval_) {
            child->drawTree(total, world, drawSize);
        }
    }
}

} // namespace panlid2
