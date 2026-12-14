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

GameHost::GameHost(GameHostConfig config) : config_(std::move(config)) { stopwatch_.Resume(); }

GameHost::GameHost(GameHostConfig config, std::shared_ptr<IFrameBasedClock> customClock)
    : config_(std::move(config)), clock_(std::move(customClock)) {
    if (clock_ == nullptr) {
        std::println(stderr, "Host clock cannot be nullptr");
        throw std::runtime_error("");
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
    game->SetClock(clock_);
    game->loadTree(deps);

    clock_->ProcessFrame(); // prevent clock fps spike at start
    TripleBuffer<std::vector<DrawInfo>> frames;

    auto updateFrame = [&] {
        clock_->ProcessFrame();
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

                // todo remove when we get throttled clock. throttle it to (config fps * 2)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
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
        PollEvents(running, threadingModeChangeRequested);

        if (threadingModeChangeRequested) {
            std::println("Threading mode changed");
            switch (activeThreadingMode) {
            case ThreadingMode::SingleThreaded:
                activeThreadingMode = ThreadingMode::MultiThreaded;
                startUpdateThread();
                break;
            case ThreadingMode::MultiThreaded:
                activeThreadingMode = ThreadingMode::SingleThreaded;
                updateThread = {};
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
