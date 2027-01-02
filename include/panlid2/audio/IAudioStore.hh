#pragma once

#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include <memory>
#include <optional>
#include <string>

namespace panlid2 {

class IAudioStore {
  public:
    virtual ~IAudioStore() = default;

    [[nodiscard]] virtual AudioGroupKey
    CreateGroup(std::optional<AudioGroupKey> parent = std::nullopt) = 0;
    // Volume 0 to 1. Pass std::nullopt for master group
    virtual void SetGroupVolume(std::optional<AudioGroupKey> group, float volume) = 0;

    [[nodiscard]] virtual Sample GetSample(std::string path,
                                           std::optional<AudioGroupKey> group = std::nullopt) = 0;
    // Use Sample::Play instead of this
    virtual void PlaySample(SampleKey key, float volume) = 0;

    [[nodiscard]] virtual std::unique_ptr<ITrack>
    GetTrack(std::string path, std::optional<AudioGroupKey> group = std::nullopt) = 0;
};

} // namespace panlid2
