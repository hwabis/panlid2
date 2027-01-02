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

    // Ignored when a subclass draws with its own pipeline
    float CornerRadius = 0.0F;
    // Ignored when a subclass draws with its own pipeline
    float BorderWidth = 0.0F;
    // Ignored when a subclass draws with its own pipeline
    glm::vec4 BorderColor{0.0F, 0.0F, 0.0F, 0.0F};

  protected:
    void Load(const DependencyContainer& deps) final;
    virtual void OnLoad(const DependencyContainer& /*deps*/) {}
    virtual void PopulateDrawInfo(DrawInfo& /*info*/) const {}

    void AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                     glm::vec2 drawSize) const override;
    [[nodiscard]] float GetAutoSizeOnAxis(int axis) const override;

  private:
    std::optional<PipelineKey> roundedBoxKey_;
};

} // namespace panlid2
