#include "geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

const std::array<FaceDirection, 6> face_directions = {{{Face::PosX, {1, 0, 0}},
                                                     {Face::NegX, {-1, 0, 0}},
                                                     {Face::PosY, {0, 1, 0}},
                                                     {Face::NegY, {0, -1, 0}},
                                                     {Face::PosZ, {0, 0, 1}},
                                                     {Face::NegZ, {0, 0, -1}}}};

static std::map<std::string, std::pair<int, int>> texture_sizes;

void set_texture_sizes(const std::map<std::string, std::pair<int, int>>& sizes) { texture_sizes = sizes; }

Skin& Skin::sides(Tex t) {
    side = std::move(t);
    return *this;
}

Skin& Skin::face(Face f, Tex t) {
    faces.insert_or_assign(f, std::move(t));
    return *this;
}

const Tex& Skin::pick(Face f) const {
    if (auto it = faces.find(f); it != faces.end()) return it->second;
    bool horizontal = f != Face::PosZ && f != Face::NegZ;
    if (horizontal && side) return *side;
    if (rest) return *rest;
    throw std::runtime_error("a skin has no texture for one of its faces");
}

const Tex& Skin::pick_slanted() const {
    if (side) return *side;
    if (rest) return *rest;
    throw std::runtime_error("a skin has no texture for a slanted face");
}

MapFace map_face(const std::vector<Vec>& verts, Vec n, const Tex& tex) {
    Vec a = verts[0], b = verts[1], c = verts[2];
    if (dot(cross(a - b, c - b), n) < 0) std::swap(a, c);
    n = nrm(n);
    MapFace f{{a, b, c}, tex.name, {1, 0, 0}, {0, -1, 0}};
    f.scale_u = f.scale_v = tex.scale;
    bool flat = std::fabs(n.z) > .75;
    if (!flat) {
        f.u = nrm(cross(Vec{} - n, {0, 0, 1}));
        f.v = {0, 0, -1};
    }
    auto size = texture_sizes.find(tex.name);
    if (tex.name != "NULL" && size != texture_sizes.end()) {
        if (tex.fit) {
            auto [w, h] = size->second;
            double umin = 1e18, umax = -1e18, vmin = 1e18, vmax = -1e18;
            for (Vec p : verts) {
                umin = std::min(umin, dot(p, f.u));
                umax = std::max(umax, dot(p, f.u));
                vmin = std::min(vmin, dot(p, f.v));
                vmax = std::max(vmax, dot(p, f.v));
            }
            f.scale_u = (umax - umin) / w;
            f.scale_v = (vmax - vmin) / h;
            f.offset_u = -umin / f.scale_u;
            f.offset_v = -vmin / f.scale_v;
        } else if (!flat) f.offset_v = std::fmod(tex.top / tex.scale, size->second.second);
    }
    return f;
}

MapBrush box(const Extent& e, const Skin& skin) {
    double X[2] = {std::min(e[0], e[3]), std::max(e[0], e[3])};
    double Y[2] = {std::min(e[1], e[4]), std::max(e[1], e[4])};
    double Z[2] = {std::min(e[2], e[5]), std::max(e[2], e[5])};
    if (!(X[1] > X[0] && Y[1] > Y[0] && Z[1] > Z[0])) throw std::runtime_error("empty box");
    MapBrush out;
    for (auto& [face, n] : face_directions) {
        int ax = n.x ? 0 : n.y ? 1 : 2;
        int s = n[ax] > 0;
        std::vector<Vec> vs;
        for (auto [i, j] : {std::pair{0, 0}, {1, 0}, {1, 1}, {0, 1}}) {
            int r[3];
            int k = 0;
            for (int q = 0; q < 3; q++) r[q] = q == ax ? s : (k++ == 0 ? i : j);
            vs.push_back({X[r[0]], Y[r[1]], Z[r[2]]});
        }
        out.push_back(map_face(vs, n, skin.pick(face)));
    }
    return out;
}

static Vec lift(Point2 p, int ax, double a) {
    double r[3];
    int k = 0;
    for (int q = 0; q < 3; q++) r[q] = q == ax ? a : p[k++];
    return {r[0], r[1], r[2]};
}

MapBrush prism(const std::vector<Point2>& pts, char axis, double a0, double a1, const Skin& skin) {
    int ax = axis - 'x';
    Point2 center{0, 0};
    for (auto& p : pts) {
        center[0] += p[0];
        center[1] += p[1];
    }
    center = {center[0] / pts.size(), center[1] / pts.size()};
    Vec C = lift(center, ax, (a0 + a1) / 2);
    MapBrush out;
    for (auto [a, s] : {std::pair{a0, -1}, {a1, 1}}) {
        Vec n;
        n[ax] = s;
        std::vector<Vec> cap;
        for (auto& p : pts) cap.push_back(lift(p, ax, a));
        Face face = ax == 0 ? (s > 0 ? Face::PosX : Face::NegX) : ax == 1 ? (s > 0 ? Face::PosY : Face::NegY) : (s > 0 ? Face::PosZ : Face::NegZ);
        out.push_back(map_face(cap, n, skin.pick(face)));
    }
    for (size_t i = 0; i < pts.size(); i++) {
        const Point2& p = pts[i];
        const Point2& q = pts[(i + 1) % pts.size()];
        std::vector<Vec> vs = {lift(p, ax, a0), lift(q, ax, a0), lift(q, ax, a1), lift(p, ax, a1)};
        Vec n = cross(vs[1] - vs[0], vs[3] - vs[0]);
        if (dot(n, vs[0] - C) < 0) n = n * -1;
        Vec u = nrm(n);
        const Tex* tex = nullptr;
        for (auto& [face, dir] : face_directions)
            if (dot(dir, u) > .99) {
                tex = &skin.pick(face);
                break;
            }
        if (!tex) tex = u.z > .3 ? &skin.pick(Face::PosZ) : u.z < -.3 ? &skin.pick(Face::NegZ) : &skin.pick_slanted();
        out.push_back(map_face(vs, n, *tex));
    }
    return out;
}

std::vector<Point2> octagon(double r, double c) {
    return {{r, -r + c}, {r, r - c}, {r - c, r}, {-r + c, r}, {-r, r - c}, {-r, -r + c}, {-r + c, -r}, {r - c, -r}};
}

Extent rotz(const Extent& b) { return {-b[3], -b[4], b[2], -b[0], -b[1], b[5]}; }
Extent mirx(const Extent& b) { return {-b[3], b[1], b[2], -b[0], b[4], b[5]}; }
std::vector<Extent> both(Extent (*f)(const Extent&), const Extent& b) { return {b, f(b)}; }

Stairs stairs(double x, double y, double z, int dx, int dy, double w, const Skin& skin, int n, double rise, double run) {
    Stairs s;
    for (int i = 0; i < n; i++) {
        double a = i * run, b = (i + 1) * run;
        if (dx) s.steps.push_back(box({x + dx * a, y, z, x + dx * b, y + w, z + rise * (i + 1)}, skin));
        else s.steps.push_back(box({x, y + dy * a, z, x + w, y + dy * b, z + rise * (i + 1)}, skin));
    }
    double L = n * run, H = n * rise;
    int d = dx ? dx : dy;
    double o = dx ? x : y;
    std::vector<Point2> profile = {{o - d * run, z}, {o + d * (L - run), z + H}, {o + d * L, z + H}, {o + d * L, z}};
    s.clip = prism(profile, dx ? 'y' : 'x', dx ? y : x, (dx ? y : x) + w, "CLIP");
    return s;
}
