#pragma once

#include "SdlHandles.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/pipelines/PipelineKey.hh"
#include <SDL3/SDL_gpu.h>
#include <cstddef>
#include <mutex>
#include <vector>

namespace panlid2 {

struct GpuPipeline {
    SdlGpuGraphicsPipelineHandle Pipeline;
    SdlGpuBufferHandle VertexBuffer;
    SdlGpuTransferBufferHandle TransferBuffer;
    PipelineDescription Desc;
};

// todo IPipelineStore, move this out of headers, to src
class PipelineStore {
  public:
    static constexpr size_t kMaxVertexBufferSize = 4ZU * 1024 * 1024;

    explicit PipelineStore(SDL_GPUDevice* device, SDL_GPUTextureFormat defaultColorFormat);

    PipelineKey Register(const PipelineDescription& description);
    void BuildPendingPipelines();
    // Key 0 provides a default passthrough pipeline
    [[nodiscard]] const GpuPipeline* Resolve(PipelineKey key) const;

  private:
    SDL_GPUDevice* device_;
    SDL_GPUTextureFormat defaultColorFormat_;

    std::vector<PipelineDescription> descriptions_; // index = key
    std::mutex descriptionsMut_;

    std::vector<GpuPipeline> built_; // index = key
};

} // namespace panlid2
