#pragma once

#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/pipelines/IPipelineStore.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/threading/Scheduler.hh"
#include "panlid2/timing/IClock.hh"
#include <cstddef>
#include <vector>

namespace panlid2 {

struct TestAccess {
    static PipelineKey MakePipelineKey(size_t id = 0) { return PipelineKey{id}; }

    static void LoadTree(Container& c) {
        struct StubPipelineStore : IPipelineStore {
            PipelineKey Get(const PipelineDescription&) override { return MakePipelineKey(0); }
            [[nodiscard]] PipelineKey GetRoundedBoxKey() const override {
                return MakePipelineKey(1);
            }
        };

        static StubPipelineStore stubPipelines;
        static const DependencyContainer dummyDeps = [] {
            DependencyContainer deps;
            deps.Cache<IPipelineStore>(stubPipelines);
            return deps;
        }();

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
