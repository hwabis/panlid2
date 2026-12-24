#pragma once

#include "panlid2/textures/Texture.hh"
#include <cstdint>
#include <span>
#include <string>

namespace panlid2 {

class ITextureStore {
  public:
    virtual ~ITextureStore() = default;
    virtual Texture Get(std::string path) = 0;
    virtual Texture Create(std::span<const uint8_t> rgbaPixels, glm::ivec2 size) = 0;
};

} // namespace panlid2
