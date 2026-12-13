#include "checks.h"
#include <cstdio>
#include <map>
#include "report.h"

void expect(const char* name, bool ok, const Player& p) {
    std::printf("  %-52s %s  (%.0f %.0f %.0f, fall %.0f)\n", name, ok ? "ok" : "FAIL", p.o.x, p.o.y, p.height(), p.fall);
    if (!ok) count_error();
}

static bool starts_with(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }

void check_spawns_and_items(const MapData& map, const PlayerWorld& world) {
    std::puts("spawns and items:");
    int pickups = 0, spawns = 0;
    for (auto& e : map.ents) {
        std::string c = e.cls();
        if (starts_with(c, "info_player")) {
            Vec o = e.origin();
            spawns++;
            if (world.stuck(o)) report_error("spawn stuck at " + e.get("origin"));
            Trace t = world.trace(o, o - Vec{0, 0, 8});
            if (t.fraction == 1) report_error("spawn floating at " + e.get("origin"));
        }
        if (starts_with(c, "weapon_") || starts_with(c, "ammo_") || starts_with(c, "item_")) {
            pickups++;
            Vec o = e.origin() + Vec{0, 0, 37 - 16.};
            if (world.stuck(o)) report_error(c + " cannot be reached (solid) at " + e.get("origin"));
            Trace t = world.trace(o, o - Vec{0, 0, 40});
            if (t.fraction == 1) report_error(c + " has no floor at " + e.get("origin"));
        }
    }
    std::printf("  %d spawns, %d pickups checked\n", spawns, pickups);
    for (auto& a : map.ents)
        if (starts_with(a.cls(), "info_player_d"))
            for (auto& b : map.ents)
                if (&a < &b && b.cls() == "info_player_deathmatch" && len(a.origin() - b.origin()) < 100)
                    report_error("spawns too close: " + a.get("origin") + " / " + b.get("origin"));
}

void check_links(const MapData& map) {
    std::map<std::string, int> names;
    for (auto& e : map.ents)
        if (e.has("targetname")) names[e.get("targetname")]++;
    for (auto& e : map.ents) {
        std::vector<std::string> targets;
        if (e.has("target")) targets.push_back(e.get("target"));
        if (e.cls() == "multi_manager") {
            int k = 0;
            for (auto& kv : e.kv)
                if (kv.first != "classname" && kv.first != "targetname" && kv.first != "origin") {
                    targets.push_back(kv.first.substr(0, kv.first.find('#')));
                    k++;
                }
            if (k > 16) report_error("multi_manager with more than 16 targets");
            std::printf("  %s: %d targets\n", e.get("targetname").c_str(), k);
        }
        for (auto& t : targets)
            if (!names.count(t)) report_error("unknown target " + t);
    }
}
