#include "panlid2/graphics/Sprite.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/graphics/SizingMode.hh"
#include <optional>

namespace panlid2 {

[[nodiscard]] std::optional<DrawInfo> Sprite::CreateDrawInfo(const glm::mat3& world,
                                                             glm::vec2 drawSize) const {
    const auto& r = Tex.UvRect;

    return DrawInfo{
        .Quad = ComputeScreenSpaceDrawQuad(world, drawSize),
        .Uv =
            {
                glm::vec2{r.x, r.y},
                glm::vec2{r.z, r.y},
                glm::vec2{r.z, r.w},
                glm::vec2{r.x, r.w},
            },
        .Color = Color,
        .TexKey = Tex.Key,
    };
}

float Sprite::GetDrawSizeOnAxis(int axis) const {
    const SizingMode mode = axis == 0 ? XSizing : YSizing;

    if (mode == SizingMode::Auto) {
        return static_cast<float>(Tex.PixelSize[axis]);
    }

    return Drawable::GetDrawSizeOnAxis(axis);
}

} // namespace panlid2
