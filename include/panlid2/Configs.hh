#pragma once

#include <cstdint>
#include <string>

namespace panlid2 {

enum class SwapchainPresentMode : std::uint8_t {
    VSync,
    Immediate,
    Mailbox,
};

enum class WindowMode : std::uint8_t {
    Windowed,
    Borderless,
    Fullscreen,
};

struct RendererConfig {
    SwapchainPresentMode PresentMode = SwapchainPresentMode::VSync;
    int FramesInFlight = 2;
};

struct GameHostConfig {
    std::string WindowTitle = "panlid2 game";
    int WindowWidth = 800;
    int WindowHeight = 600;
    WindowMode WinMode = WindowMode::Windowed;
    RendererConfig Renderer;
};

} // namespace panlid2
