#pragma once

#include "SoundHandle.hh"
#include "panlid2/audio/ITrack.hh"
#include <chrono>
#include <memory>
#include <ratio>

namespace panlid2 {

class Track : public ITrack {
  public:
    explicit Track(std::unique_ptr<SoundHandle> handle);

    void Reset() override;
    void Resume() override;
    void Pause() override;
    bool Seek(std::chrono::duration<double, std::milli> position) override;
    void SetRate(double rate) override;
    void ResetSpeedAdjustments() override;

    [[nodiscard]] std::chrono::duration<double, std::milli> GetTime() const override;
    [[nodiscard]] double GetRate() const override;
    [[nodiscard]] bool IsRunning() const override;

    void SetVolume(float volume) override;
    void SetLooping(bool looping) override;

  private:
    std::unique_ptr<SoundHandle> handle_;
    double rate_ = 1.0;
    ma_uint32 sampleRate_ = 0;
};

} // namespace panlid2
