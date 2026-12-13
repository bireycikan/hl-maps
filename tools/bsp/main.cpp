#include <cstdio>
#include <exception>
#include "checks.h"
#include "report.h"

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        std::fprintf(stderr, "usage: %s <map.bsp> <light probes file> [<Half-Life valve folder>]\n", argv[0]);
        return 2;
    }
    try {
        Bsp b(argv[1]);
        std::vector<Probe> probes = read_probes(argv[2]);
        std::printf("%s: %zu models, %zu entities\n", argv[1], b.models.size(), b.ents.size());
        check_limits(b);
        check_textures(b);
        check_links(b);
        check_placement(b);
        check_lighting(b, probes);
        if (argc == 4) check_resources(b, argv[1], argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::printf(error_count() ? "%d ERRORS\n" : "all checks passed\n", error_count());
    return error_count() != 0;
}
