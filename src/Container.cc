#include "panlid2/graphics/Container.hh"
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

void Container::loadTree() {
    Drawable::loadTree();

    // Don't use range-based loop in case children_.push_back occurs during update
    // NOLINTNEXTLINE(modernize-loop-convert)
    for (size_t i = 0; i < children_.size(); ++i) {
        if (children_[i]->isPendingRemoval_) {
            continue;
        }

        children_[i]->loadTree();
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

std::vector<DrawInfo> Container::drawTree() {
    auto ret = Drawable::drawTree();

    for (auto& child : children_) {
        if (child->isPendingRemoval_) {
            continue;
        }

        auto res = child->drawTree();
        ret.append_range(res);
    }

    return ret;
}

} // namespace panlid2
