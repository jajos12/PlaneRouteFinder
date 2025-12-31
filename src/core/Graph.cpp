#include "core/Graph.h"
#include <algorithm>

namespace Core {

void Graph::addNode(const Node& node) {
    nodes[node.id] = node;
}

void Graph::addEdge(const Edge& edge) {
    adjList[edge.sourceId].push_back(edge);
}

const Node* Graph::getNode(int id) const {
    auto it = nodes.find(id);
    if (it != nodes.end()) {
        return &it->second;
    }
    return nullptr;
}

const std::vector<Edge>& Graph::getNeighbors(int nodeId) const {
    static const std::vector<Edge> empty;
    auto it = adjList.find(nodeId);
    if (it != adjList.end()) {
        return it->second;
    }
    return empty;
}

const std::unordered_map<int, Node>& Graph::getNodes() const {
    return nodes;
}

void Graph::addRoute(int sourceId, int destId, double distance) {
    Edge edge{sourceId, destId, distance};
    addEdge(edge);
}

void Graph::removeRoute(int sourceId, int destId) {
    auto it = adjList.find(sourceId);
    if (it != adjList.end()) {
        auto& edges = it->second;
        edges.erase(
            std::remove_if(edges.begin(), edges.end(),
                [destId](const Edge& e) { return e.destId == destId; }),
            edges.end()
        );
    }
}

bool Graph::hasRoute(int sourceId, int destId) const {
    auto it = adjList.find(sourceId);
    if (it == adjList.end()) return false;
    
    for (const auto& edge : it->second) {
        if (edge.destId == destId) return true;
    }
    return false;
}

}
