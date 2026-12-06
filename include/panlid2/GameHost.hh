#pragma once

#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/Container.hh"
#include <memory>
#include <utility>

namespace panlid2 {

class GameHost {
  public:
    GameHost(GameHostConfig config) : config_(std::move(config)) {}
    void Run(std::unique_ptr<Container> game) const;

  private:
    GameHostConfig config_;
};

} // namespace panlid2
