#include "Renderer.hh"
#include "SdlHandles.hh"
#include "panlid2/Configs.hh"
#include "panlid2/DrawInfo.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <cstring>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace panlid2 {

namespace {

constexpr std::size_t kVertexArraySize = 1024;

SdlGpuShaderHandle LoadShader(SDL_GPUDevice* device, std::string filePath,
                              bool isVert /*else is frag*/) {
    size_t codeSize = 0;
    void* code = SDL_LoadFile(filePath.c_str(), &codeSize);
    if (code == nullptr) {
        std::println("Failed to load shader file {}: {}", filePath, SDL_GetError());
        throw std::runtime_error("");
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
        throw std::runtime_error("");
    }

    return shader;
}

} // namespace

Renderer::Renderer(RendererConfig config, SDL_Window* window) : window_(window) {
    device_.Reset(SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, "vulkan"));
    if (device_ == nullptr) {
        std::println(stderr, "{}", SDL_GetError());
        throw std::runtime_error("");
    }

    windowClaim_.Reset(device_, window);
    if (!windowClaim_) {
        std::println(stderr, "{}", SDL_GetError());
        throw std::runtime_error("");
    }

    SDL_GPUPresentMode presentMode;
    switch (config.PresentMode) {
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

    if (!SDL_WindowSupportsGPUPresentMode(device_, window, presentMode)) {
        std::println(stderr, "given mode not supported");
        throw std::runtime_error("");
    }

    SDL_SetGPUSwapchainParameters(device_, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, presentMode);
    SDL_SetGPUAllowedFramesInFlight(device_, static_cast<Uint32>(config.FramesInFlight));

    const SDL_DisplayMode* display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    std::println("starting. display {:.2f} Hz", display != nullptr ? display->refresh_rate : 0.0F);

    SdlGpuShaderHandle vert = LoadShader(device_, "./Passthrough.spv", true);
    SdlGpuShaderHandle frag = LoadShader(device_, "./Passthrough.spv", false);

    // todo find way to keep a C++ struct and shader struct in sync
    SDL_GPUVertexBufferDescription vertexDesc{
        .pitch = sizeof(float) * 2,
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
    };
    SDL_GPUVertexAttribute vertexAttr{
        .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
    };
    SDL_GPUColorTargetDescription colorTarget{
        .format = SDL_GetGPUSwapchainTextureFormat(device_, window),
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
    pipeline_.Reset(device_, SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo));
    if (pipeline_ == nullptr) {
        std::println("Failed to create graphics pipeline: {}", SDL_GetError());
        throw std::runtime_error("");
    }

    SDL_GPUBufferCreateInfo gpuBufferInfo{
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size = kVertexArraySize,
    };
    vertexBuffer_.Reset(device_, SDL_CreateGPUBuffer(device_, &gpuBufferInfo));
    if (vertexBuffer_ == nullptr) {
        std::println("Failed to create vertex buffer: {}", SDL_GetError());
        throw std::runtime_error("");
    }

    SDL_GPUTransferBufferCreateInfo transferInfo{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = kVertexArraySize,
    };
    transferBuffer_.Reset(device_, SDL_CreateGPUTransferBuffer(device_, &transferInfo));
    if (transferBuffer_ == nullptr) {
        std::println("Failed to create transfer buffer: {}", SDL_GetError());
        throw std::runtime_error("");
    }
}

Renderer::~Renderer() { SDL_WaitForGPUIdle(device_); }

void Renderer::Render(std::span<const DrawInfo> drawInfo) {
    SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device_);
    SDL_GPUTexture* texture = nullptr;
    Uint32 w;
    Uint32 h;
    SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window_, &texture, &w, &h);

    if (texture != nullptr) {
        SDL_GPUColorTargetInfo target{
            .texture = texture,
            .clear_color = {.r = 0.5F, .g = 0.2F, .b = 0.3F, .a = 1.0F},
            .load_op = SDL_GPU_LOADOP_CLEAR,
            .store_op = SDL_GPU_STOREOP_STORE,
        };

        SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commandBuffer, &target, 1, nullptr);

        std::vector<glm::vec2> vertices; // screen space
        vertices.reserve(drawInfo.size() * 6);
        std::size_t byteCount = 0;

        for (const auto& info : drawInfo) {
            if (byteCount > kVertexArraySize - (6 * sizeof(glm::vec2))) {
                std::println("too many drawInfo. not drawing the rest");
                break;
            }
            byteCount += 6 * sizeof(glm::vec2);

            // todo do this clip stuff in shader
            glm::vec2 posClip{info.Position.x / static_cast<float>(w) * 2 - 1,
                              1 - info.Position.y / static_cast<float>(h) * 2};
            float widthClip = info.Width / static_cast<float>(w) * 2;
            float heightClip = -info.Height / static_cast<float>(h) * 2;

            vertices.push_back(posClip);
            vertices.push_back(posClip + glm::vec2{widthClip, heightClip});
            vertices.push_back(posClip + glm::vec2{0, heightClip});
            vertices.push_back(posClip);
            vertices.push_back(posClip + glm::vec2{widthClip, 0});
            vertices.push_back(posClip + glm::vec2{widthClip, heightClip});
        }

        void* mapped = SDL_MapGPUTransferBuffer(device_, transferBuffer_, true);
        std::memcpy(mapped, vertices.data(), vertices.size() * sizeof(vertices[0]));
        SDL_UnmapGPUTransferBuffer(device_, transferBuffer_);

        SDL_GPUCommandBuffer* copyCommandBuffer = SDL_AcquireGPUCommandBuffer(device_);
        auto* copyPass = SDL_BeginGPUCopyPass(copyCommandBuffer);
        SDL_GPUTransferBufferLocation srcTransfer{
            .transfer_buffer = transferBuffer_,
        };
        SDL_GPUBufferRegion dstTransfer{
            .buffer = vertexBuffer_,
            .size = kVertexArraySize,
        };
        SDL_UploadToGPUBuffer(copyPass, &srcTransfer, &dstTransfer, true);
        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(copyCommandBuffer);

        SDL_BindGPUGraphicsPipeline(renderPass, pipeline_);
        SDL_GPUBufferBinding vertexBinding{
            .buffer = vertexBuffer_,
        };
        SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);
        SDL_DrawGPUPrimitives(renderPass, vertices.size(), 1, 0, 0);

        SDL_EndGPURenderPass(renderPass);
    }

    SDL_SubmitGPUCommandBuffer(commandBuffer);
}

} // namespace panlid2
