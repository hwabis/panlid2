#include "panlid2/graphics/DrawInfo.hh"
#include <optional>
#include <panlid2/graphics/Box.hh>

namespace panlid2 {

std::optional<DrawInfo> Box::CreateDrawInfo() {
    return DrawInfo{
        .Quad = GetScreenSpaceDrawQuad(),
        .Color = Color,
    };
}

} // namespace panlid2
