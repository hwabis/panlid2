#pragma once

#include "panlid2/Drawable.hh"
#include <cstdint>
#include <memory>

namespace panlid2 {

struct GameHostConfig {
    enum class PresentMode : std::uint8_t {
        VSync,
        Immediate,
        Mailbox,
    };
    PresentMode PresentMode = GameHostConfig::PresentMode::Mailbox;
    int FramesInFlight = 2;
};

class GameHost {
  public:
    GameHost(GameHostConfig config) : config_(config) {}
    void Run(std::unique_ptr<Drawable> game) const;

  private:
    GameHostConfig config_;
};

} // namespace panlid2
