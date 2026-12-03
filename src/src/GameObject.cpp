#include "GameObject.h"

GameObject::GameObject(int id, double x, double y, double w, double h, double vx, double vy)
    : id(id), isColliding(false), x(x), y(y), width(w), height(h), vx(vx), vy(vy) {}

void GameObject::updatePosition(double dt) {
    x += vx * dt;
    y += vy * dt;
}

int GameObject::getId() const { return id; }
double GameObject::getX() const { return x; }
double GameObject::getY() const { return y; }
double GameObject::getWidth() const { return width; }
double GameObject::getHeight() const { return height; }
double GameObject::getVelocityX() const { return vx; }
double GameObject::getVelocityY() const { return vy; }

void GameObject::setVelocity(double vx, double vy) {
    this->vx = vx;
    this->vy = vy;
}

void GameObject::setPosition(double x, double y) {
    this->x = x;
    this->y = y;
}

AABB GameObject::getAABB() const {
    return {
        x - width / 2.0,
        y - height / 2.0,
        x + width / 2.0,
        y + height / 2.0
    };
}

bool GameObject::getIsColliding() const { return isColliding; }
void GameObject::setIsColliding(bool value) { isColliding = value; }

