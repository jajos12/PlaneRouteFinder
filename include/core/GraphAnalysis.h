#pragma once
#include "Graph.h"
#include "Edge.h"
#include <vector>
#include <unordered_map>

namespace Core {

struct HubInfo {
    int airportId;
    std::string iata;
    std::string name;
    int incomingFlights;
    int outgoingFlights;
    int totalConnections;
};

class GraphAnalysis {
public:
    // Minimum Spanning Tree (Kruskal's algorithm)
    static std::vector<Edge> computeMST(const Graph& graph);
    
    // Hub identification (airports with most connections)
    static std::vector<HubInfo> identifyHubs(const Graph& graph, int topN = 10);
    
    // Calculate total MST cost
    static double calculateMSTCost(const std::vector<Edge>& mst);
    
private:
    // Union-Find for Kruskal's
    class UnionFind {
    public:
        UnionFind(int n);
        int find(int x);
        bool unite(int x, int y);
    private:
        std::vector<int> parent;
        std::vector<int> rank;
    };
};

}
