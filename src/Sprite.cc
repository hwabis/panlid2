#include "panlid2/graphics/drawables/Sprite.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/pipelines/IPipelineStore.hh"
#include "panlid2/pipelines/RoundedBoxPipeline.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include <stdexcept>
#include <vector>

namespace panlid2 {

void Sprite::Load(const DependencyContainer& deps) {
    if (const auto* pipelines = deps.TryGet<IPipelineStore>()) {
        roundedBoxKey_ = pipelines->GetRoundedBoxKey();
    }
}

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
        if (!roundedBoxKey_.has_value()) {
            throw std::runtime_error(
                "Sprite with CornerRadius or BorderWidth was drawn before Load()");
        }

        info.CustomPipelineKey = roundedBoxKey_;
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
