#pragma once
#include <array>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "vec.h"

struct Tex {
    std::string name;
    bool fit = false;
    double top = 0, scale = 1.0;
    Tex(const char* n) : name(n) {}
    Tex(std::string n, bool fit = false, double top = 0) : name(std::move(n)), fit(fit), top(top) {}
    static Tex fitted(std::string n) { return Tex(std::move(n), true); }
    static Tex aligned(std::string n, double top) { return Tex(std::move(n), false, top); }
};

class Skin {
public:
    Skin(Tex all) { faces.emplace("*", std::move(all)); }
    Skin(const char* all) : Skin(Tex(all)) {}
    Skin(std::initializer_list<std::pair<const std::string, Tex>> by_face) : faces(by_face) {}
    const Tex& pick(const std::string& dir) const;
    Skin with(const std::string& dir, Tex t) const;
    const std::map<std::string, Tex>& entries() const { return faces; }

private:
    std::map<std::string, Tex> faces;
};

using Brush = std::vector<std::string>;
using Extent = std::array<double, 6>;
using Point2 = std::array<double, 2>;

extern const std::array<std::pair<const char*, Vec>, 6> directions;

void set_texture_sizes(const std::map<std::string, std::pair<int, int>>& sizes);
std::string face_line(const std::vector<Vec>& verts, Vec n, const Tex& tex);
Brush box(const Extent& e, const Skin& skin);
Brush prism(const std::vector<Point2>& pts, char axis, double a0, double a1, const Skin& skin);
std::vector<Point2> octagon(double r, double c);
Extent rotz(const Extent& b);
Extent mirx(const Extent& b);
std::vector<Extent> both(Extent (*f)(const Extent&), const Extent& b);

struct Stairs {
    std::vector<Brush> steps;
    Brush clip;
};
Stairs stairs(double x, double y, double z, int dx, int dy, double w, const Skin& skin, int n = 16, double rise = 12, double run = 16);
