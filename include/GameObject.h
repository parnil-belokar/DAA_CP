#pragma once
#include "AABB.h"

class GameObject {
public:
    GameObject(int id, double x, double y, double w, double h, double vx, double vy);

    void updatePosition(double dt);
    
    // Getters
    int getId() const;
    double getX() const;
    double getY() const;
    double getWidth() const;
    double getHeight() const;
    double getVelocityX() const;
    double getVelocityY() const;

    // Setters
    void setVelocity(double vx, double vy);
    void setPosition(double x, double y);

    // Bounding Box
    AABB getAABB() const;

    // Visual collision state
    bool getIsColliding() const;
    void setIsColliding(bool value);

private:
    int id;
    bool isColliding;
    double x, y;
    double width, height;
    double vx, vy;
};
