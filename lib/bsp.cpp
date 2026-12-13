#include "bsp.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

const std::array<const char*, Bsp::lump_count> Bsp::lump_names = {
    "entities", "planes", "textures", "vertexes", "visibility", "nodes", "texinfo", "faces",
    "lighting", "clipnodes", "leafs", "marksurfaces", "edges", "surfedges", "models"};

template <typename T>
static std::vector<T> records(const std::vector<unsigned char>& lump) {
    std::vector<T> out(lump.size() / sizeof(T));
    if (!out.empty()) std::memcpy(out.data(), lump.data(), out.size() * sizeof(T));
    return out;
}

static std::vector<EntityKeys> parse_entities(const std::vector<unsigned char>& lump) {
    std::string text(lump.begin(), std::find(lump.begin(), lump.end(), 0));
    std::vector<EntityKeys> out;
    EntityKeys current;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        size_t a = line.find_first_not_of(" \t\r"), b = line.find_last_not_of(" \t\r");
        if (a == std::string::npos) continue;
        line = line.substr(a, b - a + 1);
        if (line == "{") current.clear();
        else if (line == "}") out.push_back(current);
        else if (line.size() > 1 && line[0] == '"') {
            std::string body = line.substr(1, line.size() - 2);
            size_t sep = body.find("\" \"");
            if (sep == std::string::npos) current[body] = "";
            else current[body.substr(0, sep)] = body.substr(sep + 3);
        }
    }
    return out;
}

Bsp::Bsp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot read " + path);
    std::vector<unsigned char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto read_int = [&](size_t at) {
        int v;
        std::memcpy(&v, d.data() + at, 4);
        return v;
    };
    if (d.size() < 4 + 8 * lump_count || read_int(0) != 30) throw std::runtime_error(path + " is not a Half-Life bsp");
    for (int i = 0; i < lump_count; i++) {
        int offset = read_int(4 + 8 * i), length = read_int(8 + 8 * i);
        lumps[i].assign(d.begin() + offset, d.begin() + offset + length);
    }
    planes = records<BspPlane>(lump("planes"));
    nodes = records<BspNode>(lump("nodes"));
    clipnodes = records<BspClipNode>(lump("clipnodes"));
    leafs = records<BspLeaf>(lump("leafs"));
    texinfo = records<BspTexinfo>(lump("texinfo"));
    faces = records<BspFace>(lump("faces"));
    vertexes = records<std::array<float, 3>>(lump("vertexes"));
    edges = records<std::array<unsigned short, 2>>(lump("edges"));
    surfedges = records<int>(lump("surfedges"));
    models = records<BspModel>(lump("models"));
    ents = parse_entities(lump("entities"));
}

const std::vector<unsigned char>& Bsp::lump(const std::string& name) const {
    for (int i = 0; i < lump_count; i++)
        if (name == lump_names[i]) return lumps[i];
    throw std::runtime_error("no lump " + name);
}

static double side_of(const BspPlane& pl, Vec p) {
    return (double)pl.normal[0] * p.x + (double)pl.normal[1] * p.y + (double)pl.normal[2] * p.z - (double)pl.dist;
}

int Bsp::contents(Vec p, int hull, int model) const {
    int n = models[model].headnode[hull];
    if (hull == hull_point) {
        while (n >= 0) {
            const BspNode& node = nodes[n];
            n = side_of(planes[node.plane], p) >= 0 ? node.children[0] : node.children[1];
        }
        return leafs[-n - 1].contents;
    }
    while (n >= 0) {
        const BspClipNode& c = clipnodes[n];
        n = side_of(planes[c.plane], p) >= 0 ? c.children[0] : c.children[1];
    }
    return n;
}

bool Bsp::solid(Vec p, int hull, const std::vector<int>& in_models) const {
    for (int m : in_models)
        if (contents(p, hull, m) == contents_solid) return true;
    return false;
}

FaceExtent Bsp::face_extent(int face) const {
    if (auto it = extents.find(face); it != extents.end()) return it->second;
    const BspFace& f = faces[face];
    const BspTexinfo& v = texinfo[f.texinfo];
    double lo[2] = {1e30, 1e30}, hi[2] = {-1e30, -1e30};
    for (int i = 0; i < f.edge_count; i++) {
        int e = surfedges[f.first_edge + i];
        const auto& p = vertexes[edges[std::abs(e)][e >= 0 ? 0 : 1]];
        for (int j = 0; j < 2; j++) {
            double st = (double)p[0] * v.vecs[j][0] + (double)p[1] * v.vecs[j][1] + (double)p[2] * v.vecs[j][2] + v.vecs[j][3];
            lo[j] = std::min(lo[j], st);
            hi[j] = std::max(hi[j], st);
        }
    }
    FaceExtent x;
    for (int j = 0; j < 2; j++) {
        int a = (int)std::floor(lo[j] / 16), b = (int)std::ceil(hi[j] / 16);
        x.mins[j] = a * 16;
        x.size[j] = (b - a) * 16;
    }
    return extents[face] = x;
}

std::optional<std::array<unsigned char, 3>> Bsp::light_at(Vec p) const {
    return light_below(models[0].headnode[0], p, {p.x, p.y, p.z - 2048});
}

std::optional<std::array<unsigned char, 3>> Bsp::light_below(int n, Vec a, Vec b) const {
    if (n < 0) return std::nullopt;
    const BspNode& node = nodes[n];
    const BspPlane& pl = planes[node.plane];
    double fa = side_of(pl, a), fb = side_of(pl, b);
    int side = fa < 0;
    if ((fb < 0) == (bool)side) return light_below(node.children[side], a, b);
    double t = fa / (fa - fb);
    Vec mid{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
    if (auto r = light_below(node.children[side], a, mid)) return r;
    const std::vector<unsigned char>& light = lump("lighting");
    for (int f = node.first_face; f < node.first_face + node.face_count; f++) {
        const BspTexinfo& v = texinfo[faces[f].texinfo];
        if (v.flags & 1) continue;
        FaceExtent x = face_extent(f);
        double ds = mid.x * v.vecs[0][0] + mid.y * v.vecs[0][1] + mid.z * v.vecs[0][2] + v.vecs[0][3] - x.mins[0];
        double dt = mid.x * v.vecs[1][0] + mid.y * v.vecs[1][1] + mid.z * v.vecs[1][2] + v.vecs[1][3] - x.mins[1];
        if (ds < 0 || dt < 0 || ds > x.size[0] || dt > x.size[1]) continue;
        int offset = faces[f].light_offset;
        if (offset < 0) return std::array<unsigned char, 3>{0, 0, 0};
        size_t o = offset + ((int)dt / 16 * (x.size[0] / 16 + 1) + (int)ds / 16) * 3;
        return std::array<unsigned char, 3>{light[o], light[o + 1], light[o + 2]};
    }
    return light_below(node.children[!side], mid, b);
}
