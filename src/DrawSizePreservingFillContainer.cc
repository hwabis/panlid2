#include "panlid2/graphics/drawables/DrawSizePreservingFillContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/SizingMode.hh"
#include <algorithm>
#include <stdexcept>

namespace panlid2 {

void DrawSizePreservingFillContainer::Update() {
    if (TargetDrawSize.x < 0.0F || TargetDrawSize.y < 0.0F ||
        (TargetDrawSize.x == 0.0F && TargetDrawSize.y == 0.0F)) {
        throw std::runtime_error(
            "DrawSizePreservingFillContainer target draw size cannot be negative or 0x0");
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

    if (TargetDrawSize.x == 0.0F) {
        const float scaleY = parentSize.y / TargetDrawSize.y;
        Scale = (Strategy == DrawSizePreservationStrategy::Separate) ? glm::vec2{1.0F, scaleY}
                                                                     : glm::vec2{scaleY, scaleY};
    } else if (TargetDrawSize.y == 0.0F) {
        const float scaleX = parentSize.x / TargetDrawSize.x;
        Scale = (Strategy == DrawSizePreservationStrategy::Separate) ? glm::vec2{scaleX, 1.0F}
                                                                     : glm::vec2{scaleX, scaleX};
    } else {
        const glm::vec2 ratio = parentSize / TargetDrawSize;

        switch (Strategy) {
        case DrawSizePreservationStrategy::Minimum: {
            const float minScale = std::min(ratio.x, ratio.y);
            Scale = {minScale, minScale};
            break;
        }
        case DrawSizePreservationStrategy::Maximum: {
            const float maxScale = std::max(ratio.x, ratio.y);
            Scale = {maxScale, maxScale};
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
    }

    Size = parentSize / Scale;
}

} // namespace panlid2
