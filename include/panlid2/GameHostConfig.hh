#pragma once

#include <cstdint>
#include <string>

namespace panlid2 {

enum class WindowMode : std::uint8_t {
    Windowed,
    Fullscreen,
};

enum class ThreadingMode : std::uint8_t {
    SingleThreaded,
    MultiThreaded,
};

enum class FrameLimit : std::uint8_t {
    VSync,
    Refresh2x,
    Refresh4x,
};

struct GameHostConfig {
    std::string WindowTitle = "panlid2 game";
    // todo glm vec2 for consistency
    int WindowWidth = 1280;
    int WindowHeight = 720;
    WindowMode WinMode = WindowMode::Windowed;
    ThreadingMode ThreadMode = ThreadingMode::MultiThreaded;
    FrameLimit Fps = FrameLimit::VSync;
};

} // namespace panlid2
