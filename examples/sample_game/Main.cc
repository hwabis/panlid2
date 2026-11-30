#include "SampleGame.hh"
#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_iostream.h>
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
#include <string>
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

    const char* driver = "vulkan";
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

    auto loadShader = [&](std::string filePath, bool isVert /*else is frag*/) {
        size_t codeSize = 0;
        void* code = SDL_LoadFile(filePath.c_str(), &codeSize);
        if (!code) {
            std::println("Failed to load shader file {}: {}", filePath, SDL_GetError());
        }

        SDL_GPUShaderCreateInfo shaderInfo{
            .code_size = codeSize,
            .code = static_cast<const Uint8*>(code),
            .entrypoint = isVert ? "VertMain" : "FragMain",
            .format = SDL_GPU_SHADERFORMAT_SPIRV,
            .stage = isVert ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT,
            // .num_uniform_buffers = isVert ? 1 : 0,
        };

        SDL_GPUShader* shader = SDL_CreateGPUShader(device, &shaderInfo);
        SDL_free(code);

        if (!shader) {
            std::println("Failed to load {} shader file: {}", isVert ? "Vert" : "Frag",
                         SDL_GetError());
        }

        return shader;
    };
    auto* vert = loadShader("./Passthrough.spv", true);
    auto* frag = loadShader("./Passthrough.spv", false);

    SDL_GPUVertexBufferDescription vertexDesc{
        .pitch = sizeof(float) * 2,
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
    };
    SDL_GPUVertexAttribute vertexAttr{
        .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
    };
    SDL_GPUColorTargetDescription colorTarget{
        .format = SDL_GetGPUSwapchainTextureFormat(device, window),
    };
    SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{
        .vertex_shader = vert,
        .fragment_shader = frag,
        .vertex_input_state{
            .vertex_buffer_descriptions = &vertexDesc,
            .num_vertex_buffers = 1,
            .vertex_attributes = &vertexAttr,
            .num_vertex_attributes = 1,
        },
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .target_info{
            .color_target_descriptions = &colorTarget,
            .num_color_targets = 1,
        },
    };
    auto* pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
    if (pipeline == nullptr) {
        std::println("Failed to create graphics pipeline: {}", SDL_GetError());
    }
    SDL_ReleaseGPUShader(device, vert);
    SDL_ReleaseGPUShader(device, frag);

    constexpr int kVertexArraySize = 1024;

    SDL_GPUBufferCreateInfo gpuBufferInfo{
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size = kVertexArraySize,
    };
    auto* vertexBuffer = SDL_CreateGPUBuffer(device, &gpuBufferInfo);

    SDL_GPUTransferBufferCreateInfo transferInfo{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = kVertexArraySize,
    };
    auto* transferBuffer = SDL_CreateGPUTransferBuffer(device, &transferInfo);

    SDL_GPUTransferBufferLocation src{
        .transfer_buffer = transferBuffer,
    };
    SDL_GPUBufferRegion dst{
        .buffer = vertexBuffer,
        .size = kVertexArraySize,
    };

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
        Uint32 w;
        Uint32 h;
        SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &texture, &w, &h);
        const double acquire = ms(start, Clock::now());

        if (texture != nullptr) {
            const auto t = static_cast<float>(std::fmod(ms(begin, start) / 1000.0, 1.0));

            SDL_GPUColorTargetInfo target{};
            target.texture = texture;
            target.clear_color = SDL_FColor{.r = t, .g = 0.2F, .b = 0.3F, .a = 1.0F};
            target.load_op = SDL_GPU_LOADOP_CLEAR;
            target.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &target, 1, nullptr);

            std::vector<glm::vec2> vertices; // pixel space
            vertices.reserve(info.size() * 6);
            int byteCount = 0;
            for (const auto& drawInfo : info) {
                if (byteCount > kVertexArraySize - (6 * sizeof(glm::vec2))) {
                    std::println("too many drawInfo. not drawing the rest");
                    break;
                }
                byteCount += 6 * sizeof(glm::vec2);
                // for now we can assume DrawInfo is a box
                // todo do this clip stuff in shader
                glm::vec2 posClip{drawInfo.Position.x / static_cast<float>(w) * 2 - 1,
                                  1 - drawInfo.Position.y / static_cast<float>(h) * 2};
                float widthClip = drawInfo.Width / static_cast<float>(w) * 2;
                float heightClip = -drawInfo.Height / static_cast<float>(h) * 2;

                vertices.push_back(posClip);
                vertices.push_back(posClip + glm::vec2{widthClip, heightClip});
                vertices.push_back(posClip + glm::vec2{0, heightClip});
                vertices.push_back(posClip);
                vertices.push_back(posClip + glm::vec2{widthClip, 0});
                vertices.push_back(posClip + glm::vec2{widthClip, heightClip});
            }
            void* mapped = SDL_MapGPUTransferBuffer(device, transferBuffer, true);
            std::memcpy(mapped, vertices.data(), vertices.size() * sizeof(vertices[0]));
            SDL_UnmapGPUTransferBuffer(device, transferBuffer);

            SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device);
            auto* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
            SDL_UploadToGPUBuffer(copyPass, &src, &dst, false);
            SDL_EndGPUCopyPass(copyPass);
            SDL_SubmitGPUCommandBuffer(commandBuffer);

            SDL_BindGPUGraphicsPipeline(pass, pipeline);
            SDL_GPUBufferBinding vertexBinding{
                .buffer = vertexBuffer,
            };
            SDL_BindGPUVertexBuffers(pass, 0, &vertexBinding, 1);
            SDL_DrawGPUPrimitives(pass, info.size() * 6, 1, 0, 0);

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
    SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
    SDL_ReleaseGPUBuffer(device, vertexBuffer);
    SDL_ReleaseGPUTransferBuffer(device, transferBuffer);

    SDL_DestroyGPUDevice(device);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
