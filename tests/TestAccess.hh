#pragma once

#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include <vector>

namespace panlid2 {

struct TestAccess {
    static void LoadTree(Container& c) { c.loadTree(); }
    static void UpdateTree(Container& c) { c.updateTree(); }
    static std::vector<DrawInfo> DrawTree(Container& c) { return c.drawTree(); }
};

} // namespace panlid2
