#pragma once

#include <cstddef>
#include <functional>

namespace panlid2 {

struct TextureKey {
    size_t Key = 0;
    bool operator==(const TextureKey&) const = default;
};

} // namespace panlid2

template <> struct std::hash<panlid2::TextureKey> {
    std::size_t operator()(const panlid2::TextureKey& k) const noexcept { return k.Key; }
};
