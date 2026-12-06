#pragma once

#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

class IAdjustableClock : public IClock {
  public:
    virtual void Reset() = 0;
    virtual void Resume() = 0;
    virtual void Pause() = 0;
    virtual bool Seek(std::chrono::duration<double, std::milli> position) = 0;
    virtual void SetRate(double rate) = 0;
    virtual void ResetSpeedAdjustments() = 0;
};

} // namespace panlid2
