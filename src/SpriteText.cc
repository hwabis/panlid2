#include "panlid2/graphics/SpriteText.hh"
#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/textures/text/FontMetrics.hh"
#include "panlid2/textures/text/FontStore.hh"
#include "panlid2/textures/text/FontUsage.hh"
#include "panlid2/textures/text/Glyph.hh"
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

std::array<glm::vec2, 4> RectToQuad(glm::vec2 topLeft, glm::vec2 bottomRight) {
    return {
        glm::vec2{topLeft.x, topLeft.y},         // top-left
        glm::vec2{bottomRight.x, topLeft.y},     // top-right
        glm::vec2{bottomRight.x, bottomRight.y}, // bottom-right
        glm::vec2{topLeft.x, bottomRight.y},     // bottom-left
    };
}

std::array<glm::vec2, 4> TransformRect(const glm::mat3& world, glm::vec2 topLeft,
                                       glm::vec2 bottomRight) {
    auto quad = RectToQuad(topLeft, bottomRight);

    for (glm::vec2& p : quad) {
        p = glm::vec2(world * glm::vec3{p.x, p.y, 1.0F});
    }

    return quad;
}

} // namespace

SpriteText::SpriteText(std::string text, FontUsage font)
    : text_(std::move(text)), font_(std::move(font)) {
    XSizing = SizingMode::Auto;
    YSizing = SizingMode::Auto;
}

void SpriteText::SetText(std::string text) {
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    rebuildLayout();
}

void SpriteText::SetFont(FontUsage font) {
    if (font_ == font) {
        return;
    }
    font_ = std::move(font);
    rebuildLayout();
}

void SpriteText::Load(const DependencyContainer& deps) {
    fontStore_ = &deps.Get<FontStore>();
    rebuildLayout();
}

void SpriteText::AddDrawInfo(std::vector<DrawInfo>& out, const glm::mat3& world,
                             glm::vec2 /*drawSize*/) const {
    for (const CharacterPart& part : parts_) {
        const glm::vec4& uv = part.Tex.UvRect;

        out.push_back(DrawInfo{
            .Quad = TransformRect(world, part.Pos, part.Pos + part.Tex.PixelSize),
            .Uv = RectToQuad({uv.x, uv.y}, {uv.z, uv.w}),
            .Color = Color,
            .TexKey = part.Tex.Key,
        });
    }
}

float SpriteText::GetDrawSizeOnAxis(int axis) const {
    const SizingMode mode = axis == 0 ? XSizing : YSizing;

    if (mode == SizingMode::Auto) {
        return textSize_[axis];
    }

    return Drawable::GetDrawSizeOnAxis(axis);
}

void SpriteText::rebuildLayout() {
    if (fontStore_ == nullptr) {
        return;
    }

    parts_.clear();
    parts_.reserve(text_.size());

    const FontMetrics metrics = fontStore_->GetMetrics(font_);
    float cursorX = 0.0F;

    for (const char c : text_) {
        const Glyph glyph = fontStore_->Get(font_, c);

        if (glyph.Tex.PixelSize.x > 0 && glyph.Tex.PixelSize.y > 0) {
            parts_.push_back(CharacterPart{
                .Tex = glyph.Tex,
                .Pos =
                    {
                        static_cast<int>(std::lround(cursorX + glyph.Offset.x)),
                        static_cast<int>(std::lround(metrics.Ascent + glyph.Offset.y)),
                    },
            });
        }

        cursorX += glyph.Advance;
    }

    textSize_ = {cursorX, metrics.Ascent + metrics.Descent};
}

} // namespace panlid2
