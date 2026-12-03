#pragma once
#include <vector>
#include <memory>
#include "GameObject.h"
#include "ICollisionDetector.h"

class Scene {
public:
    Scene(double width, double height);

    void addGameObject(const GameObject& obj);
    void update(double dt);
    
    // For rendering separation
    const std::vector<GameObject>& getGameObjects() const;
    
    // Get boundaries
    double getWidth() const;
    double getHeight() const;

    // Collision Detection
    void setCollisionDetector(std::shared_ptr<ICollisionDetector> detector);

    // Performance Metrics
    int getLastPairsChecked() const;
    int getLastActualCollisions() const;
    std::vector<std::pair<int, int>> getLastActualCollisionPairs() const;
    
    double getLastBuildTimeMs() const;
    double getLastBroadPhaseTimeMs() const;
    double getLastNarrowPhaseTimeMs() const;
    double getLastSceneUpdateTimeMs() const;

private:
    void handleBoundaryCollisions();

    std::vector<GameObject> objects;
    double width;
    double height;
    
    std::shared_ptr<ICollisionDetector> collisionDetector;
    
    int lastPairsChecked = 0;
    int lastActualCollisions = 0;
    double lastBuildTimeMs = 0.0;
    double lastBroadPhaseTimeMs = 0.0;
    double lastNarrowPhaseTimeMs = 0.0;
    double lastSceneUpdateTimeMs = 0.0;
    std::vector<std::pair<int, int>> lastActualCollisionPairs;
};
