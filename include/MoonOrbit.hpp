#pragma once

#include "MathUtils.hpp"
#include "PhysicsConstants.hpp"
#include "Vec2.hpp"

#include <cmath>

class MoonOrbit {
public:
    explicit MoonOrbit(double initialTimeDays = 4.0)
        : initialTimeSeconds_(initialTimeDays * 86400.0) {}

    void setInitialTimeDays(double days) {
        initialTimeSeconds_ = days * 86400.0;
    }

    double initialTimeDays() const {
        return initialTimeSeconds_ / 86400.0;
    }

    double angleAt(double simulationTimeSeconds) const {
        const double omega = 2.0 * math::PI / PhysicsConstants::moonOrbitPeriod;
        return omega * (initialTimeSeconds_ + simulationTimeSeconds);
    }

    Vec2 positionAt(double simulationTimeSeconds) const {
        const double a = angleAt(simulationTimeSeconds);
        return {
            PhysicsConstants::moonOrbitRadius * std::cos(a),
            PhysicsConstants::moonOrbitRadius * std::sin(a)
        };
    }

private:
    double initialTimeSeconds_{};
};
