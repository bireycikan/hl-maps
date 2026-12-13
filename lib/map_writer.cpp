#include "map_writer.h"
#include <cmath>
#include <format>
#include <fstream>

static std::string number(double x) {
    if (x == std::trunc(x)) return std::format("{}", (long long)x);
    std::string s = std::format("{:.6f}", x);
    s.erase(s.find_last_not_of('0') + 1);
    if (s.back() == '.') s.pop_back();
    return s;
}

static std::string numbers(Vec v) { return number(v.x) + " " + number(v.y) + " " + number(v.z); }

static std::string face_line(const MapFace& f) {
    return std::format("( {} ) ( {} ) ( {} ) {} [ {} {} ] [ {} {} ] 0 {} {}", numbers(f.points[0]), numbers(f.points[1]), numbers(f.points[2]), f.tex,
                       numbers(f.u), number(f.offset_u), numbers(f.v), number(f.offset_v), number(f.scale_u), number(f.scale_v));
}

void MapWriter::ent(const std::string& cls, std::vector<MapBrush> brushes, Keys kv) {
    ents.push_back({cls, std::move(kv), std::move(brushes)});
}

void MapWriter::point(const std::string& cls, int x, int y, int z, Keys kv) {
    kv.insert(kv.begin(), {"origin", std::format("{} {} {}", x, y, z)});
    ent(cls, {}, std::move(kv));
}

void MapWriter::light(int x, int y, int z, RGBi c, int intensity, Keys kv) {
    kv.insert(kv.begin(), {"_light", std::format("{} {} {} {}", c.r, c.g, c.b, intensity)});
    point("light", x, y, z, std::move(kv));
}

void MapWriter::write(const std::string& path) const {
    std::ofstream f(path, std::ios::binary);
    auto block = [&](const std::string& cls, const Keys& kv, const std::vector<MapBrush>& brushes) {
        f << "{\n\"classname\" \"" << cls << "\"\n";
        for (auto& [k, v] : kv) f << '"' << k << "\" \"" << v << "\"\n";
        for (auto& b : brushes) {
            f << "{\n";
            for (auto& face : b) f << face_line(face) << "\n";
            f << "}\n";
        }
        f << "}\n";
    };
    Keys world_keys = {{"mapversion", "220"}};
    world_keys.insert(world_keys.end(), worldspawn.begin(), worldspawn.end());
    block("worldspawn", world_keys, world);
    for (auto& e : ents) block(e.cls, e.kv, e.brushes);
}
