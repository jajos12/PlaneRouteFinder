#pragma once

namespace Core {

struct Edge {
    int sourceId;
    int destId;
    double distance; // Pre-calculated or runtime calculated
};

}
