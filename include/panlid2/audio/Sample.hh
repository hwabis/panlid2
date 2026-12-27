#pragma once

#include "panlid2/audio/SampleKey.hh"

namespace panlid2 {

class IAudioStore;

class Sample {
  public:
    Sample() = default;
    Sample(SampleKey key, IAudioStore* store) : key_(key), store_(store) {}

    // Silence if calling with Key 0
    void Play(float volume = 1.0F) const;

  private:
    SampleKey key_{};
    IAudioStore* store_ = nullptr;
};

} // namespace panlid2
