#pragma once

#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/resources/ResourceKeys.hh"

namespace panlid2 {

class IPipelineStore {
  public:
    virtual ~IPipelineStore() = default;
    virtual PipelineKey Get(const PipelineDescription& description) = 0;

    [[nodiscard]] virtual PipelineKey GetRoundedBoxKey() const = 0;
};

} // namespace panlid2
