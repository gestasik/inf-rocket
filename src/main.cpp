#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace math {
    constexpr double PI = 3.14159265358979323846;

    double degToRad(double degrees) {
        return degrees * PI / 180.0;
    }

    double radToDeg(double radians) {
        return radians * 180.0 / PI;
    }

    double clamp(double value, double low, double high) {
        return std::max(low, std::min(value, high));
    }
}

class Vec2 {
public:
    double x{};
    double y{};

    Vec2() = default;
    Vec2(double xValue, double yValue) : x(xValue), y(yValue) {}

    Vec2 operator+(const Vec2& other) const { return {x + other.x, y + other.y}; }
    Vec2 operator-(const Vec2& other) const { return {x - other.x, y - other.y}; }
    Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }
    Vec2 operator/(double scalar) const { return {x / scalar, y / scalar}; }

    Vec2& operator+=(const Vec2& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vec2& operator-=(const Vec2& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    Vec2& operator*=(double scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    double lengthSquared() const {
        return x * x + y * y;
    }

    double length() const {
        return std::sqrt(lengthSquared());
    }

    Vec2 normalized() const {
        const double len = length();
        if (len <= 1e-12) {
            return {0.0, 0.0};
        }
        return {x / len, y / len};
    }
};

Vec2 operator*(double scalar, const Vec2& vector) {
    return vector * scalar;
}

class PhysicsConstants {
public:
    // SI units.
    static constexpr double earthRadius = 6'371'000.0;             // m
    static constexpr double earthMu = 3.986004418e14;              // m^3/s^2
    static constexpr double moonRadius = 1'737'400.0;              // m
    static constexpr double moonMu = 4.9048695e12;                 // m^3/s^2
    static constexpr double moonGravityVisualMultiplier = 10.0;    // optional educational visualization coefficient
    static constexpr double moonNearAltitude = 100'000.0;          // m above lunar surface; flyby marker only
    static constexpr double moonOrbitRadius = 384'400'000.0;       // m
    static constexpr double moonOrbitPeriod = 27.321661 * 86400.0; // s
};

class Body {
public:
    Body(std::string name, double radiusMeters, sf::Color color)
        : name_(std::move(name)), radiusMeters_(radiusMeters), color_(color) {}

    const std::string& name() const { return name_; }
    double radius() const { return radiusMeters_; }
    sf::Color color() const { return color_; }

private:
    std::string name_;
    double radiusMeters_{};
    sf::Color color_;
};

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

struct RocketConfig {
    double dryMassKg = 2'000.0;
    double fuelMassKg = 1'800.0;
    double fuelRateKgPerSec = 24.0;
    double exhaustVelocityMps = 3'200.0;
    double initialSpeedMps = 10'900.0;
    double launchAngleDeg = 0.0;
    double pitchDeg = 23.0; // 0 = по касательной, 90 = строго от Земли.
    bool useMoonGravity = true;
    double moonGravityMultiplier = 1.0; // 1.0 = real Moon gravity, 10.0 = visual boost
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

    explicit Rocket(RocketConfig config = {}) : config_(config) {
        reset();
    }

    void reset() {
        fuelRemainingKg_ = config_.fuelMassKg;
        simulationTimeSeconds_ = 0.0;
        status_ = Status::Ready;
        passedNearMoon_ = false;
        closestMoonDistanceMeters_ = std::numeric_limits<double>::infinity();
        trajectory_.clear();

        const Vec2 radial = launchRadialUnit();
        position_ = radial * (PhysicsConstants::earthRadius + 1.0);
        velocity_ = {0.0, 0.0};
        trajectory_.push_back(position_);
    }

    void launch() {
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
        simulationTimeSeconds_ = 0.0;
        passedNearMoon_ = false;
        closestMoonDistanceMeters_ = std::numeric_limits<double>::infinity();
        trajectory_.clear();
        trajectory_.push_back(position_);
        status_ = Status::Flying;
    }

    void update(double dtSeconds, const Vec2& moonPosition) {
        if (status_ != Status::Flying) {
            return;
        }

        simulationTimeSeconds_ += dtSeconds;

        Vec2 acceleration = earthGravityAcceleration(position_);

        if (config_.useMoonGravity) {
            acceleration += pointGravityAcceleration(
                position_,
                moonPosition,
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

        // Semi-implicit Euler: сначала обновляем скорость, потом координату.
        velocity_ += acceleration * dtSeconds;
        position_ += velocity_ * dtSeconds;

        if (trajectory_.empty() || (position_ - trajectory_.back()).length() > 1'000'000.0) {
            trajectory_.push_back(position_);
            if (trajectory_.size() > maxTrajectoryPoints_) {
                trajectory_.erase(trajectory_.begin());
            }
        }

        updateStatus(moonPosition);
    }

    RocketConfig& config() { return config_; }
    const RocketConfig& config() const { return config_; }

    const Vec2& position() const { return position_; }
    const Vec2& velocity() const { return velocity_; }
    const std::vector<Vec2>& trajectory() const { return trajectory_; }
    double fuelRemainingKg() const { return fuelRemainingKg_; }
    double massKg() const { return config_.dryMassKg + fuelRemainingKg_; }
    double simulationTimeSeconds() const { return simulationTimeSeconds_; }
    Status status() const { return status_; }
    bool passedNearMoon() const { return passedNearMoon_; }
    double closestMoonDistanceMeters() const { return closestMoonDistanceMeters_; }
    double closestMoonAltitudeMeters() const {
        return closestMoonDistanceMeters_ - PhysicsConstants::moonRadius;
    }

    std::string statusText() const {
        switch (status_) {
            case Status::Ready: return "READY";
            case Status::Flying: return "FLYING";
            case Status::CrashedIntoEarth: return "CRASHED INTO EARTH";
            case Status::CrashedIntoMoon: return "CRASHED INTO MOON";
            case Status::ReachedMoon: return "REACHED MOON";
            case Status::OutOfBounds: return "OUT OF BOUNDS";
        }
        return "UNKNOWN";
    }

private:
    Vec2 launchRadialUnit() const {
        const double a = math::degToRad(config_.launchAngleDeg);
        return {std::cos(a), std::sin(a)};
    }

    Vec2 burnDirection() const {
        const Vec2 radial = position_.normalized();
        const Vec2 tangent{-radial.y, radial.x};
        const double pitch = math::degToRad(config_.pitchDeg);
        return (tangent * std::cos(pitch) + radial * std::sin(pitch)).normalized();
    }

    static Vec2 earthGravityAcceleration(const Vec2& position) {
        return pointGravityAcceleration(position, {0.0, 0.0}, PhysicsConstants::earthMu);
    }

    static Vec2 pointGravityAcceleration(const Vec2& position, const Vec2& source, double mu) {
        const Vec2 delta = source - position;
        const double r2 = std::max(delta.lengthSquared(), 1.0);
        const double r = std::sqrt(r2);
        return delta * (mu / (r2 * r));
    }

    void updateStatus(const Vec2& moonPosition) {
        const double distanceFromEarth = position_.length();
        const double distanceFromMoon = (position_ - moonPosition).length();

        closestMoonDistanceMeters_ = std::min(closestMoonDistanceMeters_, distanceFromMoon);

        const double nearMoonDistance = PhysicsConstants::moonRadius + PhysicsConstants::moonNearAltitude;
        if (distanceFromMoon <= nearMoonDistance) {
            // Это только отметка близкого пролёта. Симуляция не останавливается,
            // чтобы было видно отклонение траектории после сближения с Луной.
            passedNearMoon_ = true;
        }

        if (distanceFromEarth <= PhysicsConstants::earthRadius) {
            status_ = Status::CrashedIntoEarth;
        } else if (distanceFromMoon <= PhysicsConstants::moonRadius) {
            // Остановка происходит только при столкновении с физической поверхностью Луны.
            status_ = Status::CrashedIntoMoon;
        } else if (distanceFromEarth > PhysicsConstants::moonOrbitRadius * 1.8) {
            status_ = Status::OutOfBounds;
        }
    }

    RocketConfig config_;
    Vec2 position_;
    Vec2 velocity_;
    double fuelRemainingKg_{};
    double simulationTimeSeconds_{};
    bool passedNearMoon_ = false;
    double closestMoonDistanceMeters_ = std::numeric_limits<double>::infinity();
    Status status_{Status::Ready};
    std::vector<Vec2> trajectory_;
    static constexpr std::size_t maxTrajectoryPoints_ = 3000;
};

class Simulation {
public:
    Simulation() : earth_("Earth", PhysicsConstants::earthRadius, sf::Color(70, 130, 255)),
                   moon_("Moon", PhysicsConstants::moonRadius, sf::Color(190, 190, 190)),
                   moonOrbit_(4.0),
                   rocket_(RocketConfig{}) {}

    void update(double dtSeconds) {
        if (!paused_) {
            const int subSteps = 60;
            const double step = dtSeconds * timeScale_ / static_cast<double>(subSteps);
            for (int i = 0; i < subSteps; ++i) {
                const Vec2 moonPosition = moonOrbit_.positionAt(rocket_.simulationTimeSeconds());
                rocket_.update(step, moonPosition);
            }
        }
    }

    void resetRocket() {
        rocket_.reset();
    }

    void launchRocket() {
        rocket_.launch();
    }

    void applyMoonTransferPreset() {
        // Учебный пресет перелёта к Луне: старт с правой стороны Земли,
        // касательная скорость для эллиптической траектории с апогеем около орбиты Луны.
        // Топливо ставим в 0, потому что initialSpeed здесь считается уже как скорость после импульса.
        RocketConfig& config = rocket_.config();
        config.launchAngleDeg = 0.0;
        config.pitchDeg = 0.0;
        config.initialSpeedMps = lunarTransferSpeed();
        config.fuelMassKg = 0.0;
        config.useMoonGravity = true;
        config.moonGravityMultiplier = 1.0;
        moonOrbit_.setInitialTimeDays(lunarTransferMoonInitialDays(config.launchAngleDeg));
        resetRocket();
    }

    const Body& earth() const { return earth_; }
    const Body& moon() const { return moon_; }
    MoonOrbit& moonOrbit() { return moonOrbit_; }
    const MoonOrbit& moonOrbit() const { return moonOrbit_; }
    Rocket& rocket() { return rocket_; }
    const Rocket& rocket() const { return rocket_; }

    bool paused() const { return paused_; }
    void togglePause() { paused_ = !paused_; }

    double timeScale() const { return timeScale_; }
    void multiplyTimeScale(double factor) {
        timeScale_ = math::clamp(timeScale_ * factor, 100.0, 200'000.0);
    }

    Vec2 currentMoonPosition() const {
        return moonOrbit_.positionAt(rocket_.simulationTimeSeconds());
    }

private:
    static double lunarTransferSpeed() {
        const double perigee = PhysicsConstants::earthRadius + 1.0;
        const double apogee = PhysicsConstants::moonOrbitRadius;
        const double semiMajorAxis = 0.5 * (perigee + apogee);
        return std::sqrt(PhysicsConstants::earthMu * (2.0 / perigee - 1.0 / semiMajorAxis));
    }

    static double lunarTransferMoonInitialDays(double launchAngleDeg) {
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

    Body earth_;
    Body moon_;
    MoonOrbit moonOrbit_;
    Rocket rocket_;
    bool paused_ = false;
    double timeScale_ = 4'000.0; // seconds of simulation per real second.
};

class Renderer {
public:
    Renderer(unsigned int width, unsigned int height)
        : width_(width), height_(height), center_(static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.52f) {
        loadFont();
        loadEarthTexture();
        recalculateScale();
    }

    void draw(sf::RenderWindow& window, const Simulation& simulation) {
        window.clear(sf::Color(12, 14, 24));

        drawMoonOrbit(window);
        drawTrajectory(window, simulation.rocket().trajectory());
        drawEarth(window, simulation.earth());
        drawMoon(window, simulation.moon(), simulation.currentMoonPosition());
        drawRocket(window, simulation.rocket());
        drawPanel(window, simulation);

        window.display();
    }

    sf::Vector2f center() const { return center_; }
    float earthVisualRadius() const { return earthVisualRadius_; }

    double angleFromScreenPoint(sf::Vector2i mousePosition) const {
        const double dx = static_cast<double>(mousePosition.x) - center_.x;
        const double dy = static_cast<double>(mousePosition.y) - center_.y;
        return math::radToDeg(std::atan2(dy, dx));
    }

private:
    void recalculateScale() {
        const float orbitVisualRadius = static_cast<float>(std::min(width_, height_)) * 0.38f;
        metersToPixels_ = (orbitVisualRadius - earthVisualRadius_) /
            static_cast<float>(PhysicsConstants::moonOrbitRadius - PhysicsConstants::earthRadius);
    }

    bool loadFont() {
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

    bool loadEarthTexture() {
        const std::array<std::string, 7> texturePaths{
            "assets/earth.png",
            "build/Debug/assets/earth.png",
            "build/Release/assets/earth.png",
            "../assets/earth.png",
            "../../assets/earth.png",
            "RocketMoonSimulation_EarthTexture/assets/earth.png",
            "RocketMoonSimulation_EarthTexture/build/Debug/assets/earth.png"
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

    sf::Vector2f worldToScreen(const Vec2& world) const {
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

    void drawMoonOrbit(sf::RenderWindow& window) const {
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

    void drawEarth(sf::RenderWindow& window, const Body& earth) const {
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

    void drawMoon(sf::RenderWindow& window, const Body& moon, const Vec2& moonPosition) const {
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

        // Small marker for the physical center of the Moon.
        // The grey Moon circle is intentionally drawn enlarged for visibility.
        sf::CircleShape centerDot;
        centerDot.setRadius(3.0f);
        centerDot.setOrigin(3.0f, 3.0f);
        centerDot.setPosition(screen);
        centerDot.setFillColor(sf::Color(80, 255, 120));
        window.draw(centerDot);
    }

    void drawRocket(sf::RenderWindow& window, const Rocket& rocket) const {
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

    void drawTrajectory(sf::RenderWindow& window, const std::vector<Vec2>& trajectory) const {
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

    void drawPanel(sf::RenderWindow& window, const Simulation& simulation) const {
        if (!fontLoaded_) {
            return;
        }

        sf::RectangleShape panel;
        panel.setPosition(12.0f, 12.0f);
        panel.setSize({450.0f, 352.0f});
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
        const double moonPhaseDeg = std::fmod(math::radToDeg(simulation.moonOrbit().angleAt(0.0)) + 360.0, 360.0);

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
        out << "Time scale +/-: " << simulation.timeScale() << "x\n";
        out << "Sim time: " << rocket.simulationTimeSeconds() / 3600.0 << " h\n";
        out << "Speed: " << speed << " m/s | Mass: " << rocket.massKg() << " kg\n";
        out << "Distance Earth/Moon: " << distEarthKm << " / " << distMoonKm << " km\n";
        const double closestMoonAltitudeKm = rocket.closestMoonAltitudeMeters() / 1000.0;
        out << "Near Moon pass: " << (rocket.passedNearMoon() ? "YES" : "NO")
            << " | closest alt " << closestMoonAltitudeKm << " km\n";
        out << "Moon hit: surface only | near mark: +"
            << PhysicsConstants::moonNearAltitude / 1000.0 << " km\n";
        out << "SPACE launch | R reset | P pause | T preset | H gravity";

        sf::Text text;
        text.setFont(font_);
        text.setCharacterSize(15);
        text.setFillColor(sf::Color(235, 235, 240));
        text.setPosition(24.0f, 22.0f);
        text.setString(out.str());
        window.draw(text);
    }

    unsigned int width_{};
    unsigned int height_{};
    sf::Vector2f center_;
    float earthVisualRadius_ = 34.0f;
    float metersToPixels_ = 1.0f;
    sf::Font font_;
    bool fontLoaded_ = false;
    sf::Texture earthTexture_;
    bool earthTextureLoaded_ = false;
};

class InputController {
public:
    void handleEvent(const sf::Event& event, sf::RenderWindow& window, Simulation& simulation, const Renderer& renderer) {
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

private:
    static double normalizeDegrees(double degrees) {
        while (degrees < 0.0) {
            degrees += 360.0;
        }
        while (degrees >= 360.0) {
            degrees -= 360.0;
        }
        return degrees;
    }
};

int main() {
    constexpr unsigned int width = 1280;
    constexpr unsigned int height = 860;

    sf::RenderWindow window(sf::VideoMode(width, height), "Earth-Moon Rocket Simulation");
    window.setFramerateLimit(60);

    Simulation simulation;
    Renderer renderer(width, height);
    InputController input;
    sf::Clock clock;

    std::cout << "Earth-Moon Rocket Simulation\n"
              << "Controls:\n"
              << "  Mouse click on Earth: choose launch point\n"
              << "  A/D: launch point angle\n"
              << "  Q/E: launch time, therefore Moon position\n"
              << "  T: recommended Moon transfer preset\n"
              << "  Z/X: dry mass\n"
              << "  C/V: fuel mass\n"
              << "  B/N: fuel consumption rate\n"
              << "  Up/Down: initial speed\n"
              << "  Left/Right: engine pitch\n"
              << "  G: toggle Moon gravity for rocket\n"
              << "  H: toggle Moon gravity multiplier, real x1 / visual x10\n"
              << "  +/-: time scale\n"
              << "  Space: launch\n"
              << "  P: pause\n"
              << "  R: reset\n";

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            input.handleEvent(event, window, simulation, renderer);
        }

        const double dt = clock.restart().asSeconds();
        simulation.update(dt);

        std::ostringstream title;
        title << "Earth-Moon Rocket Simulation | " << simulation.rocket().statusText()
              << " | fuel " << static_cast<int>(simulation.rocket().fuelRemainingKg()) << " kg"
              << " | time " << std::fixed << std::setprecision(1)
              << simulation.rocket().simulationTimeSeconds() / 3600.0 << " h";
        window.setTitle(title.str());

        renderer.draw(window, simulation);
    }

    return 0;
}
