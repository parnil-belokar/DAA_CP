#include "AdaptiveCollisionDetector.h"
#include "SweepAndPruneDetector.h"
#include "UniformGridDetector.h"
#include "QuadTreeDetector.h"
#include <iostream>
#include <sstream>

AdaptiveCollisionDetector::AdaptiveCollisionDetector(double width, double height, const Config& conf)
    : worldWidth(width), worldHeight(height), config(conf), currentStrategy(Strategy::NONE), activeDetector(nullptr) {
}

void AdaptiveCollisionDetector::evaluateStrategy(int objectCount) {
    Strategy idealStrategy = Strategy::NONE;

    if (objectCount < config.sapMaxThreshold) {
        idealStrategy = Strategy::SWEEP_AND_PRUNE;
    } else if (objectCount < config.gridMaxThreshold) {
        idealStrategy = Strategy::UNIFORM_GRID;
    } else {
        idealStrategy = Strategy::QUADTREE;
    }

    if (currentStrategy != idealStrategy || activeDetector == nullptr) {
        currentStrategy = idealStrategy;
        
        switch (currentStrategy) {
            case Strategy::SWEEP_AND_PRUNE:
                activeDetector = std::make_shared<SweepAndPruneDetector>();
                break;
            case Strategy::UNIFORM_GRID:
                activeDetector = std::make_shared<UniformGridDetector>(worldWidth, worldHeight, config.gridCellSize);
                break;
            case Strategy::QUADTREE:
                activeDetector = std::make_shared<QuadTreeDetector>(worldWidth, worldHeight, config.quadTreeCapacity, config.quadTreeMaxDepth);
                break;
            default:
                // Fallback safe (should never hit)
                activeDetector = std::make_shared<SweepAndPruneDetector>();
                break;
        }
    }
}

void AdaptiveCollisionDetector::buildOrUpdate(const std::vector<GameObject>& objects) {
    // Determine and conditionally hot-swap the best structure 
    evaluateStrategy(static_cast<int>(objects.size()));
    
    // Delegate actual building/updating
    activeDetector->buildOrUpdate(objects);
}

std::vector<std::pair<int, int>> AdaptiveCollisionDetector::getBroadPhaseCandidates(const std::vector<GameObject>& objects) {
    if (!activeDetector) return {};
    return activeDetector->getBroadPhaseCandidates(objects);
}

std::string AdaptiveCollisionDetector::getActiveStrategyName() const {
    switch (currentStrategy) {
        case Strategy::SWEEP_AND_PRUNE: return "Adaptive_SweepAndPrune";
        case Strategy::UNIFORM_GRID:    return "Adaptive_UniformGrid";
        case Strategy::QUADTREE:        return "Adaptive_QuadTree";
        default:                        return "Adaptive_Unknown";
    }
}

std::string AdaptiveCollisionDetector::getActiveStrategyDetails() const {
    std::ostringstream oss;
    switch (currentStrategy) {
        case Strategy::SWEEP_AND_PRUNE: 
            oss << "Axis=X"; 
            break;
        case Strategy::UNIFORM_GRID:    
            oss << "CellSize=" << config.gridCellSize; 
            break;
        case Strategy::QUADTREE:        
            oss << "MaxObj=" << config.quadTreeCapacity << "_MaxDepth=" << config.quadTreeMaxDepth; 
            break;
        default: 
            oss << "None"; 
            break;
    }
    return oss.str();
}
