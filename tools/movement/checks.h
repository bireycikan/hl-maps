#pragma once
#include <string>
#include "physics.h"

void expect(const char* name, bool ok, const Player& p);
void check_routes(const Sim& sim, const std::string& path);
void check_spawns_and_items(const MapData& map, const PlayerWorld& world);
void check_links(const MapData& map);
