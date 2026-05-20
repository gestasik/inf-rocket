#pragma once

#include "Simulation.hpp"
#include "Vec2.hpp"

#include <SFML/Graphics.hpp>

class Renderer {
public:
    Renderer(unsigned int width, unsigned int height);

    void draw(sf::RenderWindow& window, const Simulation& simulation);

    sf::Vector2f center() const { return center_; }
    float earthVisualRadius() const { return earthVisualRadius_; }

    double angleFromScreenPoint(sf::Vector2i mousePosition) const;

private:
    void recalculateScale();
    bool loadFont();
    bool loadEarthTexture();

    sf::Vector2f worldToScreen(const Vec2& world) const;

    void drawMoonOrbit(sf::RenderWindow& window) const;
    void drawEarth(sf::RenderWindow& window, const Body& earth) const;
    void drawMoon(sf::RenderWindow& window, const Body& moon, const Vec2& moonPosition) const;
    void drawRocket(sf::RenderWindow& window, const Rocket& rocket) const;
    void drawTrajectory(sf::RenderWindow& window, const std::vector<Vec2>& trajectory) const;
    void drawPanel(sf::RenderWindow& window, const Simulation& simulation) const;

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
