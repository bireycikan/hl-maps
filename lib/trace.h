#pragma once
#include <utility>
#include <vector>
#include "mapfile.h"

constexpr Vec standing_half_size{16, 16, 36};
constexpr Vec crouching_half_size{16, 16, 18};

struct Hull {
    std::vector<std::pair<Vec, double>> planes;
    Vec lo, hi;
    bool contains(Vec p) const;
};

struct Trace {
    double fraction = 1;
    Vec end, normal;
    bool start_solid = false;
};

Hull expanded_planes(const Brush& b, Vec half_size);
Hull expanded_brush(const Brush& b, Vec half_size);

struct PlayerWorld {
    std::vector<Hull> hulls;
    void build(const MapData& map, Vec half_size = standing_half_size, bool switched = false);
    Trace trace(Vec a, Vec b) const;
    bool stuck(Vec o) const { return trace(o, o).start_solid; }
};
