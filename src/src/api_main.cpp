#include <iostream>
#include <string>
#include <memory>
#include <vector>
#include "json.hpp"
#include "Scene.h"
#include "GameObject.h"
#include "WorkloadGenerator.h"
#include "BruteForceDetector.h"
#include "UniformGridDetector.h"
#include "QuadTreeDetector.h"
#include "SweepAndPruneDetector.h"
#include "AdaptiveCollisionDetector.h"

using json = nlohmann::json;

SpatialDistribution parseDistribution(const std::string& s) {
    if (s == "Uniform") return SpatialDistribution::Uniform;
    if (s == "SingleCluster") return SpatialDistribution::SingleCluster;
    if (s == "MultipleClusters") return SpatialDistribution::MultipleClusters;
    return SpatialDistribution::Random;
}

MovementLevel parseMovement(const std::string& s) {
    if (s == "Static") return MovementLevel::Static;
    if (s == "Low") return MovementLevel::Low;
    if (s == "High") return MovementLevel::High;
    return MovementLevel::Medium;
}

ObjectSize parseSize(const std::string& s) {
    if (s == "Small") return ObjectSize::Small;
    if (s == "Large") return ObjectSize::Large;
    if (s == "Mixed") return ObjectSize::Mixed;
    return ObjectSize::Medium;
}

int main() {
    std::unique_ptr<Scene> scene = nullptr;
    std::shared_ptr<ICollisionDetector> detector = nullptr;
    
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        
        try {
            json req = json::parse(line);
            std::string action = req.value("action", "");
            
            if (action == "ping") {
                json res = {{"status", "ok"}};
                std::cout << res.dump() << "\n";
            }
            else if (action == "init") {
                double w = req.value("width", 800.0);
                double h = req.value("height", 600.0);
                scene = std::make_unique<Scene>(w, h);
                
                WorkloadConfig config;
                config.objectCount = req.value("objectCount", 100);
                config.seed = req.value("seed", 1337);
                config.worldWidth = w;
                config.worldHeight = h;
                config.distribution = parseDistribution(req.value("distribution", "Random"));
                config.movement = parseMovement(req.value("movementLevel", "Medium"));
                config.size = parseSize(req.value("objectSize", "Medium"));
                
                std::vector<GameObject> objects = WorkloadGenerator::generate(config);
                for (auto& obj : objects) {
                    scene->addGameObject(obj);
                }
                
                std::string algo = req.value("algorithm", "Adaptive");
                if (algo == "BruteForce") {
                    detector = std::make_shared<BruteForceDetector>();
                } else if (algo == "UniformGrid") {
                    detector = std::make_shared<UniformGridDetector>(w, h, req.value("gridCellSize", 10.0));
                } else if (algo == "QuadTree") {
                    detector = std::make_shared<QuadTreeDetector>(w, h, req.value("quadTreeCapacity", 32), req.value("quadTreeMaxDepth", 8));
                } else if (algo == "SweepAndPrune") {
                    detector = std::make_shared<SweepAndPruneDetector>(SweepAxis::X_AXIS);
                } else {
                    AdaptiveCollisionDetector::Config adaptConf;
                    detector = std::make_shared<AdaptiveCollisionDetector>(w, h, adaptConf);
                }
                scene->setCollisionDetector(detector);
                
                json res = {{"status", "ok"}};
                std::cout << res.dump() << "\n";
            }
            else if (action == "step") {
                if (!scene) {
                    json res = {{"error", "Scene not initialized"}};
                    std::cout << res.dump() << "\n";
                    continue;
                }
                
                double dt = req.value("dt", 1.0/60.0);
                scene->update(dt);
                
                json res;
                res["status"] = "ok";
                
                auto& objects = scene->getGameObjects();
                json objsJson = json::array();
                for (const auto& obj : objects) {
                    objsJson.push_back({
                        {"id", obj.getId()},
                        {"x", obj.getX()},
                        {"y", obj.getY()},
                        {"w", obj.getWidth()},
                        {"h", obj.getHeight()}
                    });
                }
                res["objects"] = objsJson;
                
                auto pairs = scene->getLastActualCollisionPairs();
                json pairsJson = json::array();
                for (const auto& p : pairs) {
                    pairsJson.push_back({p.first, p.second});
                }
                res["collisions"] = pairsJson;
                
                res["metrics"] = {
                    {"buildTimeMs", scene->getLastBuildTimeMs()},
                    {"broadPhaseTimeMs", scene->getLastBroadPhaseTimeMs()},
                    {"narrowPhaseTimeMs", scene->getLastNarrowPhaseTimeMs()},
                    {"sceneTimeMs", scene->getLastSceneUpdateTimeMs()},
                    {"pairsChecked", scene->getLastPairsChecked()},
                    {"actualCollisions", scene->getLastActualCollisions()}
                };
                
                std::cout << res.dump() << "\n";
            }
            else {
                json res = {{"error", "Unknown action"}};
                std::cout << res.dump() << "\n";
            }
            
            std::cout << std::flush;
        } catch (const std::exception& e) {
            json res = {{"error", e.what()}};
            std::cout << res.dump() << "\n";
            std::cout << std::flush;
        }
    }
    
    return 0;
}
