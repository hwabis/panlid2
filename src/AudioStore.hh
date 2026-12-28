#pragma once

#include "panlid2/allocation/ResourceKeys.hh"
#include "panlid2/audio/IAudioStore.hh"
#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include <cstddef>
#include <memory>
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

    [[nodiscard]] AudioGroupKey CreateGroup(AudioGroupKey parent = {}) override;
    void SetGroupVolume(AudioGroupKey group, float volume) override;

    [[nodiscard]] Sample GetSample(std::string path, AudioGroupKey group = {}) override;
    void PlaySample(SampleKey key, float volume) override;

    [[nodiscard]] std::unique_ptr<ITrack> GetTrack(std::string path,
                                                   AudioGroupKey group = {}) override;

    // Gets the number of voices so far for this file + group (the most overlapping plays seen)
    [[nodiscard]] size_t GetVoiceCount(const std::string& path, AudioGroupKey group = {}) const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace panlid2
