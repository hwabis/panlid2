#pragma once

#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

class ThrottledFrameClock : public FramedClock {
  public:
    using Millis = std::chrono::duration<double, std::milli>;

    bool Throttling = true;

    explicit ThrottledFrameClock(IClock* source, double maxUpdateHz = 1000.0);

    [[nodiscard]] double GetMaxUpdateHz() const;
    void SetMaxUpdateHz(double hz);

    [[nodiscard]] Millis GetTimeSlept() const;
    void ProcessFrame() override;

  private:
    void throttle();
    Millis sleep(Millis duration);

    double maxUpdateHz_ = 1000.0;
    Millis timeSlept_{};
    Millis accumulatedSleepError_{};
};

} // namespace panlid2
