#pragma once

#include "SdlHandles.hh"
#include "panlid2/textures/TextureKey.hh"
#include <SDL3/SDL_gpu.h>
#include <cstddef>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <mutex>
#include <string_view>
#include <vector>

namespace panlid2 {

struct Texture {
    TextureKey Key;
    glm::vec4 UvRect; // u0v0, u1v1
    glm::ivec2 PixelSize;
};

struct GpuTexture {
    SdlGpuTextureHandle Handle{};
};

class TextureStore {
  public:
    explicit TextureStore(SDL_GPUDevice* device);

    Texture Get(std::string_view path);
    void UploadPendingTextures();
    // Key 0 provides a default 1x1 white texture
    [[nodiscard]] const GpuTexture* Resolve(TextureKey key) const;

  private:
    Texture enqueueSurface(SdlSurfaceHandle surface);

    SDL_GPUDevice* device_;

    std::vector<SdlSurfaceHandle> pending_;
    std::mutex mut_;

    size_t nextKey_ = 0;
    std::vector<GpuTexture> uploaded_; // index = key
};

} // namespace panlid2
