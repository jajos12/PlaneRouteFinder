#include "core/Dijkstra.h"
#include "core/Distance.h"
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>
#include <chrono>

namespace Core {

struct DNode {
    int id;
    double distance;
    
    bool operator>(const DNode& other) const {
        return distance > other.distance; // Min-heap
    }
};

SearchResult Dijkstra::findPath(const Graph& graph, int startId, int endId) {
    auto startTime = std::chrono::high_resolution_clock::now();
    
    SearchResult result;
    result.nodesExplored = 0;
    
    const auto& nodes = graph.getNodes();
    
    if (nodes.find(startId) == nodes.end() || nodes.find(endId) == nodes.end()) {
        result.computationTimeMs = 0.0;
        return result; // Invalid start or end
    }

    std::priority_queue<DNode, std::vector<DNode>, std::greater<DNode>> openSet;
    openSet.push({startId, 0.0});

    std::unordered_map<int, double> distance;
    std::unordered_map<int, int> cameFrom;

    distance[startId] = 0.0;

    while (!openSet.empty()) {
        DNode current = openSet.top();
        openSet.pop();

        // Track explored node
        result.exploredNodes.insert(current.id);
        result.nodesExplored++;

        if (current.id == endId) {
            // Reconstruct path
            int curr = endId;
            while (curr != startId) {
                result.path.push_back(curr);
                curr = cameFrom.at(curr);
            }
            result.path.push_back(startId);
            std::reverse(result.path.begin(), result.path.end());
            
            auto endTime = std::chrono::high_resolution_clock::now();
            result.computationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
            
            return result;
        }

        // Skip if we've found a better path already
        if (distance.count(current.id) && current.distance > distance[current.id]) {
            continue;
        }

        const auto& neighbors = graph.getNeighbors(current.id);
        double currentDist = distance[current.id];

        for (const auto& edge : neighbors) {
            double newDist = currentDist + edge.distance;
            
            if (!distance.count(edge.destId) || newDist < distance[edge.destId]) {
                cameFrom[edge.destId] = current.id;
                distance[edge.destId] = newDist;
                openSet.push({edge.destId, newDist});
            }
        }
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    result.computationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    
    return result; // No path found
}

}
