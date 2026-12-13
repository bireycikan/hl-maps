#pragma once
#include <string>
#include "physics.h"

struct ClosedPlace {
    std::string name;
    Vec lo, hi;
};

void expect(const char* name, bool ok, const Player& p);
std::vector<ClosedPlace> check_routes(const Sim& sim, const std::string& path);
void check_reach(const MapData& map, const std::vector<ClosedPlace>& closed);
void check_spawns_and_items(const MapData& map, const PlayerWorld& world);
void check_links(const MapData& map);
