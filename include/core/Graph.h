#pragma once
#include "Node.h"
#include "Edge.h"
#include <unordered_map>
#include <vector>
#include <memory>

namespace Core {

class Graph {
public:
    void addNode(const Node& node);
    void addEdge(const Edge& edge);
    
    // Dynamic route management
    void addRoute(int sourceId, int destId, double distance);
    void removeRoute(int sourceId, int destId);
    bool hasRoute(int sourceId, int destId) const;

    const Node* getNode(int id) const;
    const std::vector<Edge>& getNeighbors(int nodeId) const;
    const std::unordered_map<int, Node>& getNodes() const;
    const std::unordered_map<int, std::vector<Edge>>& getAdjList() const { return adjList; }

private:
    std::unordered_map<int, Node> nodes;
    std::unordered_map<int, std::vector<Edge>> adjList;
};

}
