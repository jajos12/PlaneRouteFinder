#pragma once
#include "Graph.h"
#include "Dijkstra.h" // For SearchResult
#include <vector>
#include <functional>

namespace Core {

class AStar {
public:
    // Returns path and exploration statistics
    static SearchResult findPath(const Graph& graph, int startId, int endId);
};

}
