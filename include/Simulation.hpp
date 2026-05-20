#pragma once

#include "Body.hpp"
#include "MoonOrbit.hpp"
#include "Rocket.hpp"
#include "Vec2.hpp"

class Simulation {
public:
    Simulation();

    void update(double realDtSeconds);

    void resetRocket();
    void launchRocket();
    void applyMoonTransferPreset();
    void applyMoonLandingPreset();

    const Body& earth() const { return earth_; }
    const Body& moon() const { return moon_; }
    MoonOrbit& moonOrbit() { return moonOrbit_; }
    const MoonOrbit& moonOrbit() const { return moonOrbit_; }
    Rocket& rocket() { return rocket_; }
    const Rocket& rocket() const { return rocket_; }

    bool paused() const { return paused_; }
    void togglePause() { paused_ = !paused_; }

    double timeScale() const { return timeScale_; }
    void multiplyTimeScale(double factor);

    double simulationTimeSeconds() const { return simulationTimeSeconds_; }
    double fixedPhysicsStepSeconds() const { return fixedPhysicsStepSeconds_; }
    Vec2 currentMoonPosition() const;

private:
    void advanceFixedStep(double dtSeconds);

    static double lunarTransferSpeed();
    static double lunarTransferMoonInitialDays(double launchAngleDeg);

    Body earth_;
    Body moon_;
    MoonOrbit moonOrbit_;
    Rocket rocket_;
    bool paused_ = false;
    double timeScale_ = 4'000.0; 
    double simulationTimeSeconds_ = 0.0;
    double accumulatedSimulationSeconds_ = 0.0;
    static constexpr double fixedPhysicsStepSeconds_ = 2.0;
    static constexpr int maxPhysicsStepsPerFrame_ = 2500;
};
