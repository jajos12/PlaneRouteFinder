#include "core/GraphAnalysis.h"
#include <algorithm>
#include <unordered_set>

namespace Core {

// Union-Find implementation
GraphAnalysis::UnionFind::UnionFind(int n) : parent(n), rank(n, 0) {
    for (int i = 0; i < n; i++) {
        parent[i] = i;
    }
}

int GraphAnalysis::UnionFind::find(int x) {
    if (parent[x] != x) {
        parent[x] = find(parent[x]); // Path compression
    }
    return parent[x];
}

bool GraphAnalysis::UnionFind::unite(int x, int y) {
    int rootX = find(x);
    int rootY = find(y);
    
    if (rootX == rootY) return false;
    
    // Union by rank
    if (rank[rootX] < rank[rootY]) {
        parent[rootX] = rootY;
    } else if (rank[rootX] > rank[rootY]) {
        parent[rootY] = rootX;
    } else {
        parent[rootY] = rootX;
        rank[rootX]++;
    }
    return true;
}

// Kruskal's MST algorithm
std::vector<Edge> GraphAnalysis::computeMST(const Graph& graph) {
    std::vector<Edge> allEdges;
    std::unordered_set<long long> seenEdges; // To avoid duplicates
    
    const auto& nodes = graph.getNodes();
    
    // Collect all edges
    for (const auto& [nodeId, node] : nodes) {
        const auto& neighbors = graph.getNeighbors(nodeId);
        for (const auto& edge : neighbors) {
            // Create unique edge identifier (smaller ID first)
            long long edgeKey = (nodeId < edge.destId) ? 
                ((long long)nodeId << 32) | edge.destId :
                ((long long)edge.destId << 32) | nodeId;
            
            if (seenEdges.find(edgeKey) == seenEdges.end()) {
                allEdges.push_back(edge);
                seenEdges.insert(edgeKey);
            }
        }
    }
    
    // Sort edges by distance (weight)
    std::sort(allEdges.begin(), allEdges.end(), 
        [](const Edge& a, const Edge& b) { return a.distance < b.distance; });
    
    // Create ID mapping (node IDs might not be 0-indexed)
    std::unordered_map<int, int> idToIndex;
    int index = 0;
    for (const auto& [id, node] : nodes) {
        idToIndex[id] = index++;
    }
    
    UnionFind uf(nodes.size());
    std::vector<Edge> mst;
    
    // Kruskal's algorithm
    for (const auto& edge : allEdges) {
        int srcIdx = idToIndex[edge.sourceId];
        int dstIdx = idToIndex[edge.destId];
        
        if (uf.unite(srcIdx, dstIdx)) {
            mst.push_back(edge);
            if (mst.size() == nodes.size() - 1) {
                break; // MST complete
            }
        }
    }
    
    return mst;
}

std::vector<HubInfo> GraphAnalysis::identifyHubs(const Graph& graph, int topN) {
    std::unordered_map<int, HubInfo> hubData;
    
    const auto& nodes = graph.getNodes();
    
    // Initialize hub info for all airports
    for (const auto& [id, node] : nodes) {
        HubInfo info;
        info.airportId = id;
        info.iata = node.iata;
        info.name = node.name;
        info.incomingFlights = 0;
        info.outgoingFlights = 0;
        info.totalConnections = 0;
        hubData[id] = info;
    }
    
    // Count connections
    for (const auto& [nodeId, node] : nodes) {
        const auto& outgoing = graph.getNeighbors(nodeId);
        hubData[nodeId].outgoingFlights = outgoing.size();
        
        // Count incoming
        for (const auto& edge : outgoing) {
            hubData[edge.destId].incomingFlights++;
        }
    }
    
    // Calculate total
    for (auto& [id, info] : hubData) {
        info.totalConnections = info.incomingFlights + info.outgoingFlights;
    }
    
    // Convert to vector and sort
    std::vector<HubInfo> hubs;
    for (const auto& [id, info] : hubData) {
        hubs.push_back(info);
    }
    
    std::sort(hubs.begin(), hubs.end(),
        [](const HubInfo& a, const HubInfo& b) {
            return a.totalConnections > b.totalConnections;
        });
    
    // Return top N
    if (hubs.size() > static_cast<size_t>(topN)) {
        hubs.resize(topN);
    }
    
    return hubs;
}

double GraphAnalysis::calculateMSTCost(const std::vector<Edge>& mst) {
    double total = 0.0;
    for (const auto& edge : mst) {
        total += edge.distance;
    }
    return total;
}

}
