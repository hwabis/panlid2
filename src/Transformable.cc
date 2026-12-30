#include "panlid2/graphics/transforms/Transformable.hh"
#include "panlid2/graphics/transforms/Easing.hh"
#include "panlid2/threading/ThreadSafety.hh"
#include "panlid2/timing/IClock.hh"
#include <utility>

namespace panlid2 {

void Transformable::ClearTransforms() {
    if (RequiresUpdateThread()) {
        EnsureUpdateThread();
    }

    transforms_.clear();
}

void Transformable::FinishTransforms() {
    if (RequiresUpdateThread()) {
        EnsureUpdateThread();
    }

    for (auto& t : transforms_) {
        t.Apply(1.0);
    }

    ClearTransforms();
}

void Transformable::update(const IClock& clock) {
    EnsureUpdateThread();

    const Duration now = clock.GetTime();

    for (auto& t : transforms_) {
        if (!t.ClockStartTime.has_value()) {
            t.ClockStartTime = now + t.Delay;
        }

        if (now < *t.ClockStartTime) {
            continue;
        }

        const Duration endTime = *t.ClockStartTime + t.Length;

        if (now >= endTime || t.Length <= Duration{0.0}) {
            t.Apply(1.0);
        } else {
            const double progress = (now - *t.ClockStartTime).count() / t.Length.count();
            t.Apply(ApplyEasing(t.Curve, progress));
        }
    }

    std::erase_if(transforms_, [&](const Transform& t) {
        return t.ClockStartTime.has_value() && now >= (*t.ClockStartTime + t.Length);
    });
}

void Transformable::enqueueTransform(Transform transform) {
    if (RequiresUpdateThread()) {
        EnsureUpdateThread();
    }

    // Cancel any existing transform targeting the same property at or after this one's start
    std::erase_if(transforms_, [&](const Transform& existing) {
        return existing.PropertyId == transform.PropertyId && existing.Delay >= transform.Delay;
    });

    transforms_.push_back(std::move(transform));
}

} // namespace panlid2
