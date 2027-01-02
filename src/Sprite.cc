#include "panlid2/graphics/drawables/Sprite.hh"
#include "PipelineStore.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/pipelines/RoundedBoxPipeline.hh"
#include <vector>

namespace panlid2 {

void Sprite::AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                         glm::vec2 drawSize) const {
    const auto& r = Tex.UvRect;

    DrawInfo info{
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

    if (CornerRadius > 0.0F || BorderWidth > 0.0F) {
        info.PipeKey = PipelineStore::GetRoundedBoxKey();
        info.SetFragUniforms(RoundedUniforms{
            .BorderColor = BorderColor,
            .UvOrigin = info.Uv[0],
            .UvExtent = info.Uv[2] - info.Uv[0],
            .Size = drawSize,
            .CornerRadius = CornerRadius,
            .BorderWidth = BorderWidth,
        });
    }

    total.push_back(info);
}

float Sprite::GetAutoSizeOnAxis(int axis) const { return static_cast<float>(Tex.PixelSize[axis]); }

} // namespace panlid2
