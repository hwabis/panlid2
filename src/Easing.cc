#include "panlid2/graphics/transforms/Easing.hh"
#include <cmath>
#include <numbers>

namespace panlid2 {

namespace {

constexpr double kElasticConst = (2.0 * std::numbers::pi) / 3.0;
constexpr double kElasticConst2 = (2.0 * std::numbers::pi) / 4.5;
constexpr double kBackConst = 1.70158;
constexpr double kBackConst2 = kBackConst * 1.525;

double EaseOutBounce(double t) {
    constexpr double kN1 = 7.5625;
    constexpr double kD1 = 2.75;

    if (t < 1.0 / kD1) {
        return kN1 * t * t;
    }
    if (t < 2.0 / kD1) {
        t -= 1.5 / kD1;
        return (kN1 * t * t) + 0.75;
    }
    if (t < 2.5 / kD1) {
        t -= 2.25 / kD1;
        return (kN1 * t * t) + 0.9375;
    }
    t -= 2.625 / kD1;
    return (kN1 * t * t) + 0.984375;
}

double EaseInBounce(double t) { return 1.0 - EaseOutBounce(1.0 - t); }

} // namespace

double ApplyEasing(Easing easing, double time) {
    if (time <= 0.0) {
        return 0.0;
    }

    if (time >= 1.0) {
        return 1.0;
    }

    switch (easing) {
    case Easing::None:
        return time;

    case Easing::In:
    case Easing::InQuad:
        return time * time;
    case Easing::Out:
    case Easing::OutQuad:
        return 1.0 - ((1.0 - time) * (1.0 - time));
    case Easing::InOutQuad:
        return time < 0.5 ? 2.0 * time * time : 1.0 - (std::pow(-2.0 * time + 2.0, 2.0) / 2.0);

    case Easing::InCubic:
        return time * time * time;
    case Easing::OutCubic:
        return 1.0 - std::pow(1.0 - time, 3.0);
    case Easing::InOutCubic:
        return time < 0.5 ? 4.0 * time * time * time
                          : 1.0 - (std::pow(-2.0 * time + 2.0, 3.0) / 2.0);

    case Easing::InQuart:
        return time * time * time * time;
    case Easing::OutQuart:
        return 1.0 - std::pow(1.0 - time, 4.0);
    case Easing::InOutQuart:
        return time < 0.5 ? 8.0 * time * time * time * time
                          : 1.0 - (std::pow(-2.0 * time + 2.0, 4.0) / 2.0);

    case Easing::InQuint:
        return time * time * time * time * time;
    case Easing::OutQuint:
        return 1.0 - std::pow(1.0 - time, 5.0);
    case Easing::InOutQuint:
        return time < 0.5 ? 16.0 * time * time * time * time * time
                          : 1.0 - (std::pow(-2.0 * time + 2.0, 5.0) / 2.0);

    case Easing::InSine:
        return 1.0 - std::cos((time * std::numbers::pi) / 2.0);
    case Easing::OutSine:
        return std::sin((time * std::numbers::pi) / 2.0);
    case Easing::InOutSine:
        return -(std::cos(std::numbers::pi * time) - 1.0) / 2.0;

    case Easing::InExpo:
        return std::pow(2.0, (10.0 * time) - 10.0);
    case Easing::OutExpo:
        return 1.0 - std::pow(2.0, -10.0 * time);
    case Easing::InOutExpo:
        return time < 0.5 ? std::pow(2.0, (20.0 * time) - 10.0) / 2.0
                          : (2.0 - std::pow(2.0, (-20.0 * time) + 10.0)) / 2.0;

    case Easing::InCirc:
        return 1.0 - std::sqrt(1.0 - (time * time));
    case Easing::OutCirc:
        return std::sqrt(1.0 - std::pow(time - 1.0, 2.0));
    case Easing::InOutCirc:
        return time < 0.5 ? (1.0 - std::sqrt(1.0 - std::pow(2.0 * time, 2.0))) / 2.0
                          : (std::sqrt(1.0 - std::pow((-2.0 * time) + 2.0, 2.0)) + 1.0) / 2.0;

    case Easing::InElastic:
        return -std::pow(2.0, (10.0 * time) - 10.0) *
               std::sin(((time * 10.0) - 10.75) * kElasticConst);
    case Easing::OutElastic:
        return (std::pow(2.0, -10.0 * time) * std::sin(((time * 10.0) - 0.75) * kElasticConst)) +
               1.0;
    case Easing::InOutElastic:
        return time < 0.5 ? -(std::pow(2.0, (20.0 * time) - 10.0) *
                              std::sin(((20.0 * time) - 11.125) * kElasticConst2)) /
                                2.0
                          : ((std::pow(2.0, (-20.0 * time) + 10.0) *
                              std::sin(((20.0 * time) - 11.125) * kElasticConst2)) /
                             2.0) +
                                1.0;

    case Easing::InBack:
        return ((kBackConst + 1.0) * time * time * time) - (kBackConst * time * time);
    case Easing::OutBack:
        return 1.0 + ((kBackConst + 1.0) * std::pow(time - 1.0, 3.0)) +
               (kBackConst * std::pow(time - 1.0, 2.0));
    case Easing::InOutBack:
        return time < 0.5 ? (std::pow(2.0 * time, 2.0) *
                             (((kBackConst2 + 1.0) * 2.0 * time) - kBackConst2)) /
                                2.0
                          : ((std::pow((2.0 * time) - 2.0, 2.0) *
                              (((kBackConst2 + 1.0) * ((time * 2.0) - 2.0)) + kBackConst2)) +
                             2.0) /
                                2.0;

    case Easing::InBounce:
        return EaseInBounce(time);
    case Easing::OutBounce:
        return EaseOutBounce(time);
    case Easing::InOutBounce:
        return time < 0.5 ? (1.0 - EaseOutBounce(1.0 - (2.0 * time))) / 2.0
                          : (1.0 + EaseOutBounce((2.0 * time) - 1.0)) / 2.0;
    }

    return time;
}

} // namespace panlid2
