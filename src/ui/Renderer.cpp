#include "ui/Renderer.h"
#include <cmath>
#include <numbers>

namespace Ui {

Renderer::Renderer(const Core::Graph& graph, sf::Vector2u windowSize)
    : graph(graph), windowSize(windowSize), 
      cameraOffset(0.f, 0.f), zoomLevel(1.0f),
      isPanning(false), isAnimating(false), 
      animationProgress(0.0f), animationSpeed(0.3f),
      pulseTime(0.0f), showExploredNodes(false),
      animatePathDrawing(true), pathDrawProgress(0.0f), pathDrawSpeed(0.5f) {}

void Renderer::setPath(const std::vector<int>& pathIds) {
    currentPath = pathIds;
    isAnimating = !pathIds.empty();
    animationProgress = 0.0f;
    pathDrawProgress = 0.0f; // Reset path drawing animation
    particles.clear(); // Clear old particles
}

void Renderer::handleInput(sf::RenderWindow& window, const sf::Event& event) {
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::R) {
        resetCamera();
    }
    else if (event.type == sf::Event::MouseWheelScrolled) {
        // Zoom with mouse wheel
        float zoomFactor = (event.mouseWheelScroll.delta > 0) ? 1.1f : 0.9f;
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        
        // Zoom towards mouse position
        sf::Vector2f worldPosBefore = sf::Vector2f(mousePos) / zoomLevel - cameraOffset;
        zoomLevel *= zoomFactor;
        zoomLevel = std::clamp(zoomLevel, 0.5f, 5.0f);
        sf::Vector2f worldPosAfter = sf::Vector2f(mousePos) / zoomLevel - cameraOffset;
        cameraOffset += worldPosBefore - worldPosAfter;
    }
    else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Right) {
        isPanning = true;
        lastMousePos = sf::Mouse::getPosition(window);
    }
    else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Right) {
        isPanning = false;
    }
    else if (event.type == sf::Event::MouseMoved && isPanning) {
        sf::Vector2i currentMousePos = sf::Mouse::getPosition(window);
        sf::Vector2f delta = sf::Vector2f(currentMousePos - lastMousePos) / zoomLevel;
        cameraOffset += delta;
        lastMousePos = currentMousePos;
    }
}

void Renderer::update(float deltaTime) {
    pulseTime += deltaTime * 2.0f; // For pulsating effects
    
    // Update path drawing animation
    if (animatePathDrawing && pathDrawProgress < 1.0f) {
        pathDrawProgress += deltaTime * pathDrawSpeed;
        if (pathDrawProgress > 1.0f) {
            pathDrawProgress = 1.0f;
        }
    }
    
    if (isAnimating && !currentPath.empty()) {
        animationProgress += deltaTime * animationSpeed;
        if (animationProgress >= 1.0f) {
            animationProgress = 0.0f; // Loop animation
        }
        
        // Add particle trail
        if (currentPath.size() >= 2) {
            float totalSegments = static_cast<float>(currentPath.size() - 1);
            float currentSegment = animationProgress * totalSegments;
            size_t segmentIndex = static_cast<size_t>(currentSegment);
            
            if (segmentIndex < currentPath.size() - 1) {
                float t = currentSegment - segmentIndex;
                const auto* node1 = graph.getNode(currentPath[segmentIndex]);
                const auto* node2 = graph.getNode(currentPath[segmentIndex + 1]);
                
                if (node1 && node2) {
                    double lat, lon;
                    latLonInterpolate(node1->latitude, node1->longitude,
                                    node2->latitude, node2->longitude,
                                    t, lat, lon);
                    
                    sf::Vector2f worldPos = project(lat, lon);
                    sf::Vector2f screenPos = worldToScreen(worldPos);
                    
                    // Spawn particle
                    Particle p;
                    p.position = screenPos;
                    p.lifetime = 0.0f;
                    p.maxLifetime = 1.5f;
                    p.color = sf::Color(255, 200, 0, 255);
                    particles.push_back(p);
                }
            }
        }
    }
    
    // Update particles
    for (auto& p : particles) {
        p.lifetime += deltaTime;
        // Fade out
        float alpha = 1.0f - (p.lifetime / p.maxLifetime);
        p.color.a = static_cast<sf::Uint8>(alpha * 200.0f);
    }
    
    // Remove dead particles
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return p.lifetime >= p.maxLifetime; }),
        particles.end()
    );
}

sf::Vector2f Renderer::project(double lat, double lon) const {
    float x = (static_cast<float>(lon) + 180.0f) * (windowSize.x / 360.0f);
    float y = (90.0f - static_cast<float>(lat)) * (windowSize.y / 180.0f);
    return {x, y};
}

sf::Vector2f Renderer::worldToScreen(const sf::Vector2f& worldPos) const {
    return (worldPos + cameraOffset) * zoomLevel;
}

void Renderer::latLonInterpolate(double lat1, double lon1, double lat2, double lon2, 
                                 float t, double& outLat, double& outLon) const {
    // Convert to radians
    double lat1Rad = lat1 * std::numbers::pi / 180.0;
    double lon1Rad = lon1 * std::numbers::pi / 180.0;
    double lat2Rad = lat2 * std::numbers::pi / 180.0;
    double lon2Rad = lon2 * std::numbers::pi / 180.0;
    
    // Spherical linear interpolation (slerp) for great circle
    double d = std::acos(
        std::sin(lat1Rad) * std::sin(lat2Rad) + 
        std::cos(lat1Rad) * std::cos(lat2Rad) * std::cos(lon2Rad - lon1Rad)
    );
    
    if (d < 1e-10) {
        // Points are very close, use simple interpolation
        outLat = lat1 + t * (lat2 - lat1);
        outLon = lon1 + t * (lon2 - lon1);
        return;
    }
    
    double a = std::sin((1 - t) * d) / std::sin(d);
    double b = std::sin(t * d) / std::sin(d);
    
    double x = a * std::cos(lat1Rad) * std::cos(lon1Rad) + b * std::cos(lat2Rad) * std::cos(lon2Rad);
    double y = a * std::cos(lat1Rad) * std::sin(lon1Rad) + b * std::cos(lat2Rad) * std::sin(lon2Rad);
    double z = a * std::sin(lat1Rad) + b * std::sin(lat2Rad);
    
    outLat = std::atan2(z, std::sqrt(x * x + y * y)) * 180.0 / std::numbers::pi;
    outLon = std::atan2(y, x) * 180.0 / std::numbers::pi;
}

void Renderer::draw(sf::RenderWindow& window) {
    drawAirports(window);
    
    // Draw explored nodes if visualization is enabled
    if (showExploredNodes && !visualizedExploredNodes.empty()) {
        sf::VertexArray exploredPoints(sf::Points);
        for (int nodeId : visualizedExploredNodes) {
            const auto* node = graph.getNode(nodeId);
            if (node) {
                sf::Vector2f worldPos = project(node->latitude, node->longitude);
                sf::Vector2f screenPos = worldToScreen(worldPos);
                
                if (screenPos.x >= -10 && screenPos.x <= windowSize.x + 10 &&
                    screenPos.y >= -10 && screenPos.y <= windowSize.y + 10) {
                    // Pulsating yellow for explored nodes
                    float pulse = (std::sin(pulseTime * 2.0f) + 1.0f) / 2.0f;
                    sf::Uint8 brightness = static_cast<sf::Uint8>(150 + pulse * 105);
                    exploredPoints.append(sf::Vertex(screenPos, sf::Color(brightness, brightness, 0, 180)));
                }
            }
        }
        window.draw(exploredPoints);
    }
    
    drawPath(window);
    
    // Draw particles
    for (const auto& p : particles) {
        sf::CircleShape circle(3.f * zoomLevel);
        circle.setOrigin(3.f * zoomLevel, 3.f * zoomLevel);
        circle.setPosition(p.position);
        circle.setFillColor(p.color);
        window.draw(circle);
    }
    
    if (isAnimating && !currentPath.empty()) {
        drawAnimatedPlane(window);
    }
}

void Renderer::drawAirports(sf::RenderWindow& window) {
    sf::VertexArray points(sf::Points);
    
    for (const auto& [id, node] : graph.getNodes()) {
        sf::Vector2f worldPos = project(node.latitude, node.longitude);
        sf::Vector2f screenPos = worldToScreen(worldPos);
        
        // Only draw if on screen (simple culling)
        if (screenPos.x >= -10 && screenPos.x <= windowSize.x + 10 &&
            screenPos.y >= -10 && screenPos.y <= windowSize.y + 10) {
            points.append(sf::Vertex(screenPos, sf::Color(100, 100, 100, 150)));
        }
    }
    window.draw(points);
}

void Renderer::drawPath(sf::RenderWindow& window) {
    if (currentPath.size() < 2) return;

    const int CURVE_SEGMENTS = 30;
    
    // Calculate how many segments to draw based on animation progress
    int totalSegments = (currentPath.size() - 1) * CURVE_SEGMENTS;
    int segmentsToDraw = static_cast<int>(totalSegments * pathDrawProgress);
    
    int drawnSegments = 0;
    
    for (size_t i = 0; i < currentPath.size() - 1 && drawnSegments < segmentsToDraw; i++) {
        const auto* node1 = graph.getNode(currentPath[i]);
        const auto* node2 = graph.getNode(currentPath[i + 1]);
        
        if (!node1 || !node2) continue;

        sf::VertexArray lines(sf::LineStrip);
        
        // Determine how many curve segments in this leg to draw
        int segmentsInThisLeg = std::min(CURVE_SEGMENTS, segmentsToDraw - drawnSegments);
        
        for (int j = 0; j <= segmentsInThisLeg; j++) {
            float t = static_cast<float>(j) / CURVE_SEGMENTS;
            double lat, lon;
            latLonInterpolate(node1->latitude, node1->longitude,
                            node2->latitude, node2->longitude,
                            t, lat, lon);
            
            sf::Vector2f worldPos = project(lat, lon);
            sf::Vector2f screenPos = worldToScreen(worldPos);
            
            // Color gradient from cyan to magenta
            float colorT = (static_cast<float>(i) + t) / (currentPath.size() - 1);
            sf::Uint8 r = static_cast<sf::Uint8>(0 + colorT * 255);
            sf::Uint8 g = static_cast<sf::Uint8>(255 - colorT * 100);
            sf::Uint8 b = static_cast<sf::Uint8>(255);
            
            lines.append(sf::Vertex(screenPos, sf::Color(r, g, b)));
        }
        
        drawnSegments += segmentsInThisLeg;
        
        // Glow effect
        for (size_t k = 0; k < lines.getVertexCount(); k++) {
            sf::CircleShape glow(4.f * zoomLevel);
            glow.setOrigin(4.f * zoomLevel, 4.f * zoomLevel);
            glow.setPosition(lines[k].position);
            glow.setFillColor(sf::Color(lines[k].color.r, lines[k].color.g, lines[k].color.b, 50));
            window.draw(glow);
        }
        
        window.draw(lines);
    }

    // Draw start marker (green) with pulse
    if (!currentPath.empty()) {
        const auto* start = graph.getNode(currentPath.front());
        if (start) {
            float pulse = (std::sin(pulseTime * 3.0f) + 1.0f) / 2.0f;
            float radius = 6.f * zoomLevel * (1.0f + pulse * 0.3f);
            
            // Outer glow
            sf::CircleShape glow(radius * 1.5f);
            glow.setOrigin(radius * 1.5f, radius * 1.5f);
            glow.setPosition(worldToScreen(project(start->latitude, start->longitude)));
            glow.setFillColor(sf::Color(0, 255, 0, static_cast<sf::Uint8>(50 * pulse)));
            window.draw(glow);
            
            // Main marker
            sf::CircleShape c(radius);
            c.setOrigin(radius, radius);
            c.setPosition(worldToScreen(project(start->latitude, start->longitude)));
            c.setFillColor(sf::Color(0, 255, 0));
            c.setOutlineColor(sf::Color::White);
            c.setOutlineThickness(2.f);
            window.draw(c);
        }
    }

    // Draw end marker (red) with pulse
    if (!currentPath.empty()) {
        const auto* end = graph.getNode(currentPath.back());
        if (end) {
            float pulse = (std::sin(pulseTime * 3.0f + 1.5f) + 1.0f) / 2.0f;
            float radius = 6.f * zoomLevel * (1.0f + pulse * 0.3f);
            
            // Outer glow
            sf::CircleShape glow(radius * 1.5f);
            glow.setOrigin(radius * 1.5f, radius * 1.5f);
            glow.setPosition(worldToScreen(project(end->latitude, end->longitude)));
            glow.setFillColor(sf::Color(255, 0, 0, static_cast<sf::Uint8>(50 * pulse)));
            window.draw(glow);
            
            // Main marker
            sf::CircleShape c(radius);
            c.setOrigin(radius, radius);
            c.setPosition(worldToScreen(project(end->latitude, end->longitude)));
            c.setFillColor(sf::Color(255, 0, 0));
            c.setOutlineColor(sf::Color::White);
            c.setOutlineThickness(2.f);
            window.draw(c);
        }
    }
}

void Renderer::drawAnimatedPlane(sf::RenderWindow& window) {
    if (currentPath.size() < 2) return;

    // Calculate position along path
    float totalSegments = static_cast<float>(currentPath.size() - 1);
    float currentSegment = animationProgress * totalSegments;
    size_t segmentIndex = static_cast<size_t>(currentSegment);
    
    if (segmentIndex >= currentPath.size() - 1) {
        segmentIndex = currentPath.size() - 2;
    }

    float t = currentSegment - segmentIndex;

    const auto* node1 = graph.getNode(currentPath[segmentIndex]);
    const auto* node2 = graph.getNode(currentPath[segmentIndex + 1]);

    if (node1 && node2) {
        double lat, lon;
        latLonInterpolate(node1->latitude, node1->longitude,
                        node2->latitude, node2->longitude,
                        t, lat, lon);
        
        sf::Vector2f currentPos = project(lat, lon);
        sf::Vector2f screenPos = worldToScreen(currentPos);

        // Calculate direction
        sf::Vector2f pos1 = project(node1->latitude, node1->longitude);
        sf::Vector2f pos2 = project(node2->latitude, node2->longitude);
        float angle = std::atan2(pos2.y - pos1.y, pos2.x - pos1.x) * 180.f / std::numbers::pi_v<float>;

        // Create custom airplane shape
        sf::ConvexShape plane;
        plane.setPointCount(7);
        
        float scale = 6.0f * zoomLevel;
        
        // Define airplane shape points (front-facing, resembling a plane from above)
        plane.setPoint(0, sf::Vector2f(0.f, -3.f * scale));      // Nose
        plane.setPoint(1, sf::Vector2f(2.f * scale, 1.f * scale)); // Right wing
        plane.setPoint(2, sf::Vector2f(1.f * scale, 1.f * scale));  // Right fuselage
        plane.setPoint(3, sf::Vector2f(1.f * scale, 2.5f * scale)); // Right tail
        plane.setPoint(4, sf::Vector2f(0.f, 2.f * scale));          // Tail center
        plane.setPoint(5, sf::Vector2f(-1.f * scale, 2.5f * scale)); // Left tail
        plane.setPoint(6, sf::Vector2f(-2.f * scale, 1.f * scale)); // Left wing
        
        plane.setPosition(screenPos);
        plane.setRotation(angle + 90.f);
        plane.setFillColor(sf::Color(255, 255, 255));
        plane.setOutlineColor(sf::Color(50, 150, 255));
        plane.setOutlineThickness(1.5f);
        
        // Pulsating glow
        float pulse = (std::sin(pulseTime * 4.0f) + 1.0f) / 2.0f;
        
        // Draw glow layers
        for (int i = 3; i >= 1; i--) {
            sf::CircleShape glow(scale * (2.f + i));
            glow.setOrigin(scale * (2.f + i), scale * (2.f + i));
            glow.setPosition(screenPos);
            sf::Uint8 alpha = static_cast<sf::Uint8>(30  * pulse / i);
            glow.setFillColor(sf::Color(255, 200, 0, alpha));
            window.draw(glow);
        }
        
        window.draw(plane);
    }
}

int Renderer::getHoveredAirport(const sf::RenderWindow& window) const {
    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    sf::Vector2f mousePosF(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
    
    const float hoverRadius = 10.0f; // pixels
    int closestId = -1;
    float closestDist = hoverRadius;
    
    for (const auto& [id, node] : graph.getNodes()) {
        sf::Vector2f worldPos = project(node.latitude, node.longitude);
        sf::Vector2f screenPos = worldToScreen(worldPos);
        
        float dist = std::sqrt(
            (screenPos.x - mousePosF.x) * (screenPos.x - mousePosF.x) +
            (screenPos.y - mousePosF.y) * (screenPos.y - mousePosF.y)
        );
        
        if (dist < closestDist) {
            closestDist = dist;
            closestId = id;
        }
    }
    
    return closestId;
}

}
