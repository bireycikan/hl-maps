#include <cstdio>
#include <exception>
#include "checks.h"
#include "report.h"

int main(int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: %s <map file> <texture folder> <routes file>\n", argv[0]);
        return 2;
    }
    MapData map;
    read_map(argv[1], argv[2], map);
    int faces = 0;
    for (auto& b : map.brushes)
        if (!b.trigger && !b.clip)
            for (auto& s : b.sides)
                if (s.tex != "NULL" && s.tex != "sky") faces++;
    std::printf("%zu entities, %zu brushes, %d drawable brush faces\n", map.ents.size(), map.brushes.size(), faces);
    Sim sim;
    sim.build(map);
    try {
        std::vector<ClosedPlace> closed = check_routes(sim, argv[3]);
        if (!closed.empty()) check_reach(map, closed);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    check_spawns_and_items(map, sim.standing[0]);
    check_links(map);
    std::printf(error_count() ? "%d ERRORS\n" : "all checks passed\n", error_count());
    return error_count() != 0;
}
