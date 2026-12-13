#include "panlid2/graphics/Sprite.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include <optional>

namespace panlid2 {

[[nodiscard]] std::optional<DrawInfo> Sprite::CreateDrawInfo() const {
    const auto& r = Tex.UvRect;

    return DrawInfo{
        .Quad = GetScreenSpaceDrawQuad(),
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

} // namespace panlid2
