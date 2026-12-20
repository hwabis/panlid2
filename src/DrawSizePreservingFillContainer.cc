#include "panlid2/graphics/DrawSizePreservingFillContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/SizingMode.hh"
#include <algorithm>
#include <stdexcept>

namespace panlid2 {

void DrawSizePreservingFillContainer::Update() {
    if (TargetDrawSize.x <= 0.0F || TargetDrawSize.y <= 0.0F) {
        throw std::runtime_error(
            "DrawSizePreservingFillContainer target draw size cannot be 0x0 or smaller");
    }

    if (Position != glm::vec2{0, 0} || Anchor != Anchor::TopLeft || Origin != Anchor::TopLeft ||
        XSizing != SizingMode::Absolute || YSizing != SizingMode::Absolute) {
        throw std::runtime_error(
            "DrawSizePreservingFillContainer properties cannot be modified from their defaults");
    }

    if (GetParent() == nullptr) {
        return;
    }

    const glm::vec2 parentSize = GetParent()->GetDrawSize();

    if (parentSize.x <= 0.0F || parentSize.y <= 0.0F) {
        return;
    }

    const glm::vec2 ratio = parentSize / TargetDrawSize;

    switch (Strategy) {
    case DrawSizePreservationStrategy::Minimum: {
        Scale = {std::min(ratio.x, ratio.y), std::min(ratio.x, ratio.y)};
        break;
    }
    case DrawSizePreservationStrategy::Maximum: {
        Scale = {std::max(ratio.x, ratio.y), std::max(ratio.x, ratio.y)};
        break;
    }
    case DrawSizePreservationStrategy::Average: {
        const float avg = (ratio.x + ratio.y) * 0.5F;
        Scale = {avg, avg};
        break;
    }
    case DrawSizePreservationStrategy::Separate: {
        Scale = ratio;
        break;
    }
    }

    Size = parentSize / Scale;
}

} // namespace panlid2
