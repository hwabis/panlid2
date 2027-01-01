#pragma once

#include "SdlHandles.hh"
#include "panlid2/pipelines/IPipelineStore.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include <SDL3/SDL_gpu.h>
#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace panlid2 {

struct GpuPipeline {
    SdlGpuGraphicsPipelineHandle Pipeline;
    SdlGpuBufferHandle VertexBuffer;
    SdlGpuTransferBufferHandle TransferBuffer;
    PipelineDescription Desc;
};

class PipelineStore : public IPipelineStore {
  public:
    static constexpr size_t kMaxVertexBufferSize = 4ZU * 1024 * 1024;

    explicit PipelineStore(SDL_GPUDevice* device, SDL_GPUTextureFormat defaultColorFormat);

    PipelineKey Get(const PipelineDescription& description) override;
    void BuildPendingPipelines();

    static constexpr PipelineKey GetPassthroughKey() { return PipelineKey{0}; }
    static constexpr PipelineKey GetRoundedBoxKey() { return PipelineKey{1}; }
    [[nodiscard]] const GpuPipeline* Resolve(PipelineKey key) const;

  private:
    SDL_GPUDevice* device_;
    SDL_GPUTextureFormat defaultColorFormat_;

    std::unordered_map<std::string, PipelineKey> cachedKeys_;

    std::vector<PipelineDescription> descriptions_; // index = key
    std::mutex descriptionsMut_;

    std::vector<GpuPipeline> built_; // index = key
};

} // namespace panlid2
