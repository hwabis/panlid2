#pragma once

#include "panlid2/timing/IAdjustableClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

class StopwatchClock : public IAdjustableClock {
  public:
    explicit StopwatchClock(bool start = false);

    [[nodiscard]] std::chrono::duration<double, std::milli> GetTime() const override;
    [[nodiscard]] double GetRate() const override;
    [[nodiscard]] bool IsRunning() const override;

    void Reset() override;
    void Resume() override;
    void Pause() override;
    bool Seek(std::chrono::duration<double, std::milli> position) override;
    void SetRate(double rate) override;
    void ResetSpeedAdjustments() override;

  private:
    std::chrono::steady_clock::time_point lastResumedAt_{};
    std::chrono::duration<double, std::milli> banked_{};
    double rate_ = 1.0;
    bool isRunning_ = false;
};

} // namespace panlid2
