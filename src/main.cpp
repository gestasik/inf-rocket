#include "InputController.hpp"
#include "Renderer.hpp"
#include "Simulation.hpp"

#include <SFML/Graphics.hpp>

#include <iomanip>
#include <iostream>
#include <sstream>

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
              << "  T: recommended Moon transfer preset with fuel burn\n"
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
              << simulation.simulationTimeSeconds() / 3600.0 << " h";
        window.setTitle(title.str());

        renderer.draw(window, simulation);
    }

    return 0;
}
