#pragma once

class PhysicsConstants {
public:
    static constexpr double earthRadius = 6'371'000.0;             // m
    static constexpr double earthMu = 3.986004418e14;              // m^3/s^2
    static constexpr double moonRadius = 1'737'400.0;              // m
    static constexpr double moonMu = 4.9048695e12;                 // m^3/s^2
    static constexpr double moonGravityVisualMultiplier = 10.0;    // 
    static constexpr double moonNearAltitude = 500'000.0;          // m от поверхности луны
    static constexpr double moonOrbitRadius = 384'400'000.0;       // m
    static constexpr double moonOrbitPeriod = 27.321661 * 86400.0; // s
};
