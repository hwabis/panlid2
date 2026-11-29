#include "panlid2/Drawable.hh"
#include "panlid2/DrawInfo.hh"
#include <vector>

namespace panlid2 {

void Drawable::Update() {
    OnUpdate();

    for (auto& child : children_) {
        child->Update();
    }
}

std::vector<DrawInfo> Drawable::Draw() {
    std::vector<DrawInfo> ret;

    auto res = OnDraw();
    if (res) {
        ret.push_back(*res);
    }

    for (auto& child : children_) {
        auto res = child->Draw();
        ret.append_range(res);
    }

    return ret;
}

void Drawable::Load() { OnLoad(); }

} // namespace panlid2
