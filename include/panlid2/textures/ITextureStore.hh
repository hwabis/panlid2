#pragma once

#include "panlid2/textures/Texture.hh"
#include <string>

namespace panlid2 {

class ITextureStore {
  public:
    virtual ~ITextureStore() = default;
    virtual Texture Get(std::string path) = 0;
};

} // namespace panlid2
