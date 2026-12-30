#pragma once

#include "panlid2/graphics/Container.hh"
#include <cstdint>
#include <glm/vec2.hpp>

namespace panlid2 {

enum class DrawSizePreservationStrategy : uint8_t {
    Minimum,
    Maximum,
    Average,
    Separate,
};

// Scales and sizes this container to fill its parent while keeping at least TargetDrawSize
// units of virtual space available to children (adjusted per Strategy).
// A 0 component leaves that axis unconstrained.
// Do not modify Position, Anchor, Origin, or SizingMode on this container directly.
class DrawSizePreservingFillContainer : public Container {
  public:
    glm::vec2 TargetDrawSize{1280, 720};
    DrawSizePreservationStrategy Strategy = DrawSizePreservationStrategy::Minimum;

  protected:
    void Update() override;
};

} // namespace panlid2
