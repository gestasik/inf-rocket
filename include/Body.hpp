#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <utility>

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
