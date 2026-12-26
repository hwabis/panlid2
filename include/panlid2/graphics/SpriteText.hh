#pragma once

#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/textures/Texture.hh"
#include "panlid2/textures/text/FontUsage.hh"
#include <glm/vec2.hpp>
#include <string>
#include <vector>

namespace panlid2 {

class FontStore;

class SpriteText : public Drawable {
  public:
    explicit SpriteText(std::string text = {}, FontUsage font = {});

    void SetText(std::string text);
    [[nodiscard]] const std::string& GetText() const { return text_; }

    void SetFont(FontUsage font);
    [[nodiscard]] const FontUsage& GetFont() const { return font_; }

  protected:
    void Load(const DependencyContainer& deps) override;
    void AddDrawInfo(std::vector<DrawInfo>& out, const glm::mat3& world,
                     glm::vec2 drawSize) const override;
    [[nodiscard]] float GetAutoSizeOnAxis(int axis) const override;

  private:
    struct CharacterPart {
        Texture Tex{};
        glm::ivec2 Pos{};
    };

    void rebuildLayout();

    std::string text_;
    FontUsage font_{};
    glm::vec2 textSize_{};
    FontStore* fontStore_ = nullptr;
    std::vector<CharacterPart> parts_;
};

} // namespace panlid2
