#include "trace.h"
#include <algorithm>

static bool is_solid_entity(const Entity& e) {
    std::string c = e.cls();
    return c == "worldspawn" || c == "func_detail" || c == "func_wall" || c == "func_button" || c == "func_healthcharger" ||
           c == "func_recharge" || (c == "func_wall_toggle" && e.get("spawnflags") != "1");
}

bool Hull::contains(Vec p) const {
    for (auto& q : planes)
        if (dot(q.first, p) > q.second) return false;
    return true;
}

Hull expanded_planes(const Brush& b) {
    Hull h;
    for (auto& s : b.sides) {
        Vec n = s.n;
        h.planes.push_back({n, s.d + std::fabs(n.x) * player_half_size.x + std::fabs(n.y) * player_half_size.y +
                                   std::fabs(n.z) * player_half_size.z});
    }
    return h;
}

Hull expanded_brush(const Brush& b) {
    Hull h = expanded_planes(b);
    auto add = [&](Vec n, double d) {
        h.planes.push_back({n, d + std::fabs(n.x) * player_half_size.x + std::fabs(n.y) * player_half_size.y +
                                   std::fabs(n.z) * player_half_size.z});
    };
    for (int k = 0; k < 3; k++) {
        Vec n;
        n[k] = 1;
        add(n, b.hi[k]);
        n[k] = -1;
        add(n, -b.lo[k]);
    }
    h.lo = b.lo - player_half_size;
    h.hi = b.hi + player_half_size;
    return h;
}

void PlayerWorld::build(const MapData& map) {
    hulls.clear();
    for (auto& b : map.brushes)
        if (!b.trigger && is_solid_entity(map.ents[b.ent])) hulls.push_back(expanded_brush(b));
}

Trace PlayerWorld::trace(Vec a, Vec b) const {
    Trace t;
    Vec d = b - a;
    for (auto& h : hulls) {
        bool skip = false;
        for (int k = 0; k < 3; k++)
            if (std::max(a[k], b[k]) < h.lo[k] - 1 || std::min(a[k], b[k]) > h.hi[k] + 1) skip = true;
        if (skip) continue;
        double enter = -1, leave = 1;
        Vec n;
        bool starts_inside = true, miss = false;
        for (auto& p : h.planes) {
            double d1 = dot(p.first, a) - p.second, d2 = dot(p.first, b) - p.second;
            if (d1 > 0) starts_inside = false;
            if (d1 > 0 && d2 >= d1) {
                miss = true;
                break;
            }
            if (d1 <= 0 && d2 <= 0) continue;
            if (d1 > d2) {
                double f = (d1 - .03125) / (d1 - d2);
                if (f > enter) {
                    enter = f;
                    n = p.first;
                }
            } else {
                double f = (d1 + .03125) / (d1 - d2);
                leave = std::min(leave, f);
            }
        }
        if (miss) continue;
        if (starts_inside) {
            t.start_solid = true;
            continue;
        }
        if (enter < leave && enter > -1 && enter < t.fraction) {
            t.fraction = std::max(0., enter);
            t.normal = n;
        }
    }
    t.end = a + d * t.fraction;
    return t;
}
