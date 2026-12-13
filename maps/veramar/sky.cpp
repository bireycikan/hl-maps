#include <algorithm>
#include <cmath>
#include "map_program.h"
#include "noise.h"

static const Vec sun_dir = nrm({-.949, -.202, .242});

static Vec blend(Vec a, Vec b, double k) {
    k = std::clamp(k, 0.0, 1.0);
    return a * (1 - k) + b * k;
}

static Vec add_stars(Vec d, Vec c) {
    Vec p = d * 60;
    Vec cell{std::floor(p.x), std::floor(p.y), std::floor(p.z)};
    if (lattice(cell.x, cell.y, cell.z) > .05) return c;
    double gap = len(p - cell - Vec{.5, .5, .5});
    return c + Vec{220, 214, 255} * (std::exp(-gap * gap * 40) * std::clamp((d.z - .35) * 2, 0.0, 1.0));
}

static Vec sea(Vec d, double toward_sun) {
    Vec c = blend(blend({74, 62, 112}, {226, 124, 96}, toward_sun * toward_sun), {20, 52, 78}, -d.z * 5);
    double ripple = value_noise({d.x / -d.z * 2.5, d.y / -d.z * 2.5, 1});
    double path = std::exp(-std::pow(std::hypot(d.x / std::hypot(d.x, d.y) + .978, d.y / std::hypot(d.x, d.y) + .208) * 7, 2));
    c = c + Vec{255, 170, 110} * (path * .6 * std::max(0.0, ripple - .35) * std::exp(d.z * 5));
    return c * (.92 + .16 * ripple);
}

static bool coast(Vec d, double& height) {
    double angle = std::atan2(d.x, -d.y);
    if (std::fabs(angle) > 1.15) return false;
    double fade = 1 - std::pow(std::fabs(angle) / 1.15, 4);
    height = fade * (.012 + .05 * fbm({angle * 3 + 7, 2, 5}, 4));
    return d.z >= 0 && d.z < height;
}

static Vec clouds(Vec d, double toward_sun, double near_sun, Vec c) {
    Vec p{d.x / (d.z + .16), d.y / (d.z + .16), 0};
    double cover = fbm({p.x * .8 + 3, p.y * 2.4 + 9, 4}, 6), wisps = fbm({p.x * 2 + 11, p.y * 6 + 2, 8}, 4);
    double k = std::clamp((cover + (wisps - .5) * .3 - .5) * 5, 0.0, 1.0) * std::clamp(d.z * 9, 0.0, 1.0);
    Vec lit = blend({150, 92, 150}, {255, 142, 104}, toward_sun * toward_sun) + Vec{90, 70, 30} * near_sun;
    Vec shade = blend({74, 52, 112}, {168, 84, 112}, toward_sun);
    return blend(c, blend(shade, lit, 1.5 - cover * 1.4), k * .8);
}

Vec sky_shade(Vec d) {
    double toward_sun = .5 + .5 * dot(nrm({d.x, d.y, 1e-6}), nrm({sun_dir.x, sun_dir.y, 0}));
    if (d.z < -.002) return sea(d, toward_sun);
    double coast_height = 0;
    if (coast(d, coast_height)) {
        Vec land = blend({52, 40, 78}, {120, 70, 92}, toward_sun * (1 - d.z / .08));
        double angle = std::atan2(d.x, -d.y);
        bool lamp = d.z < .02 && lattice(std::floor(angle * 260), std::floor(d.z * 300), 3) < .07;
        return lamp ? Vec{255, 206, 130} : land;
    }
    double up = std::max(d.z, 0.0);
    Vec horizon = blend({142, 100, 158}, {255, 160, 92}, toward_sun * toward_sun);
    Vec c = blend(horizon, {196, 88, 130}, up * 2.6 * toward_sun);
    c = blend(c, {58, 42, 108}, std::pow(up, .7) * 1.25);
    double angle = std::acos(std::min(1.0, dot(d, sun_dir)));
    double near_sun = std::exp(-angle * 5);
    c = add_stars(d, c);
    c = c + Vec{255, 200, 130} * (.75 * std::exp(-angle * 8));
    c = clouds(d, toward_sun, near_sun, c);
    return c + Vec{255, 240, 200} * (angle < .05 ? .9 : .5 * std::exp(-(angle - .05) * 60));
}
