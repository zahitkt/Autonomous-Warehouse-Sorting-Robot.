#pragma once
#include <SFML/Graphics.hpp>
#include "types.h"
#include "warehouse.h"

bool loadFont();   // call once at start
void drawScene(sf::RenderWindow& window, const Warehouse& wh, const Settings& s);
