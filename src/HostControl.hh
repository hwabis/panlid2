#pragma once

#include "panlid2/IHostControl.hh"
#include <atomic>

namespace panlid2 {

class HostControl final : public IHostControl {
  public:
    void RequestQuit() override { quit_.store(true, std::memory_order_relaxed); }
    void RequestToggleThreading() override {
        toggleThreading_.store(true, std::memory_order_relaxed);
    }
    void RequestCycleFrameLimit() override {
        cycleFrameLimit_.store(true, std::memory_order_relaxed);
    }

    bool ConsumeQuit() { return quit_.exchange(false, std::memory_order_relaxed); }
    bool ConsumeToggleThreading() {
        return toggleThreading_.exchange(false, std::memory_order_relaxed);
    }
    bool ConsumeCycleFrameLimit() {
        return cycleFrameLimit_.exchange(false, std::memory_order_relaxed);
    }

  private:
    std::atomic<bool> quit_{false};
    std::atomic<bool> toggleThreading_{false};
    std::atomic<bool> cycleFrameLimit_{false};
};

} // namespace panlid2
