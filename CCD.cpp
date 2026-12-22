#include "CCD.h"
#include "Ball.h"

namespace {
    void stepCCD(Ball& b, const sf::FloatRect& wall, float dt) {
        sf::Vector2f movement = b.vel * dt;
        float expandedLeft = wall.position.x - b.radius;
        float expandedRight = wall.position.x + wall.size.x + b.radius;

        float tHit = 1.f;
        bool hit = false;

        if (movement.x > 0.f && b.pos.x <= expandedLeft && b.pos.x + movement.x >= expandedLeft) {
            tHit = (expandedLeft - b.pos.x) / movement.x;
            hit = true;
        }
        else if (movement.x < 0.f && b.pos.x >= expandedRight && b.pos.x + movement.x <= expandedRight) {
            tHit = (expandedRight - b.pos.x) / movement.x;
            hit = true;
        }

        if (hit) {
            b.pos += movement * tHit;
            b.vel.x = -b.vel.x;
            b.pos += b.vel * (dt * (1.f - tHit));
        }
        else {
            b.pos += movement;
        }
        b.shape.setPosition(b.pos);
    }
}

void runSim() {
    sf::RenderWindow window(sf::VideoMode({ 1000, 450 }), "1. Discrete (60 Hz) vs CCD (60 Hz)");
    window.setFramerateLimit(60);

    sf::RectangleShape wallShape({ 10.f, 330.f });
    wallShape.setPosition({ 680.f, 60.f });
    wallShape.setFillColor(sf::Color(180, 180, 190));
    sf::FloatRect wallBounds = wallShape.getGlobalBounds();

    const float radius = 8.f;
    const float speed = 2000.f;
    const float startX = 100.f;
    const float fixedDt = 1.f / 60.f;

    Ball ballDCD(startX, 150.f, radius, speed, sf::Color(235, 87, 87)); // Красный: туннелирование
    Ball ballCCD(startX, 300.f, radius, speed, sf::Color(39, 174, 96)); // Зелёный: точный отскок

    sf::Clock spawnClock, stepClock;
    float accumulator = 0.f;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
        }

        if (spawnClock.getElapsedTime().asSeconds() >= 2.5f) {
            ballDCD.reset(startX, 150.f, speed);
            ballCCD.reset(startX, 300.f, speed);
            spawnClock.restart();
        }

        accumulator += stepClock.restart().asSeconds();
        while (accumulator >= fixedDt) {
            stepDiscrete(ballDCD, wallBounds, fixedDt);
            stepCCD(ballCCD, wallBounds, fixedDt);
            accumulator -= fixedDt;
        }

        window.clear(sf::Color(30, 32, 38));
        window.draw(wallShape);
        window.draw(ballDCD.shape);
        window.draw(ballCCD.shape);
        window.display();
    }
}
