#pragma once
#include <array>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "vec.h"

struct Tex {
    std::string name;
    bool fit = false;
    double top = 0;
    double scale = 1;
    Tex(const char* n) : name(n) {}
    Tex(std::string n, bool fit = false, double top = 0) : name(std::move(n)), fit(fit), top(top) {}
    static Tex fitted(std::string n) { return Tex(std::move(n), true); }
    static Tex aligned(std::string n, double top) { return Tex(std::move(n), false, top); }
    static Tex scaled(std::string n, double scale) {
        Tex t(std::move(n));
        t.scale = scale;
        return t;
    }
    bool operator==(const Tex& o) const = default;
};

enum class Face { PosX, NegX, PosY, NegY, PosZ, NegZ };

struct FaceDirection {
    Face face;
    Vec normal;
};

extern const std::array<FaceDirection, 6> face_directions;

class Skin {
public:
    Skin() = default;
    Skin(Tex all) : rest(std::move(all)) {}
    Skin(const char* all) : Skin(Tex(all)) {}
    Skin& sides(Tex t);
    Skin& top(Tex t) { return face(Face::PosZ, std::move(t)); }
    Skin& bottom(Tex t) { return face(Face::NegZ, std::move(t)); }
    Skin& face(Face f, Tex t);
    const Tex& pick(Face f) const;
    const Tex& pick_slanted() const;

private:
    std::optional<Tex> rest, side;
    std::map<Face, Tex> faces;
};

struct MapFace {
    std::array<Vec, 3> points;
    std::string tex;
    Vec u, v;
    double offset_u = 0, offset_v = 0, scale_u = 1, scale_v = 1;
};

using MapBrush = std::vector<MapFace>;
using Extent = std::array<double, 6>;
using Point2 = std::array<double, 2>;

void set_texture_sizes(const std::map<std::string, std::pair<int, int>>& sizes);
MapFace map_face(const std::vector<Vec>& verts, Vec n, const Tex& tex);
MapBrush box(const Extent& e, const Skin& skin);
MapBrush prism(const std::vector<Point2>& pts, char axis, double a0, double a1, const Skin& skin);
std::vector<Point2> octagon(double r, double c);
Extent rotz(const Extent& b);
Extent mirx(const Extent& b);
std::vector<Extent> both(Extent (*f)(const Extent&), const Extent& b);

struct Stairs {
    std::vector<MapBrush> steps;
    MapBrush clip;
};
Stairs stairs(double x, double y, double z, int dx, int dy, double w, const Skin& skin, int n = 16, double rise = 12, double run = 16);
