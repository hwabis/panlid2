#pragma once

#include "panlid2/timing/IAdjustableClock.hh"

namespace panlid2 {

class ITrack : public IAdjustableClock {
  public:
    virtual void SetVolume(float volume) = 0;
    virtual void SetLooping(bool looping) = 0;
};

} // namespace panlid2
