#pragma once

#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/transforms/Easing.hh"
#include "panlid2/graphics/transforms/TransformSequence.hh"
#include "panlid2/timing/IClock.hh"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <glm/glm.hpp>
#include <optional>
#include <ratio>
#include <type_traits>
#include <vector>

namespace panlid2 {

class Transformable {
  public:
    using Duration = std::chrono::duration<double, std::milli>;

    virtual ~Transformable() = default;

    // The field must belong to this object
    template <typename T>
    TransformSequence AddTransform(T& field, std::type_identity_t<T> endValue,
                                   Duration duration = Duration{0.0},
                                   Easing easing = Easing::None) {
        TransformSequence seq{*this};
        seq.AddTransform(field, endValue, duration, easing);
        return seq;
    }

    // Use to start a sequence with a Delay
    TransformSequence Delay(Duration delay) {
        TransformSequence seq{*this};
        seq.Delay(delay);
        return seq;
    }

    void ClearTransforms();
    void FinishTransforms();

  protected:
    // Whether changing transforms must happen on the update thread
    [[nodiscard]] virtual bool RequiresUpdateThread() const { return true; }

  private:
    friend class Drawable;
    friend class TransformSequence;
    friend struct TestAccess;

    struct Transform {
        uintptr_t PropertyId = 0;
        Duration Delay{0.0};
        Duration Length{0.0};
        std::optional<Duration> ClockStartTime; // nullopt until first update with a clock
        Easing Curve = Easing::None;
        std::function<void(double eased)> Apply;
    };

    void update(const IClock& clock);
    void enqueueTransform(Transform transform);

    std::vector<Transform> transforms_;
};

namespace detail {

inline float LerpValue(float a, float b, float t) { return std::lerp(a, b, t); }
inline glm::vec2 LerpValue(glm::vec2 a, glm::vec2 b, float t) { return glm::mix(a, b, t); }
inline glm::vec4 LerpValue(glm::vec4 a, glm::vec4 b, float t) { return glm::mix(a, b, t); }
inline Angle LerpValue(Angle a, Angle b, float t) {
    return Angle::FromDegrees(std::lerp(a.AsDegrees(), b.AsDegrees(), t));
}

} // namespace detail

template <typename T>
TransformSequence& TransformSequence::AddTransform(T& field, std::type_identity_t<T> endValue,
                                                   Duration duration, Easing easing) {
    target_->enqueueTransform({
        .PropertyId = reinterpret_cast<uintptr_t>(std::addressof(field)),
        .Delay = cursor_,
        .Length = duration,
        .Curve = easing,
        .Apply =
            [&field, endValue, startValue = std::optional<T>{}](double easedProgress) mutable {
                if (!startValue.has_value()) {
                    startValue = field;
                }

                field = easedProgress == 1.0 ? endValue
                                             : detail::LerpValue(*startValue, endValue,
                                                                 static_cast<float>(easedProgress));
            },
    });

    stepEnd_ = std::max(stepEnd_, cursor_ + duration);

    return *this;
}

} // namespace panlid2
