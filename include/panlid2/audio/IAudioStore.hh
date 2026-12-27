#pragma once

#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include "panlid2/audio/SampleKey.hh"
#include <memory>
#include <string>

namespace panlid2 {

class IAudioStore {
  public:
    virtual ~IAudioStore() = default;

    [[nodiscard]] virtual Sample GetSample(std::string path) = 0;
    virtual void PlaySample(SampleKey key, float volume) = 0;

    [[nodiscard]] virtual std::unique_ptr<ITrack> GetTrack(std::string path) = 0;

    virtual void SetMasterVolume(float volume) = 0;
};

} // namespace panlid2
