# Route Finder ✈️

An advanced airplane route finder application that visualizes pathfinding algorithms and graph analysis in a rich, interactive UI. Built with C++, SFML, and ImGui.

![Route Finder UI Screenshot](screenshot.png)

## ✨ Features

### 🚀 Pathfinding Algorithms
- **A* (Heuristic Search):** Uses Haversine distance as a heuristic for fast, efficient pathfinding.
- **Dijkstra's Algorithm:** Guaranteed optimal shortest path.
- **Comparison Mode:** Run both algorithms simultaneously to compare execution time, nodes explored, and path optimality.

### 📊 Advanced Graph Analysis
- **Minimum Spanning Tree (MST):** Computes the most efficient network to connect all airports using Kruskal's algorithm with Union-Find.
- **Hub Identification:** Finds the top 10 most connected airports in the world.
- **Dynamic Routing:** Supports adding new routes at runtime (API initialized).

### 🎨 Ultimate UI/UX
- **Smooth Map Navigation:** Zoom and pan across the global airport network.
- **Animated Flight Traversal:** Watch the plane fly along routes with particle trails and glowing curves.
- **Progressive Path Drawing:** Routes are drawn with animated color gradients (Cyan → Magenta).
- **Search History:** Quickly re-run your last 10 searches.
- **Visual Layers:** Toggle airports, routes, and MST layers using the interactive legend.
- **Loading Indicators:** Visual feedback for long-running graph computations.

## 🛠️ Tech Stack
- **Language:** C++20
- **Graphics:** SFML (Simple and Fast Multimedia Library)
- **UI:** ImGui (Dear ImGui)
- **Build System:** CMake

## 📦 Getting Started

### Prerequisites
- CMake 3.20+
- A C++20 compatible compiler (e.g., MSVC on Windows)

### Build Instructions
1. Clone the repository.
2. Open the folder in VS Code or your preferred IDE.
3. Configure CMake:
   ```powershell
   cmake -S . -B build
   ```
4. Build the project:
   ```powershell
   cmake --build build
   ```
5. Run the application:
   ```powershell
   ./build/Debug/RouteFinder.exe
   ```

## ⌨️ Keyboard Shortcuts
- `Space`: Find Route
- `R`: Reset Camera
- `M`: Compute MST
- `H`: Show Hubs
- `1 / 2 / 3`: Select Algorithm (A*, Dijkstra, Both)

## 📂 Project Structure & Requirements Mapping

The project is designed with modularity in mind. Each functional requirement is isolated into dedicated files:

| Feature | Files | Responsibility |
| :--- | :--- | :--- |
| **Graph Core** | `Graph.h`, `Graph.cpp` | Airport nodes, route edges, and dynamic route API. |
| **Data Loading** | `DataLoader.h/cpp` | Parsing OpenFlights datasets. |
| **A* Algorithm** | `AStar.h`, `AStar.cpp` | Heuristic-based shortest path search. |
| **Dijkstra** | `Dijkstra.h`, `Dijkstra.cpp` | Classic shortest path calculation. |
| **Advanced Analysis**| `GraphAnalysis.h/cpp` | MST (Kruskal's) and Hub identification. |
| **UI Management** | `GuiLayer.h`, `GuiLayer.cpp` | ImGui windows, history, and legend logic. |
| **Visual Rendering** | `Renderer.h`, `Renderer.cpp` | SFML map rendering, animations, and particles. |

---
Developed as a DSA project for advanced graph visualization.
