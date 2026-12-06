#pragma once

#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

class ManualClock : public IClock {
  public:
    [[nodiscard]] std::chrono::duration<double, std::milli> GetTime() const override {
        return time_;
    }
    void SetTime(std::chrono::duration<double, std::milli> time) { time_ = time; }

    [[nodiscard]] double GetRate() const override { return rate_; }
    void SetRate(double rate) { rate_ = rate; }

    [[nodiscard]] bool IsRunning() const override { return isRunning_; }
    void SetRunning(bool isRunning) { isRunning_ = isRunning; }

    void Advance(std::chrono::duration<double, std::milli> length) { time_ += length; }

  private:
    std::chrono::duration<double, std::milli> time_{};
    double rate_ = 1.0;
    bool isRunning_ = true;
};

} // namespace panlid2
