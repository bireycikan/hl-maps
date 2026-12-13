#pragma once
#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "vec.h"

constexpr int contents_solid = -2;
constexpr int hull_point = 0, hull_stand = 1, hull_crouch = 3;

using EntityKeys = std::map<std::string, std::string>;

struct BspPlane {
    float normal[3];
    float dist;
    int type;
};
struct BspNode {
    int plane;
    short children[2];
    short mins[3], maxs[3];
    unsigned short first_face, face_count;
};
struct BspClipNode {
    int plane;
    short children[2];
};
struct BspLeaf {
    int contents, visofs;
    short mins[3], maxs[3];
    unsigned short first_mark, mark_count;
    unsigned char ambient[4];
};
struct BspTexinfo {
    float vecs[2][4];
    int miptex, flags;
};
struct BspFace {
    short plane, side;
    int first_edge;
    short edge_count, texinfo;
    unsigned char styles[4];
    int light_offset;
};
struct BspModel {
    float mins[3], maxs[3], origin[3];
    int headnode[4];
    int visleafs, first_face, face_count;
};

struct FaceExtent {
    std::array<int, 2> mins, size;
};

enum class Lump {
    Entities, Planes, Textures, Vertexes, Visibility, Nodes, Texinfo, Faces,
    Lighting, Clipnodes, Leafs, Marksurfaces, Edges, Surfedges, Models
};
constexpr int lump_count = 15;

class Bsp {
public:
    explicit Bsp(const std::string& path);
    std::vector<BspPlane> planes;
    std::vector<BspNode> nodes;
    std::vector<BspClipNode> clipnodes;
    std::vector<BspLeaf> leafs;
    std::vector<BspTexinfo> texinfo;
    std::vector<BspFace> faces;
    std::vector<std::array<float, 3>> vertexes;
    std::vector<std::array<unsigned short, 2>> edges;
    std::vector<int> surfedges;
    std::vector<BspModel> models;
    std::vector<EntityKeys> ents;

    const std::vector<unsigned char>& lump(Lump l) const { return lumps[(int)l]; }
    int contents(Vec p, int hull, int model) const;
    bool solid(Vec p, int hull, const std::vector<int>& models) const;
    FaceExtent face_extent(int face) const;
    std::optional<std::array<unsigned char, 3>> light_at(Vec p) const;

private:
    std::array<std::vector<unsigned char>, lump_count> lumps;
    mutable std::map<int, FaceExtent> extents;
    std::optional<std::array<unsigned char, 3>> light_below(int node, Vec a, Vec b) const;
};

static_assert(sizeof(BspPlane) == 20 && sizeof(BspNode) == 24 && sizeof(BspClipNode) == 8 && sizeof(BspLeaf) == 28);
static_assert(sizeof(BspTexinfo) == 40 && sizeof(BspFace) == 20 && sizeof(BspModel) == 64);
