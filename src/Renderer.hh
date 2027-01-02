#pragma once

#include "PipelineStore.hh"
#include "SdlHandles.hh"
#include "TextureStore.hh"
#include "panlid2/GameHostConfig.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/pipelines/IPipelineStore.hh"
#include "panlid2/textures/ITextureStore.hh"
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <span>

namespace panlid2 {

class Renderer {
  public:
    Renderer(SDL_Window* window, SDL_GPUDevice* device);
    ~Renderer();

    void Render(std::span<const DrawInfo> drawInfo);
    [[nodiscard]] ITextureStore& GetTextures() { return textures_; }
    [[nodiscard]] IPipelineStore& GetPipelines() { return pipelines_; }

    [[nodiscard]] FrameLimit SetFrameLimit(FrameLimit limit);

  private:
    // keep these members in order (raii dependencies)
    SDL_Window* window_;
    SDL_GPUDevice* device_;
    SdlGpuDeviceWindowClaim windowClaim_;
    PipelineStore pipelines_;
    TextureStore textures_;
    SdlGpuSamplerHandle defaultSampler_;

    FrameLimit currentLimit_ = FrameLimit::VSync; // SDL's presentmode is vsync by default
};

} // namespace panlid2
