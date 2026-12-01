#pragma once

#include "panlid2/Drawable.hh"
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace panlid2 {

enum class SwapchainPresentMode : std::uint8_t {
    VSync,
    Immediate,
    Mailbox,
};

struct GameHostConfig {
    std::string WindowTitle = "panlid2 game";
    int WindowWidth = 800;
    int WindowHeight = 600;
    SwapchainPresentMode PresentMode = SwapchainPresentMode::VSync;
    int FramesInFlight = 2;
};

class GameHost {
  public:
    GameHost(GameHostConfig config) : config_(std::move(config)) {}
    void Run(std::unique_ptr<Drawable> game) const;

  private:
    GameHostConfig config_;
};

} // namespace panlid2
