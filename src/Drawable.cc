#include "panlid2/Drawable.hh"
#include <memory>

namespace panlid2 {

auto Drawable::update() -> void {
    OnUpdate();

    for (auto& child : children_) {
        child->update();
    }
}

} // namespace panlid2
