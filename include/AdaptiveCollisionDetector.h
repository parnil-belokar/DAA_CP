#pragma once
#include "ICollisionDetector.h"
#include <memory>
#include <string>

class AdaptiveCollisionDetector : public ICollisionDetector {
public:
    // Expose configuration via a struct to avoid magic numbers
    struct Config {
        int sapMaxThreshold;
        int gridMaxThreshold;
        
        double gridCellSize;
        int quadTreeCapacity;
        int quadTreeMaxDepth;
        
        Config() : sapMaxThreshold(2000), gridMaxThreshold(50000), gridCellSize(10.0), quadTreeCapacity(32), quadTreeMaxDepth(8) {}
    };

    AdaptiveCollisionDetector(double width, double height, const Config& config);

    void buildOrUpdate(const std::vector<GameObject>& objects) override;
    std::vector<std::pair<int, int>> getBroadPhaseCandidates(const std::vector<GameObject>& objects) override;

    // Diagnostics to make the dynamic choice explainable
    std::string getActiveStrategyName() const;
    std::string getActiveStrategyDetails() const;

private:
    void evaluateStrategy(int objectCount);

    double worldWidth;
    double worldHeight;
    Config config;
    
    enum class Strategy { NONE, SWEEP_AND_PRUNE, UNIFORM_GRID, QUADTREE };
    Strategy currentStrategy;
    
    std::shared_ptr<ICollisionDetector> activeDetector;
};
