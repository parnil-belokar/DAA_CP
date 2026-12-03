#pragma once
#include <vector>
#include <utility>
#include "GameObject.h"

struct CollisionResult {
    int pairsChecked = 0;
    std::vector<std::pair<int, int>> collisions; // pairs of GameObject IDs
};

class ICollisionDetector {
public:
    virtual ~ICollisionDetector() = default;
    
    // 1. Build or update spatial structures (Grid, QuadTree, Sorting)
    virtual void buildOrUpdate(const std::vector<GameObject>& objects) = 0;

    // 2. Query spatial structures for broad-phase candidate pairs
    virtual std::vector<std::pair<int, int>> getBroadPhaseCandidates(const std::vector<GameObject>& objects) = 0;
};
