#pragma once
#include <string>
#include <vector>
#include <memory>
#include "ICollisionDetector.h"
#include "WorkloadGenerator.h"

struct BenchmarkMetrics {
    std::string experimentId;
    unsigned int randomSeed;
    std::string algorithm;
    std::string algorithmParams;
    
    int objectCount;
    std::string distribution;
    std::string movementLevel;
    std::string objectSize;
    
    double worldWidth;
    double worldHeight;
    
    std::string gridCellSize;
    std::string quadtreeCapacity;
    std::string quadtreeMaxDepth;

    int framesRun;
    
    // Aggregated stats
    double avgBuildTimeMs;
    double avgUpdateTimeMs; // Same as build time for some, or separate
    double avgBroadPhaseTimeMs;
    double avgNarrowPhaseTimeMs;
    double avgTotalColTimeMs;
    double avgSceneTimeMs;
    double avgTotalFrameTimeMs;
    
    double minTotalColTimeMs;
    double maxTotalColTimeMs;

    double avgCandidates;
    double avgCollisions;
    
    double memoryUsageMb = 0.0;
    std::string correctnessStatus = "Valid";
};

class Benchmark {
public:
    static BenchmarkMetrics run(const std::string& expId,
                                const std::string& algoName, 
                                const std::string& algoParams,
                                std::shared_ptr<ICollisionDetector> detector, 
                                const std::vector<GameObject>& initialObjects,
                                const WorkloadConfig& config,
                                int numFrames);
                                
    static void exportToCSV(const std::vector<BenchmarkMetrics>& results, const std::string& filename);
};
