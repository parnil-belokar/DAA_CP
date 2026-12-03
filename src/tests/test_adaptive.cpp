#include <iostream>
#include <cassert>
#include <vector>
#include <algorithm>
#include "AdaptiveCollisionDetector.h"
#include "BruteForceDetector.h"
#include "WorkloadGenerator.h"
#include "Scene.h"

void testBoundaries() {
    std::cout << "[Test] Verifying Selection Boundaries...\n";
    
    AdaptiveCollisionDetector::Config config;
    AdaptiveCollisionDetector detector(800, 600, config);

    auto testN = [&](int n, const std::string& expectedName) {
        std::vector<GameObject> objects;
        for (int i = 0; i < n; i++) objects.push_back(GameObject(i, 0.0, 0.0, 10.0, 10.0, 0.0, 0.0));
        detector.buildOrUpdate(objects);
        assert(detector.getActiveStrategyName() == expectedName);
        std::cout << "  - N=" << n << " correctly selected " << expectedName << "\n";
    };

    testN(1999, "Adaptive_SweepAndPrune");
    testN(2000, "Adaptive_UniformGrid");
    testN(49999, "Adaptive_UniformGrid");
    testN(50000, "Adaptive_QuadTree");
}

void testCorrectness() {
    std::cout << "\n[Test] Verifying Correctness vs BruteForce...\n";
    
    WorkloadConfig wConf;
    wConf.seed = 42;
    wConf.worldWidth = 800;
    wConf.worldHeight = 600;
    wConf.distribution = SpatialDistribution::Random;
    wConf.movement = MovementLevel::Medium;
    wConf.size = ObjectSize::Medium;
    
    auto testN = [&](int n, SpatialDistribution dist, MovementLevel mov, ObjectSize sz, int sapThresh, int gridThresh) {
        wConf.objectCount = n;
        wConf.distribution = dist;
        wConf.movement = mov;
        wConf.size = sz;
        
        std::vector<GameObject> initialObjects;
        if (n > 0) {
            initialObjects = WorkloadGenerator::generate(wConf);
        }
        
        Scene sceneAdaptive(800, 600);
        AdaptiveCollisionDetector::Config aConf;
        aConf.sapMaxThreshold = sapThresh;
        aConf.gridMaxThreshold = gridThresh;
        
        auto adaptive = std::make_shared<AdaptiveCollisionDetector>(800, 600, aConf);
        sceneAdaptive.setCollisionDetector(adaptive);
        for (auto& obj : initialObjects) sceneAdaptive.addGameObject(obj);
        
        Scene sceneBrute(800, 600);
        auto brute = std::make_shared<BruteForceDetector>();
        sceneBrute.setCollisionDetector(brute);
        for (auto& obj : initialObjects) sceneBrute.addGameObject(obj);
        
        sceneAdaptive.update(1.0/60.0);
        sceneBrute.update(1.0/60.0);
        
        auto adaptivePairs = sceneAdaptive.getLastActualCollisionPairs();
        auto brutePairs = sceneBrute.getLastActualCollisionPairs();
        
        auto canonicalize = [](std::vector<std::pair<int, int>>& pairs) {
            for (auto& p : pairs) {
                if (p.first > p.second) std::swap(p.first, p.second);
            }
            std::sort(pairs.begin(), pairs.end());
            pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
        };
        
        canonicalize(adaptivePairs);
        canonicalize(brutePairs);
        
        assert(adaptivePairs.size() == brutePairs.size());
        for (size_t i = 0; i < adaptivePairs.size(); i++) {
            assert(adaptivePairs[i] == brutePairs[i]);
        }
        
        std::cout << "  - Correctness matched: N=" << n << " (" << adaptive->getActiveStrategyName() << ") -> " << adaptivePairs.size() << " exact pairs.\n";
    };

    // Edge Cases
    testN(0, SpatialDistribution::Random, MovementLevel::Static, ObjectSize::Small, 2000, 50000);
    testN(1, SpatialDistribution::Random, MovementLevel::Static, ObjectSize::Small, 2000, 50000);
    
    // Scale Thresholds (Keep N relatively small to avoid Brute Force out-of-memory > 10GB allocations)
    testN(1999, SpatialDistribution::Random, MovementLevel::Medium, ObjectSize::Medium, 2000, 50000);
    testN(2000, SpatialDistribution::Uniform, MovementLevel::Low, ObjectSize::Large, 2000, 50000);
    
    // Test QuadTree boundary safely at a smaller N by dynamically adjusting thresholds
    testN(4999, SpatialDistribution::MultipleClusters, MovementLevel::High, ObjectSize::Mixed, 2000, 5000);
    testN(5000, SpatialDistribution::SingleCluster, MovementLevel::Static, ObjectSize::Small, 2000, 5000);
}



int main() {
    std::cout << "Running AdaptiveCollisionDetector Tests...\n\n";
    
    testBoundaries();
    testCorrectness();
    
    std::cout << "\nAll tests passed successfully!\n";
    return 0;
}
