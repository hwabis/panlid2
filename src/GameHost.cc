#include "panlid2/GameHost.hh"
#include "Renderer.hh"
#include "SdlHandles.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <memory>
#include <print>
#include <stdexcept>
#include <utility>
#include <vector>

namespace panlid2 {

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

    SDL_WindowFlags windowMode;
    switch (config_.WinMode) {
    case panlid2::WindowMode::Windowed:
        windowMode = SDL_WINDOW_RESIZABLE;
        break;
    case panlid2::WindowMode::Borderless:
        windowMode = SDL_WINDOW_BORDERLESS;
        break;
    case panlid2::WindowMode::Fullscreen:
        windowMode = SDL_WINDOW_FULLSCREEN;
        break;
    }

    // todo create window only when everything else ready so we don't have black window on startup
    SdlWindowHandle window{SDL_CreateWindow(config_.WindowTitle.c_str(), config_.WindowWidth,
                                            config_.WindowHeight, windowMode)};
    if (window == nullptr) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    Renderer renderer{config_.Renderer, window};

    game->SetClock(clock_);
    game->loadTree();

    clock_->ProcessFrame(); // prevent clock fps spike at start
    std::vector<DrawInfo> info;
    bool running = true;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        info.clear();

        // todo do these on separate game thread ??
        clock_->ProcessFrame();
        game->updateTree();

        game->drawTree(info);
        renderer.Render(info);
    }
}

} // namespace panlid2
