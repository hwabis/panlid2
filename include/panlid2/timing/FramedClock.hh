#pragma once

#include "panlid2/timing/IClock.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

class FramedClock : public IFrameBasedClock {
  public:
    explicit FramedClock(IClock* source);

    void ChangeSource(IClock* source);

    [[nodiscard]] std::chrono::duration<double, std::milli> GetTime() const override;
    [[nodiscard]] double GetRate() const override;
    [[nodiscard]] bool IsRunning() const override;

    [[nodiscard]] std::chrono::duration<double, std::milli> GetDeltaTime() const override;
    [[nodiscard]] double GetFramesPerSecond() const override;
    void ProcessFrame() override;

  protected:
    void SampleSource() { currentTime_ = source_->GetTime(); }

  private:
    IClock* source_ = nullptr;
    std::chrono::duration<double, std::milli> currentTime_{};
    std::chrono::duration<double, std::milli> lastTime_{};

    double fps_{};
    std::chrono::steady_clock::time_point lastFpsTime_{};
    std::chrono::duration<double, std::milli> fpsElapsed_{};
    int fpsFrames_{};
};

} // namespace panlid2
