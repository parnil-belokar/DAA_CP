#include "Benchmark.h"
#include "Scene.h"
#include <iostream>
#include <chrono>
#include <fstream>
#include <limits>
#include <algorithm>
#include <regex>

BenchmarkMetrics Benchmark::run(const std::string& expId,
                                const std::string& algoName, 
                                const std::string& algoParams,
                                std::shared_ptr<ICollisionDetector> detector, 
                                const std::vector<GameObject>& initialObjects,
                                const WorkloadConfig& config,
                                int numFrames) {
    Scene scene(config.worldWidth, config.worldHeight);
    scene.setCollisionDetector(detector);

    for (const auto& obj : initialObjects) {
        scene.addGameObject(obj);
    }

    double totalBuildTime = 0.0;
    double totalBroadTime = 0.0;
    double totalNarrowTime = 0.0;
    double totalColTime = 0.0;
    double minColTime = std::numeric_limits<double>::max();
    double maxColTime = 0.0;
    double totalSceneTime = 0.0;
    double totalFrameTime = 0.0;
    long long totalPairs = 0;
    long long totalActual = 0;

    // Simulation loop
    double dt = 1.0 / 60.0;

    // Warm-up (ignored in timing)
    for (int i = 0; i < 5; ++i) {
        try {
            scene.update(dt);
        } catch (const std::bad_alloc& e) {
            std::cerr << "\n    [EXCEPTION] std::bad_alloc caught during warm-up! " << algoName << " exceeded memory limits.\n";
            BenchmarkMetrics metrics;
            metrics.experimentId = expId;
            metrics.randomSeed = config.seed;
            metrics.algorithm = algoName;
            metrics.algorithmParams = algoParams;
            metrics.objectCount = config.objectCount;
            metrics.distribution = config.getDistributionStr();
            metrics.movementLevel = config.getMovementStr();
            metrics.objectSize = config.getSizeStr();
            metrics.worldWidth = config.worldWidth;
            metrics.worldHeight = config.worldHeight;
            metrics.correctnessStatus = "INFEASIBLE (bad_alloc)";
            return metrics;
        }
    }

    for (int i = 0; i < numFrames; ++i) {
        auto startFrame = std::chrono::high_resolution_clock::now();
        
        try {
            scene.update(dt);
        } catch (const std::bad_alloc& e) {
            std::cerr << "\n    [EXCEPTION] std::bad_alloc caught! " << algoName << " exceeded memory limits.\n";
            BenchmarkMetrics metrics;
            metrics.experimentId = expId;
            metrics.randomSeed = config.seed;
            metrics.algorithm = algoName;
            metrics.algorithmParams = algoParams;
            metrics.objectCount = config.objectCount;
            metrics.distribution = config.getDistributionStr();
            metrics.movementLevel = config.getMovementStr();
            metrics.objectSize = config.getSizeStr();
            metrics.worldWidth = config.worldWidth;
            metrics.worldHeight = config.worldHeight;
            metrics.correctnessStatus = "INFEASIBLE (bad_alloc)";
            return metrics;
        }
        
        auto endFrame = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> frameDur = endFrame - startFrame;
        
        double fTime = frameDur.count();
        double cTime = scene.getLastBuildTimeMs() + scene.getLastBroadPhaseTimeMs() + scene.getLastNarrowPhaseTimeMs();
        
        totalFrameTime += fTime;
        totalSceneTime += scene.getLastSceneUpdateTimeMs();
        
        totalBuildTime += scene.getLastBuildTimeMs();
        totalBroadTime += scene.getLastBroadPhaseTimeMs();
        totalNarrowTime += scene.getLastNarrowPhaseTimeMs();
        totalColTime += cTime;
        
        minColTime = std::min(minColTime, cTime);
        maxColTime = std::max(maxColTime, cTime);
        
        totalPairs += scene.getLastPairsChecked();
        totalActual += scene.getLastActualCollisions();
        
        // Timeout check: if a single frame takes more than 3 seconds (3000 ms), abort
        if (fTime > 3000.0) {
            BenchmarkMetrics metrics;
            metrics.experimentId = expId;
            metrics.randomSeed = config.seed;
            metrics.algorithm = algoName;
            metrics.algorithmParams = algoParams;
            metrics.objectCount = config.objectCount;
            metrics.distribution = config.getDistributionStr();
            metrics.movementLevel = config.getMovementStr();
            metrics.objectSize = config.getSizeStr();
            metrics.worldWidth = config.worldWidth;
            metrics.worldHeight = config.worldHeight;
            metrics.correctnessStatus = "TIMEOUT";
            return metrics;
        }
    }

    BenchmarkMetrics metrics;
    metrics.experimentId = expId;
    metrics.randomSeed = config.seed;
    metrics.algorithm = algoName;
    metrics.algorithmParams = algoParams;
    metrics.objectCount = config.objectCount;
    metrics.distribution = config.getDistributionStr();
    metrics.movementLevel = config.getMovementStr();
    metrics.objectSize = config.getSizeStr();
    
    // Parse grid/quadtree parameters from algoParams
    metrics.gridCellSize = "null";
    metrics.quadtreeCapacity = "null";
    metrics.quadtreeMaxDepth = "null";
    
    if (algoName == "UniformGrid") {
        std::regex re("CellSize=([\\d\\.]+)");
        std::smatch match;
        if (std::regex_search(algoParams, match, re)) {
            metrics.gridCellSize = match[1];
        }
    } else if (algoName == "QuadTree") {
        std::regex re("MaxObj=(\\d+)_MaxDepth=(\\d+)");
        std::smatch match;
        if (std::regex_search(algoParams, match, re)) {
            metrics.quadtreeCapacity = match[1];
            metrics.quadtreeMaxDepth = match[2];
        }
    }
    metrics.worldWidth = config.worldWidth;
    metrics.worldHeight = config.worldHeight;
    metrics.memoryUsageMb = 0.0; // Not available on Windows without complex API calls
    metrics.correctnessStatus = "Valid"; // Will be updated by main.cpp

    metrics.framesRun = numFrames;
    metrics.avgCandidates = static_cast<double>(totalPairs) / numFrames;
    metrics.avgCollisions = static_cast<double>(totalActual) / numFrames;
    metrics.minTotalColTimeMs = minColTime;
    metrics.maxTotalColTimeMs = maxColTime;
    
    metrics.avgBuildTimeMs = totalBuildTime / numFrames;
    metrics.avgBroadPhaseTimeMs = totalBroadTime / numFrames;
    metrics.avgNarrowPhaseTimeMs = totalNarrowTime / numFrames;
    metrics.avgTotalColTimeMs = totalColTime / numFrames;
    
    metrics.avgUpdateTimeMs = metrics.avgBuildTimeMs; // Alias
    
    metrics.avgSceneTimeMs = totalSceneTime / numFrames;
    metrics.avgTotalFrameTimeMs = totalFrameTime / numFrames;

    return metrics;
}

void Benchmark::exportToCSV(const std::vector<BenchmarkMetrics>& results, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open " << filename << " for writing.\n";
        return;
    }

    // Write header
    file << "experiment_id,random_seed,world_width,world_height,algorithm,object_count,distribution,movement_level,object_size,"
         << "grid_cell_size,quadtree_capacity,quadtree_max_depth,"
         << "average_scene_update_ms,average_build_time_ms,average_structure_update_ms,average_broad_phase_time_ms,average_narrow_phase_time_ms,"
         << "average_total_time_ms,min_total_time_ms,max_total_time_ms,candidate_pairs,actual_collisions,memory_usage_mb,correctness_status\n";

    for (const auto& m : results) {
        file << m.experimentId << ","
             << m.randomSeed << ","
             << m.worldWidth << ","
             << m.worldHeight << ","
             << m.algorithm << ","
             << m.objectCount << ","
             << m.distribution << ","
             << m.movementLevel << ","
             << m.objectSize << ","
             << m.gridCellSize << ","
             << m.quadtreeCapacity << ","
             << m.quadtreeMaxDepth << ","
             << m.avgSceneTimeMs << ","
             << m.avgBuildTimeMs << ","
             << m.avgUpdateTimeMs << ","
             << m.avgBroadPhaseTimeMs << ","
             << m.avgNarrowPhaseTimeMs << ","
             << m.avgTotalColTimeMs << ","
             << m.minTotalColTimeMs << ","
             << m.maxTotalColTimeMs << ","
             << m.avgCandidates << ","
             << m.avgCollisions << ","
             << m.memoryUsageMb << ","
             << m.correctnessStatus << "\n";
    }
}
