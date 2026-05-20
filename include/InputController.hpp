#pragma once

#include "Renderer.hpp"
#include "Simulation.hpp"

#include <SFML/Graphics.hpp>

class InputController {
public:
    void handleEvent(const sf::Event& event, sf::RenderWindow& window, Simulation& simulation, const Renderer& renderer);

private:
    static double normalizeDegrees(double degrees);
};
