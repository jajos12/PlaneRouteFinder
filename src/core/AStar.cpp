#include "core/AStar.h"
#include "core/Distance.h"
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>
#include <cmath>
#include <chrono>

namespace Core {

struct PNode {
    int id;
    double f_score;
    
    bool operator>(const PNode& other) const {
        return f_score > other.f_score; // Min-heap
    }
};

SearchResult AStar::findPath(const Graph& graph, int startId, int endId) {
    auto startTime = std::chrono::high_resolution_clock::now();
    
    SearchResult result;
    result.nodesExplored = 0;
    
    const auto& nodes = graph.getNodes();
    
    if (nodes.find(startId) == nodes.end() || nodes.find(endId) == nodes.end()) {
        result.computationTimeMs = 0.0;
        return result; // Invalid start or end
    }

    std::priority_queue<PNode, std::vector<PNode>, std::greater<PNode>> openSet;
    openSet.push({startId, 0.0});

    std::unordered_map<int, double> gScore;
    std::unordered_map<int, int> cameFrom;
    
    gScore[startId] = 0.0;
    
    const Node& endNode = nodes.at(endId);

    while (!openSet.empty()) {
        PNode current = openSet.top();
        openSet.pop();

        // Track explored node
        result.exploredNodes.insert(current.id);
        result.nodesExplored++;

        if (current.id == endId) {
            // Reconstruct path
            std::vector<int> path;
            int curr = endId;
            while (curr != startId) {
                path.push_back(curr);
                curr = cameFrom.at(curr);
            }
            path.push_back(startId);
            std::reverse(path.begin(), path.end());
            
            result.path = path;
            
            auto endTime = std::chrono::high_resolution_clock::now();
            result.computationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
            
            return result;
        }

        const auto& neighbors = graph.getNeighbors(current.id);
        const Node& currNode = nodes.at(current.id);
        double currentG = gScore[current.id];

        for (const auto& edge : neighbors) {
            double tentativeG = currentG + edge.distance;
            
            if (!gScore.count(edge.destId) || tentativeG < gScore[edge.destId]) {
                cameFrom[edge.destId] = current.id;
                gScore[edge.destId] = tentativeG;
                
                const Node& neighborNode = nodes.at(edge.destId);
                double h = Utils::haversine(neighborNode.latitude, neighborNode.longitude, 
                                          endNode.latitude, endNode.longitude);
                
                openSet.push({edge.destId, tentativeG + h});
            }
        }
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    result.computationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    
    return result; // No path found
}

}
