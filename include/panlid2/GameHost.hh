#pragma once

#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/timing/FramedClock.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/StopwatchClock.hh"
#include <memory>

namespace panlid2 {

class GameHost {
  public:
    explicit GameHost(GameHostConfig config);
    GameHost(GameHostConfig config, std::shared_ptr<IFrameBasedClock> customClock);

    GameHost(const GameHost&) = delete;
    GameHost& operator=(const GameHost&) = delete;
    GameHost(GameHost&&) = delete;
    GameHost& operator=(GameHost&&) = delete;

    void Run(std::unique_ptr<Container> game);

  private:
    GameHostConfig config_;
    StopwatchClock stopwatch_;
    std::shared_ptr<IFrameBasedClock> clock_ = std::make_shared<FramedClock>(&stopwatch_);
};

} // namespace panlid2
