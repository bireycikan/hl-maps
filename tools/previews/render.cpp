#include "render.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <thread>

static double next_random(unsigned& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s / 4294967296.;
}

static Vec outdoor_light(const std::string& value) {
    double r = 0, g = 0, b = 0, i = 0;
    std::sscanf(value.c_str(), "%lf %lf %lf %lf", &r, &g, &b, &i);
    return Vec{r, g, b} * (i / 255 / 130);
}

static bool translucent_entity(const Entity& e) {
    std::string c = e.cls();
    return c == "func_wall_toggle" || c == "func_illusionary" || (c == "func_wall" && e.get("rendermode") == "2");
}

Renderer::Renderer(const MapData& map, const Skybox& sky, const std::set<std::string>& glowing) : map(map), sky(sky), glowing(glowing) {
    pass.assign(map.brushes.size(), 0);
    std::vector<int> ix;
    for (size_t i = 0; i < map.brushes.size(); i++) {
        const Brush& b = map.brushes[i];
        if (b.trigger || b.clip) continue;
        pass[i] = translucent_entity(map.ents[b.ent]) ? 2 : 1;
        ix.push_back(i);
    }
    build(ix);
    for (auto& e : map.ents) {
        if (e.cls() == "light") {
            double r, g, b, i;
            std::sscanf(e.get("_light").c_str(), "%lf %lf %lf %lf", &r, &g, &b, &i);
            lights.push_back({e.origin(), Vec{r * r, g * g, b * b} * (1 / 65025.), i, e.has("targetname")});
        }
        if (e.cls() == "light_environment") {
            double pitch = 0, yaw = 0, unused = 0;
            std::sscanf(e.get("angles").c_str(), "%lf %lf %lf", &unused, &yaw, &unused);
            pitch = -std::atof(e.get("pitch").c_str());
            double y = yaw * std::numbers::pi / 180, p = pitch * std::numbers::pi / 180;
            sun_dir = Vec{-std::cos(y) * std::cos(p), -std::sin(y) * std::cos(p), std::sin(p)};
            sun_color = outdoor_light(e.get("_light"));
            sky_color = outdoor_light(e.get("_diffuse_light"));
        }
    }
}

int Renderer::build(std::vector<int> ix) {
    Node n;
    n.lo = {1e9, 1e9, 1e9};
    n.hi = {-1e9, -1e9, -1e9};
    for (int i : ix)
        for (int k = 0; k < 3; k++) {
            n.lo[k] = std::min(n.lo[k], map.brushes[i].lo[k]);
            n.hi[k] = std::max(n.hi[k], map.brushes[i].hi[k]);
        }
    int id = nodes.size();
    nodes.push_back(n);
    if (ix.size() <= 3) {
        nodes[id].brushes = ix;
        return id;
    }
    int ax = 0;
    Vec d = n.hi - n.lo;
    if (d.y > d[ax]) ax = 1;
    if (d.z > d[ax]) ax = 2;
    std::sort(ix.begin(), ix.end(), [&](int a, int b) {
        return map.brushes[a].lo[ax] + map.brushes[a].hi[ax] < map.brushes[b].lo[ax] + map.brushes[b].hi[ax];
    });
    int m = ix.size() / 2;
    int l = build(std::vector<int>(ix.begin(), ix.begin() + m)), r = build(std::vector<int>(ix.begin() + m, ix.end()));
    nodes[id].left = l;
    nodes[id].right = r;
    return id;
}

void Renderer::cast(Vec o, Vec d, Hit& h, bool translucent, double tmin) const {
    Vec inv{1 / d.x, 1 / d.y, 1 / d.z};
    int stack[64], n = 0;
    stack[n++] = 0;
    while (n) {
        const Node& q = nodes[stack[--n]];
        double a = tmin, b = h.t;
        for (int k = 0; k < 3; k++) {
            double t1 = (q.lo[k] - .01 - o[k]) * inv[k], t2 = (q.hi[k] + .01 - o[k]) * inv[k];
            if (t1 > t2) std::swap(t1, t2);
            a = std::max(a, t1);
            b = std::min(b, t2);
        }
        if (a > b) continue;
        if (q.left >= 0) {
            stack[n++] = q.left;
            stack[n++] = q.right;
            continue;
        }
        for (int i : q.brushes) {
            if ((pass[i] == 2) != translucent) continue;
            double in = -1e18, out = 1e18;
            int si = -1;
            bool miss = false;
            auto& S = map.brushes[i].sides;
            for (size_t j = 0; j < S.size(); j++) {
                double dn = dot(S[j].n, d), ds = S[j].d - dot(S[j].n, o);
                if (std::fabs(dn) < 1e-12) {
                    if (ds < 0) {
                        miss = true;
                        break;
                    }
                    continue;
                }
                double t = ds / dn;
                if (dn < 0) {
                    if (t > in) {
                        in = t;
                        si = j;
                    }
                } else out = std::min(out, t);
            }
            if (miss || in > out || in <= tmin || in >= h.t || si < 0) continue;
            if (S[si].tex == "NULL" && (translucent || map.ents[map.brushes[i].ent].cls() == "func_wall")) continue;
            if (S[si].tex[0] == '{') {
                Vec p = o + d * in;
                int u = (int)std::floor(dot(p, S[si].u) / S[si].su + S[si].ou), v = (int)std::floor(dot(p, S[si].v) / S[si].sv + S[si].ov);
                const Image* m = S[si].img;
                u = ((u % m->w) + m->w) % m->w;
                v = ((v % m->h) + m->h) % m->h;
                const unsigned char* c = &m->rgb[(v * m->w + u) * 3];
                if (c[2] > 240 && c[0] < 10) continue;
            }
            h.t = in;
            h.brush = i;
            h.side = si;
        }
    }
}

Vec Renderer::texel(const Side& s, Vec p) const {
    double u = dot(p, s.u) / s.su + s.ou, v = dot(p, s.v) / s.sv + s.ov;
    const Image* m = s.img;
    if (!m->w) return {1, 0, 1};
    u -= .5;
    v -= .5;
    int x = std::floor(u), y = std::floor(v);
    double fx = u - x, fy = v - y;
    Vec r;
    for (int k = 0; k < 4; k++) {
        int X = (((x + (k & 1)) % m->w) + m->w) % m->w, Y = (((y + (k >> 1)) % m->h) + m->h) % m->h;
        const unsigned char* c = &m->rgb[(Y * m->w + X) * 3];
        double w = (k & 1 ? fx : 1 - fx) * (k >> 1 ? fy : 1 - fy);
        r = r + Vec{(double)c[0], (double)c[1], (double)c[2]} * (w / 255);
    }
    return r;
}

bool Renderer::occluded(Vec p, Vec q) const {
    Vec d = q - p;
    double l = len(d);
    Hit h;
    h.t = l - .5;
    cast(p, d * (1 / l), h, false, .1);
    return h.brush >= 0 && !map.brushes[h.brush].sky;
}

Vec Renderer::direct(Vec p, Vec n) const {
    Vec r;
    if (dot(n, sun_dir) > 0) {
        Hit h;
        cast(p, sun_dir, h, false, .1);
        if (h.brush < 0 || map.brushes[h.brush].sky) r = r + sun_color * dot(n, sun_dir);
    }
    for (auto& l : lights) {
        if (l.alarm && !breach) continue;
        Vec d = l.pos - p;
        double q = dot(d, d), k = std::sqrt(q);
        double c = dot(n, d) / k;
        if (c <= 0) continue;
        double I = l.intensity * c / q * 28;
        if (I < .004) continue;
        if (occluded(p, l.pos)) continue;
        r = r + l.color * I;
    }
    return r;
}

Vec Renderer::skylight(Vec p, Vec n, unsigned& seed) const {
    const int rays = 16;
    int open = 0;
    for (int i = 0; i < rays; i++) {
        double z = 1 - 2 * (i + next_random(seed)) / rays, a = 2 * std::numbers::pi * next_random(seed), r = std::sqrt(1 - z * z);
        Vec d = nrm(n * 1.001 + Vec{r * std::cos(a), r * std::sin(a), z});
        Hit h;
        cast(p, d, h, false, .1);
        open += h.brush < 0 || map.brushes[h.brush].sky;
    }
    return sky_color * ((double)open / rays);
}

Vec Renderer::lit(const Side& s, Vec p, unsigned& seed) const {
    Vec t = texel(s, p);
    if (emissive(s.tex)) return t * 1.05;
    Vec l = direct(p, s.n) + skylight(p, s.n, seed) + Vec{.012, .014, .02};
    Vec x = mul(mul(t, t), l) * 2.6;
    return {std::sqrt(std::min(1., x.x)), std::sqrt(std::min(1., x.y)), std::sqrt(std::min(1., x.z))};
}

Vec Renderer::shade(Vec o, Vec d, unsigned& seed) const {
    Hit h;
    cast(o, d, h, false, .01);
    Vec c;
    if (h.brush < 0 || map.brushes[h.brush].sky || map.brushes[h.brush].sides[h.side].tex == "sky") c = sky.sample(d);
    else {
        const Side& s = map.brushes[h.brush].sides[h.side];
        c = lit(s, o + d * h.t + s.n * .2, seed);
    }
    double tmin = .01;
    std::vector<Hit> layers;
    while (true) {
        Hit q;
        q.t = h.t;
        cast(o, d, q, true, tmin);
        if (q.brush < 0) break;
        layers.push_back(q);
        tmin = q.t + .5;
    }
    for (auto q = layers.rbegin(); q != layers.rend(); ++q) {
        const Side& s = map.brushes[q->brush].sides[q->side];
        const Entity& e = map.ents[map.brushes[q->brush].ent];
        bool shown = e.cls() != "func_wall_toggle" || ((e.get("spawnflags") == "1") == breach);
        if (!shown) continue;
        Vec p = o + d * q->t;
        if (std::atoi(e.get("rendermode").c_str()) == 0) {
            c = lit(s, p + s.n * .2, seed);
            continue;
        }
        Vec t = texel(s, p);
        double a = std::atof(e.get("renderamt").c_str()) / 255;
        c = e.get("rendermode") == "5" ? c + t * a : c * (1 - a) + t * a;
    }
    return c;
}

void Renderer::render(const std::string& path, const Camera& cam, int W, int HH) {
    breach = cam.breach;
    Vec f = nrm(cam.target - cam.eye), r = nrm(cross(f, {0, 0, 1})), u = cross(r, f);
    double k = std::tan(cam.fov * std::numbers::pi / 360);
    Image im;
    im.w = W;
    im.h = HH;
    im.rgb.resize(W * HH * 3);
    std::atomic<int> row{0};
    std::vector<std::thread> workers;
    for (unsigned t = 0; t < std::thread::hardware_concurrency(); t++)
        workers.emplace_back([&] {
            int y;
            while ((y = row++) < HH)
                for (int x = 0; x < W; x++) {
                    unsigned s = (y * 7919 + x * 104729 + 1) | 1;
                    double X = ((x + next_random(s)) / W * 2 - 1) * k, Y = (1 - (y + next_random(s)) / HH * 2) * k * HH / W;
                    Vec q = shade(cam.eye, nrm(f + r * X + u * Y), s);
                    Vec c = Vec{} + Vec{std::min(q.x, 1.), std::min(q.y, 1.), std::min(q.z, 1.)};
                    c = c * 255.;
                    for (int i = 0; i < 3; i++) im.rgb[(y * W + x) * 3 + i] = (unsigned char)std::clamp(c[i], 0., 255.);
                }
        });
    for (auto& t : workers) t.join();
    write_ppm(path, im);
}
