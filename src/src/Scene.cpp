#include "Scene.h"
#include "Timer.h"
#include <unordered_map>
#include <iostream>

Scene::Scene(double width, double height) : width(width), height(height) {}

void Scene::addGameObject(const GameObject& obj) {
    objects.push_back(obj);
}

void Scene::setCollisionDetector(std::shared_ptr<ICollisionDetector> detector) {
    collisionDetector = detector;
}

void Scene::update(double dt) {
    Timer updateTimer;
    for (auto& obj : objects) {
        obj.updatePosition(dt);
        obj.setIsColliding(false); // Reset visual state
    }
    
    handleBoundaryCollisions();
    lastSceneUpdateTimeMs = updateTimer.getElapsedMs();
    
    if (collisionDetector) {
        Timer buildTimer;
        collisionDetector->buildOrUpdate(objects);
        lastBuildTimeMs = buildTimer.getElapsedMs();

        // 2. Broad Phase Query
        Timer broadTimer;
        auto candidates = collisionDetector->getBroadPhaseCandidates(objects);
        lastBroadPhaseTimeMs = broadTimer.getElapsedMs();
        
        lastPairsChecked = candidates.size();
        
        // 3. Narrow Phase (AABB intersection)
        Timer narrowTimer;
        
        // To do narrow phase quickly and track actual collisions
        std::vector<std::pair<int, int>> actualCollisions;
        actualCollisions.reserve(candidates.size());
        
        // Optimize lookup if IDs don't perfectly match index, but right now index == ID
        // Still, let's use direct lookup if we assume index == ID, which is true in our gen
        for (const auto& pair : candidates) {
            const auto& obj1 = objects[pair.first];
            const auto& obj2 = objects[pair.second];
            
            if (obj1.getAABB().intersects(obj2.getAABB())) {
                actualCollisions.push_back(pair);
            }
        }
        
        lastNarrowPhaseTimeMs = narrowTimer.getElapsedMs();
        lastActualCollisions = actualCollisions.size();
        lastActualCollisionPairs = actualCollisions; // Store them
        
        // Visual updates
        for (const auto& pair : actualCollisions) {
            objects[pair.first].setIsColliding(true);
            objects[pair.second].setIsColliding(true);
        }
    }
}

void Scene::handleBoundaryCollisions() {
    for (auto& obj : objects) {
        AABB box = obj.getAABB();
        double vx = obj.getVelocityX();
        double vy = obj.getVelocityY();
        bool bounced = false;

        if (box.minX < 0) {
            obj.setPosition(obj.getWidth() / 2.0, obj.getY());
            vx = -vx;
            bounced = true;
        } else if (box.maxX > width) {
            obj.setPosition(width - obj.getWidth() / 2.0, obj.getY());
            vx = -vx;
            bounced = true;
        }

        if (box.minY < 0) {
            obj.setPosition(obj.getX(), obj.getHeight() / 2.0);
            vy = -vy;
            bounced = true;
        } else if (box.maxY > height) {
            obj.setPosition(obj.getX(), height - obj.getHeight() / 2.0);
            vy = -vy;
            bounced = true;
        }

        if (bounced) {
            obj.setVelocity(vx, vy);
        }
    }
}

const std::vector<GameObject>& Scene::getGameObjects() const {
    return objects;
}

double Scene::getWidth() const { return width; }
double Scene::getHeight() const { return height; }

int Scene::getLastPairsChecked() const { return lastPairsChecked; }
int Scene::getLastActualCollisions() const { return lastActualCollisions; }
std::vector<std::pair<int, int>> Scene::getLastActualCollisionPairs() const { return lastActualCollisionPairs; }
double Scene::getLastBuildTimeMs() const { return lastBuildTimeMs; }
double Scene::getLastBroadPhaseTimeMs() const { return lastBroadPhaseTimeMs; }
double Scene::getLastNarrowPhaseTimeMs() const { return lastNarrowPhaseTimeMs; }
double Scene::getLastSceneUpdateTimeMs() const { return lastSceneUpdateTimeMs; }
