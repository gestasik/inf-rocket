#include "Simulation.hpp"

#include "MathUtils.hpp"
#include "PhysicsConstants.hpp"

#include <algorithm>
#include <cmath>

Simulation::Simulation()
    : earth_("Earth", PhysicsConstants::earthRadius, sf::Color(70, 130, 255)),
      moon_("Moon", PhysicsConstants::moonRadius, sf::Color(190, 190, 190)),
      moonOrbit_(4.0),
      rocket_(RocketConfig{}) {}

void Simulation::update(double realDtSeconds) {
    if (paused_ || rocket_.status() != Rocket::Status::Flying || realDtSeconds <= 0.0) {
        return;
    }

    const double safeRealDtSeconds = std::min(realDtSeconds, 0.25);
    accumulatedSimulationSeconds_ += safeRealDtSeconds * timeScale_;

    const int requiredSteps = static_cast<int>(
        accumulatedSimulationSeconds_ / fixedPhysicsStepSeconds_
    );

    if (requiredSteps <= 0) {
        return;
    }

    if (requiredSteps <= maxPhysicsStepsPerFrame_) {
        for (int i = 0; i < requiredSteps; ++i) {
            advanceFixedStep(fixedPhysicsStepSeconds_);
            accumulatedSimulationSeconds_ -= fixedPhysicsStepSeconds_;
        }
    } else {
        const double adaptiveStep =
            accumulatedSimulationSeconds_ / static_cast<double>(maxPhysicsStepsPerFrame_);

        for (int i = 0; i < maxPhysicsStepsPerFrame_; ++i) {
            advanceFixedStep(adaptiveStep);
        }

        accumulatedSimulationSeconds_ = 0.0;
    }
}

void Simulation::resetRocket() {
    rocket_.reset();
    simulationTimeSeconds_ = 0.0;
    accumulatedSimulationSeconds_ = 0.0;
}

void Simulation::launchRocket() {
    simulationTimeSeconds_ = 0.0;
    accumulatedSimulationSeconds_ = 0.0;
    rocket_.launch();
}

void Simulation::applyMoonTransferPreset() {
    RocketConfig& config = rocket_.config();
    config.launchAngleDeg = 0.0;
    config.pitchDeg = 0.0;
    config.initialSpeedMps = lunarTransferSpeed() - 1'100.0;
    config.dryMassKg = 2'000.0;
    config.fuelMassKg = 1'000.0;
    config.fuelRateKgPerSec = 30.0;
    config.exhaustVelocityMps = 3'200.0;
    config.useMoonGravity = true;
    config.moonGravityMultiplier = 1.0;
    moonOrbit_.setInitialTimeDays(10.487);
    resetRocket();
}


void Simulation::applyMoonLandingPreset() {
    RocketConfig& config = rocket_.config();
    config.launchAngleDeg = 0.0;
    config.pitchDeg = 0.0;
    config.initialSpeedMps = lunarTransferSpeed() - 1'100.0;
    config.dryMassKg = 2'000.0;
    config.fuelMassKg = 1'000.0;
    config.fuelRateKgPerSec = 30.0;
    config.exhaustVelocityMps = 3'200.0;
    config.useMoonGravity = true;
    config.moonGravityMultiplier = 1.0;
    moonOrbit_.setInitialTimeDays(10.487);
    resetRocket();
}

void Simulation::multiplyTimeScale(double factor) {
    timeScale_ = math::clamp(timeScale_ * factor, 100.0, 200'000.0);
}

Vec2 Simulation::currentMoonPosition() const {
    return moonOrbit_.positionAt(simulationTimeSeconds_);
}

void Simulation::advanceFixedStep(double dtSeconds) {
    const double currentTime = simulationTimeSeconds_;
    const double nextTime = simulationTimeSeconds_ + dtSeconds;

    const Vec2 moonPositionForGravity = moonOrbit_.positionAt(currentTime);
    const Vec2 moonPositionForStatus = moonOrbit_.positionAt(nextTime);

    rocket_.update(dtSeconds, moonPositionForGravity, moonPositionForStatus);
    simulationTimeSeconds_ = nextTime;
}

double Simulation::lunarTransferSpeed() {
    const double perigee = PhysicsConstants::earthRadius + 1.0;
    const double apogee = PhysicsConstants::moonOrbitRadius;
    const double semiMajorAxis = 0.5 * (perigee + apogee);
    return std::sqrt(PhysicsConstants::earthMu * (2.0 / perigee - 1.0 / semiMajorAxis));
}

double Simulation::lunarTransferMoonInitialDays(double launchAngleDeg) {
    const double perigee = PhysicsConstants::earthRadius + 1.0;
    const double apogee = PhysicsConstants::moonOrbitRadius;
    const double semiMajorAxis = 0.5 * (perigee + apogee);
    const double transferTime = math::PI * std::sqrt((semiMajorAxis * semiMajorAxis * semiMajorAxis) / PhysicsConstants::earthMu);
    const double moonAngularSpeed = 2.0 * math::PI / PhysicsConstants::moonOrbitPeriod;
    const double leadAngle = moonAngularSpeed * transferTime;
    const double targetApogeeAngle = math::degToRad(launchAngleDeg + 180.0);
    double moonInitialAngle = targetApogeeAngle - leadAngle;

    while (moonInitialAngle < 0.0) {
        moonInitialAngle += 2.0 * math::PI;
    }
    while (moonInitialAngle >= 2.0 * math::PI) {
        moonInitialAngle -= 2.0 * math::PI;
    }

    return moonInitialAngle / (2.0 * math::PI) * (PhysicsConstants::moonOrbitPeriod / 86400.0);
}
