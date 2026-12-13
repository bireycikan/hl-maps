#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <format>
#include <map>
#include <numbers>
#include <thread>
#include "checks.h"
#include "report.h"

namespace {

constexpr double cell = 16, bucket = 64, step_height = 18, crouch_lift = 18;
constexpr int longest_fall = 500;
constexpr double gravity = 800, jump_speed = 268.3, air_speed = 30, tick = .02;
constexpr Vec half_size{15.9, 15.9, 18};

double feet(Vec o) { return o.z - half_size.z; }

class CrouchWorld {
public:
    CrouchWorld(const MapData& map, bool switched) {
        PlayerWorld whole;
        whole.build(map, half_size, switched);
        lo = whole.hulls[0].lo;
        Vec hi = whole.hulls[0].hi;
        for (auto& h : whole.hulls)
            for (int k = 0; k < 3; k++) {
                lo[k] = std::min(lo[k], h.lo[k]);
                hi[k] = std::max(hi[k], h.hi[k]);
            }
        width = (int)((hi.x - lo.x) / bucket) + 1;
        int depth = (int)((hi.y - lo.y) / bucket) + 1;
        buckets.resize(width * depth);
        const double margin = 2 * cell;
        for (int y = 0; y < depth; y++)
            for (int x = 0; x < width; x++) {
                Vec a{lo.x + x * bucket - margin, lo.y + y * bucket - margin}, b{a.x + bucket + 2 * margin, a.y + bucket + 2 * margin};
                for (auto& h : whole.hulls)
                    if (h.lo.x <= b.x && h.hi.x >= a.x && h.lo.y <= b.y && h.hi.y >= a.y) buckets[y * width + x].hulls.push_back(h);
            }
    }

    Trace trace(Vec a, Vec b) const { return at(a).trace(a, b); }
    bool stuck(Vec o) const { return at(o).stuck(o); }
    double bottom() const { return lo.z; }

private:
    Vec lo;
    int width = 0;
    std::vector<PlayerWorld> buckets;

    const PlayerWorld& at(Vec o) const { return buckets[(int)((o.y - lo.y) / bucket) * width + (int)((o.x - lo.x) / bucket)]; }
};

class Mover {
public:
    explicit Mover(const CrouchWorld& world) : world(world) {}

    std::vector<Vec> moves(Vec o) const {
        std::vector<Vec> out;
        bool edge = false;
        for (int dx = -1; dx <= 1; dx++)
            for (int dy = -1; dy <= 1; dy++) {
                if (!dx && !dy) continue;
                size_t before = out.size();
                walk(o, {o.x + dx * cell, o.y + dy * cell, o.z}, out);
                if (out.size() == before || std::fabs(out.back().z - o.z) > step_height) edge = true;
            }
        if (edge) jumps(o, out);
        return out;
    }

private:
    const CrouchWorld& world;

    void walk(Vec o, Vec to, std::vector<Vec>& out) const {
        Vec up = world.trace(o, o + Vec{0, 0, step_height}).end;
        Trace over = world.trace(up, {to.x, to.y, up.z});
        if (over.fraction < 1) return;
        Trace down = world.trace(over.end, {to.x, to.y, world.bottom()});
        if (down.fraction < 1 && down.normal.z >= .7) out.push_back(down.end);
    }

    void jumps(Vec o, std::vector<Vec>& out) const {
        bool stands = world.trace(o, o + Vec{0, 0, 2 * half_size.z}).fraction == 1;
        Vec start = stands ? o + Vec{0, 0, crouch_lift} : o;
        const int directions = 32;
        for (double speed : {270., 150., 60.}) {
            if (!stands && speed > 90) continue;
            for (int i = 0; i < directions; i++) {
                double a = 2 * std::numbers::pi * i / directions;
                fly(start, {std::cos(a) * speed, std::sin(a) * speed, jump_speed}, out);
            }
        }
    }

    void fly(Vec o, Vec v, std::vector<Vec>& out) const {
        for (int i = 0; i < longest_fall && o.z > world.bottom(); i++) {
            double rise = (v.z - gravity * tick / 2) * tick;
            v.z -= gravity * tick;
            Trace t = world.trace(o, o + Vec{0, 0, rise});
            o = t.end;
            if (t.fraction < 1) {
                if (rise <= 0 && t.normal.z >= .7) {
                    land(o, out);
                    return;
                }
                if (rise <= 0) {
                    Vec left{0, 0, rise * (1 - t.fraction)};
                    o = world.trace(o, o + left - t.normal * (dot(left, t.normal) - .1)).end;
                }
                v.z = std::min(v.z, 0.);
            }
            for (int axis : {0, 1}) {
                Vec d;
                d[axis] = v[axis] * tick;
                Trace side = world.trace(o, o + d);
                o = side.end;
                if (side.fraction < 1) v[axis] = std::clamp(v[axis], -air_speed, air_speed);
            }
        }
    }

    void land(Vec o, std::vector<Vec>& out) const {
        for (double x : {std::floor(o.x / cell), std::floor(o.x / cell) + 1})
            for (double y : {std::floor(o.y / cell), std::floor(o.y / cell) + 1}) walk(o, {x * cell, y * cell, o.z}, out);
    }
};

struct Places {
    std::vector<Vec> origins;
    std::vector<std::vector<int>> next;
    std::vector<int> came_from;

    int add(Vec o, int from) {
        std::vector<int>& column = columns[{(int)std::lround(o.x / cell), (int)std::lround(o.y / cell)}];
        for (int i : column)
            if (std::fabs(origins[i].z - o.z) < 2) return i;
        column.push_back(origins.size());
        origins.push_back(o);
        came_from.push_back(from);
        return origins.size() - 1;
    }

private:
    std::map<std::array<int, 2>, std::vector<int>> columns;
};

Places flood(const CrouchWorld& world, const std::vector<Vec>& starts) {
    Places places;
    for (Vec o : starts)
        if (!world.stuck(o)) places.add(o, -1);
    Mover mover(world);
    for (size_t from = 0; from < places.origins.size();) {
        size_t to = places.origins.size();
        std::vector<std::vector<Vec>> found(to - from);
        std::atomic<size_t> index{0};
        std::vector<std::thread> workers;
        for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); t++)
            workers.emplace_back([&] {
                size_t i;
                while ((i = index++) < found.size()) found[i] = mover.moves(places.origins[from + i]);
            });
        for (auto& w : workers) w.join();
        for (size_t i = 0; i < found.size(); i++) {
            std::vector<int> next;
            for (Vec o : found[i]) next.push_back(places.add(o, from + i));
            std::sort(next.begin(), next.end());
            next.erase(std::unique(next.begin(), next.end()), next.end());
            places.next.push_back(next);
        }
        from = to;
    }
    return places;
}

std::vector<char> can_return(const Places& places, size_t spawns) {
    std::vector<std::vector<int>> previous(places.origins.size());
    for (size_t i = 0; i < places.next.size(); i++)
        for (int j : places.next[i]) previous[j].push_back(i);
    std::vector<char> back(places.origins.size(), 0);
    std::vector<int> open;
    for (size_t i = 0; i < spawns; i++) {
        back[i] = 1;
        open.push_back(i);
    }
    while (!open.empty()) {
        int i = open.back();
        open.pop_back();
        for (int j : previous[i])
            if (!back[j]) {
                back[j] = 1;
                open.push_back(j);
            }
    }
    return back;
}

bool inside(Vec o, const ClosedPlace& place) {
    return o.x > place.lo.x && o.x < place.hi.x && o.y > place.lo.y && o.y < place.hi.y && feet(o) >= place.lo.z - 1 && feet(o) < place.hi.z;
}

std::string at(Vec o) { return std::format("{:.0f} {:.0f} {:.0f}", o.x, o.y, feet(o)); }

std::string way_to(const Places& places, int i) {
    std::string way = at(places.origins[i]);
    const int jumps_shown = 5;
    for (int shown = 0; shown < jumps_shown && places.came_from[i] >= 0; i = places.came_from[i]) {
        Vec here = places.origins[i], before = places.origins[places.came_from[i]];
        if (std::fabs(here.z - before.z) <= step_height && std::hypot(here.x - before.x, here.y - before.y) < 2 * cell) continue;
        way += " < " + at(before);
        shown++;
    }
    return way;
}

}

void check_reach(const MapData& map, const std::vector<ClosedPlace>& closed) {
    std::puts("reach (walking, jumping, crouch-jumping, dropping):");
    CrouchWorld world(map, false), switched(map, true);
    std::vector<Vec> spawns;
    for (auto& e : map.ents) {
        if (e.cls() != "info_player_deathmatch") continue;
        Vec o = e.origin();
        Vec on_grid{std::round(o.x / cell) * cell, std::round(o.y / cell) * cell, o.z};
        if (world.stuck(on_grid)) continue;
        spawns.push_back(world.trace(on_grid, {on_grid.x, on_grid.y, world.bottom()}).end);
    }
    Places from_spawns = flood(world, spawns);
    for (auto& place : closed) {
        auto reached = std::find_if(from_spawns.origins.begin(), from_spawns.origins.end(), [&](Vec o) { return inside(o, place); });
        bool ok = reached == from_spawns.origins.end();
        std::printf("  closed: %-44s %s\n", place.name.c_str(), ok ? "ok" : "FAIL");
        if (!ok) report_error(place.name + " is reached: " + way_to(from_spawns, reached - from_spawns.origins.begin()));
    }

    Places with_open = flood(switched, spawns);
    std::vector<Vec> starts = spawns;
    starts.insert(starts.end(), with_open.origins.begin(), with_open.origins.end());
    Places all = flood(world, starts);
    std::vector<char> back = can_return(all, spawns.size());
    int trapped = std::count(back.begin(), back.end(), 0);
    std::printf("  %zu places reached, %zu with the switch on, %d without a way back\n", from_spawns.origins.size(), with_open.origins.size(), trapped);
    const int shown = 12;
    for (size_t i = 0, n = 0; i < back.size() && n < shown; i++)
        if (!back[i]) {
            report_error("no way back to a spawn from " + at(all.origins[i]));
            n++;
        }
}
