#pragma once
#include <string>
#include <utility>
#include <vector>
#include "geometry.h"

using Keys = std::vector<std::pair<std::string, std::string>>;

struct RGBi {
    int r, g, b;
};

class MapWriter {
public:
    Keys worldspawn;
    std::vector<MapBrush> world;

    void ent(const std::string& cls, std::vector<MapBrush> brushes, Keys kv = {});
    void point(const std::string& cls, int x, int y, int z, Keys kv = {});
    void light(int x, int y, int z, RGBi c, int intensity, Keys kv = {});
    size_t entity_count() const { return ents.size(); }
    void write(const std::string& path) const;

private:
    struct Ent {
        std::string cls;
        Keys kv;
        std::vector<MapBrush> brushes;
    };
    std::vector<Ent> ents;
};
