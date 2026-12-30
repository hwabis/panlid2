#include "panlid2/graphics/transforms/TransformSequence.hh"
#include <algorithm>

namespace panlid2 {

TransformSequence& TransformSequence::Then() {
    cursor_ = stepEnd_;
    return *this;
}

TransformSequence& TransformSequence::Delay(Duration delay) {
    cursor_ += delay;
    stepEnd_ = std::max(stepEnd_, cursor_);
    return *this;
}

} // namespace panlid2
