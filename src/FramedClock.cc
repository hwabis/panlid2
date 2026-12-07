#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <print>
#include <ratio>
#include <stdexcept>

namespace panlid2 {

using Clock = std::chrono::steady_clock;

FramedClock::FramedClock(IClock* source) : source_(source) {
    if (source == nullptr) {
        std::println(stderr, "FramedClock source cannot be nullptr");
        throw std::runtime_error("");
    }

    ChangeSource(source);
}

void FramedClock::ChangeSource(IClock* source) {
    source_ = source;
    lastFpsTime_ = Clock::now();
    currentTime_ = lastTime_ = source_->GetTime();
}

std::chrono::duration<double, std::milli> FramedClock::GetTime() const { return currentTime_; }

double FramedClock::GetRate() const { return source_->GetRate(); }

bool FramedClock::IsRunning() const { return source_->IsRunning(); }

std::chrono::duration<double, std::milli> FramedClock::GetDeltaTime() const {
    return currentTime_ - lastTime_;
}

double FramedClock::GetFramesPerSecond() const { return fps_; }

void FramedClock::ProcessFrame() {
    lastTime_ = currentTime_;

    if (source_ != nullptr) {
        currentTime_ = source_->GetTime();
    }

    const auto now = Clock::now();
    fpsElapsed_ += now - lastFpsTime_;
    lastFpsTime_ = now;
    fpsFrames_++;

    using namespace std::chrono_literals;
    if (fpsElapsed_ >= 250ms) {
        const double seconds = std::chrono::duration<double>(fpsElapsed_).count();
        fps_ = std::ceil(fpsFrames_ / seconds);

        fpsElapsed_ = {};
        fpsFrames_ = 0;
    }
}

} // namespace panlid2
