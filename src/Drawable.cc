#include "panlid2/Drawable.hh"
#include "panlid2/DrawInfo.hh"
#include <vector>

namespace panlid2 {

void Drawable::LoadTree() {
    if (!isLoaded_) {
        Load();
        isLoaded_ = true;
    }
}

// todo does this even need to be its own method..
void Drawable::UpdateTree() { Update(); }

// todo same question
std::vector<DrawInfo> Drawable::DrawTree() {
    auto ret = CreateDrawInfo();

    if (ret) {
        return {*ret};
    }

    return {};
}

} // namespace panlid2
