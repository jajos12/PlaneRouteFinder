#pragma once
#include "core/Graph.h"
#include "core/Dijkstra.h"
#include "core/GraphAnalysis.h"
#include <functional>

namespace Ui {
    class Renderer; // Forward declaration


class GuiLayer {
public:
    GuiLayer(Core::Graph& graph);

    void render(int& selectedStartId, int& selectedEndId, bool& triggerSearch);
    void renderRouteInfo(const std::vector<int>& currentPath, double mstCost = 0.0);
    void renderMetrics(const Core::SearchResult& astarResult, const Core::SearchResult& dijkstraResult);
    void renderMSTAnalysis(const std::vector<Core::Edge>& mst, const Core::Graph& graph);
    void renderHubAnalysis(const std::vector<Core::HubInfo>& hubs);
    void setHoveredAirport(int airportId); // Called by Renderer
    
    // Algorithm selection
    enum class Algorithm { AStar, Dijkstra, Both };
    Algorithm getSelectedAlgorithm() const { return selectedAlgorithm; }
    
    // Analysis triggers
    bool shouldComputeMST() const { return computeMST; }
    bool shouldShowHubs() const { return showHubs; }
    void resetAnalysisFlags() { computeMST = false; showHubs = false; }
    
    // View controls
    void renderViewControls(Ui::Renderer& renderer);
    
    // Keyboard shortcut triggers (called from main)
    void triggerFindRoute() { /* Will trigger in render via reference */ }
    void triggerComputeMST() { computeMST = true; }
    void triggerShowHubs() { showHubs = true; }
    void setAlgorithm(Algorithm alg) { selectedAlgorithm = alg; }
    
    // Search history
    // Search history and simulation
    void renderSearchHistory(int& startId, int& endId, bool& triggerSearch);
    void renderSimulationPanel();
    void addToHistory(int startId, int endId, const std::string& startIata, const std::string& endIata);
    
    // Loading states
    void setComputingMST(bool computing) { isComputingMST = computing; }
    void setComputingHubs(bool computing) { isComputingHubs = computing; }
    
    // Legend and visibility
    void renderLegend();
    bool shouldShowAirports() const { return showAirports; }
    bool shouldShowRoutes() const { return showRoutes; }
    bool shouldShowMSTLayer() const { return showMST; }

private:
    Core::Graph& graph;
    int hoveredAirportId;
    
    // Helper to render a searchable combo
    bool renderAirportSelection(const char* label, int& selectedId, char* filterBuffer, size_t bufferSize);

    // Buffers for search text
    char startFilter[128] = "";
    char endFilter[128] = "";
    char simStartFilter[128] = "";
    char simEndFilter[128] = "";
    
    int simSrcId = -1;
    int simDstId = -1;
    std::string simStatus = "";
    float simStatusTimer = 0.0f;
    
    // Algorithm selection
    Algorithm selectedAlgorithm = Algorithm::AStar;
    
    // Analysis flags
    bool computeMST = false;
    bool showHubs = false;
    
    // Loading states
    bool isComputingMST = false;
    bool isComputingHubs = false;
    
    // Search history
    struct SearchEntry {
        int startId;
        int endId;
        std::string startIata;
        std::string endIata;
    };
    std::vector<SearchEntry> searchHistory;
    static constexpr int MAX_HISTORY = 10;
    
    // Layer visibility toggles
    bool showAirports = true;
    bool showRoutes = true;
    bool showMST = false;
    
    // Helper functions
    double calculatePathDistance(const std::vector<int>& path) const;
    std::string formatDistance(double km) const;
    std::string formatDuration(double km) const;
};

}
