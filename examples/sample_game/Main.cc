#include "SampleGame.hh"
#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <print>
#include <ratio>
#include <vector>

struct SlowFrame {
    double At;
    double Gap;
    double Acquire;
};

int main(int argc, char** argv) {
    using Clock = std::chrono::steady_clock;
    const auto ms = [](Clock::time_point a, Clock::time_point b) {
        return std::chrono::duration<double, std::milli>(b - a).count();
    };

    const char* driver = argc > 1 && std::strcmp(argv[1], "default") != 0 ? argv[1] : nullptr;
    const char* modeName = argc > 2 ? argv[2] : "vsync";
    const int framesInFlight = argc > 3 ? std::atoi(argv[3]) : 2;
    const double seconds = argc > 4 ? std::atof(argv[4]) : 30.0;

    SDL_GPUPresentMode presentMode = SDL_GPU_PRESENTMODE_VSYNC;

    if (std::strcmp(modeName, "mailbox") == 0) {
        presentMode = SDL_GPU_PRESENTMODE_MAILBOX;
    } else if (std::strcmp(modeName, "immediate") == 0) {
        presentMode = SDL_GPU_PRESENTMODE_IMMEDIATE;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::println(stderr, "{}", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("bare loop", 800, 600, 0);
    SDL_GPUDevice* device = SDL_CreateGPUDevice(
        SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true,
        driver);

    if (window == nullptr || device == nullptr || !SDL_ClaimWindowForGPUDevice(device, window)) {
        std::println(stderr, "{}", SDL_GetError());
        return 1;
    }

    if (!SDL_WindowSupportsGPUPresentMode(device, window, presentMode)) {
        std::println(stderr, "present mode {} not supported", modeName);
        return 1;
    }

    SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, presentMode);
    SDL_SetGPUAllowedFramesInFlight(device, static_cast<Uint32>(framesInFlight));

    const SDL_DisplayMode* display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    std::println("driver {}, present {}, frames in flight {}, display {:.2f} Hz",
                 SDL_GetGPUDeviceDriver(device), modeName, framesInFlight,
                 display != nullptr ? display->refresh_rate : 0.0F);

    std::vector<SlowFrame> slow;
    slow.reserve(100000);

    const auto begin = Clock::now();
    auto last = begin;
    bool running = true;
    long frames = 0;
    double worst = 0.0;

    SampleGame game; // todo this can live on a different thread. Update and Draw stuff
    game.Load();

    while (running && ms(begin, Clock::now()) < seconds * 1000.0) {
        game.Update();
        auto info = game.Draw();
        static bool printed = false;
        if (!printed) {
            std::println("info size {}", info.size());
            printed = true;
        }

        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        const auto start = Clock::now();
        const double gap = ms(last, start);
        last = start;

        SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUTexture* texture = nullptr;
        SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &texture, nullptr, nullptr);
        const double acquire = ms(start, Clock::now());

        if (texture != nullptr) {
            const auto t = static_cast<float>(std::fmod(ms(begin, start) / 1000.0, 1.0));

            SDL_GPUColorTargetInfo target{};
            target.texture = texture;
            target.clear_color = SDL_FColor{.r = t, .g = 0.2F, .b = 0.3F, .a = 1.0F};
            target.load_op = SDL_GPU_LOADOP_CLEAR;
            target.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &target, 1, nullptr);
            // todo info somehow?
            SDL_EndGPURenderPass(pass);
        }

        SDL_SubmitGPUCommandBuffer(commands);
        ++frames;

        worst = std::max(gap, worst);

        if ((gap > 25.0 || acquire > 25.0) && slow.size() < slow.capacity()) {
            slow.push_back(
                SlowFrame{.At = ms(begin, start) / 1000.0, .Gap = gap, .Acquire = acquire});
        }
    }

    for (const SlowFrame& frame : slow) {
        std::println("t={:.2f} s slow frame: gap {:.1f} ms, acquire {:.1f} ms", frame.At, frame.Gap,
                     frame.Acquire);
    }

    std::println("{} frames, {} slow, worst gap {:.1f} ms", frames, slow.size(), worst);

    SDL_WaitForGPUIdle(device);
    SDL_ReleaseWindowFromGPUDevice(device, window);
    SDL_DestroyGPUDevice(device);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
