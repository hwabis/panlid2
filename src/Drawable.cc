#include "panlid2/Drawable.hh"
#include "panlid2/DrawInfo.hh"
#include <vector>

namespace panlid2 {

Drawable::Drawable() {
    // todo onload somewhere async
    OnLoad();
}

void Drawable::Update() {
    OnUpdate();

    for (auto& child : children_) {
        child->Update();
    }
}

std::vector<DrawInfo> Drawable::Draw() {
    std::vector<DrawInfo> ret;

    for (auto& child : children_) {
        auto res = child->OnDraw();
        if (res) {
            ret.push_back(*res);
        }
    }

    auto res = OnDraw();
    if (res) {
        ret.push_back(*res);
    }

    return ret;
}

} // namespace panlid2
