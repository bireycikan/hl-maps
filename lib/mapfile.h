#pragma once
#include <map>
#include <string>
#include <vector>
#include "image.h"
#include "vec.h"

struct Side {
    Vec n;
    double d = 0;
    Vec u, v;
    double ou = 0, ov = 0, su = 1, sv = 1;
    std::string tex;
    const Image* img = nullptr;
};

struct Brush {
    std::vector<Side> sides;
    Vec lo, hi;
    int ent = 0;
    std::vector<Vec> verts;
    bool sky = false, clip = false, trigger = false;
};

struct Entity {
    std::map<std::string, std::string> kv;
    std::vector<int> brushes;
    std::string get(const std::string& key) const;
    bool has(const std::string& key) const { return kv.count(key) > 0; }
    std::string cls() const { return get("classname"); }
    Vec origin() const;
};

struct MapData {
    std::vector<Entity> ents;
    std::vector<Brush> brushes;
    std::map<std::string, Image> textures;
};

std::string texture_file_name(const std::string& name);
void read_map(const std::string& path, const std::string& texture_dir, MapData& map);
