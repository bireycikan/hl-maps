#include "mapfile.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include "report.h"

std::string Entity::get(const std::string& key) const {
    auto it = kv.find(key);
    return it == kv.end() ? std::string() : it->second;
}

Vec Entity::origin() const {
    Vec o;
    std::sscanf(get("origin").c_str(), "%lf %lf %lf", &o.x, &o.y, &o.z);
    return o;
}

std::string texture_file_name(const std::string& name) {
    std::string r;
    for (char c : name) {
        if (c == '~') r += "T_";
        else if (c == '+') r += "P_";
        else if (c == '{') r += "M_";
        else r += c;
    }
    return r;
}

static const Image* load_texture(MapData& map, const std::string& dir, const std::string& name) {
    auto it = map.textures.find(name);
    if (it != map.textures.end()) return &it->second;
    Image im;
    if (!read_ppm(dir + "/" + texture_file_name(name) + ".ppm", im)) {
        report_error("missing texture " + name);
        return &(map.textures[name] = Image());
    }
    return &(map.textures[name] = im);
}

static void parse(const std::string& path, const std::string& texture_dir, MapData& map) {
    std::ifstream f(path);
    std::string l;
    int depth = 0;
    while (std::getline(f, l)) {
        if (l == "{") {
            depth++;
            if (depth == 1) map.ents.push_back({});
            else {
                map.brushes.push_back({});
                map.brushes.back().ent = map.ents.size() - 1;
                map.ents.back().brushes.push_back(map.brushes.size() - 1);
            }
        } else if (l == "}") {
            depth--;
        } else if (depth == 1) {
            size_t a = l.find('"', 1), b = l.find('"', a + 1), c = l.rfind('"');
            std::string k = l.substr(1, a - 1), v = l.substr(b + 1, c - b - 1);
            if (map.ents.back().kv.count(k)) report_error("duplicate key " + k);
            map.ents.back().kv[k] = v;
        } else {
            Vec q[3];
            Side s;
            char tx[64];
            double rotation;
            int n = std::sscanf(l.c_str(),
                "( %lf %lf %lf ) ( %lf %lf %lf ) ( %lf %lf %lf ) %63s [ %lf %lf %lf %lf ] [ %lf %lf %lf %lf ] %lf %lf %lf",
                &q[0].x, &q[0].y, &q[0].z, &q[1].x, &q[1].y, &q[1].z, &q[2].x, &q[2].y, &q[2].z, tx,
                &s.u.x, &s.u.y, &s.u.z, &s.ou, &s.v.x, &s.v.y, &s.v.z, &s.ov, &rotation, &s.su, &s.sv);
            if (n != 21) {
                report_error("bad face line: " + l);
                continue;
            }
            s.n = nrm(cross(q[0] - q[1], q[2] - q[1]));
            s.d = dot(s.n, q[1]);
            s.tex = tx;
            s.img = load_texture(map, texture_dir, tx);
            if (std::fabs(dot(nrm(cross(s.u, s.v)), s.n)) < .5) report_error("texture axis perpendicular to face " + l);
            map.brushes.back().sides.push_back(s);
        }
    }
}

static void finish_brushes(MapData& map) {
    for (size_t i = 0; i < map.brushes.size(); i++) {
        Brush& b = map.brushes[i];
        auto& S = b.sides;
        for (size_t x = 0; x < S.size(); x++)
            for (size_t y = x + 1; y < S.size(); y++)
                for (size_t z = y + 1; z < S.size(); z++) {
                    Vec a = S[x].n, c = S[y].n, e = S[z].n;
                    double D = dot(a, cross(c, e));
                    if (std::fabs(D) < 1e-6) continue;
                    Vec p = (cross(c, e) * S[x].d + cross(e, a) * S[y].d + cross(a, c) * S[z].d) * (1 / D);
                    bool inside = true;
                    for (auto& s : S)
                        if (dot(s.n, p) > s.d + .05) inside = false;
                    if (inside) b.verts.push_back(p);
                }
        if (b.verts.size() < 4) {
            report_error("degenerate brush " + std::to_string(i) + " in " + map.ents[b.ent].cls() + " " + S[0].tex);
            continue;
        }
        b.lo = b.hi = b.verts[0];
        for (Vec p : b.verts)
            for (int k = 0; k < 3; k++) {
                b.lo[k] = std::min(b.lo[k], p[k]);
                b.hi[k] = std::max(b.hi[k], p[k]);
            }
        for (auto& s : S) {
            int corners = 0;
            for (Vec p : b.verts)
                if (std::fabs(dot(s.n, p) - s.d) < .05) corners++;
            if (corners < 3) report_error("face without area " + s.tex);
        }
        for (int k = 0; k < 3; k++)
            if (b.hi[k] > 4000 || b.lo[k] < -4000) report_error("brush out of world");
        for (auto& s : S) {
            if (s.tex == "sky") b.sky = true;
            if (s.tex == "CLIP") b.clip = true;
            if (s.tex == "AAATRIGGER") b.trigger = true;
        }
    }
}

void read_map(const std::string& path, const std::string& texture_dir, MapData& map) {
    parse(path, texture_dir, map);
    finish_brushes(map);
}
