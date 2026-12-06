#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <print>
#include <ratio>
#include <stdexcept>
#include <utility>

namespace panlid2 {

using Clock = std::chrono::steady_clock;

FramedClock::FramedClock(std::shared_ptr<IClock> source) {
    if (source == nullptr) {
        std::println(stderr, "FramedClock source cannot be nullptr");
        throw std::runtime_error("");
    }

    ChangeSource(std::move(source));
}

void FramedClock::ChangeSource(std::shared_ptr<IClock> source) {
    source_ = std::move(source);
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

    if (source_) {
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
