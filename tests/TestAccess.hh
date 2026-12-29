#pragma once

#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/threading/Scheduler.hh"
#include "panlid2/timing/IClock.hh"
#include <vector>

namespace panlid2 {

struct TestAccess {
    static void LoadTree(Container& c) {
        const static DependencyContainer dummyDeps;
        c.loadTree(dummyDeps);
    }
    static void LoadTree(Container& c, const DependencyContainer& deps) { c.loadTree(deps); }
    static void UpdateTree(Container& c) { c.updateTree(); }
    static void DrawTree(Container& c, std::vector<DrawInfo>& drawInfo) {
        c.drawTree(drawInfo, glm::mat3{1.0F}, glm::vec2{0.0F});
    }
    static void UpdateScheduler(Scheduler& scheduler, const IClock& clock) {
        scheduler.update(clock);
    }
};

} // namespace panlid2
