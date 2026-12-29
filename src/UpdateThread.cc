#include "UpdateThread.hh"
#include "TripleBuffer.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/threading/ThreadSafety.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ThrottledFrameClock.hh"
#include <exception>
#include <mutex>
#include <spdlog/spdlog.h>
#include <stop_token>
#include <thread>
#include <vector>

namespace panlid2 {

UpdateThread::UpdateThread(ThreadingMode mode, TripleBuffer<std::vector<DrawInfo>>& drawBuf,
                           Container& game, IFrameBasedClock& clock, ThrottledFrameClock* throttled)
    : mode_(mode), drawBuf_(&drawBuf), game_(&game), clock_(&clock), throttled_(throttled) {
    SetThreadingMode(mode);
}

void UpdateThread::Tick() {
    if (mode_ == ThreadingMode::SingleThreaded) {
        tick();
    }
}

const std::vector<DrawInfo>& UpdateThread::ReadFrame() {
    {
        std::scoped_lock lock{exceptionMutex_};

        if (threadException_ != nullptr) {
            std::rethrow_exception(threadException_);
        }
    }

    if (const auto* fresh = drawBuf_->Read(); fresh != nullptr) {
        prevFrame_ = fresh;
    }

    return prevFrame_ != nullptr ? *prevFrame_ : empty_;
}

void UpdateThread::SetThreadingMode(ThreadingMode mode) {
    if (mode == ThreadingMode::MultiThreaded) {
        if (throttled_ != nullptr) {
            throttled_->Throttling = true;
        }

        if (!thread_.joinable()) {
            startThread();
        }
    } else {
        thread_ = {};

        if (throttled_ != nullptr) {
            throttled_->Throttling = false;
        }
    }

    mode_ = mode;
}

void UpdateThread::ToggleThreadingMode() {
    SetThreadingMode(mode_ == ThreadingMode::SingleThreaded ? ThreadingMode::MultiThreaded
                                                            : ThreadingMode::SingleThreaded);
}

void UpdateThread::tick() {
    UpdateThreadScope scope;
    clock_->ProcessFrame();
    game_->updateTree();
    auto& info = drawBuf_->GetForWrite();
    info.clear();
    game_->drawTree(info, glm::mat3{1.0F}, glm::vec2{0.0F});
    drawBuf_->Publish();
}

void UpdateThread::startThread() {
    thread_ = std::jthread([this](const std::stop_token& st) {
        try {
            while (!st.stop_requested()) {
                tick();
            }
        } catch (...) {
            std::scoped_lock lock{exceptionMutex_};
            threadException_ = std::current_exception();
        }
    });
}

} // namespace panlid2
