#pragma once

#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/pipelines/PipelineKey.hh"

namespace panlid2 {

class IPipelineStore {
  public:
    virtual ~IPipelineStore() = default;
    virtual PipelineKey Register(const PipelineDescription& description) = 0;
};

} // namespace panlid2
