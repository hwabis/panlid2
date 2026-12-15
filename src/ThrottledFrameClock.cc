#include "panlid2/timing/ThrottledFrameClock.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IClock.hh"
#include <algorithm>
#include <cstdio>
#include <print>
#include <stdexcept>
#include <thread>

namespace panlid2 {

ThrottledFrameClock::ThrottledFrameClock(IClock* source, double maxUpdateHz) : FramedClock(source) {
    SetMaxUpdateHz(maxUpdateHz);
}

double ThrottledFrameClock::GetMaxUpdateHz() const { return maxUpdateHz_; }

void ThrottledFrameClock::SetMaxUpdateHz(double hz) {
    if (hz < 0.0) {
        std::println(stderr, "Throttled clock hz cannot be negative");
        throw std::runtime_error("");
    }

    maxUpdateHz_ = hz;
}

ThrottledFrameClock::Millis ThrottledFrameClock::GetTimeSlept() const { return timeSlept_; }

void ThrottledFrameClock::ProcessFrame() {
    FramedClock::ProcessFrame();

    if (Throttling && maxUpdateHz_ > 0.0) {
        throttle();
    } else {
        timeSlept_ = Millis::zero();
    }
}

void ThrottledFrameClock::throttle() {
    const Millis targetFrameTime{1000.0 / maxUpdateHz_};
    const Millis excessFrameTime = targetFrameTime - GetDeltaTime();
    const Millis sleepTarget = std::max(Millis::zero(), excessFrameTime + accumulatedSleepError_);

    timeSlept_ = sleep(sleepTarget);

    constexpr double kMaxCatchupFps = 30.0;
    constexpr Millis kMinSleepError{-1000.0 / kMaxCatchupFps};
    accumulatedSleepError_ =
        std::max(kMinSleepError, accumulatedSleepError_ + (excessFrameTime - timeSlept_));
}

ThrottledFrameClock::Millis ThrottledFrameClock::sleep(Millis duration) {
    if (duration <= Millis::zero()) {
        return Millis::zero();
    }

    const Millis before = GetTime();
    std::this_thread::sleep_for(duration);
    SampleSource();
    return GetTime() - before;
}

} // namespace panlid2
