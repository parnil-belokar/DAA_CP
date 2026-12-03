#include "BruteForceDetector.h"

void BruteForceDetector::buildOrUpdate(const std::vector<GameObject>& objects) {
    // Brute force doesn't build any spatial structures
}

std::vector<std::pair<int, int>> BruteForceDetector::getBroadPhaseCandidates(const std::vector<GameObject>& objects) {
    std::vector<std::pair<int, int>> candidates;
    int n = objects.size();
    
    // Total possible pairs is N*(N-1)/2. Preallocate for speed if desired, but we can just reserve an estimate.
    // Actually, BruteForce returns ALL pairs.
    candidates.reserve((n * (n - 1)) / 2);
    
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            candidates.push_back({objects[i].getId(), objects[j].getId()});
        }
    }
    
    return candidates;
}
