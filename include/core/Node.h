#pragma once
#include <string>

namespace Core {

struct Node {
    int id;
    std::string name;
    std::string city;
    std::string country;
    std::string iata;
    std::string icao;
    double latitude;
    double longitude;
};

}
