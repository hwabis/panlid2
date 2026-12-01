#include "panlid2/Drawable.hh"
#include "panlid2/DrawInfo.hh"
#include <vector>

namespace panlid2 {

void Drawable::load() {
    OnLoad();

    for (auto& child : children_) {
        child->load();
    }
}

void Drawable::update() {
    OnUpdate();

    for (auto& child : children_) {
        child->update();
    }
}

std::vector<DrawInfo> Drawable::draw() {
    std::vector<DrawInfo> ret;

    auto res = OnDraw();
    if (res) {
        ret.push_back(*res);
    }

    for (auto& child : children_) {
        auto res = child->draw();
        ret.append_range(res);
    }

    return ret;
}

} // namespace panlid2
