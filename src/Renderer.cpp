#include "Renderer.hpp"

#include "MathUtils.hpp"
#include "PhysicsConstants.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

Renderer::Renderer(unsigned int width, unsigned int height)
    : width_(width),
      height_(height),
      center_(static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.52f) {
    loadFont();
    loadEarthTexture();
    recalculateScale();
}

void Renderer::draw(sf::RenderWindow& window, const Simulation& simulation) {
    window.clear(sf::Color(12, 14, 24));

    drawMoonOrbit(window);
    drawTrajectory(window, simulation.rocket().trajectory());
    drawEarth(window, simulation.earth());
    drawMoon(window, simulation.moon(), simulation.currentMoonPosition());
    drawRocket(window, simulation.rocket());
    drawPanel(window, simulation);

    window.display();
}

double Renderer::angleFromScreenPoint(sf::Vector2i mousePosition) const {
    const double dx = static_cast<double>(mousePosition.x) - center_.x;
    const double dy = static_cast<double>(mousePosition.y) - center_.y;
    return math::radToDeg(std::atan2(dy, dx));
}

void Renderer::recalculateScale() {
    const float orbitVisualRadius = static_cast<float>(std::min(width_, height_)) * 0.38f;
    metersToPixels_ = (orbitVisualRadius - earthVisualRadius_) /
        static_cast<float>(PhysicsConstants::moonOrbitRadius - PhysicsConstants::earthRadius);
}

bool Renderer::loadFont() {
    const std::array<std::string, 6> fontPaths{
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Helvetica.ttf"
    };

    for (const auto& path : fontPaths) {
        if (font_.loadFromFile(path)) {
            fontLoaded_ = true;
            return true;
        }
    }

    fontLoaded_ = false;
    return false;
}

bool Renderer::loadEarthTexture() {
    const std::array<std::string, 8> texturePaths{
        "assets/earth.png",
        "build/Debug/assets/earth.png",
        "build/Release/assets/earth.png",
        "../assets/earth.png",
        "../../assets/earth.png",
        "RocketMoonSimulation_Fixed/assets/earth.png",
        "RocketMoonSimulation_Fixed/build/Debug/assets/earth.png",
        "RocketMoonSimulation_Fixed/build/Release/assets/earth.png"
    };

    for (const auto& path : texturePaths) {
        if (earthTexture_.loadFromFile(path)) {
            earthTextureLoaded_ = true;
            return true;
        }
    }

    earthTextureLoaded_ = false;
    return false;
}

sf::Vector2f Renderer::worldToScreen(const Vec2& world) const {
    const double worldRadius = world.length();
    if (worldRadius < 1.0) {
        return center_;
    }

    const Vec2 unit = world / worldRadius;
    double visualRadius = 0.0;

    if (worldRadius <= PhysicsConstants::earthRadius) {
        visualRadius = earthVisualRadius_ * (worldRadius / PhysicsConstants::earthRadius);
    } else {
        visualRadius = earthVisualRadius_ + (worldRadius - PhysicsConstants::earthRadius) * metersToPixels_;
    }

    return {
        center_.x + static_cast<float>(unit.x * visualRadius),
        center_.y + static_cast<float>(unit.y * visualRadius)
    };
}

void Renderer::drawMoonOrbit(sf::RenderWindow& window) const {
    sf::CircleShape orbit;
    const float radius = earthVisualRadius_ + static_cast<float>((PhysicsConstants::moonOrbitRadius - PhysicsConstants::earthRadius) * metersToPixels_);
    orbit.setRadius(radius);
    orbit.setOrigin(radius, radius);
    orbit.setPosition(center_);
    orbit.setFillColor(sf::Color::Transparent);
    orbit.setOutlineColor(sf::Color(80, 84, 104));
    orbit.setOutlineThickness(1.0f);
    window.draw(orbit);
}

void Renderer::drawEarth(sf::RenderWindow& window, const Body& earth) const {
    if (earthTextureLoaded_) {
        sf::Sprite earthSprite;
        earthSprite.setTexture(earthTexture_);

        const sf::Vector2u textureSize = earthTexture_.getSize();
        earthSprite.setOrigin(
            static_cast<float>(textureSize.x) * 0.5f,
            static_cast<float>(textureSize.y) * 0.5f
        );
        earthSprite.setPosition(center_);

        const float diameter = earthVisualRadius_ * 2.0f;
        earthSprite.setScale(
            diameter / static_cast<float>(textureSize.x),
            diameter / static_cast<float>(textureSize.y)
        );

        window.draw(earthSprite);
    } else {
        sf::CircleShape shape;
        shape.setRadius(earthVisualRadius_);
        shape.setOrigin(earthVisualRadius_, earthVisualRadius_);
        shape.setPosition(center_);
        shape.setFillColor(earth.color());
        shape.setOutlineColor(sf::Color(150, 190, 255));
        shape.setOutlineThickness(2.0f);
        window.draw(shape);
    }
}

void Renderer::drawMoon(sf::RenderWindow& window, const Body& moon, const Vec2& moonPosition) const {
    const sf::Vector2f screen = worldToScreen(moonPosition);
    constexpr float moonVisualRadius = 10.0f;
    sf::CircleShape shape;
    shape.setRadius(moonVisualRadius);
    shape.setOrigin(moonVisualRadius, moonVisualRadius);
    shape.setPosition(screen);
    shape.setFillColor(moon.color());
    shape.setOutlineColor(sf::Color(230, 230, 230));
    shape.setOutlineThickness(1.5f);
    window.draw(shape);

    sf::CircleShape centerDot;
    centerDot.setRadius(3.0f);
    centerDot.setOrigin(3.0f, 3.0f);
    centerDot.setPosition(screen);
    centerDot.setFillColor(sf::Color(80, 255, 120));
    window.draw(centerDot);
}

void Renderer::drawRocket(sf::RenderWindow& window, const Rocket& rocket) const {
    const sf::Vector2f screen = worldToScreen(rocket.position());
    sf::CircleShape shape;
    shape.setRadius(5.0f);
    shape.setOrigin(5.0f, 5.0f);
    shape.setPosition(screen);

    if (rocket.status() == Rocket::Status::Ready) {
        shape.setFillColor(sf::Color(255, 230, 70));
    } else if (rocket.status() == Rocket::Status::Flying) {
        shape.setFillColor(sf::Color(255, 90, 70));
    } else if (rocket.status() == Rocket::Status::ReachedMoon || rocket.status() == Rocket::Status::CrashedIntoMoon) {
        shape.setFillColor(sf::Color(80, 255, 130));
    } else {
        shape.setFillColor(sf::Color(255, 80, 120));
    }

    window.draw(shape);

    if (rocket.status() == Rocket::Status::Ready) {
        const double a = math::degToRad(rocket.config().launchAngleDeg);
        const sf::Vector2f p1(center_.x + static_cast<float>(std::cos(a) * earthVisualRadius_),
                              center_.y + static_cast<float>(std::sin(a) * earthVisualRadius_));
        const sf::Vector2f p2(center_.x + static_cast<float>(std::cos(a) * (earthVisualRadius_ + 22.0f)),
                              center_.y + static_cast<float>(std::sin(a) * (earthVisualRadius_ + 22.0f)));
        sf::Vertex line[] = {sf::Vertex(p1, sf::Color::Yellow), sf::Vertex(p2, sf::Color::Yellow)};
        window.draw(line, 2, sf::Lines);
    }
}

void Renderer::drawTrajectory(sf::RenderWindow& window, const std::vector<Vec2>& trajectory) const {
    if (trajectory.size() < 2) {
        return;
    }

    sf::VertexArray lines(sf::LineStrip, trajectory.size());
    for (std::size_t i = 0; i < trajectory.size(); ++i) {
        lines[i].position = worldToScreen(trajectory[i]);
        lines[i].color = sf::Color(255, 170, 80);
    }
    window.draw(lines);
}

void Renderer::drawPanel(sf::RenderWindow& window, const Simulation& simulation) const {
    if (!fontLoaded_) {
        return;
    }

    sf::RectangleShape panel;
    panel.setPosition(12.0f, 12.0f);
    panel.setSize({470.0f, 384.0f});
    panel.setFillColor(sf::Color(0, 0, 0, 150));
    panel.setOutlineColor(sf::Color(90, 95, 120));
    panel.setOutlineThickness(1.0f);
    window.draw(panel);

    const Rocket& rocket = simulation.rocket();
    const RocketConfig& config = rocket.config();
    const Vec2 moonPosition = simulation.currentMoonPosition();
    const double distEarthKm = rocket.position().length() / 1000.0;
    const double distMoonKm = (rocket.position() - moonPosition).length() / 1000.0;
    const double speed = rocket.velocity().length();
    const double moonPhaseDeg = std::fmod(math::radToDeg(simulation.moonOrbit().angleAt(simulation.simulationTimeSeconds())) + 360.0, 360.0);

    std::ostringstream out;
    out << std::fixed << std::setprecision(1);
    out << "Earth-Moon Rocket Simulation\n";
    out << "Status: " << rocket.statusText() << (simulation.paused() ? " | PAUSED" : "") << "\n";
    out << "Start angle A/D or mouse: " << config.launchAngleDeg << " deg\n";
    out << "Moon launch time Q/E: " << simulation.moonOrbit().initialTimeDays() << " days"
        << " | phase " << moonPhaseDeg << " deg\n";
    out << "Dry mass Z/X: " << config.dryMassKg << " kg\n";
    out << "Fuel mass C/V: " << config.fuelMassKg << " kg"
        << " | left " << rocket.fuelRemainingKg() << " kg\n";
    out << "Fuel rate B/N: " << config.fuelRateKgPerSec << " kg/s\n";
    out << "Initial speed Up/Down: " << config.initialSpeedMps << " m/s\n";
    out << "Pitch Left/Right: " << config.pitchDeg << " deg\n";
    out << "Moon gravity G: " << (config.useMoonGravity ? "ON" : "OFF")
        << " x" << config.moonGravityMultiplier << " (H boost)\n";
    out << "Time scale +/-: " << simulation.timeScale() << "x"
        << " | fixed dt " << simulation.fixedPhysicsStepSeconds() << " s\n";
    out << "Sim time: " << simulation.simulationTimeSeconds() / 3600.0 << " h\n";
    out << "Speed: " << speed << " m/s | Mass: " << rocket.massKg() << " kg\n";
    out << "Distance Earth/Moon: " << distEarthKm << " / " << distMoonKm << " km\n";
    const double closestMoonAltitudeKm = rocket.closestMoonAltitudeMeters() / 1000.0;
    out << "Near Moon pass: " << (rocket.passedNearMoon() ? "YES" : "NO")
        << " | closest alt " << closestMoonAltitudeKm << " km\n";
    out << "Moon landing radius: +"
        << PhysicsConstants::moonNearAltitude / 1000.0 << " km\n";
    out << "SPACE launch | R reset | P pause | T transfer | L landing";

    sf::Text text;
    text.setFont(font_);
    text.setCharacterSize(15);
    text.setFillColor(sf::Color(235, 235, 240));
    text.setPosition(24.0f, 22.0f);
    text.setString(out.str());
    window.draw(text);
}
