#include "Renderer.hh"
#include "SdlHandles.hh"
#include "panlid2/Configs.hh"
#include "panlid2/DrawInfo.hh"
#include "panlid2/PipelineDescription.hh"
#include "panlid2/PipelineKey.hh"
#include "panlid2/pipelines/Passthrough.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <optional>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

constexpr size_t kMaxVertexBufferSize = 4ZU * 1024 * 1024;
constexpr int kVerticesPerDrawInfo = 6;

SdlGpuShaderHandle LoadShader(SDL_GPUDevice* device, const PipelineDescription& description,
                              bool isVert /*else is frag*/) {
    size_t codeSize = 0;
    // todo get path relative to exe
    void* code = SDL_LoadFile(description.SpvVertFragPath.c_str(), &codeSize);
    if (code == nullptr) {
        std::println("Failed to load shader file {}: {}", description.SpvVertFragPath,
                     SDL_GetError());
        throw std::runtime_error("");
    }

    SDL_GPUShaderCreateInfo shaderInfo{
        .code_size = codeSize,
        .code = static_cast<const Uint8*>(code),
        .entrypoint = isVert ? description.VertFuncName.c_str() : description.FragFuncName.c_str(),
        .format = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = isVert ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT,
        .num_uniform_buffers = static_cast<Uint32>(isVert ? description.SizeofVertUniforms.size()
                                                          : description.SizeofFragUniforms.size()),
    };

    SdlGpuShaderHandle shader{device, SDL_CreateGPUShader(device, &shaderInfo)};
    SDL_free(code);

    if (shader == nullptr) {
        std::println("Failed to load {} shader file: {}", isVert ? "Vert" : "Frag", SDL_GetError());
        throw std::runtime_error("");
    }

    return shader;
}

std::vector<SDL_GPUVertexAttribute> ToSdl(const std::vector<VertexAttribute>& attributes) {
    std::vector<SDL_GPUVertexAttribute> ret;

    for (const auto& a : attributes) {
        SDL_GPUVertexElementFormat format;
        switch (a.Format) {
        case VertexFormat::Float:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            break;
        case VertexFormat::Float2:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            break;
        case VertexFormat::Float3:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            break;
        case VertexFormat::Float4:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
            break;
        }

        ret.push_back({
            .location = static_cast<Uint32>(a.Location),
            .buffer_slot = 0,
            .format = format,
            .offset = static_cast<Uint32>(a.Offset),
        });
    }

    return ret;
}

struct SingleDraw {
    PipelineKey PipeKey;
    size_t FirstIndex{};
    int NumVertices{};
};

struct VerticesToDraw {
    // todo ... how do we do like vector<sizeof(generic vertex)>
    std::unordered_map<PipelineKey, std::vector<pipelines::PassthroughVertex>> Vertices;
    std::vector<SingleDraw> OrderedDraws;
};

VerticesToDraw GetVerticesToDraw(std::span<const DrawInfo> drawInfo) {
    VerticesToDraw ret;

    for (const auto& info : drawInfo) {
        auto& vertices = ret.Vertices[info.PipeKey];

        if ((vertices.size() + kVerticesPerDrawInfo) * sizeof(vertices[0]) > kMaxVertexBufferSize) {
            std::println("This pipeline cannot fit any more vertices into the vertex buffer");
            continue;
        }

        size_t firstIndex = vertices.size();

        const auto tl = info.TopLeft;
        const auto tr = tl + glm::vec2(info.Size.x, 0);
        const auto bl = tl + glm::vec2(0, info.Size.y);
        const auto br = tl + glm::vec2(info.Size.x, info.Size.y);
        vertices.insert(vertices.end(), {
                                            {.TopLeft = tl, .ColorRgba = info.ColorRgba},
                                            {.TopLeft = br, .ColorRgba = info.ColorRgba},
                                            {.TopLeft = bl, .ColorRgba = info.ColorRgba},
                                            {.TopLeft = tl, .ColorRgba = info.ColorRgba},
                                            {.TopLeft = tr, .ColorRgba = info.ColorRgba},
                                            {.TopLeft = br, .ColorRgba = info.ColorRgba},
                                        });

        if (ret.OrderedDraws.empty() || ret.OrderedDraws.back().PipeKey != info.PipeKey) {
            ret.OrderedDraws.push_back({
                .PipeKey = info.PipeKey,
                .FirstIndex = firstIndex,
                .NumVertices = 0,
            });
        }
        ret.OrderedDraws.back().NumVertices += kVerticesPerDrawInfo;
    }

    return ret;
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

    RegisterPipeline(pipelines::GetPassthroughPipeline());
}

Renderer::~Renderer() { SDL_WaitForGPUIdle(device_); }

PipelineKey Renderer::RegisterPipeline(const PipelineDescription& description) {
    SdlGpuShaderHandle vert = LoadShader(device_, description, true);
    SdlGpuShaderHandle frag = LoadShader(device_, description, false);

    SDL_GPUColorTargetDescription colorTarget{
        .format = SDL_GetGPUSwapchainTextureFormat(device_, window_),
    };
    SDL_GPUVertexBufferDescription bufferDesc{
        .pitch = static_cast<Uint32>(description.SizeofVertex),
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
    };

    auto attrs = ToSdl(description.VertexAttributes);

    SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{
        .vertex_shader = vert,
        .fragment_shader = frag,
        .vertex_input_state{
            .vertex_buffer_descriptions = &bufferDesc,
            .num_vertex_buffers = 1,
            .vertex_attributes = attrs.data(),
            .num_vertex_attributes = static_cast<Uint32>(description.VertexAttributes.size()),
        },
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .target_info{
            .color_target_descriptions = &colorTarget,
            .num_color_targets = 1,
        },
    };

    SdlGpuGraphicsPipelineHandle pipeline = {device_,
                                             SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo)};
    if (pipeline == nullptr) {
        std::println("Failed to create graphics pipeline: {}", SDL_GetError());
        throw std::runtime_error("");
    }

    SDL_GPUBufferCreateInfo gpuBufferInfo{
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size = kMaxVertexBufferSize,
    };
    SdlGpuBufferHandle vertexBuffer{device_, SDL_CreateGPUBuffer(device_, &gpuBufferInfo)};
    if (vertexBuffer == nullptr) {
        std::println("Failed to create vertex buffer: {}", SDL_GetError());
        throw std::runtime_error("");
    }

    SDL_GPUTransferBufferCreateInfo transferInfo{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = kMaxVertexBufferSize,
    };
    SdlGpuTransferBufferHandle transferBuffer{device_,
                                              SDL_CreateGPUTransferBuffer(device_, &transferInfo)};
    if (transferBuffer == nullptr) {
        std::println("Failed to create transfer buffer: {}", SDL_GetError());
        throw std::runtime_error("");
    }

    pipelines_.push_back({
        .Pipeline = std::move(pipeline),
        .VertexBuffer = std::move(vertexBuffer),
        .TransferBuffer = std::move(transferBuffer),
        .Desc = description,
    });

    return PipelineKey{pipelines_.size() - 1};
}

void Renderer::Render(std::span<const DrawInfo> drawInfo) {
    SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device_);

    SDL_GPUTexture* texture = nullptr;
    Uint32 w;
    Uint32 h;
    SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window_, &texture, &w, &h);
    if (texture == nullptr) {
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return;
    }

    auto toDraw = GetVerticesToDraw(drawInfo);

    SDL_GPUCommandBuffer* copyCommandBuffer = SDL_AcquireGPUCommandBuffer(device_);
    auto* copyPass = SDL_BeginGPUCopyPass(copyCommandBuffer);

    for (const auto& [pipelineKey, vertices] : toDraw.Vertices) {
        GpuPipeline* pipeline = &pipelines_[pipelineKey.Key];
        const auto byteCount = static_cast<Uint32>(vertices.size() * sizeof(vertices[0]));

        void* mapped = SDL_MapGPUTransferBuffer(device_, pipeline->TransferBuffer, true);
        std::memcpy(mapped, vertices.data(), byteCount);
        SDL_UnmapGPUTransferBuffer(device_, pipeline->TransferBuffer);

        SDL_GPUTransferBufferLocation srcTransfer{
            .transfer_buffer = pipeline->TransferBuffer,
        };
        SDL_GPUBufferRegion dstTransfer{
            .buffer = pipeline->VertexBuffer,
            .size = byteCount,
        };

        SDL_UploadToGPUBuffer(copyPass, &srcTransfer, &dstTransfer, true);
    }

    SDL_EndGPUCopyPass(copyPass);
    SDL_SubmitGPUCommandBuffer(copyCommandBuffer);

    SDL_GPUColorTargetInfo target{
        .texture = texture,
        .clear_color = {.r = 0.5F, .g = 0.2F, .b = 0.3F, .a = 1.0F},
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_STORE,
    };
    SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commandBuffer, &target, 1, nullptr);

    std::optional<PipelineKey> prevPipeKey;

    for (const auto& draw : toDraw.OrderedDraws) {
        const GpuPipeline* pipeline = &pipelines_.at(draw.PipeKey.Key);

        if (prevPipeKey != draw.PipeKey) {
            SDL_BindGPUGraphicsPipeline(renderPass, pipeline->Pipeline);
        }
        prevPipeKey = draw.PipeKey;

        SDL_GPUBufferBinding vertexBinding{
            .buffer = pipeline->VertexBuffer,
        };
        SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);
        // todo sync... hmm where do we pass in uniform data
        glm::vec2 windowSize{static_cast<float>(w), static_cast<float>(h)};
        SDL_PushGPUVertexUniformData(commandBuffer, 0, &windowSize, sizeof(windowSize));

        SDL_DrawGPUPrimitives(renderPass, draw.NumVertices, 1, draw.FirstIndex, 0);
    }

    SDL_EndGPURenderPass(renderPass);
    SDL_SubmitGPUCommandBuffer(commandBuffer);
}

} // namespace panlid2
