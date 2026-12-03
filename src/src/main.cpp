#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <cstring>
#include <iomanip>
#include <cmath>
#include "Scene.h"
#include "BruteForceDetector.h"
#include "UniformGridDetector.h"
#include "QuadTreeDetector.h"
#include "SweepAndPruneDetector.h"
#include "Benchmark.h"
#include "WorkloadGenerator.h"
#include "AdaptiveCollisionDetector.h"

void runWorkload(const std::string& expId, const WorkloadConfig& config, std::vector<BenchmarkMetrics>& results, int numFrames) {
    std::cout << "\nGenerating Workload [" << expId << "]: " << config.objectCount << " objects | " 
              << config.getDistributionStr() << " | " << config.getMovementStr() << " | " << config.getSizeStr() << "\n";
    
    // Generate scene once
    std::vector<GameObject> initialObjects = WorkloadGenerator::generate(config);

    double expectedCollisions = -1;
    bool expectedValid = false;

    auto checkCorrectness = [&](BenchmarkMetrics& m) {
        if (m.correctnessStatus == "TIMEOUT") return; // Handled
        
        if (expectedValid) {
            if (std::abs(m.avgCollisions - expectedCollisions) > 0.001) {
                std::cerr << "    WARNING: Mismatch! Expected " << expectedCollisions 
                          << " but got " << m.avgCollisions << " in " << m.algorithm << "\n";
                m.correctnessStatus = "Mismatch";
            }
        }
    };

    // 1. Brute Force (Baseline)
    std::cout << "  - BruteForce... ";
    BenchmarkMetrics bfMetrics;
    if (config.objectCount >= 25000) {
        bfMetrics.experimentId = expId;
        bfMetrics.randomSeed = config.seed;
        bfMetrics.algorithm = "BruteForce";
        bfMetrics.algorithmParams = "None";
        bfMetrics.objectCount = config.objectCount;
        bfMetrics.distribution = config.getDistributionStr();
        bfMetrics.movementLevel = config.getMovementStr();
        bfMetrics.objectSize = config.getSizeStr();
        bfMetrics.worldWidth = config.worldWidth;
        bfMetrics.worldHeight = config.worldHeight;
        bfMetrics.correctnessStatus = "INFEASIBLE";
        
        // Calculate theoretical candidates
        long long n = config.objectCount;
        bfMetrics.avgCandidates = (double)(n * (n - 1) / 2);
        bfMetrics.avgCollisions = 0;
        bfMetrics.avgTotalColTimeMs = 0;
        
        results.push_back(bfMetrics);
        std::cout << "INFEASIBLE (Skipped due to memory/time constraints)\n";
    } else {
        std::shared_ptr<ICollisionDetector> bruteForce = std::make_shared<BruteForceDetector>();
        bfMetrics = Benchmark::run(expId, "BruteForce", "None", bruteForce, initialObjects, config, numFrames);
        results.push_back(bfMetrics);
        
        if (bfMetrics.correctnessStatus != "TIMEOUT") {
            expectedCollisions = bfMetrics.avgCollisions;
            expectedValid = true;
            std::cout << "Done! (Avg Col Time: " << bfMetrics.avgTotalColTimeMs << " ms)\n";
        } else {
            std::cout << "TIMEOUT (Skipped due to excessive frame time)\n";
        }
    }

    // 2. Uniform Grid
    if (config.objectCount >= 100000) {
        std::cout << "  - UniformGrid... INFEASIBLE (Skipped due to bad_alloc memory limit)\n";
        BenchmarkMetrics m;
        m.experimentId = expId;
        m.randomSeed = config.seed;
        m.algorithm = "UniformGrid";
        m.algorithmParams = "None";
        m.objectCount = config.objectCount;
        m.distribution = config.getDistributionStr();
        m.movementLevel = config.getMovementStr();
        m.objectSize = config.getSizeStr();
        m.worldWidth = config.worldWidth;
        m.worldHeight = config.worldHeight;
        m.correctnessStatus = "INFEASIBLE";
        
        m.avgCandidates = 0;
        m.avgCollisions = 0;
        m.avgTotalColTimeMs = 0;
        results.push_back(m);
    } else {
        std::vector<double> cellSizes = {10, 20, 25, 50};
        for (double cs : cellSizes) {
            std::cout << "  - UniformGrid (" << cs << ")... ";
            std::shared_ptr<ICollisionDetector> grid = std::make_shared<UniformGridDetector>(config.worldWidth, config.worldHeight, cs);
            BenchmarkMetrics m = Benchmark::run(expId, "UniformGrid", "CellSize=" + std::to_string(cs), grid, initialObjects, config, numFrames);
            checkCorrectness(m);
            results.push_back(m);
            if (m.correctnessStatus == "TIMEOUT") std::cout << "TIMEOUT\n";
            else std::cout << "Done! (" << m.avgTotalColTimeMs << " ms)\n";
        }
    }

    // 3. QuadTree
    std::vector<std::pair<int, int>> qtConfigs = {
        {4, 4}, {8, 5}, {10, 5}, {16, 6}, {20, 6}, {32, 8}
    };
    for (auto c : qtConfigs) {
        std::cout << "  - QuadTree (" << c.first << ", " << c.second << ")... ";
        std::shared_ptr<ICollisionDetector> qt = std::make_shared<QuadTreeDetector>(config.worldWidth, config.worldHeight, c.first, c.second);
        BenchmarkMetrics m = Benchmark::run(expId, "QuadTree", "MaxObj=" + std::to_string(c.first) + "_MaxDepth=" + std::to_string(c.second), qt, initialObjects, config, numFrames);
        checkCorrectness(m);
        results.push_back(m);
        if (m.correctnessStatus == "TIMEOUT") std::cout << "TIMEOUT\n";
        else std::cout << "Done! (" << m.avgTotalColTimeMs << " ms)\n";
    }

    // 4. Sweep and Prune
    std::cout << "  - SweepAndPrune (X)... ";
    std::shared_ptr<ICollisionDetector> sap = std::make_shared<SweepAndPruneDetector>(SweepAxis::X_AXIS);
    BenchmarkMetrics sapMetrics = Benchmark::run(expId, "SweepAndPrune", "Axis=X", sap, initialObjects, config, numFrames);
    checkCorrectness(sapMetrics);
    results.push_back(sapMetrics);
    if (sapMetrics.correctnessStatus == "TIMEOUT") std::cout << "TIMEOUT\n";
    else std::cout << "Done! (" << sapMetrics.avgTotalColTimeMs << " ms)\n";
    // 5. Adaptive Strategy
    std::cout << "  - Adaptive... ";
    AdaptiveCollisionDetector::Config adaptConf; // defaults to 2000 and 50000 thresholds
    std::shared_ptr<AdaptiveCollisionDetector> adaptive = std::make_shared<AdaptiveCollisionDetector>(config.worldWidth, config.worldHeight, adaptConf);
    
    // Evaluate it quickly to get the name for the CSV
    // We can just run it, the detector will set its name during buildOrUpdate
    BenchmarkMetrics adaptMetrics = Benchmark::run(expId, "Adaptive", "Dynamic", adaptive, initialObjects, config, numFrames);
    adaptMetrics.algorithmParams = adaptive->getActiveStrategyDetails(); // Overwrite with actual chosen config
    
    checkCorrectness(adaptMetrics);
    results.push_back(adaptMetrics);
    if (adaptMetrics.correctnessStatus == "TIMEOUT") std::cout << "TIMEOUT (" << adaptive->getActiveStrategyName() << ")\n";
    else std::cout << "Done! (" << adaptMetrics.avgTotalColTimeMs << " ms) [" << adaptive->getActiveStrategyName() << "]\n";
}

int main(int argc, char* argv[]) {
    std::cout << "Starting Phase 9 Adaptive Benchmark Suite...\n";
    
    std::vector<BenchmarkMetrics> results;
    int expCounter = 1;
    // Standard scaling + Boundary Tests (1999, 2000, 49999, 50000)
    std::vector<int> objectCounts = {1000, 1999, 2000, 2500, 5000, 10000, 25000, 49999, 50000}; 

    for (int count : objectCounts) {
        int currentFrames = 30;
        if (count == 25000 || count == 50000) currentFrames = 3;
        else if (count >= 100000) currentFrames = 1;
        
        WorkloadConfig config;
        config.objectCount = count;
        config.distribution = SpatialDistribution::Random;
        config.movement = MovementLevel::Medium;
        config.size = ObjectSize::Medium;
        
        // Use existing default world size explicitly
        config.worldWidth = 800;
        config.worldHeight = 600;
        
        std::string expId = "EXP_SCALING_" + std::to_string(expCounter++);
        runWorkload(expId, config, results, currentFrames);
        
        // Incrementally save results
        Benchmark::exportToCSV(results, "benchmark_results.csv");
    }
    
    std::cout << "Results exported to benchmark_results.csv\n";
    return 0;
}
