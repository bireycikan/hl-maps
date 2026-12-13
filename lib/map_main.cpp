#include <cstdio>
#include <exception>
#include <string>
#include "map_program.h"
#include "skybox.h"
#include "wad.h"

static int write_map(const std::string& path) {
    std::map<std::string, std::pair<int, int>> sizes;
    for (auto& t : map_textures()) sizes[t.name] = {t.canvas.w, t.canvas.h};
    set_texture_sizes(sizes);
    MapWriter m = build_map();
    m.write(path);
    std::printf("%zu world brushes, %zu entities -> %s\n", m.world.size(), m.entity_count(), path.c_str());
    return 0;
}

int main(int argc, char** argv) {
    std::string command = argc > 1 ? argv[1] : "";
    try {
        if (command == "sky" && argc == 3) {
            write_skybox(argv[2], sky_shade);
            return 0;
        }
        if (command == "textures" && argc == 4) {
            std::vector<NamedTexture> textures = map_textures();
            size_t size = write_wad(textures, argv[2], argv[3]);
            std::printf("%zu textures, %zu KiB -> %s\n", textures.size(), size / 1024, argv[2]);
            return 0;
        }
        if (command == "map" && argc == 3) return write_map(argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s: %s\n", argv[0], e.what());
        return 1;
    }
    std::fprintf(stderr, "usage: %s sky <output prefix> | textures <output wad> <texture folder> | map <output map>\n", argv[0]);
    return 2;
}
