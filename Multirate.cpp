#include "Multirate.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

namespace {
    struct Body {
        sf::CircleShape shape;
        sf::Vector2f pos;
        sf::Vector2f vel;
        float radius;
        float invMass;
        float targetSpeed;

        Body(float x, float y, float r, sf::Vector2f v, sf::Color color)
            : pos(x, y), vel(v), radius(r) {
            invMass = 1.f / (r * r);
            targetSpeed = std::sqrt(v.x * v.x + v.y * v.y);
            shape.setRadius(radius);
            shape.setOrigin({ radius, radius });
            shape.setPosition(pos);
            shape.setFillColor(color);
        }

        void syncShape() {
            shape.setPosition(pos);
        }
    };

    struct Wall {
        sf::RectangleShape shape;
        sf::FloatRect bounds;

        Wall(float x, float y, float w, float h) {
            shape.setSize({ w, h });
            shape.setPosition({ x, y });
            shape.setFillColor(sf::Color(160, 165, 175));
            bounds = shape.getGlobalBounds();
        }
    };

    void boundaryCollision(Body& b, float width, float height) {
        if (b.pos.x - b.radius < 0.f) {
            b.pos.x = b.radius;
            b.vel.x = std::abs(b.vel.x);
        }
        else if (b.pos.x + b.radius > width) {
            b.pos.x = width - b.radius;
            b.vel.x = -std::abs(b.vel.x);
        }

        if (b.pos.y - b.radius < 0.f) {
            b.pos.y = b.radius;
            b.vel.y = std::abs(b.vel.y);
        }
        else if (b.pos.y + b.radius > height) {
            b.pos.y = height - b.radius;
            b.vel.y = -std::abs(b.vel.y);
        }
    }

    void rectCollision(Body& b, const Wall& wall) {
        float left = wall.bounds.position.x;
        float right = left + wall.bounds.size.x;
        float top = wall.bounds.position.y;
        float bottom = top + wall.bounds.size.y;

        float closestX = std::clamp(b.pos.x, left, right);
        float closestY = std::clamp(b.pos.y, top, bottom);

        sf::Vector2f delta = b.pos - sf::Vector2f{ closestX, closestY };
        float distSq = delta.x * delta.x + delta.y * delta.y;

        if (distSq >= b.radius * b.radius) return;

        if (distSq > 0.0001f) {
            float dist = std::sqrt(distSq);
            sf::Vector2f normal = delta / dist;
            float penetration = b.radius - dist;

            b.pos += normal * penetration;
            float velAlongNormal = b.vel.x * normal.x + b.vel.y * normal.y;
            if (velAlongNormal < 0.f) {
                b.vel -= normal * (2.f * velAlongNormal);
            }
        }
        else {
            float overlapLeft = std::abs(b.pos.x - left);
            float overlapRight = std::abs(right - b.pos.x);
            float overlapTop = std::abs(b.pos.y - top);
            float overlapBottom = std::abs(bottom - b.pos.y);

            float minOverlap = std::min({ overlapLeft, overlapRight, overlapTop, overlapBottom });
            if (minOverlap == overlapLeft) {
                b.pos.x = left - b.radius;
                b.vel.x = -std::abs(b.vel.x);
            }
            else if (minOverlap == overlapRight) {
                b.pos.x = right + b.radius;
                b.vel.x = std::abs(b.vel.x);
            }
            else if (minOverlap == overlapTop) {
                b.pos.y = top - b.radius;
                b.vel.y = -std::abs(b.vel.y);
            }
            else {
                b.pos.y = bottom + b.radius;
                b.vel.y = std::abs(b.vel.y);
            }
        }
    }

    void ñircleCollision(Body& a, Body& b) {
        sf::Vector2f delta = b.pos - a.pos;
        float distSq = delta.x * delta.x + delta.y * delta.y;
        float minDist = a.radius + b.radius;

        if (distSq >= minDist * minDist || distSq < 0.0001f) return;

        float dist = std::sqrt(distSq);
        sf::Vector2f normal = delta / dist;
        float penetration = minDist - dist;

        float totalInvMass = a.invMass + b.invMass;
        sf::Vector2f correction = normal * (penetration / totalInvMass);
        a.pos -= correction * a.invMass;
        b.pos += correction * b.invMass;

        sf::Vector2f relVel = b.vel - a.vel;
        float velAlongNormal = relVel.x * normal.x + relVel.y * normal.y;
        if (velAlongNormal > 0.f) return;

        float impulse = -2.f * velAlongNormal / totalInvMass;
        a.vel -= normal * (impulse * a.invMass);
        b.vel += normal * (impulse * b.invMass);

        float lenA = std::sqrt(a.vel.x * a.vel.x + a.vel.y * a.vel.y);
        if (lenA > 0.0001f) a.vel = (a.vel / lenA) * a.targetSpeed;

        float lenB = std::sqrt(b.vel.x * b.vel.x + b.vel.y * b.vel.y);
        if (lenB > 0.0001f) b.vel = (b.vel / lenB) * b.targetSpeed;

    }
}

void runMultirate() {
    const float winW = 1000.f;
    const float winH = 650.f;

    sf::RenderWindow window(sf::VideoMode({ static_cast<unsigned int>(winW), static_cast<unsigned int>(winH) }),
        "Multi-rate: ON (Normal: 60 Hz | Fast: 240 Hz) [SPACE to switch]");
    window.setFramerateLimit(60);

    std::vector<Wall> walls = {
        Wall(245.f, 0.f, 10.f, winH),
        Wall(495.f, 0.f, 10.f, winH),
        Wall(745.f, 0.f, 10.f, winH)
    };

    const float roomLeft[4] = { 25.f, 275.f, 525.f, 775.f };
    const float roomRight[4] = { 225.f, 475.f, 725.f, 975.f };

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> distRadiusNormal(10.f, 16.f);
    std::uniform_real_distribution<float> distAngle(0.f, 6.28318f);
    std::uniform_real_distribution<float> distSpeedNormal(120.f, 200.f);
    std::uniform_real_distribution<float> distY(40.f, winH - 40.f);

    std::vector<Body> normalObjects;
    std::vector<Body> fastObjects;

    const int normalPerRoom = 6; 
    const int fastPerRoom = 2;   
    const float fastRadius = 8.f;
    const float fastSpeed = 2400.f;

    
    for (int room = 0; room < 4; ++room) {
        std::uniform_real_distribution<float> distRoomX(roomLeft[room], roomRight[room]);

        for (int i = 0; i < normalPerRoom; ++i) {
            float r = distRadiusNormal(rng);
            float angle = distAngle(rng);
            float spd = distSpeedNormal(rng);
            normalObjects.emplace_back(distRoomX(rng), distY(rng), r,
                sf::Vector2f{ std::cos(angle) * spd, std::sin(angle) * spd },
                sf::Color(52, 152, 219));
        }

        for (int i = 0; i < fastPerRoom; ++i) {
            float angle = distAngle(rng);
            fastObjects.emplace_back(distRoomX(rng), distY(rng), fastRadius,
                sf::Vector2f{ std::cos(angle) * fastSpeed, std::sin(angle) * fastSpeed },
                sf::Color(231, 76, 60));
        }
    }

    const float dt60 = 1.f / 60.f;
    bool useMultiRate = true;

    sf::Clock stepClock;
    float accumulator = 0.f;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Space) {
                    useMultiRate = !useMultiRate;
                    if (useMultiRate) {
                        window.setTitle("Multi-rate: ON (Normal: 60 Hz | Fast: 240 Hz) [SPACE to switch]");
                    }
                    else {
                        window.setTitle("Multi-rate: OFF (ALL at 60 Hz) [SPACE to switch]");
                    }
                }
            }
        }

        accumulator += stepClock.restart().asSeconds();
        while (accumulator >= dt60) {
            for (auto& obj : normalObjects) {
                obj.pos += obj.vel * dt60;
                boundaryCollision(obj, winW, winH);
                for (const auto& w : walls) {
                    rectCollision(obj, w);
                }
            }
            for (size_t i = 0; i < normalObjects.size(); ++i) {
                for (size_t j = i + 1; j < normalObjects.size(); ++j) {
                    ñircleCollision(normalObjects[i], normalObjects[j]);
                }
            }

            int subSteps = useMultiRate ? 4 : 1;
            const float dtFast = dt60 / subSteps;

            for (int step = 0; step < subSteps; ++step) {
                for (auto& fast : fastObjects) {
                    fast.pos += fast.vel * dtFast;
                    boundaryCollision(fast, winW, winH);
                    for (const auto& w : walls) {
                        rectCollision(fast, w);
                    }
                }
                for (size_t i = 0; i < fastObjects.size(); ++i) {
                    for (auto& norm : normalObjects) {
                        ñircleCollision(fastObjects[i], norm);
                    }
                    for (size_t j = i + 1; j < fastObjects.size(); ++j) {
                        ñircleCollision(fastObjects[i], fastObjects[j]);
                    }
                }
            }

            accumulator -= dt60;
        }

        window.clear(sf::Color(28, 30, 36));
        for (const auto& w : walls) {
            window.draw(w.shape);
        }
        for (auto& norm : normalObjects) {
            norm.syncShape();
            window.draw(norm.shape);
        }
        for (auto& fast : fastObjects) {
            fast.syncShape();
            window.draw(fast.shape);
        }
        window.display();
    }
}
