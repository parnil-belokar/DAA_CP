#pragma once

struct AABB {
    double minX;
    double minY;
    double maxX;
    double maxY;

    bool intersects(const AABB& other) const {
        return (minX <= other.maxX && maxX >= other.minX &&
                minY <= other.maxY && maxY >= other.minY);
    }
};
