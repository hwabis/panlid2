#pragma once

#include "SdlHandles.hh"
#include "panlid2/allocation/ResourceKeys.hh"
#include "panlid2/textures/ITextureStore.hh"
#include "panlid2/textures/Texture.hh"
#include <SDL3/SDL_gpu.h>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace panlid2 {

struct GpuTexture {
    SdlGpuTextureHandle Handle{};
};

class TextureStore : public ITextureStore {
  public:
    explicit TextureStore(SDL_GPUDevice* device);

    Texture Get(std::string path) override;
    Texture Create(std::span<const uint8_t> rgbaPixels, glm::ivec2 size) override;

    void UploadPendingTextures();
    // Key 0 provides a 1x1 white texture
    // Key 1 provides a 1x1 magenta texture
    [[nodiscard]] const GpuTexture* Resolve(TextureKey key) const;

  private:
    Texture enqueueSurface(SdlSurfaceHandle surface);

    SDL_GPUDevice* device_;

    std::vector<SdlSurfaceHandle> pending_;
    std::mutex pendingMut_;

    size_t nextKey_ = 0;
    std::vector<GpuTexture> uploaded_; // index = key

    Texture defaultMagenta_;

    std::string basePath_;
    std::unordered_map<std::string, Texture> cachedPaths_;
    std::mutex cacheMut_;
};

} // namespace panlid2
