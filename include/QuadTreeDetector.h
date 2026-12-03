#pragma once
#include "ICollisionDetector.h"
#include <vector>
#include <memory>
#include <unordered_set>
#include <algorithm>

class QuadTreeNode {
public:
    QuadTreeNode(const AABB& boundary, int depth, int maxObjects, int maxDepth);

    void insert(int objIdx, const std::vector<GameObject>& allObjects);
    void retrieveCandidates(const std::vector<GameObject>& allObjects, std::vector<std::pair<int, int>>& candidates, std::unordered_set<uint64_t>& checkedPairs);
    void clear();

private:
    void subdivide();

    AABB bounds;
    int depth;
    int maxObjects;
    int maxDepth;
    
    std::vector<int> objects;
    std::unique_ptr<QuadTreeNode> children[4];
    
    inline uint64_t getPairKey(int id1, int id2) const {
        uint64_t minId = std::min(id1, id2);
        uint64_t maxId = std::max(id1, id2);
        return (minId << 32) | maxId;
    }
};

class QuadTreeDetector : public ICollisionDetector {
public:
    QuadTreeDetector(double width, double height, int maxObjects = 10, int maxDepth = 5);
    
    void buildOrUpdate(const std::vector<GameObject>& objects) override;
    std::vector<std::pair<int, int>> getBroadPhaseCandidates(const std::vector<GameObject>& objects) override;

private:
    double worldWidth;
    double worldHeight;
    int maxObjects;
    int maxDepth;
    std::unique_ptr<QuadTreeNode> root;
};
