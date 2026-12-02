#pragma once

#include <cstddef>
#include <optional>

namespace panlid2 {

struct PipelineHandle {
    std::optional<size_t> Key;
};

} // namespace panlid2
