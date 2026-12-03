#pragma once
#include "GameObject.h"
#include <vector>
#include <string>

enum class SpatialDistribution {
    Uniform,
    Random,
    SingleCluster,
    MultipleClusters
};

enum class MovementLevel {
    Static,
    Low,
    Medium,
    High
};

enum class ObjectSize {
    Small,
    Medium,
    Large,
    Mixed
};

struct WorkloadConfig {
    int objectCount = 1000;
    SpatialDistribution distribution = SpatialDistribution::Random;
    MovementLevel movement = MovementLevel::Medium;
    ObjectSize size = ObjectSize::Medium;
    unsigned int seed = 1337;
    double worldWidth = 800.0;
    double worldHeight = 600.0;

    std::string getDistributionStr() const;
    std::string getMovementStr() const;
    std::string getSizeStr() const;
};

class WorkloadGenerator {
public:
    static std::vector<GameObject> generate(const WorkloadConfig& config);
};
