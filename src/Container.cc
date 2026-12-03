#include "panlid2/Container.hh"
#include "panlid2/DrawInfo.hh"
#include "panlid2/Drawable.hh"
#include <vector>

namespace panlid2 {

void Container::LoadTree() {
    Drawable::LoadTree();

    for (auto& child : children_) {
        child->LoadTree();
    }
}

void Container::UpdateTree() {
    Drawable::UpdateTree();

    for (auto& child : children_) {
        child->UpdateTree();
    }
}

std::vector<DrawInfo> Container::DrawTree() {
    auto ret = Drawable::DrawTree();

    for (auto& child : children_) {
        auto res = child->DrawTree();
        ret.append_range(res);
    }

    return ret;
}

} // namespace panlid2
