#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-sfml.h>
#include "core/Graph.h"
#include "core/DataLoader.h"
#include "core/AStar.h"
#include "core/Dijkstra.h"
#include "core/GraphAnalysis.h"
#include "ui/Renderer.h"
#include "ui/GuiLayer.h"
#include <iostream>

int main() {
    // Top-level error handling
    try {
        Core::Graph graph;
        std::cout << "Loading airports..." << std::endl;
        if (!Core::DataLoader::loadAirports("assets/airports.dat", graph)) {
            std::cerr << "Failed to load airports!" << std::endl;
            return 1;
        }
        std::cout << "Loaded " << graph.getNodes().size() << " airports." << std::endl;

        std::cout << "Loading routes..." << std::endl;
        Core::DataLoader::loadRoutes("assets/routes.dat", graph);
        std::cout << "Routes loaded." << std::endl;

        // Test A* from JFK (3797) to Heathrow (507)
        // Note: IDs depend on the data content. From the file earlier:
        // LHR is ID 507 (row 503 in my view, but ID is col 0)
        // Let's find JFK... I don't know the ID offhand. 
        // I will search for "JFK" or just pick two known ones.
        // LHR is 507. CDG (Paris) is likely ~1382.
        // Let's print logic to find them.

        sf::RenderWindow window(sf::VideoMode(1280, 720), "Airplane Route Finder");
        window.setFramerateLimit(60);
        ImGui::SFML::Init(window);

        // UI Modules
        Ui::Renderer renderer(graph, window.getSize());
        Ui::GuiLayer gui(graph);

        int startId = -1;
        int endId = -1;
        bool triggerSearch = false;

        sf::Clock deltaClock;
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                ImGui::SFML::ProcessEvent(window, event);
                
                // Pass events to renderer for camera controls
                renderer.handleInput(window, event);
                
                // Keyboard shortcuts (SFML level - always work!)
                if (event.type == sf::Event::KeyPressed) {
                    if (!ImGui::GetIO().WantCaptureKeyboard) { // Only if ImGui doesn't need the key
                        switch (event.key.code) {
                            case sf::Keyboard::Space:
                                triggerSearch = true;
                                break;
                            case sf::Keyboard::M:
                                gui.triggerComputeMST();
                                break;
                            case sf::Keyboard::H:
                                gui.triggerShowHubs();
                                break;
                            case sf::Keyboard::Num1:
                                gui.setAlgorithm(Ui::GuiLayer::Algorithm::AStar);
                                break;
                            case sf::Keyboard::Num2:
                                gui.setAlgorithm(Ui::GuiLayer::Algorithm::Dijkstra);
                                break;
                            case sf::Keyboard::Num3:
                                gui.setAlgorithm(Ui::GuiLayer::Algorithm::Both);
                                break;
                            default:
                                break;
                        }
                    }
                }
                
                if (event.type == sf::Event::Closed) {
                    window.close();
                }
            }

            float deltaTime = deltaClock.restart().asSeconds();
            ImGui::SFML::Update(window, sf::seconds(deltaTime));
            
            // Update renderer animation
            renderer.update(deltaTime);
            
            // Update hover state
            int hoveredAirport = renderer.getHoveredAirport(window);
            gui.setHoveredAirport(hoveredAirport);

            // Render UI
            gui.render(startId, endId, triggerSearch);
            
            static double currentMstCost = 0.0;
            gui.renderRouteInfo(renderer.getCurrentPath(), currentMstCost);
            gui.renderViewControls(renderer);
            gui.renderSearchHistory(startId, endId, triggerSearch);
            gui.renderSimulationPanel();
            gui.renderLegend();
            
            // Static analysis results
            static Core::SearchResult lastAstarResult, lastDijkstraResult;
            static std::vector<Core::Edge> mstEdges;
            static std::vector<Core::HubInfo> topHubs;

            // Logic
            if (triggerSearch) {
                if (startId != -1 && endId != -1) {
                    std::cout << "Searching path from " << startId << " to " << endId << "..." << std::endl;
                    
                    Core::SearchResult astarResult, dijkstraResult;
                    
                    auto alg = gui.getSelectedAlgorithm();
                    
                    if (alg == Ui::GuiLayer::Algorithm::AStar || alg == Ui::GuiLayer::Algorithm::Both) {
                        std::cout << "Running A*..." << std::endl;
                        astarResult = Core::AStar::findPath(graph, startId, endId);
                        std::cout << "  Nodes explored: " << astarResult.nodesExplored << std::endl;
                        std::cout << "  Time: " << astarResult.computationTimeMs << " ms" << std::endl;
                    }
                    
                    if (alg == Ui::GuiLayer::Algorithm::Dijkstra || alg == Ui::GuiLayer::Algorithm::Both) {
                        std::cout << "Running Dijkstra..." << std::endl;
                        dijkstraResult = Core::Dijkstra::findPath(graph, startId, endId);
                        std::cout << "  Nodes explored: " << dijkstraResult.nodesExplored << std::endl;
                        std::cout << "  Time: " << dijkstraResult.computationTimeMs << " ms" << std::endl;
                    }
                    
                    // Display the path (prefer A* if both)
                    const auto& resultToShow = (alg == Ui::GuiLayer::Algorithm::Dijkstra) ? dijkstraResult : astarResult;
                    
                    if (resultToShow.path.empty()) {
                        std::cout << "No path found!" << std::endl;
                    } else {
                        std::cout << "Path found with " << resultToShow.path.size() << " nodes." << std::endl;
                        renderer.setPath(resultToShow.path);
                        
                        // Add to search history
                        const auto* startNode = graph.getNode(startId);
                        const auto* endNode = graph.getNode(endId);
                        if (startNode && endNode) {
                            gui.addToHistory(startId, endId, startNode->iata, endNode->iata);
                        }
                        
                        // Visualize explored nodes
                        if (alg == Ui::GuiLayer::Algorithm::Both) {
                            // Show A* explored nodes (usually fewer, more interesting)
                            renderer.setExploredNodes(astarResult.exploredNodes);
                        } else {
                            renderer.setExploredNodes(resultToShow.exploredNodes);
                        }
                    }
                    
                    // Show metrics if comparing
                    if (alg == Ui::GuiLayer::Algorithm::Both) {
                        gui.renderMetrics(astarResult, dijkstraResult);
                        lastAstarResult = astarResult;
                        lastDijkstraResult = dijkstraResult;
                    }
                    
                    triggerSearch = false;
                }
            }
            
            // MST Computation
            if (gui.shouldComputeMST()) {
                gui.setComputingMST(true);
                std::cout << "Computing Minimum Spanning Tree..." << std::endl;
                mstEdges = Core::GraphAnalysis::computeMST(graph);
                currentMstCost = Core::GraphAnalysis::calculateMSTCost(mstEdges);
                std::cout << "  MST Edges: " << mstEdges.size() << std::endl;
                std::cout << "  Total Cost: " << currentMstCost << " km" << std::endl;
                gui.setComputingMST(false);
                gui.resetAnalysisFlags();
            }
            
            // Hub Analysis
            if (gui.shouldShowHubs()) {
                gui.setComputingHubs(true);
                std::cout << "Identifying major hubs..." << std::endl;
                topHubs = Core::GraphAnalysis::identifyHubs(graph, 10);
                std::cout << "  Top hub: " << topHubs[0].iata << " (" << topHubs[0].totalConnections << " connections)" << std::endl;
                gui.setComputingHubs(false);
                gui.resetAnalysisFlags();
            }
            
            // Render analysis panels
            gui.renderMSTAnalysis(mstEdges, graph);
            gui.renderHubAnalysis(topHubs);

            window.clear(sf::Color(20, 20, 30)); 
            
            // Render Map
            renderer.draw(window);
            
            ImGui::SFML::Render(window);
            window.display();
        }
        ImGui::SFML::Shutdown();
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
