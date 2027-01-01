#pragma once

#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/textures/Texture.hh"
#include <vector>

namespace panlid2 {

class Sprite : public Drawable {
  public:
    Texture Tex{};
    float CornerRadius = 0.0F;
    float BorderWidth = 0.0F;
    glm::vec4 BorderColor{0.0F, 0.0F, 0.0F, 0.0F};

  protected:
    void AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                     glm::vec2 drawSize) const override;
    [[nodiscard]] float GetAutoSizeOnAxis(int axis) const override;
};

} // namespace panlid2
