#include <cstdio>
#include <exception>
#include <stdexcept>
#include "records.h"
#include "render.h"
#include "report.h"

PreviewSet read_previews(const std::string& path) {
    PreviewSet set;
    for (const Record& r : read_records(path)) {
        if (r.words[0] == "camera" && r.words.size() == 10)
            set.cameras.push_back({r.words[1], {r.number(2), r.number(3), r.number(4)}, {r.number(5), r.number(6), r.number(7)}, r.number(8), r.number(9) != 0});
        else if (r.words[0] == "glow" && r.words.size() == 2) set.glowing.insert(r.words[1]);
        else throw std::runtime_error(r.where + ": camera <name> <eye x y z> <target x y z> <fov> <breach 0|1>, or glow <texture>");
    }
    return set;
}

int main(int argc, char** argv) {
    if (argc != 6) {
        std::fprintf(stderr, "usage: %s <map file> <texture folder> <sky prefix> <previews file> <output folder>\n", argv[0]);
        return 2;
    }
    try {
        MapData map;
        read_map(argv[1], argv[2], map);
        Skybox sky;
        if (!sky.load(argv[3])) throw std::runtime_error(std::string("sky ") + argv[3] + " not found");
        PreviewSet set = read_previews(argv[4]);
        Renderer renderer(map, sky, set.glowing);
        const int width = 800, height = width * 9 / 16;
        for (auto& cam : set.cameras) renderer.render(std::string(argv[5]) + "/" + cam.name + ".ppm", cam, width, height);
        std::printf("%zu previews -> %s\n", set.cameras.size(), argv[5]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    return error_count() != 0;
}
