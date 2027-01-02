#include "panlid2/GameHost.hh"
#include "AudioStore.hh"
#include "HostControl.hh"
#include "InputManager.hh"
#include "RawInputEvents.hh"
#include "Renderer.hh"
#include "SdlHandles.hh"
#include "SdlInputMap.hh"
#include "TripleBuffer.hh"
#include "UpdateThread.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/IHostControl.hh"
#include "panlid2/audio/IAudioStore.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/pipelines/IPipelineStore.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/textures/ITextureStore.hh"
#include "panlid2/textures/text/FontStore.hh"
#include "panlid2/threading/ThreadSafety.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include "panlid2/timing/ThrottledFrameClock.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <exception>
#include <format>
#include <magic_enum/magic_enum.hpp>
#include <memory>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

SDL_WindowFlags ToSdl(WindowMode mode) {
    switch (mode) {
    case WindowMode::Windowed:
        return SDL_WINDOW_RESIZABLE;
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

FrameLimit NextFrameLimit(FrameLimit limit) {
    switch (limit) {
    case FrameLimit::VSync:
        return FrameLimit::Refresh2x;
    case FrameLimit::Refresh2x:
        return FrameLimit::Refresh4x;
    case FrameLimit::Refresh4x:
        return FrameLimit::VSync;
    }
    std::unreachable();
}

struct ResizeWatchContext {
    InputManager* InputRoot = nullptr;
    UpdateThread* Thread = nullptr;
    Renderer* Render = nullptr;
    std::exception_ptr Error;
};

bool SDLCALL OnWindowEventWatch(void* userdata, SDL_Event* event) noexcept {
    auto* ctx = static_cast<ResizeWatchContext*>(userdata);

    if (ctx->Error) {
        return true;
    }

    try {
        if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
            ctx->InputRoot->EnqueueEvent(RawWindowResize{
                .NewDimension =
                    {
                        static_cast<float>(event->window.data1),
                        static_cast<float>(event->window.data2),
                    },
            });
        } else if (event->type == SDL_EVENT_WINDOW_EXPOSED) {
            ctx->Thread->Tick();
            ctx->Render->Render(ctx->Thread->ReadFrame());
        }
    } catch (...) {
        ctx->Error = std::current_exception();
    }
    return true;
}
} // namespace

GameHost::GameHost(GameHostConfig config) : GameHost(std::move(config), nullptr) {}

GameHost::GameHost(GameHostConfig config, std::shared_ptr<IFrameBasedClock> customUpdateClock)
    : config_(std::move(config)) {
    stopwatch_.Resume();

    if (customUpdateClock == nullptr) {
        auto throttled = std::make_shared<ThrottledFrameClock>(stopwatch_);
        throttledUpdateClock_ = throttled.get();
        updateClock_ = std::move(throttled);
    } else {
        updateClock_ = std::move(customUpdateClock);
    }
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
void GameHost::Run(std::unique_ptr<Container> game) {
    SdlContext sdl{SDL_INIT_VIDEO};
    if (!sdl) {
        throw std::runtime_error(std::format("Could not init SDL: {}", SDL_GetError()));
    }

    SDL_WindowFlags windowMode = ToSdl(config_.WinMode) | SDL_WINDOW_HIDDEN;

    SdlWindowHandle window{SDL_CreateWindow(config_.WindowTitle.c_str(), config_.Dimensions.x,
                                            config_.Dimensions.y, windowMode)};
    if (window == nullptr) {
        throw std::runtime_error(std::format("Could not create window: {}", SDL_GetError()));
    }

    SdlGpuDeviceHandle device{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, "vulkan")};
    if (device == nullptr) {
        throw std::runtime_error(std::format("Could not create GPU device: {}", SDL_GetError()));
    }

    Renderer renderer{window, device};
    FrameLimit activeFrameLimit = renderer.SetFrameLimit(config_.Fps);
    float monitorRefreshRate = GetMonitorRefreshRate(window);
    setNewClockHz(monitorRefreshRate, activeFrameLimit);

    DependencyContainer deps;
    // todo document this list so ppl know what's available
    deps.Cache<IPipelineStore>(renderer.GetPipelines());
    ITextureStore& textureStore = renderer.GetTextures();
    deps.Cache<ITextureStore>(textureStore);
    FontStore fontStore{textureStore};
    deps.Cache<FontStore>(fontStore);
    AudioStore audioStore;
    deps.Cache<IAudioStore>(audioStore);
    HostControl hostControl;
    deps.Cache<IHostControl>(hostControl);

    auto inputRoot = std::make_unique<InputManager>(&hostControl);

    int w = 0;
    int h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    inputRoot->Size = {static_cast<float>(w), static_cast<float>(h)};

    inputRoot->SetClock(updateClock_);

    game->XSizing = SizingMode::Relative;
    game->YSizing = SizingMode::Relative;
    game->Size = {1.0F, 1.0F};
    inputRoot->Add(std::move(game));
    {
        UpdateThreadScope scope;
        inputRoot->loadTree(deps);
    }

    updateClock_->ProcessFrame(); // prevent clock fps spike at start
    TripleBuffer<std::vector<DrawInfo>> drawBuf;

    UpdateThread updateThread{config_.ThreadMode, drawBuf, *inputRoot, *updateClock_,
                              throttledUpdateClock_};

    ResizeWatchContext watchCtx{
        .InputRoot = inputRoot.get(),
        .Thread = &updateThread,
        .Render = &renderer,
    };
    EventWatchGuard windowWatch{OnWindowEventWatch, &watchCtx};

    SDL_GetWindowSizeInPixels(window, &w, &h);
    inputRoot->EnqueueEvent(RawWindowResize{
        .NewDimension = {w, h},
    });

    updateThread.Tick();
    SDL_ShowWindow(window);

    bool running = true;

    while (running) {
        renderClock_->ProcessFrame();

        const float density = SDL_GetWindowPixelDensity(window);
        glm::vec2 coordScale = density > 0.0F ? glm::vec2{density} : glm::vec2{1.0F};

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (auto raw = ToRawInputEvent(event, coordScale)) {
                inputRoot->EnqueueEvent(*raw);
            }
        }

        if (watchCtx.Error) {
            std::rethrow_exception(std::exchange(watchCtx.Error, nullptr));
        }

        updateThread.Tick();

        if (hostControl.ConsumeQuit()) {
            running = false;
        }
        if (hostControl.ConsumeToggleThreading()) {
            updateThread.ToggleThreadingMode();
            spdlog::info("Threading mode cycled: {}",
                         magic_enum::enum_name(updateThread.GetThreadingMode()));
        }
        if (hostControl.ConsumeCycleFrameLimit()) {
            activeFrameLimit = renderer.SetFrameLimit(NextFrameLimit(activeFrameLimit));
            setNewClockHz(monitorRefreshRate, activeFrameLimit);
            spdlog::info("Frame limit cycled: {}", magic_enum::enum_name(activeFrameLimit));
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
