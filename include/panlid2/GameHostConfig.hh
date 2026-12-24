#pragma once

#include <cstdint>
#include <glm/vec2.hpp>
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
    glm::ivec2 Dimensions{1280, 720};
    WindowMode WinMode = WindowMode::Windowed;
    ThreadingMode ThreadMode = ThreadingMode::MultiThreaded;
    FrameLimit Fps = FrameLimit::VSync;
};

} // namespace panlid2
