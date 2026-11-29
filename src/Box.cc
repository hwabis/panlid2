#include "panlid2/DrawInfo.hh"
#include <optional>
#include <panlid2/Box.hh>

namespace panlid2 {

std::optional<DrawInfo> Box::OnDraw() {
    return DrawInfo{
        .Position = {100, 1000},
        .Width = 200,
        .Height = 100,
    };
}

} // namespace panlid2
