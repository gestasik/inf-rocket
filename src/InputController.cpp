#include "InputController.hpp"

#include "MathUtils.hpp"
#include "PhysicsConstants.hpp"

#include <algorithm>

void InputController::handleEvent(const sf::Event& event, sf::RenderWindow& window, Simulation& simulation, const Renderer& renderer) {
    if (event.type == sf::Event::Closed) {
        window.close();
        return;
    }

    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        if (simulation.rocket().status() == Rocket::Status::Ready) {
            const double angle = renderer.angleFromScreenPoint({event.mouseButton.x, event.mouseButton.y});
            simulation.rocket().config().launchAngleDeg = normalizeDegrees(angle);
            simulation.resetRocket();
        }
        return;
    }

    if (event.type != sf::Event::KeyPressed) {
        return;
    }

    RocketConfig& config = simulation.rocket().config();
    const bool canEditLaunch = simulation.rocket().status() == Rocket::Status::Ready;

    switch (event.key.code) {
        case sf::Keyboard::Escape:
            window.close();
            break;
        case sf::Keyboard::Space:
            simulation.launchRocket();
            break;
        case sf::Keyboard::R:
            simulation.resetRocket();
            break;
        case sf::Keyboard::P:
            simulation.togglePause();
            break;
        case sf::Keyboard::G:
            config.useMoonGravity = !config.useMoonGravity;
            break;
        case sf::Keyboard::H:
            config.moonGravityMultiplier = (config.moonGravityMultiplier < 2.0)
                ? PhysicsConstants::moonGravityVisualMultiplier
                : 1.0;
            break;
        case sf::Keyboard::Add:
        case sf::Keyboard::Equal:
            simulation.multiplyTimeScale(1.25);
            break;
        case sf::Keyboard::Subtract:
        case sf::Keyboard::Dash:
            simulation.multiplyTimeScale(0.8);
            break;
        case sf::Keyboard::A:
            if (canEditLaunch) {
                config.launchAngleDeg = normalizeDegrees(config.launchAngleDeg - 5.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::D:
            if (canEditLaunch) {
                config.launchAngleDeg = normalizeDegrees(config.launchAngleDeg + 5.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::Q:
            if (canEditLaunch) {
                simulation.moonOrbit().setInitialTimeDays(simulation.moonOrbit().initialTimeDays() - 0.5);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::T:
            if (canEditLaunch) {
                simulation.applyMoonTransferPreset();
            }
            break;
        case sf::Keyboard::L:
            if (canEditLaunch) {
                simulation.applyMoonLandingPreset();
            }
            break;
        case sf::Keyboard::E:
            if (canEditLaunch) {
                simulation.moonOrbit().setInitialTimeDays(simulation.moonOrbit().initialTimeDays() + 0.5);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::Z:
            if (canEditLaunch) {
                config.dryMassKg = std::max(100.0, config.dryMassKg - 100.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::X:
            if (canEditLaunch) {
                config.dryMassKg += 100.0;
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::C:
            if (canEditLaunch) {
                config.fuelMassKg = std::max(0.0, config.fuelMassKg - 100.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::V:
            if (canEditLaunch) {
                config.fuelMassKg += 100.0;
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::B:
            if (canEditLaunch) {
                config.fuelRateKgPerSec = std::max(1.0, config.fuelRateKgPerSec - 2.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::N:
            if (canEditLaunch) {
                config.fuelRateKgPerSec += 2.0;
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::Up:
            if (canEditLaunch) {
                config.initialSpeedMps += 100.0;
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::Down:
            if (canEditLaunch) {
                config.initialSpeedMps = std::max(0.0, config.initialSpeedMps - 100.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::Left:
            if (canEditLaunch) {
                config.pitchDeg = math::clamp(config.pitchDeg - 2.0, -45.0, 90.0);
                simulation.resetRocket();
            }
            break;
        case sf::Keyboard::Right:
            if (canEditLaunch) {
                config.pitchDeg = math::clamp(config.pitchDeg + 2.0, -45.0, 90.0);
                simulation.resetRocket();
            }
            break;
        default:
            break;
    }
}

double InputController::normalizeDegrees(double degrees) {
    while (degrees < 0.0) {
        degrees += 360.0;
    }
    while (degrees >= 360.0) {
        degrees -= 360.0;
    }
    return degrees;
}
