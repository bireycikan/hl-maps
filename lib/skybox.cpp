#include "skybox.h"
#include <algorithm>

const SkyFace sky_faces[6] = {
    {"rt", {1, 0, 0}, {0, -1, 0}, {0, 0, 1}}, {"lf", {-1, 0, 0}, {0, 1, 0}, {0, 0, 1}},
    {"bk", {0, 1, 0}, {1, 0, 0}, {0, 0, 1}},  {"ft", {0, -1, 0}, {-1, 0, 0}, {0, 0, 1}},
    {"up", {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}}, {"dn", {0, 0, -1}, {0, -1, 0}, {1, 0, 0}}};

void write_skybox(const std::string& prefix, Vec (*shade)(Vec direction)) {
    const int S = 256, SS = 3;
    for (auto& f : sky_faces) {
        Image im;
        im.w = im.h = S;
        im.rgb.resize(S * S * 3);
        for (int y = S - 1; y >= 0; y--)
            for (int x = 0; x < S; x++) {
                Vec c{0, 0, 0};
                for (int i = 0; i < SS * SS; i++) {
                    double X = (x + (i % SS + .5) / SS) / S * 2 - 1, Y = 1 - (y + (i / SS + .5) / SS) / S * 2;
                    Vec q = shade(nrm(f.forward + f.right * X + f.up * Y));
                    c = c + Vec{std::min(q.x, 255.), std::min(q.y, 255.), std::min(q.z, 255.)};
                }
                c = c * (1. / (SS * SS));
                for (int k = 0; k < 3; k++) im.rgb[(y * S + x) * 3 + k] = (unsigned char)std::clamp(c[k], 0., 255.);
            }
        write_tga(prefix + f.suffix + ".tga", im);
    }
}

bool Skybox::load(const std::string& prefix) {
    for (int i = 0; i < 6; i++)
        if (!read_tga(prefix + sky_faces[i].suffix + ".tga", faces[i])) return false;
    return true;
}

Vec Skybox::sample(Vec d) const {
    double ax = std::fabs(d.x), ay = std::fabs(d.y), az = std::fabs(d.z);
    int f = ax >= ay && ax >= az ? (d.x > 0 ? 0 : 1) : ay >= az ? (d.y > 0 ? 2 : 3) : (d.z > 0 ? 4 : 5);
    const SkyFace& face = sky_faces[f];
    const Image& m = faces[f];
    double k = dot(d, face.forward);
    double last = m.w - 1;
    double x = (dot(d, face.right) / k + 1) / 2 * last, y = (1 - dot(d, face.up) / k) / 2 * last;
    int X = std::clamp((int)(x + .5), 0, m.w - 1), Y = std::clamp((int)(y + .5), 0, m.h - 1);
    const unsigned char* c = &m.rgb[(Y * m.w + X) * 3];
    return Vec{(double)c[0], (double)c[1], (double)c[2]} * (1 / 255.);
}
