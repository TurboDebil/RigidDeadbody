#pragma once
#include <SFML/Graphics.hpp>

struct Ball {
    sf::CircleShape shape;
    sf::Vector2f pos;
    sf::Vector2f vel;
    float radius;

    Ball(float x, float y, float r, float vx, sf::Color color);
    void reset(float x, float y, float vx);
};

void stepDiscrete(Ball& b, const sf::FloatRect& wall, float dt);
