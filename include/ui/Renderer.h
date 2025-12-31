#pragma once
#include <SFML/Graphics.hpp>
#include "core/Graph.h"
#include <vector>
#include <unordered_set>

namespace Ui {

class Renderer {
public:
    Renderer(const Core::Graph& graph, sf::Vector2u windowSize);

    void draw(sf::RenderWindow& window);
    void setPath(const std::vector<int>& pathIds);
    void handleInput(sf::RenderWindow& window, const sf::Event& event);
    void update(float deltaTime);
    
    // Hover detection
    int getHoveredAirport(const sf::RenderWindow& window) const;
    const std::vector<int>& getCurrentPath() const { return currentPath; }
    
    // Visualization control
    void setExploredNodes(const std::unordered_set<int>& nodes) { 
        visualizedExploredNodes = nodes;
        showExploredNodes = true;
    }
    void clearExploredNodes() { showExploredNodes = false; visualizedExploredNodes.clear(); }
    
    // Camera controls
    void resetCamera() { 
        cameraOffset = sf::Vector2f(0.f, 0.f); 
        zoomLevel = 1.0f; 
    }
    
    // Animation controls
    void setAnimationSpeed(float speed) { animationSpeed = std::clamp(speed, 0.1f, 5.0f); }
    float getAnimationSpeed() const { return animationSpeed; }

private:
    const Core::Graph& graph;
    sf::Vector2u windowSize;
    std::vector<int> currentPath;

    // Camera state
    sf::Vector2f cameraOffset;
    float zoomLevel;
    bool isPanning;
    sf::Vector2i lastMousePos;

    // Animation state
    bool isAnimating;
    float animationProgress;  // 0.0 to 1.0
    float animationSpeed;
    
    // Particle system for plane trail
    struct Particle {
        sf::Vector2f position;
        float lifetime;
        float maxLifetime;
        sf::Color color;
    };
    std::vector<Particle> particles;
    
    // Visual effects
    float pulseTime;
    bool showExploredNodes;
    std::unordered_set<int> visualizedExploredNodes;
    
    // Path drawing animation
    bool animatePathDrawing;
    float pathDrawProgress;
    float pathDrawSpeed;

    sf::Vector2f project(double lat, double lon) const;
    sf::Vector2f worldToScreen(const sf::Vector2f& worldPos) const;
    
    // Great circle interpolation
    void latLonInterpolate(double lat1, double lon1, double lat2, double lon2, float t, double& outLat, double& outLon) const;
    
    void drawAirports(sf::RenderWindow& window);
    void drawPath(sf::RenderWindow& window);
    void drawAnimatedPlane(sf::RenderWindow& window);
};

}
