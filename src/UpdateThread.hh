#pragma once

#include "TripleBuffer.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ThrottledFrameClock.hh"
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

namespace panlid2 {

class UpdateThread {
  public:
    UpdateThread(ThreadingMode mode, TripleBuffer<std::vector<DrawInfo>>& drawBuf, Container& game,
                 IFrameBasedClock& clock, ThrottledFrameClock* throttled = nullptr);

    // If called from outside in multithreaded mode, this is a no-op
    void Tick();
    [[nodiscard]] const std::vector<DrawInfo>& ReadFrame();

    [[nodiscard]] ThreadingMode GetThreadingMode() const { return mode_; }
    void SetThreadingMode(ThreadingMode mode);
    void ToggleThreadingMode();

  private:
    void tick();
    void startThread();

    ThreadingMode mode_;

    TripleBuffer<std::vector<DrawInfo>>* drawBuf_;
    const std::vector<DrawInfo>* prevFrame_ = nullptr;
    const std::vector<DrawInfo> empty_;

    Container* game_;
    IFrameBasedClock* clock_;
    ThrottledFrameClock* throttled_;

    std::mutex exceptionMutex_;
    std::exception_ptr threadException_;

    std::jthread thread_; // needs to stay the last declared member for raii
};

} // namespace panlid2
