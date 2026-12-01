#include "panlid2/GameHost.hh"
#include "Renderer.hh"
#include "SdlHandles.hh"
#include "panlid2/Drawable.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <memory>
#include <print>

namespace panlid2 {

void GameHost::Run(std::unique_ptr<Drawable> game) const {
    SdlContext sdl{SDL_INIT_VIDEO};
    if (!sdl) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    SdlWindowHandle window{SDL_CreateWindow(config_.WindowTitle.c_str(), config_.WindowWidth,
                                            config_.WindowHeight, 0)};
    if (window == nullptr) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    Renderer renderer{config_.Renderer, window};

    // todo load async? do it on the game thread?
    game->OnLoad();

    bool running = true;
    while (running) {
        // todo do these on separate game thread ??
        game->update();
        auto info = game->draw();

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        renderer.Render(info);
    }
}

} // namespace panlid2
