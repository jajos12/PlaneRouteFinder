#include "core/DataLoader.h"
#include "core/Distance.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>

namespace Core {

// Helper to parse CSV line keeping quotes in mind or just split by comma?
// OpenFlights uses quotes for strings but numbers are unquoted.
// Simplistic parser: specific to OpenFlights format
std::vector<std::string> parseCSVLine(const std::string& line) {
    std::vector<std::string> result;
    std::string current;
    bool insideQuotes = false;
    
    for (char c : line) {
        if (c == '"') {
            insideQuotes = !insideQuotes;
        } else if (c == ',' && !insideQuotes) {
            result.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    result.push_back(current);
    return result;
}

// Remove quotes from string if present
std::string stripQuotes(const std::string& s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

bool DataLoader::loadAirports(const std::string& filepath, Graph& graph) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Failed to open " << filepath << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        auto tokens = parseCSVLine(line);
        if (tokens.size() < 8) continue;

        try {
            Node node;
            node.id = std::stoi(tokens[0]);
            node.name = stripQuotes(tokens[1]);
            node.city = stripQuotes(tokens[2]);
            node.country = stripQuotes(tokens[3]);
            node.iata = stripQuotes(tokens[4]);
            node.icao = stripQuotes(tokens[5]);
            node.latitude = std::stod(tokens[6]);
            node.longitude = std::stod(tokens[7]);
            
            graph.addNode(node);
        } catch (...) {
            continue; // Skip malformed lines
        }
    }
    return true;
}

bool DataLoader::loadRoutes(const std::string& filepath, Graph& graph) {
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    std::string line;
    while (std::getline(file, line)) {
        auto tokens = parseCSVLine(line);
        if (tokens.size() < 6) continue;

        try {
             // OpenFlights Routes: Airline, ID, Source, SourceID, Dest, DestID, ...
             // SourceID is index 3, DestID is index 5.
             // Sometimes IDs are "\N" if unknown.
            std::string sIdStr = tokens[3];
            std::string dIdStr = tokens[5];

            if (sIdStr == "\\N" || dIdStr == "\\N") continue;

            int sourceId = std::stoi(sIdStr);
            int destId = std::stoi(dIdStr);

            // Verify both nodes exist
            const Node* sNode = graph.getNode(sourceId);
            const Node* dNode = graph.getNode(destId);

            if (sNode && dNode) {
                double dist = Utils::haversine(sNode->latitude, sNode->longitude, 
                                             dNode->latitude, dNode->longitude);
                
                Edge edge{sourceId, destId, dist};
                graph.addEdge(edge);
            }

        } catch (...) {
            continue; 
        }
    }
    return true;
}

}
