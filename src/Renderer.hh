#pragma once

#include "SdlHandles.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/pipelines/PipelineKey.hh"
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <span>
#include <vector>

namespace panlid2 {

struct GpuPipeline {
    SdlGpuGraphicsPipelineHandle Pipeline;
    SdlGpuBufferHandle VertexBuffer;
    SdlGpuTransferBufferHandle TransferBuffer;
    PipelineDescription Desc;
};

class Renderer {
  public:
    Renderer(RendererConfig config, SDL_Window* window);
    ~Renderer();

    // todo there should be... someone else responsible for this. some kind of texture store
    PipelineKey RegisterPipeline(const PipelineDescription& description);
    void Render(std::span<const DrawInfo> drawInfo);

  private:
    SDL_Window* window_;
    SdlGpuDeviceHandle device_;
    SdlGpuDeviceWindowClaim windowClaim_;
    std::vector<GpuPipeline> pipelines_;
};

} // namespace panlid2
