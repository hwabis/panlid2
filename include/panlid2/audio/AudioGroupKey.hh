#pragma once

#include <cstdint>

namespace panlid2 {

struct AudioGroupKey {
    uint32_t Key = 0;
    bool operator==(const AudioGroupKey&) const = default;
};

} // namespace panlid2
