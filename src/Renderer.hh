#pragma once

#include "SdlHandles.hh"
#include "panlid2/Configs.hh"
#include "panlid2/DrawInfo.hh"
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <span>

namespace panlid2 {

class Renderer {
  public:
    Renderer(RendererConfig config, SDL_Window* window);
    ~Renderer();

    void Render(std::span<const DrawInfo> drawInfo);

  private:
    SDL_Window* window_;
    SdlGpuDeviceHandle device_;
    SdlGpuDeviceWindowClaim windowClaim_;
    SdlGpuGraphicsPipelineHandle pipeline_;
    SdlGpuBufferHandle vertexBuffer_;
    SdlGpuTransferBufferHandle transferBuffer_;
    SDL_GPUTransferBufferLocation srcTransfer_{};
    SDL_GPUBufferRegion dstTransfer_{};
};

} // namespace panlid2
