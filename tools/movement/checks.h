#pragma once
#include "physics.h"

void expect(const char* name, bool ok, const Player& p);
void check_aphelion_routes(const Sim& sim);
void check_spawns_and_items(const MapData& map, const PlayerWorld& world);
void check_links(const MapData& map);
