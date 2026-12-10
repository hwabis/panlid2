#pragma once

#include <cstdint>
#include <string>

namespace panlid2 {

enum class WindowMode : std::uint8_t {
    Windowed,
    Borderless,
    Fullscreen,
};

enum class FrameLimit : std::uint8_t {
    VSync,
    Refresh2x,
    Refresh4x,
};

enum class ThreadingMode : std::uint8_t {
    SingleThreaded,
    MultiThreaded,
};

struct GameHostConfig {
    std::string WindowTitle = "panlid2 game";
    int WindowWidth = 800;
    int WindowHeight = 600;
    WindowMode WinMode = WindowMode::Windowed;
    ThreadingMode ThreadMode = ThreadingMode::SingleThreaded;
    FrameLimit Fps = FrameLimit::VSync;
};

} // namespace panlid2
