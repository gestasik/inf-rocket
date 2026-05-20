#pragma once

#include "Vec2.hpp"

#include <cstddef>
#include <limits>
#include <string>
#include <vector>

struct RocketConfig {
    double dryMassKg = 2'000.0;
    double fuelMassKg = 1'800.0;
    double fuelRateKgPerSec = 24.0;
    double exhaustVelocityMps = 3'200.0;
    double initialSpeedMps = 10'900.0;
    double launchAngleDeg = 0.0;
    double pitchDeg = 23.0; // 0 = по касательной, 90 = по нормали
    bool useMoonGravity = true;
    double moonGravityMultiplier = 1.0; // 1 ряльная, 10 увеличенная для наглядности
};

class Rocket {
public:
    enum class Status {
        Ready,
        Flying,
        CrashedIntoEarth,
        CrashedIntoMoon,
        ReachedMoon,
        OutOfBounds
    };

    explicit Rocket(RocketConfig config = {});

    void reset();
    void launch();

    void update(double dtSeconds, const Vec2& moonPositionForGravity, const Vec2& moonPositionForStatus);

    RocketConfig& config() { return config_; }
    const RocketConfig& config() const { return config_; }

    const Vec2& position() const { return position_; }
    const Vec2& velocity() const { return velocity_; }
    const std::vector<Vec2>& trajectory() const { return trajectory_; }
    double fuelRemainingKg() const { return fuelRemainingKg_; }
    double massKg() const { return config_.dryMassKg + fuelRemainingKg_; }
    Status status() const { return status_; }
    bool passedNearMoon() const { return passedNearMoon_; }
    double closestMoonDistanceMeters() const { return closestMoonDistanceMeters_; }
    double closestMoonAltitudeMeters() const;

    std::string statusText() const;

private:
    Vec2 launchRadialUnit() const;
    Vec2 burnDirection() const;

    static Vec2 earthGravityAcceleration(const Vec2& position);
    static Vec2 pointGravityAcceleration(const Vec2& position, const Vec2& source, double mu);

    void updateStatus(const Vec2& moonPosition);
    void addTrajectoryPointIfNeeded();

    RocketConfig config_;
    Vec2 position_;
    Vec2 velocity_;
    double fuelRemainingKg_{};
    bool passedNearMoon_ = false;
    double closestMoonDistanceMeters_ = std::numeric_limits<double>::infinity();
    Status status_{Status::Ready};
    std::vector<Vec2> trajectory_;
    static constexpr std::size_t maxTrajectoryPoints_ = 3000;
};
