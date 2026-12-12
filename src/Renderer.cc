#include "Renderer.hh"
#include "SdlHandles.hh"
#include "ViewUniforms.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/pipelines/Passthrough.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/pipelines/PipelineKey.hh"
#include "panlid2/pipelines/PipelineStore.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <optional>
#include <print>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

constexpr int kVerticesPerDrawInfo = 6;

struct SingleDraw {
    PipelineKey PipeKey;
    size_t FirstIndex{};
    int NumVertices{};
};

struct VerticesToDraw {
    // todo ... how do we do like vector<sizeof(generic vertex)>
    std::unordered_map<PipelineKey, std::vector<PassthroughVertex>> Vertices;
    std::vector<SingleDraw> OrderedDraws;
};

VerticesToDraw GetVerticesToDraw(std::span<const DrawInfo> drawInfo) {
    VerticesToDraw ret;

    for (const auto& info : drawInfo) {
        auto& vertices = ret.Vertices[info.PipeKey];

        // todo knowing about PipelineStore::kMaxVertexBufferSize is a little awkward
        if ((vertices.size() + kVerticesPerDrawInfo) * sizeof(vertices[0]) >
            PipelineStore::kMaxVertexBufferSize) {
            std::println(stderr,
                         "This pipeline cannot fit any more vertices into the vertex buffer");
            continue;
        }

        size_t firstIndex = vertices.size();

        const auto tl = info.Quad[0];
        const auto tr = info.Quad[1];
        const auto br = info.Quad[2];
        const auto bl = info.Quad[3];
        vertices.insert(vertices.end(), {
                                            {.Position = tl, .Color = info.Color},
                                            {.Position = br, .Color = info.Color},
                                            {.Position = bl, .Color = info.Color},
                                            {.Position = tl, .Color = info.Color},
                                            {.Position = tr, .Color = info.Color},
                                            {.Position = br, .Color = info.Color},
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

Renderer::Renderer(FrameLimit fps, SDL_Window* window, SDL_GPUDevice* device)
    : window_(window), device_(device), windowClaim_(device, window),
      pipelines_(device, SDL_GetGPUSwapchainTextureFormat(device, window)) {
    if (!windowClaim_) {
        std::println(stderr, "{}", SDL_GetError());
        throw std::runtime_error("");
    }

    // ignore SDL immediate
    SDL_GPUPresentMode presentMode =
        fps == FrameLimit::VSync ? SDL_GPU_PRESENTMODE_VSYNC : SDL_GPU_PRESENTMODE_MAILBOX;
    // todo save framelimit member variable, and throttle render loop if not vsync

    if (!SDL_WindowSupportsGPUPresentMode(device_, window, presentMode)) {
        std::println(stderr, "given mode not supported");
        // todo if it's mailbox, fallback to vsync or immediate.
        // host derive update rate from a present mode that we can actually use
        throw std::runtime_error("");
    }

    SDL_SetGPUSwapchainParameters(device_, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, presentMode);
    constexpr Uint32 kFramesInFlight = 2;
    SDL_SetGPUAllowedFramesInFlight(device_, kFramesInFlight);

    const SDL_DisplayMode* display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    std::println(stderr, "starting. display {:.2f} Hz",
                 display != nullptr ? display->refresh_rate : 0.0F);
}

Renderer::~Renderer() { SDL_WaitForGPUIdle(device_); }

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

    pipelines_.BuildPendingPipelines();
    auto toDraw = GetVerticesToDraw(drawInfo);

    SDL_GPUCommandBuffer* copyCommandBuffer = SDL_AcquireGPUCommandBuffer(device_);
    auto* copyPass = SDL_BeginGPUCopyPass(copyCommandBuffer);

    for (const auto& [pipelineKey, vertices] : toDraw.Vertices) {
        const GpuPipeline* pipeline = pipelines_.Resolve(pipelineKey);
        if (pipeline == nullptr) {
            std::println(stderr, "Tried to get an unloaded pipeline!");
            pipeline = pipelines_.Resolve(PipelineKey{0});
        }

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
        const GpuPipeline* pipeline = pipelines_.Resolve(draw.PipeKey);
        if (pipeline == nullptr) {
            std::println(stderr, "Tried to get an unloaded pipeline!");
            pipeline = pipelines_.Resolve(PipelineKey{0});
        }

        if (prevPipeKey != draw.PipeKey) {
            SDL_BindGPUGraphicsPipeline(renderPass, pipeline->Pipeline);
        }
        prevPipeKey = draw.PipeKey;

        SDL_GPUBufferBinding vertexBinding{
            .buffer = pipeline->VertexBuffer,
        };
        SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);

        ViewUniforms viewUniforms{
            .WindowSize = {w, h},
        };
        SDL_PushGPUVertexUniformData(commandBuffer, 0, &viewUniforms, sizeof(viewUniforms));

        SDL_DrawGPUPrimitives(renderPass, draw.NumVertices, 1, draw.FirstIndex, 0);
    }

    SDL_EndGPURenderPass(renderPass);
    SDL_SubmitGPUCommandBuffer(commandBuffer);
}

} // namespace panlid2
