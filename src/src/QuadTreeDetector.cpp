#include "QuadTreeDetector.h"

QuadTreeNode::QuadTreeNode(const AABB& boundary, int depth, int maxObjects, int maxDepth)
    : bounds(boundary), depth(depth), maxObjects(maxObjects), maxDepth(maxDepth) {
    for (int i = 0; i < 4; ++i) {
        children[i] = nullptr;
    }
}

void QuadTreeNode::clear() {
    objects.clear();
    for (int i = 0; i < 4; ++i) {
        if (children[i]) {
            children[i]->clear();
            children[i] = nullptr;
        }
    }
}

void QuadTreeNode::subdivide() {
    double halfWidth = (bounds.maxX - bounds.minX) / 2.0;
    double halfHeight = (bounds.maxY - bounds.minY) / 2.0;
    double x = bounds.minX;
    double y = bounds.minY;

    children[0] = std::make_unique<QuadTreeNode>(AABB{x, y, x + halfWidth, y + halfHeight}, depth + 1, maxObjects, maxDepth);
    children[1] = std::make_unique<QuadTreeNode>(AABB{x + halfWidth, y, bounds.maxX, y + halfHeight}, depth + 1, maxObjects, maxDepth);
    children[2] = std::make_unique<QuadTreeNode>(AABB{x, y + halfHeight, x + halfWidth, bounds.maxY}, depth + 1, maxObjects, maxDepth);
    children[3] = std::make_unique<QuadTreeNode>(AABB{x + halfWidth, y + halfHeight, bounds.maxX, bounds.maxY}, depth + 1, maxObjects, maxDepth);
}

void QuadTreeNode::insert(int objIdx, const std::vector<GameObject>& allObjects) {
    const AABB& objBounds = allObjects[objIdx].getAABB();

    if (children[0] != nullptr) {
        // Node has children, insert into overlapping ones
        for (int i = 0; i < 4; ++i) {
            if (children[i]->bounds.intersects(objBounds)) {
                children[i]->insert(objIdx, allObjects);
            }
        }
        return;
    }

    objects.push_back(objIdx);

    // Subdivide if capacity exceeded and not at max depth
    if (static_cast<int>(objects.size()) > maxObjects && depth < maxDepth) {
        subdivide();
        
        for (int idx : objects) {
            const AABB& b = allObjects[idx].getAABB();
            for (int i = 0; i < 4; ++i) {
                if (children[i]->bounds.intersects(b)) {
                    children[i]->insert(idx, allObjects);
                }
            }
        }
        objects.clear();
    }
}

void QuadTreeNode::retrieveCandidates(const std::vector<GameObject>& allObjects, std::vector<std::pair<int, int>>& candidates, std::unordered_set<uint64_t>& checkedPairs) {
    if (children[0] != nullptr) {
        for (int i = 0; i < 4; ++i) {
            children[i]->retrieveCandidates(allObjects, candidates, checkedPairs);
        }
        return;
    }

    // Leaf node: check all pairs
    int n = objects.size();
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int idx1 = objects[i];
            int idx2 = objects[j];
            
            if (idx1 == idx2) continue; // Should not happen in a set-like leaf, but just in case
            
            int id1 = allObjects[idx1].getId();
            int id2 = allObjects[idx2].getId();
            
            uint64_t key = getPairKey(id1, id2);
            if (checkedPairs.insert(key).second) {
                candidates.push_back({id1, id2});
            }
        }
    }
}


QuadTreeDetector::QuadTreeDetector(double width, double height, int maxObjects, int maxDepth)
    : worldWidth(width), worldHeight(height), maxObjects(maxObjects), maxDepth(maxDepth), root(nullptr) {}

void QuadTreeDetector::buildOrUpdate(const std::vector<GameObject>& objects) {
    AABB worldBounds = {0.0, 0.0, worldWidth, worldHeight};
    root = std::make_unique<QuadTreeNode>(worldBounds, 0, maxObjects, maxDepth);
    
    // Build tree
    for (size_t i = 0; i < objects.size(); ++i) {
        root->insert(i, objects);
    }
}

std::vector<std::pair<int, int>> QuadTreeDetector::getBroadPhaseCandidates(const std::vector<GameObject>& objects) {
    std::vector<std::pair<int, int>> candidates;
    if (!root) return candidates;
    
    std::unordered_set<uint64_t> checkedPairs;
    root->retrieveCandidates(objects, candidates, checkedPairs);
    return candidates;
}
