#include "Ball.h"

Ball::Ball(float x, float y, float r, float vx, sf::Color color)
    : pos(x, y), vel(vx, 0.f), radius(r) {
    shape.setRadius(radius);
    shape.setOrigin({ radius, radius });
    shape.setPosition(pos);
    shape.setFillColor(color);
}

void Ball::reset(float x, float y, float vx) {
    pos = { x, y };
    vel = { vx, 0.f };
    shape.setPosition(pos);
}

void stepDiscrete(Ball& b, const sf::FloatRect& wall, float dt) {
    b.pos += b.vel * dt;
    float wallLeft = wall.position.x;
    float wallRight = wall.position.x + wall.size.x;

    if (b.pos.x + b.radius > wallLeft && b.pos.x - b.radius < wallRight) {
        b.pos.x = (b.vel.x > 0.f) ? (wallLeft - b.radius) : (wallRight + b.radius);
        b.vel.x = -b.vel.x;
    }
    b.shape.setPosition(b.pos);
}
