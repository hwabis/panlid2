#include "panlid2/DrawInfo.hh"
#include <optional>
#include <panlid2/Box.hh>

namespace panlid2 {

std::optional<DrawInfo> Box::CreateDrawInfo() {
    // todo use actual drawable transform and stuff
    return DrawInfo{
        .TopLeft = {100, 100},
        .Size = {200, 100},
    };
}

} // namespace panlid2
