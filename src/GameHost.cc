#include "panlid2/GameHost.hh"
#include "Renderer.hh"
#include "SdlHandles.hh"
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
#include <chrono>
#include <cstdio>
#include <memory>
#include <print>
#include <stdexcept>
#include <stop_token>
#include <thread>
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

float GetWindowRefreshRate(SDL_Window* window) {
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

void PollEvents(bool& running, bool& threadingModeChangeRequested) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.key == SDLK_F2) {
            threadingModeChangeRequested = true;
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

    const float displayRefreshRate = GetWindowRefreshRate(window);
    if (throttledUpdateClock_ != nullptr) {
        throttledUpdateClock_->SetMaxUpdateHz(
            GetUpdateRefreshRate(displayRefreshRate, config_.Fps));
        throttledUpdateClock_->Throttling = (config_.ThreadMode == ThreadingMode::MultiThreaded);
    }
    renderClock_->SetMaxUpdateHz(GetRenderRefreshRate(displayRefreshRate, config_.Fps));
    // todo handle changing rate frame limit in-game with a keybind (just like with presentmode)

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

    // todo this might not be the right way to prevent burst.. also check renderClock
    updateClock_->ProcessFrame(); // prevent clock fps spike at start
    TripleBuffer<std::vector<DrawInfo>> frames;

    auto updateFrame = [&] {
        updateClock_->ProcessFrame();
        game->updateTree();
        auto& info = frames.GetForWrite();
        info.clear();
        game->drawTree(info);
        frames.Publish();
    };

    std::jthread updateThread;

    auto startUpdateThread = [&] {
        updateThread = std::jthread([&](const std::stop_token& st) {
            while (!st.stop_requested()) {
                updateFrame();
            }
        });
    };

    ThreadingMode activeThreadingMode = config_.ThreadMode;
    bool threadingModeChangeRequested = false;

    if (activeThreadingMode == ThreadingMode::MultiThreaded) {
        startUpdateThread();
    }

    std::vector<DrawInfo>* prevFrames = nullptr;
    bool running = true;

    while (running) {
        // todo check active fps mode, not from starting config. first check if change requested...
        renderClock_->Throttling = (config_.Fps != FrameLimit::VSync);
        renderClock_->ProcessFrame();

        PollEvents(running, threadingModeChangeRequested);

        if (threadingModeChangeRequested) {
            std::println("Threading mode changed");
            switch (activeThreadingMode) {
            case ThreadingMode::SingleThreaded:
                activeThreadingMode = ThreadingMode::MultiThreaded;
                if (throttledUpdateClock_ != nullptr) {
                    throttledUpdateClock_->Throttling = true;
                }
                startUpdateThread();
                break;
            case ThreadingMode::MultiThreaded:
                activeThreadingMode = ThreadingMode::SingleThreaded;
                updateThread = {};
                if (throttledUpdateClock_ != nullptr) {
                    throttledUpdateClock_->Throttling = false;
                }
                break;
            }

            threadingModeChangeRequested = false;
        }

        if (activeThreadingMode == ThreadingMode::SingleThreaded) {
            updateFrame();
        }

        auto* newFrames = frames.Read();

        if (newFrames != nullptr) {
            prevFrames = newFrames;
        }

        if (prevFrames != nullptr) {
            renderer.Render(*prevFrames);
        } else {
            renderer.Render({}); // nothing published yet
        }
    }
}

} // namespace panlid2
