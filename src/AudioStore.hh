#pragma once

#include "panlid2/audio/IAudioStore.hh"
#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace panlid2 {

class AudioStore : public IAudioStore {
  public:
    explicit AudioStore(bool silent = false);
    ~AudioStore() override;

    AudioStore(const AudioStore&) = delete;
    AudioStore& operator=(const AudioStore&) = delete;
    AudioStore(AudioStore&&) = delete;
    AudioStore& operator=(AudioStore&&) = delete;

    [[nodiscard]] AudioGroupKey
    CreateGroup(std::optional<AudioGroupKey> parent = std::nullopt) override;
    void SetGroupVolume(std::optional<AudioGroupKey> group, float volume) override;

    [[nodiscard]] Sample GetSample(std::string path,
                                   std::optional<AudioGroupKey> group = std::nullopt) override;
    void PlaySample(SampleKey key, float volume) override;

    [[nodiscard]] std::unique_ptr<ITrack>
    GetTrack(std::string path, std::optional<AudioGroupKey> group = std::nullopt) override;

    // Gets the number of voices so far for this file + group (the most overlapping plays seen)
    [[nodiscard]] size_t GetVoiceCount(const std::string& path,
                                       std::optional<AudioGroupKey> group = std::nullopt) const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace panlid2
