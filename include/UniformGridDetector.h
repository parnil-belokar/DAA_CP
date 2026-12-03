#pragma once
#include "ICollisionDetector.h"
#include <vector>
#include <unordered_set>
#include <algorithm>

class UniformGridDetector : public ICollisionDetector {
public:
    UniformGridDetector(double width, double height, double cellSize);
    
    void buildOrUpdate(const std::vector<GameObject>& objects) override;
    std::vector<std::pair<int, int>> getBroadPhaseCandidates(const std::vector<GameObject>& objects) override;

    double getCellSize() const;
    void setCellSize(double size);

private:
    double worldWidth;
    double worldHeight;
    double cellSize;
    int cols;
    int rows;
    std::vector<std::vector<int>> grid;
    
    inline uint64_t getPairKey(int id1, int id2) const {
        uint64_t minId = std::min(id1, id2);
        uint64_t maxId = std::max(id1, id2);
        return (minId << 32) | maxId;
    }
};
