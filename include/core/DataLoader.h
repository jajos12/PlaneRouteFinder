#pragma once
#include "Graph.h"
#include <string>

namespace Core {

class DataLoader {
public:
    static bool loadAirports(const std::string& filepath, Graph& graph);
    static bool loadRoutes(const std::string& filepath, Graph& graph);
};

}
