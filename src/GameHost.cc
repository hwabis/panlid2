#include "panlid2/GameHost.hh"
#include "panlid2/Drawable.hh"
#include "panlid2/SdlHandles.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <print>
#include <string>
#include <vector>

namespace panlid2 {

namespace {

SdlGpuShaderHandle LoadShader(SDL_GPUDevice* device, std::string filePath,
                              bool isVert /*else is frag*/) {
    size_t codeSize = 0;
    void* code = SDL_LoadFile(filePath.c_str(), &codeSize);
    if (code == nullptr) {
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

    SdlGpuShaderHandle shader{device, SDL_CreateGPUShader(device, &shaderInfo)};
    SDL_free(code);

    if (shader == nullptr) {
        std::println("Failed to load {} shader file: {}", isVert ? "Vert" : "Frag", SDL_GetError());
    }

    return shader;
}

} // namespace

void GameHost::Run(std::unique_ptr<Drawable> game) const {
    SdlContext sdl{SDL_INIT_VIDEO};
    if (!sdl) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    SdlWindowHandle window{SDL_CreateWindow(config_.WindowTitle.c_str(), config_.WindowWidth,
                                            config_.WindowHeight, 0)};
    SdlGpuDeviceHandle device{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, "vulkan")};
    if (window == nullptr || device == nullptr) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    SdlGpuDeviceWindowClaim windowClaim{device, window};
    if (!windowClaim) {
        std::println(stderr, "{}", SDL_GetError());
        return;
    }

    SDL_GPUPresentMode presentMode;
    switch (config_.PresentMode) {
    case SwapchainPresentMode::VSync:
        presentMode = SDL_GPU_PRESENTMODE_VSYNC;
        break;
    case SwapchainPresentMode::Immediate:
        presentMode = SDL_GPU_PRESENTMODE_IMMEDIATE;
        break;
    case SwapchainPresentMode::Mailbox:
        presentMode = SDL_GPU_PRESENTMODE_MAILBOX;
        break;
    }

    if (!SDL_WindowSupportsGPUPresentMode(device, window, presentMode)) {
        std::println(stderr, "given mode not supported");
        return;
    }

    SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, presentMode);
    SDL_SetGPUAllowedFramesInFlight(device, static_cast<Uint32>(config_.FramesInFlight));

    const SDL_DisplayMode* display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    std::println("starting. display {:.2f} Hz", display != nullptr ? display->refresh_rate : 0.0F);

    // todo load async? do it on the game thread?
    game->OnLoad();

    SdlGpuShaderHandle vert = LoadShader(device, "./Passthrough.spv", true);
    SdlGpuShaderHandle frag = LoadShader(device, "./Passthrough.spv", false);

    // todo find way to keep a C++ struct and shader struct in sync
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
    SdlGpuGraphicsPipelineHandle pipeline{device,
                                          SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo)};
    if (pipeline == nullptr) {
        std::println("Failed to create graphics pipeline: {}", SDL_GetError());
    }

    constexpr std::size_t kVertexArraySize = 1024;

    SDL_GPUBufferCreateInfo gpuBufferInfo{
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size = kVertexArraySize,
    };
    SdlGpuBufferHandle vertexBuffer{device, SDL_CreateGPUBuffer(device, &gpuBufferInfo)};

    SDL_GPUTransferBufferCreateInfo transferInfo{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = kVertexArraySize,
    };
    SdlGpuTransferBufferHandle transferBuffer{device,
                                              SDL_CreateGPUTransferBuffer(device, &transferInfo)};

    SDL_GPUTransferBufferLocation src{
        .transfer_buffer = transferBuffer,
    };
    SDL_GPUBufferRegion dst{
        .buffer = vertexBuffer,
        .size = kVertexArraySize,
    };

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

        SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUTexture* texture = nullptr;
        Uint32 w;
        Uint32 h;
        SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window, &texture, &w, &h);

        if (texture != nullptr) {
            SDL_GPUColorTargetInfo target{
                .texture = texture,
                .clear_color = {.r = 0.5F, .g = 0.2F, .b = 0.3F, .a = 1.0F},
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE,
            };

            SDL_GPURenderPass* renderPass =
                SDL_BeginGPURenderPass(commandBuffer, &target, 1, nullptr);

            std::vector<glm::vec2> vertices; // screen space
            vertices.reserve(info.size() * 6);
            std::size_t byteCount = 0;

            for (const auto& drawInfo : info) {
                if (byteCount > kVertexArraySize - (6 * sizeof(glm::vec2))) {
                    std::println("too many drawInfo. not drawing the rest");
                    break;
                }
                byteCount += 6 * sizeof(glm::vec2);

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

            SDL_GPUCommandBuffer* copyCommandBuffer = SDL_AcquireGPUCommandBuffer(device);
            auto* copyPass = SDL_BeginGPUCopyPass(copyCommandBuffer);
            SDL_UploadToGPUBuffer(copyPass, &src, &dst, true);
            SDL_EndGPUCopyPass(copyPass);
            SDL_SubmitGPUCommandBuffer(copyCommandBuffer);

            SDL_BindGPUGraphicsPipeline(renderPass, pipeline);
            SDL_GPUBufferBinding vertexBinding{
                .buffer = vertexBuffer,
            };
            SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);
            SDL_DrawGPUPrimitives(renderPass, vertices.size() * 6, 1, 0, 0);

            SDL_EndGPURenderPass(renderPass);
        }

        SDL_SubmitGPUCommandBuffer(commandBuffer);
    }

    SDL_WaitForGPUIdle(device);
}

} // namespace panlid2
