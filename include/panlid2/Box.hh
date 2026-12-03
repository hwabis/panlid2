#pragma once

#include "panlid2/DrawInfo.hh"
#include "panlid2/Drawable.hh"
#include <optional>

namespace panlid2 {

// todo actually inherits sprite
class Box : public Drawable {
  protected:
    std::optional<DrawInfo> CreateDrawInfo() override;
};

} // namespace panlid2
