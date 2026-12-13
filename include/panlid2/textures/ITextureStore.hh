#pragma once

#include "panlid2/textures/Texture.hh"
#include <string_view>

namespace panlid2 {

class ITextureStore {
  public:
    virtual ~ITextureStore() = default;
    virtual Texture Get(std::string_view path) = 0;
};

} // namespace panlid2
