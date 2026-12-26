#pragma once

namespace panlid2 {

struct FontMetrics {
    float Ascent{};  // top of box -> baseline (positive go down)
    float Descent{}; // baseline -> bottom of box (positive go down)
};

} // namespace panlid2
