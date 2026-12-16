#pragma once

#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/StopwatchClock.hh"
#include "panlid2/timing/ThrottledFrameClock.hh"
#include <memory>

namespace panlid2 {

class GameHost {
  public:
    explicit GameHost(GameHostConfig config);
    GameHost(GameHostConfig config, std::shared_ptr<IFrameBasedClock> customUpdateClock);

    GameHost(const GameHost&) = delete;
    GameHost& operator=(const GameHost&) = delete;
    GameHost(GameHost&&) = delete;
    GameHost& operator=(GameHost&&) = delete;

    void Run(std::unique_ptr<Container> game);

  private:
    GameHostConfig config_;
    StopwatchClock stopwatch_;

    std::shared_ptr<IFrameBasedClock> updateClock_;
    ThrottledFrameClock* throttledUpdateClock_ = nullptr; // stays nullptr if custom clock passed

    std::shared_ptr<ThrottledFrameClock> renderClock_ =
        std::make_shared<ThrottledFrameClock>(&stopwatch_);

    void setNewClockHz(float monitorRefreshRate, FrameLimit newLimit);
};

} // namespace panlid2
