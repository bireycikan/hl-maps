#include <algorithm>
#include <cmath>
#include "map_program.h"

static const Vec sun_dir = nrm({-.949, -.202, .242});

static Vec blend(Vec a, Vec b, double k) {
    k = std::clamp(k, 0.0, 1.0);
    return a * (1 - k) + b * k;
}

Vec sky_shade(Vec d) {
    double toward_sun = .5 + .5 * dot(nrm({d.x, d.y, 1e-6}), nrm({sun_dir.x, sun_dir.y, 0}));
    if (d.z < 0) return blend(blend({70, 60, 104}, {196, 110, 92}, toward_sun * toward_sun), {26, 50, 74}, -d.z * 4);
    Vec horizon = blend({132, 104, 158}, {255, 158, 96}, toward_sun * toward_sun);
    Vec c = blend(horizon, {66, 48, 112}, std::pow(d.z, .6) * 1.2);
    double angle = std::acos(std::min(1.0, dot(d, sun_dir)));
    return c + Vec{255, 210, 140} * (.8 * std::exp(-angle * 9)) + Vec{255, 244, 210} * (angle < .045 ? 1 : 0);
}
