#pragma once

#include "Pulse.spv.h"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/drawables/Box.hh"
#include "panlid2/pipelines/IPipelineStore.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include <chrono>
#include <cmath>
#include <optional>

struct PulseUniforms {
    float Time = 0.0F;
};

class PulsingBox : public panlid2::Box {
  protected:
    void OnLoad(const panlid2::DependencyContainer& deps) override {
        pipeline_ = deps.Get<panlid2::IPipelineStore>().Get({
            .Name = "PulseBox",
            .FragShaderBytecode = Pulse_spv,
            .UsesFragTexture = false,
            .UsesFragUniforms = true,
        });
    }

    void PopulateDrawInfo(panlid2::DrawInfo& info) const override {
        const double seconds = std::chrono::duration<double>(GetClock()->GetTime()).count();

        info.CustomPipelineKey = pipeline_;
        info.SetFragUniforms(PulseUniforms{
            .Time = static_cast<float>(std::fmod(seconds, 1000.0)),
        });
    }

  private:
    std::optional<panlid2::PipelineKey> pipeline_;
};
