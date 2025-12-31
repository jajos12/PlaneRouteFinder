#pragma once
#include <cmath>
#include <numbers>

namespace Core {
namespace Utils {

    constexpr double EARTH_RADIUS_KM = 6371.0;

    inline double toRadians(double degrees) {
        return degrees * std::numbers::pi / 180.0;
    }

    inline double haversine(double lat1, double lon1, double lat2, double lon2) {
        double dLat = toRadians(lat2 - lat1);
        double dLon = toRadians(lon2 - lon1);
        
        double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                   std::cos(toRadians(lat1)) * std::cos(toRadians(lat2)) *
                   std::sin(dLon / 2) * std::sin(dLon / 2);
        
        double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
        return EARTH_RADIUS_KM * c;
    }

}
}
