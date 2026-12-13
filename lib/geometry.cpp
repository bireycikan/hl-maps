#include "geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

const std::array<std::pair<const char*, Vec>, 6> directions = {{
    {"+x", {1, 0, 0}}, {"-x", {-1, 0, 0}}, {"+y", {0, 1, 0}}, {"-y", {0, -1, 0}}, {"+z", {0, 0, 1}}, {"-z", {0, 0, -1}}}};

static std::map<std::string, std::pair<int, int>> texture_sizes;

void set_texture_sizes(const std::map<std::string, std::pair<int, int>>& sizes) { texture_sizes = sizes; }

const Tex& Skin::pick(const std::string& dir) const {
    if (auto it = faces.find(dir); it != faces.end()) return it->second;
    if (auto it = faces.find(dir[1] != 'z' ? "side" : "*"); it != faces.end()) return it->second;
    if (auto it = faces.find("*"); it != faces.end()) return it->second;
    throw std::runtime_error("no texture for face " + dir);
}

Skin Skin::with(const std::string& dir, Tex t) const {
    Skin s = *this;
    s.faces.insert_or_assign(dir, std::move(t));
    return s;
}

static std::string number(double x) {
    if (x == std::trunc(x)) return std::to_string((long long)x);
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", x);
    std::string s = buf;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

static double floor_mod(double a, double m) {
    double r = std::fmod(a, m);
    if (r != 0 && ((m < 0) != (r < 0))) r += m;
    return r;
}

std::string face_line(const std::vector<Vec>& verts, Vec n, const Tex& tex) {
    Vec a = verts[0], b = verts[1], c = verts[2];
    if (dot(cross(a - b, c - b), n) < 0) std::swap(a, c);
    n = nrm(n);
    Vec u, v;
    if (std::fabs(n.z) > .75) {
        u = {1, 0, 0};
        v = {0, -1, 0};
    } else {
        u = nrm(cross(Vec{} - n, {0, 0, 1}));
        v = {0, 0, -1};
    }
    double su = 1, sv = 1, ou = 0, ov = 0;
    auto size = texture_sizes.find(tex.name);
    if (tex.name != "NULL" && size != texture_sizes.end()) {
        if (tex.fit) {
            auto [w, h] = size->second;
            double umin = 1e18, umax = -1e18, vmin = 1e18, vmax = -1e18;
            for (Vec p : verts) {
                umin = std::min(umin, dot(p, u));
                umax = std::max(umax, dot(p, u));
                vmin = std::min(vmin, dot(p, v));
                vmax = std::max(vmax, dot(p, v));
            }
            su = (umax - umin) / w;
            sv = (vmax - vmin) / h;
            ou = -umin / su;
            ov = -vmin / sv;
        } else {
            su = sv = tex.scale;
            ov = std::fabs(n.z) <= .75 ? tex.top / sv : 0;
            ov = floor_mod(ov, size->second.second);
        }
    }
    std::string line;
    for (Vec p : {a, b, c}) line += "( " + number(p.x) + " " + number(p.y) + " " + number(p.z) + " ) ";
    line += tex.name + " [ " + number(u.x) + " " + number(u.y) + " " + number(u.z) + " " + number(ou) + " ] [ " + number(v.x) + " " +
            number(v.y) + " " + number(v.z) + " " + number(ov) + " ] 0 " + number(su) + " " + number(sv);
    return line;
}

Brush box(const Extent& e, const Skin& skin) {
    double X[2] = {std::min(e[0], e[3]), std::max(e[0], e[3])};
    double Y[2] = {std::min(e[1], e[4]), std::max(e[1], e[4])};
    double Z[2] = {std::min(e[2], e[5]), std::max(e[2], e[5])};
    if (!(X[1] > X[0] && Y[1] > Y[0] && Z[1] > Z[0])) throw std::runtime_error("empty box");
    Brush out;
    for (auto& [d, n] : directions) {
        int ax = d[1] - 'x';
        int s = d[0] == '+';
        std::vector<Vec> vs;
        for (auto [i, j] : {std::pair{0, 0}, {1, 0}, {1, 1}, {0, 1}}) {
            int r[3];
            int k = 0;
            for (int q = 0; q < 3; q++) r[q] = q == ax ? s : (k++ == 0 ? i : j);
            vs.push_back({X[r[0]], Y[r[1]], Z[r[2]]});
        }
        out.push_back(face_line(vs, n, skin.pick(d)));
    }
    return out;
}

static Vec lift(Point2 p, int ax, double a) {
    double r[3];
    int k = 0;
    for (int q = 0; q < 3; q++) r[q] = q == ax ? a : p[k++];
    return {r[0], r[1], r[2]};
}

Brush prism(const std::vector<Point2>& pts, char axis, double a0, double a1, const Skin& skin) {
    int ax = axis - 'x';
    Point2 center{0, 0};
    for (auto& p : pts) {
        center[0] += p[0];
        center[1] += p[1];
    }
    center = {center[0] / pts.size(), center[1] / pts.size()};
    Vec C = lift(center, ax, (a0 + a1) / 2);
    Brush out;
    for (auto [a, s] : {std::pair{a0, -1}, {a1, 1}}) {
        Vec n;
        n[ax] = s;
        std::vector<Vec> cap;
        for (auto& p : pts) cap.push_back(lift(p, ax, a));
        out.push_back(face_line(cap, n, skin.pick(std::string(s > 0 ? "+" : "-") + axis)));
    }
    for (size_t i = 0; i < pts.size(); i++) {
        const Point2& p = pts[i];
        const Point2& q = pts[(i + 1) % pts.size()];
        std::vector<Vec> vs = {lift(p, ax, a0), lift(q, ax, a0), lift(q, ax, a1), lift(p, ax, a1)};
        Vec n = cross(vs[1] - vs[0], vs[3] - vs[0]);
        if (dot(n, vs[0] - C) < 0) n = n * -1;
        Vec u = nrm(n);
        std::string d = u.z > .3 ? "+z" : u.z < -.3 ? "-z" : "side";
        for (auto& [name, dir] : directions)
            if (dot(dir, u) > .99) {
                d = name;
                break;
            }
        out.push_back(face_line(vs, n, skin.pick(d)));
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
