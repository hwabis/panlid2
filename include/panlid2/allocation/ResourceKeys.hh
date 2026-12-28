#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace panlid2 {

template <typename Tag, typename T = size_t> struct StrongKey {
    T Key = 0;
    std::strong_ordering operator<=>(const StrongKey&) const = default;
};

using AudioGroupKey = StrongKey<struct AudioGroupTag, uint32_t>;
using SampleKey = StrongKey<struct SampleTag>;
using TextureKey = StrongKey<struct TextureTag>;
using PipelineKey = StrongKey<struct PipelineTag>;

} // namespace panlid2

template <typename Tag, typename T> struct std::hash<panlid2::StrongKey<Tag, T>> {
    std::size_t operator()(const panlid2::StrongKey<Tag, T>& k) const noexcept {
        return std::hash<T>{}(k.Key);
    }
};
