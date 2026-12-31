#pragma once

#include "panlid2/graphics/Container.hh"
#include "panlid2/input/InputEvents.hh"
#include <functional>

namespace panlid2 {

class ClickableContainer : public Container {
  public:
    std::function<void()> Action;
    bool Enabled = true;

  protected:
    bool OnMouseDown(const MouseButtonEvent& /*e*/) override;
    bool OnClick(const ClickEvent& /*e*/) override;
};

} // namespace panlid2
