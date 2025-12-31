#pragma once
#include "Graph.h"
#include <vector>
#include <unordered_set>

namespace Core {

struct SearchResult {
    std::vector<int> path;
    std::unordered_set<int> exploredNodes;
    int nodesExplored;
    double computationTimeMs;
};

class Dijkstra {
public:
    // Returns path and exploration statistics
    static SearchResult findPath(const Graph& graph, int startId, int endId);
};

}
