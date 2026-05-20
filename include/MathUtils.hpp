#pragma once

#include <algorithm>
#include <cmath>

namespace math {
    constexpr double PI = 3.14159265358979323846;

    inline double degToRad(double degrees) {
        return degrees * PI / 180.0;
    }

    inline double radToDeg(double radians) {
        return radians * 180.0 / PI;
    }

    inline double clamp(double value, double low, double high) {
        return std::max(low, std::min(value, high));
    }
}
