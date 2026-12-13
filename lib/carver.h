#pragma once
#include <vector>
#include "geometry.h"

class RoomCarver {
public:
    void air(const Extent& e, const Skin& skin) { ops.push_back({true, e, skin}); }
    void solid(const Extent& e, const Skin& skin) { ops.push_back({false, e, skin}); }
    std::vector<MapBrush> brushes() const;

private:
    struct Op {
        bool air;
        Extent extent;
        Skin skin;
    };
    std::vector<Op> ops;
};
