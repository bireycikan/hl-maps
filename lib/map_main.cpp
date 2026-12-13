#include <cstdio>
#include <string>
#include "map_program.h"
#include "skybox.h"
#include "wad.h"

int main(int argc, char** argv) {
    std::string command = argc > 1 ? argv[1] : "";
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
    std::fprintf(stderr, "usage: %s sky <output prefix> | textures <output wad> <texture folder>\n", argv[0]);
    return 2;
}
