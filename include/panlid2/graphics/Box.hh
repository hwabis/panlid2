#pragma once

#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include <optional>

namespace panlid2 {

// todo actually inherits sprite
class Box : public Drawable {
  protected:
    std::optional<DrawInfo> CreateDrawInfo() override;
};

} // namespace panlid2
