#include <algorithm>
#include <cmath>
#include "map_program.h"
#include "noise.h"

static const Vec moon_center = nrm({-.16, .93, .30}), sun_dir = nrm({.45, -.35, .82});

static Vec add_stars(Vec d, double band, Vec c) {
    for (int L = 0; L < 3; L++) {
        double s = L == 0 ? 38 : L == 1 ? 70 : 120;
        Vec p = d * s;
        int X = std::floor(p.x), Y = std::floor(p.y), Z = std::floor(p.z);
        for (int i = -1; i < 2; i++)
            for (int j = -1; j < 2; j++)
                for (int k = -1; k < 2; k++) {
                    int a = X + i, bb = Y + j, e = Z + k;
                    if (lattice(a + L * 997, bb, e) > (.016 + .03 * band)) continue;
                    Vec q = nrm(Vec{a + lattice(a, bb + 51, e), bb + lattice(a, bb, e + 77), e + lattice(a + 13, bb, e)});
                    double ang = std::acos(std::min(1.0, dot(q, d)));
                    double m = lattice(a + 5, bb + 6, e + 7);
                    double sz = (L == 0 ? .0048 : .0034);
                    double I = std::exp(-ang * ang / (sz * sz) * 1.6) * (L == 0 ? 330 : L == 1 ? 190 : 120) * (.35 + m * m);
                    double t = lattice(a + 9, bb, e);
                    c = c + Vec{I * (t > .6 ? 1 : .8), I * .92, I * (t < .45 ? 1.1 : .78)};
                }
    }
    return c;
}

static double moon_cut(double X, double Y) {
    return X * .72 + Y * .69 - .50 + (value_noise({X * 5, Y * 5, 2}) - .5) * .34;
}

static void moon_body(Vec& c, double mx, double my, double cx, double cy, double r, double ph, bool main) {
    double X = (mx - cx) / r, Y = (my - cy) / r, rr = X * X + Y * Y;
    if (rr >= 1) return;
    if (main && moon_cut(X, Y) > 0) return;
    double Z = std::sqrt(1 - rr);
    Vec n = nrm(Vec{X, Y, Z});
    Vec light = nrm({.80, .42, .30});
    double l = std::max(0.0, dot(n, light));
    Vec sp = n * 3.1 + Vec{ph, ph, ph};
    double t = fbm(sp, 6), cr = fbm(sp * 2.7, 4);
    double alb = 70 + 150 * t - (cr > .55 ? 36 : 0);
    double glow = 0;
    if (main) glow = std::exp(moon_cut(X, Y) * 16);
    double k = std::pow(l, .8) * 1.15 + .035;
    double e = std::min(1.0, (1 - rr) * r * 60);
    Vec o{alb * k * .94 + glow * 255, alb * k * .97 + glow * 110, alb * k * 1.05 + glow * 36};
    c = c * (1 - e) + o * e;
}

static Vec add_moon(Vec d, Vec c) {
    Vec u = nrm(cross(moon_center, Vec{0, 0, 1})), v = cross(u, moon_center);
    double R = .40;
    double mx = dot(d, u) / dot(d, moon_center), my = dot(d, v) / dot(d, moon_center);
    if (dot(d, moon_center) <= .5) return c;
    moon_body(c, mx, my, 0, 0, R, 3, true);
    for (int i = 0; i < 46; i++) {
        double a = .765 + (lattice(i, 1, 1) - .5) * 1.9, dd = R * (.62 + lattice(i, 2, 2) * 1.15);
        moon_body(c, mx, my, std::cos(a) * dd, std::sin(a) * dd, R * (.012 + .085 * std::pow(lattice(i, 3, 3), 3)), i * 3.1, false);
    }
    double rr = std::sqrt(mx * mx + my * my) / R;
    if (rr > 1) c = c + Vec{60, 84, 120} * (.35 * std::exp(-(rr - 1) * 9) * std::max(0.0, .5 + .5 * (mx * .8 + my * .5) / R));
    return c;
}

Vec sky_shade(Vec d) {
    Vec c{2, 3, 7};
    Vec ax = nrm({.35, .25, .9});
    double b = dot(d, ax), w = fbm(d * 3 + Vec{5, 5, 5}, 5);
    double off = (b + (w - .5) * .55) / .23;
    double band = std::exp(-off * off);
    double f = fbm(d * 6 + Vec{11, 3, 7}, 6), g = fbm(d * 4 + Vec{2, 8, 1}, 5);
    c = c + Vec{34, 24, 78} * (band * f * 1.3) + Vec{14, 58, 84} * (band * (g * g) * 2.1);
    c = c + Vec{80, 30, 66} * (band * std::max(0.0, fbm(d * 5 + Vec{31, 8, 1}, 5) - .42) * 1.7);
    c = add_stars(d, band, c);
    double sa = std::acos(std::min(1.0, dot(d, sun_dir)));
    c = c + Vec{255, 244, 226} * (sa < .035 ? 1.4 : 0) + Vec{190, 180, 200} * (.9 * std::exp(-sa * 13)) +
        Vec{70, 74, 110} * (.8 * std::exp(-sa * 3.6));
    return add_moon(d, c);
}
