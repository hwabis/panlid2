#pragma once

#include "panlid2/allocation/ResourceKeys.hh"

namespace panlid2 {

class IAudioStore;

class Sample {
  public:
    Sample() = default;
    Sample(SampleKey key, AudioGroupKey group, IAudioStore* store)
        : key_(key), group_(group), store_(store) {}

    // Silence if calling with Key 0
    // Volume 0 to 1
    void Play(float volume = 1.0F) const;

  private:
    SampleKey key_;
    AudioGroupKey group_;
    IAudioStore* store_ = nullptr;
};

} // namespace panlid2
