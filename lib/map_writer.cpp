#include "map_writer.h"
#include <fstream>

void MapWriter::ent(const std::string& cls, std::vector<Brush> brushes, Keys kv) {
    ents.push_back({cls, std::move(kv), std::move(brushes)});
}

void MapWriter::point(const std::string& cls, int x, int y, int z, Keys kv) {
    kv.insert(kv.begin(), {"origin", std::to_string(x) + " " + std::to_string(y) + " " + std::to_string(z)});
    ent(cls, {}, std::move(kv));
}

void MapWriter::light(int x, int y, int z, RGBi c, int intensity, Keys kv) {
    kv.insert(kv.begin(), {"_light", std::to_string(c.r) + " " + std::to_string(c.g) + " " + std::to_string(c.b) + " " + std::to_string(intensity)});
    point("light", x, y, z, std::move(kv));
}

void MapWriter::write(const std::string& path) const {
    std::ofstream f(path, std::ios::binary);
    auto block = [&](const std::string& cls, const Keys& kv, const std::vector<Brush>& brushes) {
        f << "{\n\"classname\" \"" << cls << "\"\n";
        for (auto& [k, v] : kv) f << '"' << k << "\" \"" << v << "\"\n";
        for (auto& b : brushes) {
            f << "{\n";
            for (auto& line : b) f << line << "\n";
            f << "}\n";
        }
        f << "}\n";
    };
    Keys world_keys = {{"mapversion", "220"}};
    world_keys.insert(world_keys.end(), worldspawn.begin(), worldspawn.end());
    block("worldspawn", world_keys, world);
    for (auto& e : ents) block(e.cls, e.kv, e.brushes);
}
