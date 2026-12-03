#include "UniformGridDetector.h"
#include <cmath>

UniformGridDetector::UniformGridDetector(double width, double height, double cellSize)
    : worldWidth(width), worldHeight(height), cellSize(cellSize) {
    cols = std::ceil(worldWidth / cellSize);
    rows = std::ceil(worldHeight / cellSize);
}

double UniformGridDetector::getCellSize() const {
    return cellSize;
}

void UniformGridDetector::setCellSize(double size) {
    cellSize = size;
    cols = std::ceil(worldWidth / cellSize);
    rows = std::ceil(worldHeight / cellSize);
}

void UniformGridDetector::buildOrUpdate(const std::vector<GameObject>& objects) {
    int numCells = cols * rows;
    
    // Clear and resize grid
    grid.clear();
    grid.resize(numCells);
    
    // Insert objects into grid
    for (size_t i = 0; i < objects.size(); ++i) {
        AABB box = objects[i].getAABB();
        
        int startCol = std::max(0, static_cast<int>(std::floor(box.minX / cellSize)));
        int endCol = std::min(cols - 1, static_cast<int>(std::floor(box.maxX / cellSize)));
        
        int startRow = std::max(0, static_cast<int>(std::floor(box.minY / cellSize)));
        int endRow = std::min(rows - 1, static_cast<int>(std::floor(box.maxY / cellSize)));
        
        for (int r = startRow; r <= endRow; ++r) {
            for (int c = startCol; c <= endCol; ++c) {
                grid[r * cols + c].push_back(i);
            }
        }
    }
}

std::vector<std::pair<int, int>> UniformGridDetector::getBroadPhaseCandidates(const std::vector<GameObject>& objects) {
    std::vector<std::pair<int, int>> candidates;
    std::unordered_set<uint64_t> checkedPairs;
    
    for (const auto& cell : grid) {
        int n = cell.size();
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                int obj1_idx = cell[i];
                int obj2_idx = cell[j];
                
                int id1 = objects[obj1_idx].getId();
                int id2 = objects[obj2_idx].getId();
                
                uint64_t pairKey = getPairKey(id1, id2);
                
                if (checkedPairs.insert(pairKey).second) {
                    candidates.push_back({id1, id2});
                }
            }
        }
    }
    
    return candidates;
}
