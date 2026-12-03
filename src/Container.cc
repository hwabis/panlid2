#include "panlid2/Container.hh"
#include "panlid2/DrawInfo.hh"
#include "panlid2/Drawable.hh"
#include <vector>

namespace panlid2 {

void Container::loadTree() {
    Drawable::loadTree();

    for (auto& child : children_) {
        child->loadTree();
    }
}

void Container::updateTree() {
    Drawable::updateTree();

    for (auto& child : children_) {
        child->updateTree();
    }
}

std::vector<DrawInfo> Container::drawTree() {
    auto ret = Drawable::drawTree();

    for (auto& child : children_) {
        auto res = child->drawTree();
        ret.append_range(res);
    }

    return ret;
}

} // namespace panlid2
