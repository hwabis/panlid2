#include "panlid2/graphics/Sprite.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/graphics/SizingMode.hh"
#include <vector>

namespace panlid2 {

void Sprite::AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                         glm::vec2 drawSize) const {
    const auto& r = Tex.UvRect;

    total.push_back({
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
    });
}

float Sprite::GetDrawSizeOnAxis(int axis) const {
    const SizingMode mode = axis == 0 ? XSizing : YSizing;

    if (mode == SizingMode::Auto) {
        return static_cast<float>(Tex.PixelSize[axis]);
    }

    return Drawable::GetDrawSizeOnAxis(axis);
}

} // namespace panlid2
