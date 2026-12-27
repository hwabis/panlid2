#pragma once

#include "panlid2/audio/AudioGroupKey.hh"
#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include "panlid2/audio/SampleKey.hh"
#include <memory>
#include <string>

namespace panlid2 {

class IAudioStore {
  public:
    virtual ~IAudioStore() = default;

    [[nodiscard]] virtual AudioGroupKey CreateGroup(AudioGroupKey parent = {}) = 0;
    // Group 0 is default (master). Volume 0 to 1
    virtual void SetGroupVolume(AudioGroupKey group, float volume) = 0;

    [[nodiscard]] virtual Sample GetSample(std::string path, AudioGroupKey group = {}) = 0;
    // Use Sample::Play instead of this
    virtual void PlaySample(SampleKey key, AudioGroupKey group, float volume) = 0;

    [[nodiscard]] virtual std::unique_ptr<ITrack> GetTrack(std::string path,
                                                           AudioGroupKey group = {}) = 0;
};

} // namespace panlid2
