#include "panlid2/DrawInfo.hh"
#include <optional>
#include <panlid2/Box.hh>

namespace panlid2 {

std::optional<DrawInfo> Box::CreateDrawInfo() {
    return DrawInfo{
        // todo anchor/origin dependent
        // todo this should be like screen position not local
        .TopLeft = Position,
        .Size = Size,
        .Color = Color,
    };
}

} // namespace panlid2
