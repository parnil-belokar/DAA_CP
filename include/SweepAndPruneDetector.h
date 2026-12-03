#pragma once
#include "ICollisionDetector.h"
#include <vector>

enum class SweepAxis {
    X_AXIS,
    Y_AXIS
};

struct Endpoint {
    double value;
    bool isMin;
    int objIdx;
};

class SweepAndPruneDetector : public ICollisionDetector {
public:
    SweepAndPruneDetector(SweepAxis axis = SweepAxis::X_AXIS);
    
    void buildOrUpdate(const std::vector<GameObject>& objects) override;
    std::vector<std::pair<int, int>> getBroadPhaseCandidates(const std::vector<GameObject>& objects) override;

    void setAxis(SweepAxis newAxis);

private:
    void updateEndpoints(const std::vector<GameObject>& objects);
    void insertionSort();

    SweepAxis axis;
    std::vector<Endpoint> endpoints;
};
