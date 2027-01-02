#pragma once

#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/textures/Texture.hh"
#include <optional>
#include <vector>

namespace panlid2 {

class Sprite : public Drawable {
  public:
    Texture Tex;
    float CornerRadius = 0.0F;
    float BorderWidth = 0.0F;
    glm::vec4 BorderColor{0.0F, 0.0F, 0.0F, 0.0F};

  protected:
    // note: anybody inheriting Sprite and override this has to do Sprite::Load.
    // todo make sprite override LoadInternal or something
    void Load(const DependencyContainer& deps) override;
    void AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                     glm::vec2 drawSize) const override;
    [[nodiscard]] float GetAutoSizeOnAxis(int axis) const override;

  private:
    std::optional<PipelineKey> roundedBoxKey_;
};

} // namespace panlid2
