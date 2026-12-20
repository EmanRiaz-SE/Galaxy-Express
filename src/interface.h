#pragma once

#include <SFML/Graphics.hpp>

// Processes window events and user interactions for every interface screen.
void handleWindowEvents(sf::RenderWindow& screen);

// Draws the currently selected Galaxy Express screen.
void drawCurrentScreen(sf::RenderWindow& screen, const sf::Font& font);