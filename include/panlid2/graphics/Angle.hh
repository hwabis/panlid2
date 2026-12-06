#pragma once

#include <glm/trigonometric.hpp>

namespace panlid2 {

struct Angle {
    // Clockwise
    float Radians{};

    static constexpr Angle FromDegrees(float degrees) { return {glm::radians(degrees)}; }
    [[nodiscard]] constexpr float AsDegrees() const { return glm::degrees(Radians); }
    void SetDegrees(float degrees) { Radians = glm::radians(degrees); }

    constexpr Angle operator+(Angle other) const { return {Radians + other.Radians}; }
    constexpr Angle operator-(Angle other) const { return {Radians - other.Radians}; }
    constexpr Angle operator*(float scalar) const { return {Radians * scalar}; }
    Angle& operator+=(Angle other) {
        Radians += other.Radians;
        return *this;
    }
    Angle& operator-=(Angle other) {
        Radians -= other.Radians;
        return *this;
    }
};

} // namespace panlid2
