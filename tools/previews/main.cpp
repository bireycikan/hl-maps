#include <cstdio>
#include "render.h"
#include "report.h"

int main(int argc, char** argv) {
    if (argc != 5) {
        std::fprintf(stderr, "usage: %s <map file> <texture folder> <sky prefix> <output folder>\n", argv[0]);
        return 2;
    }
    MapData map;
    read_map(argv[1], argv[2], map);
    Skybox sky;
    if (!sky.load(argv[3])) {
        std::fprintf(stderr, "sky %s not found\n", argv[3]);
        return 1;
    }
    Renderer renderer(map, sky);
    const int width = 800, height = width * 9 / 16;
    for (auto& cam : aphelion_cameras) renderer.render(std::string(argv[4]) + "/" + cam.name + ".ppm", cam, width, height);
    std::printf("%zu previews -> %s\n", aphelion_cameras.size(), argv[4]);
    return error_count() != 0;
}
