#pragma once

#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/textures/Texture.hh"
#include <optional>

namespace panlid2 {

class Sprite : public Drawable {
  public:
    Texture Tex{};

  protected:
    [[nodiscard]] std::optional<DrawInfo> CreateDrawInfo(const glm::mat3& world,
                                                         glm::vec2 drawSize) const override;
    [[nodiscard]] float GetDrawSizeOnAxis(int axis) const override;
};

} // namespace panlid2
