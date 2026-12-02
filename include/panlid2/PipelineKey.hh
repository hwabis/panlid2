#pragma once

#include <cstddef>
#include <functional>

namespace panlid2 {

struct PipelineKey {
    size_t Key = 0;
    bool operator==(const PipelineKey&) const = default;
};

} // namespace panlid2

template <> struct std::hash<panlid2::PipelineKey> {
    std::size_t operator()(const panlid2::PipelineKey& k) const noexcept { return k.Key; }
};
