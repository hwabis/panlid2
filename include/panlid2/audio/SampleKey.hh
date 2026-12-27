#pragma once

#include <cstddef>
#include <functional>

namespace panlid2 {

struct SampleKey {
    size_t Key = 0;
    bool operator==(const SampleKey&) const = default;
};

} // namespace panlid2

template <> struct std::hash<panlid2::SampleKey> {
    std::size_t operator()(const panlid2::SampleKey& k) const noexcept { return k.Key; }
};
