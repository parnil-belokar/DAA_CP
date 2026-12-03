#pragma once
#include "ICollisionDetector.h"

class BruteForceDetector : public ICollisionDetector {
public:
    void buildOrUpdate(const std::vector<GameObject>& objects) override;
    std::vector<std::pair<int, int>> getBroadPhaseCandidates(const std::vector<GameObject>& objects) override;
};
