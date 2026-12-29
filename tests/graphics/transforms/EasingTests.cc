#include "panlid2/graphics/transforms/Easing.hh"
#include <algorithm>
#include <array>
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <utility>

using namespace panlid2;
using Catch::Matchers::WithinAbs;

namespace {

constexpr int kSamples = 1000;

// Keep in sync with ApplyEasing
constexpr std::array kAll{
    Easing::None,        Easing::In,         Easing::InQuad,       Easing::Out,
    Easing::OutQuad,     Easing::InOutQuad,  Easing::InCubic,      Easing::OutCubic,
    Easing::InOutCubic,  Easing::InQuart,    Easing::OutQuart,     Easing::InOutQuart,
    Easing::InQuint,     Easing::OutQuint,   Easing::InOutQuint,   Easing::InSine,
    Easing::OutSine,     Easing::InOutSine,  Easing::InExpo,       Easing::OutExpo,
    Easing::InOutExpo,   Easing::InCirc,     Easing::OutCirc,      Easing::InOutCirc,
    Easing::InElastic,   Easing::OutElastic, Easing::InOutElastic, Easing::InBack,
    Easing::OutBack,     Easing::InOutBack,  Easing::InBounce,     Easing::OutBounce,
    Easing::InOutBounce,
};

// Families where Out(t) == 1 - In(1 - t)
constexpr std::array<std::pair<Easing, Easing>, 10> kMirrored{{
    {Easing::InQuad, Easing::OutQuad},
    {Easing::InCubic, Easing::OutCubic},
    {Easing::InQuart, Easing::OutQuart},
    {Easing::InQuint, Easing::OutQuint},
    {Easing::InSine, Easing::OutSine},
    {Easing::InExpo, Easing::OutExpo},
    {Easing::InCirc, Easing::OutCirc},
    {Easing::InElastic, Easing::OutElastic},
    {Easing::InBack, Easing::OutBack},
    {Easing::InBounce, Easing::OutBounce},
}};

// Easings that never go backwards (Back overshoots, Elastic and Bounce oscillate on purpose)
constexpr std::array kMonotonic{
    Easing::None,       Easing::In,        Easing::Out,        Easing::InQuad,
    Easing::OutQuad,    Easing::InOutQuad, Easing::InCubic,    Easing::OutCubic,
    Easing::InOutCubic, Easing::InQuart,   Easing::OutQuart,   Easing::InOutQuart,
    Easing::InQuint,    Easing::OutQuint,  Easing::InOutQuint, Easing::InSine,
    Easing::OutSine,    Easing::InOutSine, Easing::InExpo,     Easing::OutExpo,
    Easing::InOutExpo,  Easing::InCirc,    Easing::OutCirc,    Easing::InOutCirc,
};

double Sample(int i) { return static_cast<double>(i) / kSamples; }

} // namespace

TEST_CASE("Every easing starts at 0 and ends at 1", "[Easing]") {
    for (const Easing easing : kAll) {
        INFO("easing " << static_cast<int>(easing));
        REQUIRE(ApplyEasing(easing, 0.0) == 0.0);
        REQUIRE(ApplyEasing(easing, 1.0) == 1.0);
    }
}

TEST_CASE("Times outside 0 to 1 are clamped to the endpoints", "[Easing]") {
    for (const Easing easing : kAll) {
        INFO("easing " << static_cast<int>(easing));
        REQUIRE(ApplyEasing(easing, -0.5) == 0.0);
        REQUIRE(ApplyEasing(easing, 1.5) == 1.0);
    }
}

TEST_CASE("The curve itself lands next to the endpoints, not only the clamp", "[Easing]") {
    constexpr double kNear = 1e-9;
    constexpr double kTolerance = 2e-3;

    for (const Easing easing : kAll) {
        INFO("easing " << static_cast<int>(easing));
        REQUIRE_THAT(ApplyEasing(easing, kNear), WithinAbs(0.0, kTolerance));
        REQUIRE_THAT(ApplyEasing(easing, 1.0 - kNear), WithinAbs(1.0, kTolerance));
    }
}

TEST_CASE("None is linear", "[Easing]") {
    for (int i = 0; i <= kSamples; ++i) {
        REQUIRE_THAT(ApplyEasing(Easing::None, Sample(i)), WithinAbs(Sample(i), 1e-12));
    }
}

TEST_CASE("In and Out are the quadratic easings", "[Easing]") {
    for (int i = 0; i <= kSamples; ++i) {
        REQUIRE(ApplyEasing(Easing::In, Sample(i)) == ApplyEasing(Easing::InQuad, Sample(i)));
        REQUIRE(ApplyEasing(Easing::Out, Sample(i)) == ApplyEasing(Easing::OutQuad, Sample(i)));
    }
}

TEST_CASE("A few known values", "[Easing]") {
    REQUIRE_THAT(ApplyEasing(Easing::InQuad, 0.5), WithinAbs(0.25, 1e-12));
    REQUIRE_THAT(ApplyEasing(Easing::OutQuad, 0.5), WithinAbs(0.75, 1e-12));
    REQUIRE_THAT(ApplyEasing(Easing::InOutQuad, 0.25), WithinAbs(0.125, 1e-12));
    REQUIRE_THAT(ApplyEasing(Easing::InCubic, 0.5), WithinAbs(0.125, 1e-12));
    REQUIRE_THAT(ApplyEasing(Easing::OutCubic, 0.5), WithinAbs(0.875, 1e-12));
}

TEST_CASE("Out is In played backwards", "[Easing]") {
    for (const auto& [in, out] : kMirrored) {
        INFO("in " << static_cast<int>(in) << ", out " << static_cast<int>(out));
        for (int i = 0; i <= kSamples; ++i) {
            const double t = Sample(i);
            REQUIRE_THAT(ApplyEasing(out, t), WithinAbs(1.0 - ApplyEasing(in, 1.0 - t), 1e-9));
        }
    }
}

TEST_CASE("InOut easings are symmetric around the middle", "[Easing]") {
    constexpr std::array kInOut{
        Easing::InOutQuad, Easing::InOutCubic,  Easing::InOutQuart, Easing::InOutQuint,
        Easing::InOutSine, Easing::InOutExpo,   Easing::InOutCirc,  Easing::InOutElastic,
        Easing::InOutBack, Easing::InOutBounce,
    };

    for (const Easing easing : kInOut) {
        INFO("easing " << static_cast<int>(easing));
        REQUIRE_THAT(ApplyEasing(easing, 0.5), WithinAbs(0.5, 1e-9));
        for (int i = 0; i <= kSamples; ++i) {
            const double t = Sample(i);
            REQUIRE_THAT(ApplyEasing(easing, t) + ApplyEasing(easing, 1.0 - t),
                         WithinAbs(1.0, 1e-9));
        }
    }
}

TEST_CASE("The smooth easings never go backwards", "[Easing]") {
    for (const Easing easing : kMonotonic) {
        INFO("easing " << static_cast<int>(easing));
        double previous = ApplyEasing(easing, 0.0);
        for (int i = 1; i <= kSamples; ++i) {
            const double current = ApplyEasing(easing, Sample(i));
            REQUIRE(current >= previous - 1e-12);
            previous = current;
        }
    }
}

TEST_CASE("Back overshoots on purpose", "[Easing]") {
    double highest = 0.0;
    double lowest = 0.0;
    for (int i = 0; i <= kSamples; ++i) {
        highest = std::max(highest, ApplyEasing(Easing::OutBack, Sample(i)));
        lowest = std::min(lowest, ApplyEasing(Easing::InBack, Sample(i)));
    }

    REQUIRE(highest > 1.0);
    REQUIRE(lowest < 0.0);
}

TEST_CASE("Bounce stays within 0 to 1", "[Easing]") {
    for (const Easing easing : {Easing::InBounce, Easing::OutBounce, Easing::InOutBounce}) {
        for (int i = 0; i <= kSamples; ++i) {
            const double value = ApplyEasing(easing, Sample(i));
            REQUIRE(value >= -1e-12);
            REQUIRE(value <= 1.0 + 1e-12);
        }
    }
}
