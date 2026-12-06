#include "panlid2/timing/StopwatchClock.hh"
#include <chrono>
#include <ratio>

namespace panlid2 {

using Clock = std::chrono::steady_clock;

StopwatchClock::StopwatchClock(bool start) {
    if (start) {
        Resume();
    }
}

std::chrono::duration<double, std::milli> StopwatchClock::GetTime() const {
    if (!isRunning_) {
        return banked_;
    }

    return banked_ + (Clock::now() - lastResumedAt_) * rate_;
}

double StopwatchClock::GetRate() const { return rate_; }

bool StopwatchClock::IsRunning() const { return isRunning_; }

void StopwatchClock::Reset() {
    banked_ = {};
    lastResumedAt_ = Clock::now();
    isRunning_ = false;
}

void StopwatchClock::Resume() {
    if (isRunning_) {
        return;
    }

    lastResumedAt_ = Clock::now();
    isRunning_ = true;
}

void StopwatchClock::Pause() {
    if (!isRunning_) {
        return;
    }

    banked_ += (Clock::now() - lastResumedAt_) * rate_;
    isRunning_ = false;
}

bool StopwatchClock::Seek(std::chrono::duration<double, std::milli> position) {
    banked_ = position;
    lastResumedAt_ = Clock::now();
    return true;
}

void StopwatchClock::SetRate(double rate) {
    if (rate_ == rate) {
        return;
    }

    const auto now = Clock::now();

    if (isRunning_) {
        banked_ += (now - lastResumedAt_) * rate_;
        lastResumedAt_ = now;
    }

    rate_ = rate;
}

void StopwatchClock::ResetSpeedAdjustments() { SetRate(1); }

} // namespace panlid2
