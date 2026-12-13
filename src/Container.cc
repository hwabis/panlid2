#include "panlid2/graphics/Container.hh"
#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include <cstddef>
#include <memory>
#include <vector>

namespace panlid2 {

bool Container::Remove(Drawable* child) {
    if (child == nullptr || child->parent_ != this || child->isPendingRemoval_) {
        return false;
    }

    child->isPendingRemoval_ = true;
    hasPendingRemovals_ = true;

    return true;
}

void Container::Clear() {
    hasPendingRemovals_ = true;

    for (auto& child : children_) {
        child->isPendingRemoval_ = true;
    }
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
