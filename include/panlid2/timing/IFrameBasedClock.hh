
#pragma once

#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

class IFrameBasedClock : public IClock {
  public:
    [[nodiscard]] virtual std::chrono::duration<double, std::milli> GetDeltaTime() const = 0;
    [[nodiscard]] virtual double GetFramesPerSecond() const = 0;
    virtual void ProcessFrame() = 0;
};

} // namespace panlid2
