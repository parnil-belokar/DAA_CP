#include "SweepAndPruneDetector.h"
#include <algorithm>
#include <iostream>

SweepAndPruneDetector::SweepAndPruneDetector(SweepAxis axis) : axis(axis) {}

void SweepAndPruneDetector::setAxis(SweepAxis newAxis) {
    axis = newAxis;
}

void SweepAndPruneDetector::updateEndpoints(const std::vector<GameObject>& objects) {
    if (endpoints.size() != objects.size() * 2) {
        endpoints.resize(objects.size() * 2);
        
        // Initial setup
        for (size_t i = 0; i < objects.size(); ++i) {
            const AABB& box = objects[i].getAABB();
            endpoints[i * 2].objIdx = i;
            endpoints[i * 2].isMin = true;
            endpoints[i * 2].value = (axis == SweepAxis::X_AXIS) ? box.minX : box.minY;
            
            endpoints[i * 2 + 1].objIdx = i;
            endpoints[i * 2 + 1].isMin = false;
            endpoints[i * 2 + 1].value = (axis == SweepAxis::X_AXIS) ? box.maxX : box.maxY;
        }
    } else {
        // Update values
        for (size_t i = 0; i < endpoints.size(); ++i) {
            const AABB& box = objects[endpoints[i].objIdx].getAABB();
            if (endpoints[i].isMin) {
                endpoints[i].value = (axis == SweepAxis::X_AXIS) ? box.minX : box.minY;
            } else {
                endpoints[i].value = (axis == SweepAxis::X_AXIS) ? box.maxX : box.maxY;
            }
        }
    }
}

void SweepAndPruneDetector::insertionSort() {
    for (size_t i = 1; i < endpoints.size(); ++i) {
        Endpoint key = endpoints[i];
        int j = static_cast<int>(i) - 1;
        
        while (j >= 0 && endpoints[j].value > key.value) {
            endpoints[j + 1] = endpoints[j];
            j = j - 1;
        }
        endpoints[j + 1] = key;
    }
}

void SweepAndPruneDetector::buildOrUpdate(const std::vector<GameObject>& objects) {
    if (objects.empty()) return;
    updateEndpoints(objects);
    insertionSort();
}

std::vector<std::pair<int, int>> SweepAndPruneDetector::getBroadPhaseCandidates(const std::vector<GameObject>& objects) {
    std::vector<std::pair<int, int>> candidates;
    if (objects.empty()) return candidates;

    std::vector<int> activeList;
    
    for (const auto& ep : endpoints) {
        if (ep.isMin) {
            for (int activeIdx : activeList) {
                int id1 = objects[ep.objIdx].getId();
                int id2 = objects[activeIdx].getId();
                candidates.push_back({id1, id2});
            }
            activeList.push_back(ep.objIdx);
        } else {
            for (size_t i = 0; i < activeList.size(); ++i) {
                if (activeList[i] == ep.objIdx) {
                    activeList[i] = activeList.back();
                    activeList.pop_back();
                    break;
                }
            }
        }
    }
    
    return candidates;
}
