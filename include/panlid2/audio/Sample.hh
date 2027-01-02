#pragma once

#include "panlid2/resources/ResourceKeys.hh"
#include <optional>

namespace panlid2 {

class IAudioStore;

class Sample {
  public:
    Sample() = default;
    Sample(std::optional<SampleKey> key, IAudioStore* store) : key_(key), store_(store) {}

    // No-op if sample failed to load (std::nullopt)
    // Volume 0 to 1
    void Play(float volume = 1.0F) const;

  private:
    std::optional<SampleKey> key_;
    IAudioStore* store_ = nullptr;
};

} // namespace panlid2
