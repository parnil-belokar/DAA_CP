#include "WorkloadGenerator.h"
#include <random>
#include <cmath>

std::string WorkloadConfig::getDistributionStr() const {
    switch (distribution) {
        case SpatialDistribution::Uniform: return "Uniform";
        case SpatialDistribution::Random: return "Random";
        case SpatialDistribution::SingleCluster: return "SingleCluster";
        case SpatialDistribution::MultipleClusters: return "MultipleClusters";
    }
    return "Unknown";
}

std::string WorkloadConfig::getMovementStr() const {
    switch (movement) {
        case MovementLevel::Static: return "Static";
        case MovementLevel::Low: return "Low";
        case MovementLevel::Medium: return "Medium";
        case MovementLevel::High: return "High";
    }
    return "Unknown";
}

std::string WorkloadConfig::getSizeStr() const {
    switch (size) {
        case ObjectSize::Small: return "Small";
        case ObjectSize::Medium: return "Medium";
        case ObjectSize::Large: return "Large";
        case ObjectSize::Mixed: return "Mixed";
    }
    return "Unknown";
}

std::vector<GameObject> WorkloadGenerator::generate(const WorkloadConfig& config) {
    std::vector<GameObject> objects;
    objects.reserve(config.objectCount);

    std::mt19937 gen(config.seed);
    std::uniform_real_distribution<> posDistX(0.0, config.worldWidth);
    std::uniform_real_distribution<> posDistY(0.0, config.worldHeight);
    
    // Size distribution
    std::uniform_real_distribution<> sizeSmall(2.0, 5.0);
    std::uniform_real_distribution<> sizeMedium(5.0, 15.0);
    std::uniform_real_distribution<> sizeLarge(15.0, 40.0);
    std::uniform_real_distribution<> sizeMixed(2.0, 40.0);
    
    // Velocity magnitude
    double velMag = 0.0;
    if (config.movement == MovementLevel::Low) velMag = 10.0;
    else if (config.movement == MovementLevel::Medium) velMag = 50.0;
    else if (config.movement == MovementLevel::High) velMag = 150.0;
    
    std::uniform_real_distribution<> angleDist(0.0, 2.0 * 3.14159265);
    std::uniform_real_distribution<> velMagVariation(velMag * 0.5, velMag * 1.5);

    // For clusters
    int numClusters = (config.distribution == SpatialDistribution::SingleCluster) ? 1 : 5;
    std::vector<std::pair<double, double>> clusterCenters;
    for (int i = 0; i < numClusters; ++i) {
        clusterCenters.push_back({posDistX(gen), posDistY(gen)});
    }
    std::uniform_int_distribution<> clusterSelect(0, numClusters - 1);
    std::normal_distribution<> clusterDist(0.0, std::min(config.worldWidth, config.worldHeight) * 0.1);

    // For uniform grid placement
    int gridCols = std::ceil(std::sqrt(config.objectCount));
    double cellW = config.worldWidth / gridCols;
    double cellH = config.worldHeight / gridCols;

    for (int i = 0; i < config.objectCount; ++i) {
        double w = 10.0, h = 10.0;
        
        // Size
        switch (config.size) {
            case ObjectSize::Small: w = h = sizeSmall(gen); break;
            case ObjectSize::Medium: w = h = sizeMedium(gen); break;
            case ObjectSize::Large: w = h = sizeLarge(gen); break;
            case ObjectSize::Mixed: w = h = sizeMixed(gen); break;
        }

        // Position
        double x = 0.0, y = 0.0;
        if (config.distribution == SpatialDistribution::Uniform) {
            int row = i / gridCols;
            int col = i % gridCols;
            x = col * cellW + cellW / 2.0;
            y = row * cellH + cellH / 2.0;
        } else if (config.distribution == SpatialDistribution::Random) {
            x = posDistX(gen);
            y = posDistY(gen);
        } else { // Single or Multiple Clusters
            int c = clusterSelect(gen);
            x = clusterCenters[c].first + clusterDist(gen);
            y = clusterCenters[c].second + clusterDist(gen);
        }

        // Keep inside bounds roughly
        x = std::max(0.0, std::min(config.worldWidth - w, x));
        y = std::max(0.0, std::min(config.worldHeight - h, y));

        // Velocity
        double vx = 0.0, vy = 0.0;
        if (config.movement != MovementLevel::Static) {
            double angle = angleDist(gen);
            double speed = velMagVariation(gen);
            vx = std::cos(angle) * speed;
            vy = std::sin(angle) * speed;
        }

        GameObject obj(i, x, y, w, h, vx, vy);
        objects.push_back(obj);
    }

    return objects;
}
