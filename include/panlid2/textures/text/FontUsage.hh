#pragma once

#include <cstddef>
#include <functional>
#include <string>

namespace panlid2 {

struct FontUsage {
    std::string Path = "assets/fonts/GoogleSans-Regular.ttf";
    float Size = 20.0F;

    bool operator==(const FontUsage&) const = default;
};

} // namespace panlid2

template <> struct std::hash<panlid2::FontUsage> {
    std::size_t operator()(const panlid2::FontUsage& f) const noexcept {
        const std::size_t h1 = std::hash<std::string>{}(f.Path);
        const std::size_t h2 = std::hash<float>{}(f.Size);
        return h1 ^ (h2 + 0x9e3779b9U + (h1 << 6U) + (h1 >> 2U));
    }
};
