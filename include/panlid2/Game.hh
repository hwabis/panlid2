#pragma once

#include "panlid2/Drawable.hh"

namespace panlid2 {

class Game : public Drawable {
  public:
    void Update() { update(); }

  protected:
    void OnUpdate() override;
};

} // namespace panlid2
