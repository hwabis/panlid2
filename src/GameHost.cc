#include "panlid2/GameHost.hh"
#include "Renderer.hh"
#include "SdlHandles.hh"
#include "UpdateThread.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/allocation/TripleBuffer.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/textures/ITextureStore.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ThrottledFrameClock.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <memory>
#include <print>
#include <stdexcept>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

SDL_WindowFlags ToSdl(WindowMode mode) {
    switch (mode) {
    case WindowMode::Windowed:
        return SDL_WINDOW_RESIZABLE;
    case WindowMode::Borderless:
        return SDL_WINDOW_BORDERLESS;
    case WindowMode::Fullscreen:
        return SDL_WINDOW_FULLSCREEN;
    }
    std::unreachable();
}

float GetMonitorRefreshRate(SDL_Window* window) {
    constexpr float kFallbackHz = 60.0F;
    const SDL_DisplayID display = SDL_GetDisplayForWindow(window);

    if (display == 0) {
        return kFallbackHz;
    }

    if (const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
        mode != nullptr && mode->refresh_rate > 0.0F) {
        return mode->refresh_rate;
    }

    return kFallbackHz;
}

double GetUpdateRefreshRate(float displayRefreshRate, FrameLimit frameLimit) {
    switch (frameLimit) {
    case FrameLimit::VSync:
    case FrameLimit::Refresh2x:
        return 4 * displayRefreshRate;
    case FrameLimit::Refresh4x:
        return 8 * displayRefreshRate;
    }
    std::unreachable();
}

double GetRenderRefreshRate(float displayRefreshRate, FrameLimit frameLimit) {
    switch (frameLimit) {
    case FrameLimit::VSync:
        return displayRefreshRate; // SDL throttles itself for VSync but let's return this anyway
    case FrameLimit::Refresh2x:
        return 2 * displayRefreshRate;
    case FrameLimit::Refresh4x:
        return 4 * displayRefreshRate;
    }
    std::unreachable();
}

void PollEvents(bool& running, bool& threadingModeChangeRequested,
                bool& frameLimitChangeRequested) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // todo handle nothing here, pump all to update thread
        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.key == SDLK_F2) {
            threadingModeChangeRequested = true;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.key == SDLK_F3) {
            frameLimitChangeRequested = true;
        }
    }
}

} // namespace

GameHost::GameHost(GameHostConfig config) : GameHost(std::move(config), nullptr) {}

GameHost::GameHost(GameHostConfig config, std::shared_ptr<IFrameBasedClock> customUpdateClock)
    : config_(std::move(config)) {
    stopwatch_.Resume();

    if (customUpdateClock == nullptr) {
        auto throttled = std::make_shared<ThrottledFrameClock>(&stopwatch_);
        throttledUpdateClock_ = throttled.get();
        updateClock_ = std::move(throttled);
    } else {
        updateClock_ = std::move(customUpdateClock);
    }
}

void GameHost::Run(std::unique_ptr<Container> game) {
    SdlContext sdl{SDL_INIT_VIDEO};
    if (!sdl) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    SDL_WindowFlags windowMode = ToSdl(config_.WinMode);

    // todo create window only when everything else ready so we don't have black window on startup
    SdlWindowHandle window{SDL_CreateWindow(config_.WindowTitle.c_str(), config_.WindowWidth,
                                            config_.WindowHeight, windowMode)};
    if (window == nullptr) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    float monitorRefreshRate = GetMonitorRefreshRate(window);
    setNewClockHz(monitorRefreshRate, config_.Fps);

    SdlGpuDeviceHandle device{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, "vulkan")};
    if (device == nullptr) {
        std::println(stderr, "{}", SDL_GetError());
        throw std::runtime_error("");
    }

    Renderer renderer{config_.Fps, window, device};

    DependencyContainer deps;
    deps.Cache<ITextureStore>(renderer.GetTextures());

    int w = 0;
    int h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    // todo re-set size whenever window size changes
    game->Size = {static_cast<float>(w), static_cast<float>(h)};
    game->SetClock(updateClock_);
    game->loadTree(deps);

    updateClock_->ProcessFrame(); // prevent clock fps spike at start
    TripleBuffer<std::vector<DrawInfo>> drawBuf;

    UpdateThread updateThread{config_.ThreadMode, &drawBuf, game.get(), updateClock_.get(),
                              throttledUpdateClock_};

    ThreadingMode activeThreadingMode = config_.ThreadMode;
    bool threadingModeChangeRequested = false;
    FrameLimit activeFrameLimit = config_.Fps;
    bool frameLimitChangeRequested = false;

    bool running = true;

    while (running) {
        renderClock_->ProcessFrame();

        PollEvents(running, threadingModeChangeRequested, frameLimitChangeRequested);

        if (threadingModeChangeRequested) {
            activeThreadingMode = (activeThreadingMode == ThreadingMode::SingleThreaded)
                                      ? ThreadingMode::MultiThreaded
                                      : ThreadingMode::SingleThreaded;
            updateThread.SetThreadingMode(activeThreadingMode);
            threadingModeChangeRequested = false;
            std::println("Threading mode cycled");
        }

        if (frameLimitChangeRequested) {
            switch (activeFrameLimit) {
            case FrameLimit::VSync:
                activeFrameLimit = FrameLimit::Refresh2x;
                break;
            case FrameLimit::Refresh2x:
                activeFrameLimit = FrameLimit::Refresh4x;
                break;
            case FrameLimit::Refresh4x:
                activeFrameLimit = FrameLimit::VSync;
                break;
            }

            setNewClockHz(monitorRefreshRate, activeFrameLimit);
            frameLimitChangeRequested = false;
            std::println("Frame limit cycled");
        }

        if (activeThreadingMode == ThreadingMode::SingleThreaded) {
            updateThread.Tick();
        }

        renderer.Render(updateThread.ReadFrame());
    }
}

void GameHost::setNewClockHz(float monitorRefreshRate, FrameLimit newLimit) {
    if (throttledUpdateClock_ != nullptr) {
        throttledUpdateClock_->SetMaxUpdateHz(GetUpdateRefreshRate(monitorRefreshRate, newLimit));
    }

    renderClock_->SetMaxUpdateHz(GetRenderRefreshRate(monitorRefreshRate, newLimit));
    renderClock_->Throttling = (newLimit != FrameLimit::VSync);
}

} // namespace panlid2
