#include "panlid2/graphics/drawables/ClickableContainer.hh"
#include "panlid2/input/InputEvents.hh"

namespace panlid2 {

bool ClickableContainer::OnClick(const ClickEvent& /*e*/) {
    if (!Enabled) {
        return false;
    }

    if (Action) {
        Action();
    }

    return true;
}

} // namespace panlid2
