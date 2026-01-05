#include "ui/GuiLayer.h"
#include "ui/Renderer.h"
#include "core/Distance.h"
#include <imgui.h>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace Ui {

GuiLayer::GuiLayer(Core::Graph& graph) 
    : graph(graph), hoveredAirportId(-1), simSrcId(-1), simDstId(-1), simStatusTimer(0.0f) {}

void GuiLayer::setHoveredAirport(int airportId) {
    hoveredAirportId = airportId;
}

void GuiLayer::render(int& selectedStartId, int& selectedEndId, bool& triggerSearch) {
    ImGui::Begin("Flight Controls");

    ImGui::Text("Select Airports to find the shortest route.");
    ImGui::Separator();

    if (renderAirportSelection("Start Airport", selectedStartId, startFilter, sizeof(startFilter))) {
        // Selection changed
    }

    if (renderAirportSelection("End Airport", selectedEndId, endFilter, sizeof(endFilter))) {
        // Selection changed
    }

    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 1.0f, 1.0f), "Algorithm:");
    
    int alg = static_cast<int>(selectedAlgorithm);
    ImGui::RadioButton("A* (Heuristic)", &alg, 0);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Fast pathfinding using distance heuristic\n(Explores fewer nodes)");
    }
    ImGui::RadioButton("Dijkstra (Classic)", &alg, 1);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Classic shortest path algorithm\n(Guaranteed optimal, explores more nodes)");
    }
    ImGui::RadioButton("Both (Compare)", &alg, 2);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Run both algorithms and compare performance");
    }
    selectedAlgorithm = static_cast<Algorithm>(alg);

    ImGui::Separator();

    if (ImGui::Button("Find Route", ImVec2(-1,0))) {
        triggerSearch = true;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Search for shortest path between airports\n(Hotkey: Space)");
    }
    
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), "Advanced Analysis:");
    
    if (isComputingMST) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Computing MST...");
        ImGui::ProgressBar(-1.0f * (float)ImGui::GetTime(), ImVec2(-1, 0));
    } else {
        if (ImGui::Button("Compute MST", ImVec2(-1, 0))) {
            computeMST = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Find minimum spanning tree\n(Critical routes to connect all airports)");
        }
    }
    
    if (isComputingHubs) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Analyzing Hubs...");
        ImGui::ProgressBar(-1.0f * (float)ImGui::GetTime(), ImVec2(-1, 0));
    } else {
        if (ImGui::Button("Show Top Hubs", ImVec2(-1, 0))) {
            showHubs = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Identify major airport hubs\n(Ranked by connection count)");
        }
    }
    
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Controls:");
    ImGui::BulletText("Mouse Wheel: Zoom");
    ImGui::BulletText("Right Click + Drag: Pan");
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.0f, 1.0f), "Keyboard Shortcuts:");
    ImGui::BulletText("Space: Find Route");
    ImGui::BulletText("R: Reset View");
    ImGui::BulletText("M: Compute MST");
    ImGui::BulletText("H: Show Hubs");
    ImGui::BulletText("1/2/3: Algorithm Select");

    ImGui::End();
    
    // Update status timer
    if (simStatusTimer > 0.0f) {
        simStatusTimer -= ImGui::GetIO().DeltaTime;
    }
    
    // Hover tooltip
    if (hoveredAirportId != -1) {
        const auto* node = graph.getNode(hoveredAirportId);
        if (node) {
            ImGui::BeginTooltip();
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "%s", node->name.c_str());
            ImGui::Separator();
            ImGui::Text("IATA: %s | ICAO: %s", node->iata.c_str(), node->icao.c_str());
            ImGui::Text("City: %s", node->city.c_str());
            ImGui::Text("Country: %s", node->country.c_str());
            ImGui::Text("Coordinates: %.2f, %.2f", node->latitude, node->longitude);
            ImGui::EndTooltip();
        }
    }
}

void GuiLayer::renderRouteInfo(const std::vector<int>& currentPath, double mstCost) {
    ImGui::Begin("Route Information");
    
    if (currentPath.empty()) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No route selected");
        ImGui::Text("Select start and end airports,");
        ImGui::Text("then click 'Find Route'");
    } else {
        // Header
        const auto* start = graph.getNode(currentPath.front());
        const auto* end = graph.getNode(currentPath.back());
        
        if (start && end) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "%s", start->iata.c_str());
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), " → ");
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "%s", end->iata.c_str());
            
            ImGui::Separator();
            
            // Statistics
            double totalDist = calculatePathDistance(currentPath);
            ImGui::Text("Distance: %s", formatDistance(totalDist).c_str());
            ImGui::Text("Legs: %d flights", (int)(currentPath.size() - 1));
            
            if (mstCost > 0.0) {
                ImGui::Separator();
                ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "Cost Analysis:");
                double ratio = (totalDist / mstCost) * 100.0;
                ImGui::Text("vs Total MST Cost: %.1f%%", ratio);
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("How much of the total planetary critical infrastructure (MST)\nthis single route consumes.");
                }
                
                // Progress bar visualization
                float progress = static_cast<float>(totalDist / mstCost);
                ImGui::ProgressBar(progress, ImVec2(-1, 0), "");
            }
            
            ImGui::Separator();
            
            // Detailed route
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 1.0f, 1.0f), "Route Details:");
            
            if (ImGui::BeginChild("RouteDetails", ImVec2(0, 200), true)) {
                for (size_t i = 0; i < currentPath.size(); i++) {
                    const auto* node = graph.getNode(currentPath[i]);
                    if (node) {
                        if (i == 0) {
                            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "START");
                        } else if (i == currentPath.size() - 1) {
                            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "END");
                        } else {
                            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "LEG %d", (int)i);
                        }
                        
                        ImGui::Text("  %s - %s", node->iata.c_str(), node->name.c_str());
                        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "  %s", node->city.c_str());
                        
                        // Show leg distance
                        if (i < currentPath.size() - 1) {
                            const auto* nextNode = graph.getNode(currentPath[i + 1]);
                            if (nextNode) {
                                double legDist = Core::Utils::haversine(
                                    node->latitude, node->longitude,
                                    nextNode->latitude, nextNode->longitude
                                );
                                ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), 
                                    "  ↓ %s", formatDistance(legDist).c_str());
                            }
                        }
                        
                        if (i < currentPath.size() - 1) {
                            ImGui::Spacing();
                        }
                    }
                }
            }
            ImGui::EndChild();
        }
    }
    
    ImGui::End();
}

void GuiLayer::renderMetrics(const Core::SearchResult& astarResult, const Core::SearchResult& dijkstraResult) {
    ImGui::Begin("Performance Metrics");
    
    bool hasAstar = !astarResult.path.empty() || astarResult.nodesExplored > 0;
    bool hasDijkstra = !dijkstraResult.path.empty() || dijkstraResult.nodesExplored > 0;
    
    if (!hasAstar && !hasDijkstra) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No search performed");
        ImGui::Text("Run a pathfinding search to");
        ImGui::Text("see performance metrics");
    } else {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "Algorithm Comparison");
        ImGui::Separator();
        
        // Table header
        ImGui::Columns(hasAstar && hasDijkstra ? 3 : 2, "MetricsTable");
        ImGui::Text("Metric");
        ImGui::NextColumn();
        
        if (hasAstar) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "A*");
            ImGui::NextColumn();
        }
        
        if (hasDijkstra) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Dijkstra");
            ImGui::NextColumn();
        }
        
        ImGui::Separator();
        
        // Nodes Explored
        ImGui::Text("Nodes Explored");
        ImGui::NextColumn();
        if (hasAstar) {
            ImGui::Text("%d", astarResult.nodesExplored);
            ImGui::NextColumn();
        }
        if (hasDijkstra) {
            ImGui::Text("%d", dijkstraResult.nodesExplored);
            ImGui::NextColumn();
        }
        
        // Computation Time
        ImGui::Text("Time (ms)");
        ImGui::NextColumn();
        if (hasAstar) {
            ImGui::Text("%.2f", astarResult.computationTimeMs);
            ImGui::NextColumn();
        }
        if (hasDijkstra) {
            ImGui::Text("%.2f", dijkstraResult.computationTimeMs);
            ImGui::NextColumn();
        }
        
        // Path Length
        ImGui::Text("Path Length");
        ImGui::NextColumn();
        if (hasAstar) {
            ImGui::Text("%d stops", (int)astarResult.path.size());
            ImGui::NextColumn();
        }
        if (hasDijkstra) {
            ImGui::Text("%d stops", (int)dijkstraResult.path.size());
            ImGui::NextColumn();
        }
        
        ImGui::Columns(1);
        
        // Comparison stats
        if (hasAstar && hasDijkstra) {
           ImGui::Separator();
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "Performance Gain:");
            
            if (astarResult.nodesExplored > 0 && dijkstraResult.nodesExplored > 0) {
                float nodeReduction = 100.0f * (1.0f - (float)astarResult.nodesExplored / dijkstraResult.nodesExplored);
                float speedup = dijkstraResult.computationTimeMs / astarResult.computationTimeMs;
                
                ImGui::BulletText("%.1f%% fewer nodes", nodeReduction);
                ImGui::BulletText("%.2fx faster", speedup);
            }
            
            // Path optimality check
            if (astarResult.path.size() == dijkstraResult.path.size()) {
                ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Both found optimal path");
            }
        }
    }
    
    ImGui::End();
}

double GuiLayer::calculatePathDistance(const std::vector<int>& path) const {
    double total = 0.0;
    for (size_t i = 0; i < path.size() - 1; i++) {
        const auto* n1 = graph.getNode(path[i]);
        const auto* n2 = graph.getNode(path[i + 1]);
        if (n1 && n2) {
            total += Core::Utils::haversine(n1->latitude, n1->longitude, 
                                           n2->latitude, n2->longitude);
        }
    }
    return total;
}

std::string GuiLayer::formatDistance(double km) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0) << km << " km";
    oss << " (" << std::fixed << std::setprecision(0) << (km * 0.621371) << " mi)";
    return oss.str();
}

void GuiLayer::renderMSTAnalysis(const std::vector<Core::Edge>& mst, const Core::Graph& graph) {
    ImGui::Begin("MST Analysis");
    
    if (mst.empty()) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No MST computed");
        ImGui::Text("Click 'Compute MST' to calculate");
        ImGui::Text("the minimum spanning tree");
    } else {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f), "Minimum Spanning Tree");
        ImGui::Separator();
        
        double totalCost = Core::GraphAnalysis::calculateMSTCost(mst);
        int nodeCount = graph.getNodes().size();
        
        ImGui::Text("Total Edges: %d", (int)mst.size());
        ImGui::Text("Expected (N-1): %d", nodeCount - 1);
        ImGui::Text("Total Cost: %s", formatDistance(totalCost).c_str());
        
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 1.0f, 1.0f), "Critical Routes:");
        
        if (ImGui::BeginChild("MSTRoutes", ImVec2(0, 300), true)) {
            for (size_t i = 0; i < std::min(mst.size(), size_t(20)); i++) {
                const auto& edge = mst[i];
                const auto* src = graph.getNode(edge.sourceId);
                const auto* dst = graph.getNode(edge.destId);
                
                if (src && dst) {
                    ImGui::Text("%2d. %s → %s", (int)(i + 1), src->iata.c_str(), dst->iata.c_str());
                    ImGui::SameLine(200);
                    ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "%s", formatDistance(edge.distance).c_str());
                }
            }
            
            if (mst.size() > 20) {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "... and %d more", (int)(mst.size() - 20));
            }
        }
        ImGui::EndChild();
        
        ImGui::Separator();
        ImGui::TextWrapped("The MST represents the minimum cost network to connect all airports.");
    }
    
    ImGui::End();
}

void GuiLayer::renderHubAnalysis(const std::vector<Core::HubInfo>& hubs) {
    ImGui::Begin("Hub Analysis");
    
    if (hubs.empty()) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No hubs analyzed");
        ImGui::Text("Click 'Show Top Hubs' to identify");
        ImGui::Text("major airport hubs");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "Major Airport Hubs");
        ImGui::Separator();
        
        ImGui::Columns(4, "HubTable");
        ImGui::Text("Rank");
        ImGui::NextColumn();
        ImGui::Text("Airport");
        ImGui::NextColumn();
        ImGui::Text("In/Out");
        ImGui::NextColumn();
        ImGui::Text("Total");
        ImGui::NextColumn();
        ImGui::Separator();
        
        for (size_t i = 0; i < hubs.size(); i++) {
            const auto& hub = hubs[i];
            
            ImGui::Text("#%d", (int)(i + 1));
            ImGui::NextColumn();
            
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "%s", hub.iata.c_str());
            ImGui::Text("%s", hub.name.c_str());
            ImGui::NextColumn();
            
            ImGui::Text("%d / %d", hub.incomingFlights, hub.outgoingFlights);
            ImGui::NextColumn();
            
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%d", hub.totalConnections);
            ImGui::NextColumn();
            
            if (i < hubs.size() - 1) {
                ImGui::Separator();
            }
        }
        
        ImGui::Columns(1);
        ImGui::Separator();
        ImGui::TextWrapped("Hubs are ranked by total number of connections (incoming + outgoing flights).");
    }
    
    ImGui::End();
}

void GuiLayer::renderViewControls(Ui::Renderer& renderer) {
    ImGui::Begin("View Controls");
    
    // Animation Speed Control
    ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), "Animation:");
    float speed = renderer.getAnimationSpeed();
    if (ImGui::SliderFloat("Speed", &speed, 0.1f, 5.0f, "%.1fx")) {
        renderer.setAnimationSpeed(speed);
    }
    
    ImGui::Separator();
    
    // Camera Controls
    ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), "Camera:");
    if (ImGui::Button("Reset View", ImVec2(-1, 0))) {
        renderer.resetCamera();
    }
    
    ImGui::End();
}

void GuiLayer::addToHistory(int startId, int endId, const std::string& startIata, const std::string& endIata) {
    // Check if this search already exists
    for (const auto& entry : searchHistory) {
        if (entry.startId == startId && entry.endId == endId) {
            return; // Already in history
        }
    }
    
    SearchEntry entry{startId, endId, startIata, endIata};
    searchHistory.insert(searchHistory.begin(), entry); // Add to front
    
    if (searchHistory.size() > MAX_HISTORY) {
        searchHistory.resize(MAX_HISTORY);
    }
}

void GuiLayer::renderSearchHistory(int& startId, int& endId, bool& triggerSearch) {
    ImGui::Begin("Search History");
    
    if (searchHistory.empty()) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No recent searches");
        ImGui::Text("Your recent route searches");
        ImGui::Text("will appear here");
    } else {
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), "Recent Searches:");
        ImGui::Separator();
        
        for (size_t i = 0; i < searchHistory.size(); i++) {
            const auto& entry = searchHistory[i];
            
            ImGui::PushID(i);
            
            std::string label = entry.startIata + " → " + entry.endIata;
            if (ImGui::Button(label.c_str(), ImVec2(-1, 0))) {
                startId = entry.startId;
                endId = entry.endId;
                triggerSearch = true;
            }
            
            // Tooltip with hint
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Click to re-run this search");
            }
            
            ImGui::PopID();
        }
        
        ImGui::Separator();
        if (ImGui::Button("Clear History", ImVec2(-1, 0))) {
            searchHistory.clear();
        }
    }
    
    ImGui::End();
}

void GuiLayer::renderLegend() {
    ImGui::Begin("Legend & Layers");
    
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "Layers:");
    ImGui::Separator();
    
    ImGui::Checkbox("Show Airports", &showAirports);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle airport markers visibility");
    }
    
    ImGui::Checkbox("Show Routes", &showRoutes);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle flight path  visibility");
    }
    
    ImGui::Checkbox("Show MST", &showMST);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle MST edges visibility (compute first)");
    }
    
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), "Legend:");
    
    // Color indicators
    ImGui::BulletText(""); ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Green");
    ImGui::SameLine(); ImGui::Text("= Start");
    
    ImGui::BulletText(""); ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Red");
    ImGui::SameLine(); ImGui::Text("= End");
    
    ImGui::BulletText(""); ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Yellow");
    ImGui::SameLine(); ImGui::Text("= Explored");
    
    ImGui::BulletText(""); ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "Cyan→Mag");
    ImGui::SameLine(); ImGui::Text("= Route");
    
    ImGui::End();
}

std::string GuiLayer::formatDuration(double km) const {
    // Average cruising speed: 800 km/h
    double hours = km / 800.0;
    int h = static_cast<int>(hours);
    int m = static_cast<int>((hours - h) * 60);
    
    std::ostringstream oss;
    if (h > 0) {
        oss << h << "h " << m << "min";
    } else {
        oss << m << " min";
    }
    return oss.str();
}

bool GuiLayer::renderAirportSelection(const char* label, int& selectedId, char* filterBuffer, size_t bufferSize) {
    bool changed = false;
    
    ImGui::Text("%s", label);
    ImGui::InputText((std::string("Filter##") + label).c_str(), filterBuffer, bufferSize);

    if (ImGui::BeginListBox((std::string("List##") + label).c_str())) {
        std::string filterLower = filterBuffer;
        std::transform(filterLower.begin(), filterLower.end(), filterLower.begin(), ::tolower);

        int count = 0;
        for (const auto& [id, node] : graph.getNodes()) {
            // Check filter
            if (!filterLower.empty()) {
                std::string nameLower = node.name;
                std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
                std::string iataLower = node.iata;
                std::transform(iataLower.begin(), iataLower.end(), iataLower.begin(), ::tolower);

                if (nameLower.find(filterLower) == std::string::npos && 
                    iataLower.find(filterLower) == std::string::npos) {
                    continue;
                }
            }

            // Display item
            std::string displayText = node.iata + " - " + node.name + " (" + node.city + ")";
            bool isSelected = (selectedId == id);
            
            if (ImGui::Selectable(displayText.c_str(), isSelected)) {
                selectedId = id;
                changed = true;
            }

            // Set default focus
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }

            count++;
            if (count > 50 && !filterLower.empty()) {
               // Limit results for filtered search performance if we have tons (but 4000 is fine for ImGui usually)
            }
        }
        ImGui::EndListBox();
    }
    return changed;
}

void GuiLayer::renderSimulationPanel() {
    ImGui::Begin("Route Simulation");
    
    ImGui::TextWrapped("Add new flight routes to the system dynamically.");
     ImGui::Separator();

    renderAirportSelection("Source Airport", simSrcId, simStartFilter, sizeof(simStartFilter));
    renderAirportSelection("Destination Airport", simDstId, simEndFilter, sizeof(simEndFilter));

    ImGui::Separator();
    
    bool canAdd = (simSrcId != -1 && simDstId != -1 && simSrcId != simDstId);
    
    if (!canAdd) {
        ImGui::BeginDisabled();
    }
    
    if (ImGui::Button("Simulate New Flight", ImVec2(-1, 0))) {
        if (graph.hasRoute(simSrcId, simDstId)) {
            simStatus = "Route already exists!";
            simStatusTimer = 3.0f;
        } else {
            const auto* src = graph.getNode(simSrcId);
            const auto* dst = graph.getNode(simDstId);
            if (src && dst) {
                double dist = Core::Utils::haversine(src->latitude, src->longitude, dst->latitude, dst->longitude);
                graph.addRoute(simSrcId, simDstId, dist);
                // Also add reverse for simplicity in this sim
                graph.addRoute(simDstId, simSrcId, dist);
                
                simStatus = "Route added: " + src->iata + " <-> " + dst->iata;
                simStatusTimer = 3.0f;
            }
        }
    }
    
    if (!canAdd) {
        ImGui::EndDisabled();
    }

    if (simStatusTimer > 0.0f) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "%s", simStatus.c_str());
    }

    ImGui::End();
}

}
