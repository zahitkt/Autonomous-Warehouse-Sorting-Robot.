#include <algorithm>
#include <optional>
#include <SFML/Graphics.hpp>
#include "render.h"
#include "types.h"
#include "warehouse.h"

static void clampSettings(Settings& s) {
    s.numShelves  = std::max(1, std::min(30, s.numShelves));
    s.numPackages = std::max(1, std::min(std::min(s.numShelves, 12), s.numPackages));
    s.speed       = std::max(0.5, std::min(16.0, s.speed));
}

static void applyMode(Settings& s, int mode) {
    if (mode == 1)      { s.modeName = "Easy";   s.numShelves = 5;  s.numPackages = 3; }
    else if (mode == 2) { s.modeName = "Medium"; s.numShelves = 12; s.numPackages = 6; }
    else                { s.modeName = "Hard";   s.numShelves = 28; s.numPackages = 12; }
}

int main() {
    const unsigned winW = static_cast<unsigned>(COLS * TILE + SIDEBAR_W);
    const unsigned winH = static_cast<unsigned>(ROWS * TILE);

    sf::RenderWindow window(sf::VideoMode({winW, winH}), "Autonomous Warehouse Sorting Robot");
    window.setFramerateLimit(60);
    loadFont();

    Settings  settings;
    Warehouse wh;
    applyMode(settings, 2);
    wh.generate(settings);

    sf::Clock clock;
    double acc = 0;
    const double FIXED_DT = 0.02;   // contorl simiualtion timing

    while (window.isOpen()) {
        
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            const auto* keyEvent = event->getIf<sf::Event::KeyPressed>();
            if (!keyEvent) continue;
            const sf::Keyboard::Key k = keyEvent->code;
            using Key = sf::Keyboard::Key;

            if (k == Key::Escape) window.close();

            // can change speed any time
            if (k == Key::Equal || k == Key::Add)         settings.speed *= 2;
            if (k == Key::Hyphen || k == Key::Subtract)   settings.speed /= 2;   // SFML 3: Dash -> Hyphen

            // everything else only when robot not running
            if (!wh.isRunning()) {
                bool regen = false;
                if (k == Key::Num1) { applyMode(settings, 1); regen = true; }
                if (k == Key::Num2) { applyMode(settings, 2); regen = true; }
                if (k == Key::Num3) { applyMode(settings, 3); regen = true; }
                if (k == Key::R)    regen = true;
                if (k == Key::Up)    { settings.numPackages++; settings.modeName = "Custom"; regen = true; }
                if (k == Key::Down)  { settings.numPackages--; settings.modeName = "Custom"; regen = true; }
                if (k == Key::Right) { settings.numShelves++;  settings.modeName = "Custom"; regen = true; }
                if (k == Key::Left)  { settings.numShelves--;  settings.modeName = "Custom"; regen = true; }

                clampSettings(settings);
                if (regen) wh.generate(settings);

                if (k == Key::Space) {
                    if (wh.state == State::Done) wh.generate(settings);
                    wh.start();
                }
            }
            clampSettings(settings);
        }

        acc += clock.restart().asSeconds() * settings.speed;
        if (acc > 1.0) acc = 1.0;  
        while (acc >= FIXED_DT) {
            wh.update(FIXED_DT);
            acc -= FIXED_DT;
        }

        drawScene(window, wh, settings);
        window.display();
    }
    return 0;
}
