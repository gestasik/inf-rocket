#include "Rocket.hpp"

#include "MathUtils.hpp"
#include "PhysicsConstants.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

Rocket::Rocket(RocketConfig config) : config_(config) {
    reset();
}

void Rocket::reset() {
    fuelRemainingKg_ = config_.fuelMassKg;
    status_ = Status::Ready;
    passedNearMoon_ = false;
    closestMoonDistanceMeters_ = std::numeric_limits<double>::infinity();
    trajectory_.clear();

    const Vec2 radial = launchRadialUnit();
    position_ = radial * (PhysicsConstants::earthRadius + 1.0);
    velocity_ = {0.0, 0.0};
    trajectory_.push_back(position_);
}

void Rocket::launch() {
    if (status_ != Status::Ready) {
        return;
    }

    const Vec2 radial = launchRadialUnit();
    const Vec2 tangent{-radial.y, radial.x};
    const double pitch = math::degToRad(config_.pitchDeg);
    const Vec2 launchDirection =
        (tangent * std::cos(pitch) + radial * std::sin(pitch)).normalized();

    position_ = radial * (PhysicsConstants::earthRadius + 1.0);
    velocity_ = launchDirection * config_.initialSpeedMps;
    fuelRemainingKg_ = config_.fuelMassKg;
    passedNearMoon_ = false;
    closestMoonDistanceMeters_ = std::numeric_limits<double>::infinity();
    trajectory_.clear();
    trajectory_.push_back(position_);
    status_ = Status::Flying;
}

void Rocket::update(double dtSeconds, const Vec2& moonPositionForGravity, const Vec2& moonPositionForStatus) {
    if (status_ != Status::Flying || dtSeconds <= 0.0) {
        return;
    }

    Vec2 acceleration = earthGravityAcceleration(position_);

    if (config_.useMoonGravity) {
        acceleration += pointGravityAcceleration(
            position_,
            moonPositionForGravity,
            PhysicsConstants::moonMu * config_.moonGravityMultiplier
        );
    }

    const double currentMass = massKg();
    if (fuelRemainingKg_ > 0.0 && currentMass > 1.0) {
        const double fuelToBurn = std::min(fuelRemainingKg_, config_.fuelRateKgPerSec * dtSeconds);
        const double actualFuelRate = fuelToBurn / dtSeconds;
        const double thrustNewtons = actualFuelRate * config_.exhaustVelocityMps;
        acceleration += burnDirection() * (thrustNewtons / currentMass);
        fuelRemainingKg_ -= fuelToBurn;
    }

    position_ += velocity_ * dtSeconds + acceleration * (0.5 * dtSeconds * dtSeconds);
    velocity_ += acceleration * dtSeconds;

    addTrajectoryPointIfNeeded();
    updateStatus(moonPositionForStatus);
}

double Rocket::closestMoonAltitudeMeters() const {
    return closestMoonDistanceMeters_ - PhysicsConstants::moonRadius;
}

std::string Rocket::statusText() const {
    switch (status_) {
        case Status::Ready: return "READY";
        case Status::Flying: return "FLYING";
        case Status::CrashedIntoEarth: return "CRASHED INTO EARTH";
        case Status::CrashedIntoMoon: return "CRASHED INTO MOON";
        case Status::ReachedMoon: return "LANDED ON MOON";
        case Status::OutOfBounds: return "OUT OF BOUNDS";
    }
    return "UNKNOWN";
}

Vec2 Rocket::launchRadialUnit() const {
    const double a = math::degToRad(config_.launchAngleDeg);
    return {std::cos(a), std::sin(a)};
}

Vec2 Rocket::burnDirection() const {
    const Vec2 radial = position_.normalized();
    const Vec2 tangent{-radial.y, radial.x};
    const double pitch = math::degToRad(config_.pitchDeg);
    return (tangent * std::cos(pitch) + radial * std::sin(pitch)).normalized();
}

Vec2 Rocket::earthGravityAcceleration(const Vec2& position) {
    return pointGravityAcceleration(position, {0.0, 0.0}, PhysicsConstants::earthMu);
}

Vec2 Rocket::pointGravityAcceleration(const Vec2& position, const Vec2& source, double mu) {
    const Vec2 delta = source - position;
    const double r2 = std::max(delta.lengthSquared(), 1.0);
    const double r = std::sqrt(r2);
    return delta * (mu / (r2 * r));
}

void Rocket::updateStatus(const Vec2& moonPosition) {
    const double distanceFromEarth = position_.length();
    const double distanceFromMoon = (position_ - moonPosition).length();

    closestMoonDistanceMeters_ = std::min(closestMoonDistanceMeters_, distanceFromMoon);

    const double landingCaptureDistance = PhysicsConstants::moonRadius + PhysicsConstants::moonNearAltitude;
    if (distanceFromMoon <= landingCaptureDistance) {
        passedNearMoon_ = true;

        Vec2 surfaceDirection = (position_ - moonPosition).normalized();
        if (surfaceDirection.lengthSquared() <= 1e-12) {
            surfaceDirection = {1.0, 0.0};
        }
        position_ = moonPosition + surfaceDirection * PhysicsConstants::moonRadius;
        velocity_ = {0.0, 0.0};
        status_ = Status::ReachedMoon;
        addTrajectoryPointIfNeeded();
        return;
    }

    if (distanceFromEarth <= PhysicsConstants::earthRadius) {
        status_ = Status::CrashedIntoEarth;
    } else if (distanceFromEarth > PhysicsConstants::moonOrbitRadius * 1.8) {
        status_ = Status::OutOfBounds;
    }
}

void Rocket::addTrajectoryPointIfNeeded() {
    if (trajectory_.empty() || (position_ - trajectory_.back()).length() > 1'000'000.0) {
        trajectory_.push_back(position_);
        if (trajectory_.size() > maxTrajectoryPoints_) {
            trajectory_.erase(trajectory_.begin());
        }
    }
}
