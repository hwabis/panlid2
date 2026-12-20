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

class DrawSizePreservingFillContainer : public Container {
  public:
    glm::vec2 TargetDrawSize{1280, 720};
    DrawSizePreservationStrategy Strategy = DrawSizePreservationStrategy::Minimum;

  protected:
    void Update() override;
};

} // namespace panlid2
