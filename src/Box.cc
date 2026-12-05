#include "panlid2/DrawInfo.hh"
#include <optional>
#include <panlid2/Box.hh>

namespace panlid2 {

std::optional<DrawInfo> Box::CreateDrawInfo() {
    return DrawInfo{
        // todo use matrix
        .TopLeft = ToScreenSpace(),
        .Size = Size,
        .Color = Color,
    };
}

} // namespace panlid2
