#pragma once

#include "panlid2/graphics/transforms/Easing.hh"
#include <chrono>
#include <ratio>
#include <type_traits>

namespace panlid2 {

class Transformable;

class TransformSequence {
  public:
    using Duration = std::chrono::duration<double, std::milli>;

    template <typename T>
    TransformSequence& AddTransform(T& field, std::type_identity_t<T> endValue, Duration duration,
                                    Easing easing);
    TransformSequence& Then();                // cursor_ = stepEnd_
    TransformSequence& Delay(Duration delay); // cursor_ += delay

  private:
    friend class Transformable;
    explicit TransformSequence(Transformable& target) : target_(&target) {}

    Transformable* target_;
    Duration cursor_{0.0};  // where the next added transform starts
    Duration stepEnd_{0.0}; // latest end among the transforms added since the last Then
};

} // namespace panlid2
