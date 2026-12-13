#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include "map_program.h"
#include "random.h"

static const Color coral{226, 128, 108}, mint{140, 204, 180}, cream{226, 210, 178}, gold{255, 196, 92}, pink{255, 84, 168}, cyan{70, 220, 250};
static const Color night{20, 16, 30}, glass{52, 48, 84}, chrome{170, 176, 190}, lilac{196, 150, 214};

static Color mix(Color a, Color b, double k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }

static Canvas tiled(Color base, int tile_w, int tile_h, unsigned seed) {
    Canvas t(128, 128, base);
    for (int y = 0; y < 128; y += tile_h)
        for (int x = 0; x < 128; x += tile_w) t.bevel(x, y, x + tile_w, y + tile_h, 1.15, .75);
    t.grime(seed, .08, 0);
    return t;
}

static void groove(Canvas& t, int x0, int x1, int y) {
    t.shade(x0, y, x1, y + 2, .62);
    t.shade(x0, y + 2, x1, y + 3, 1.18);
}

static Canvas plaster(Color base, Color accent, unsigned seed) {
    Canvas t(128, 128, base);
    t.rect(0, 6, 128, 14, accent);
    for (int y : {3, 14, 20, 26}) groove(t, 0, 128, y);
    t.shade(0, 0, 1, 128, .85);
    t.shade(64, 28, 65, 128, .88);
    t.grime(seed, .07, 16);
    return t;
}

static void window(Canvas& t, int x0, int y0, int x1, int y1, bool lit, Color light) {
    t.rect(x0 - 2, y0 - 2, x1 + 2, y1 + 2, {236, 228, 214});
    for (int y = y0; y < y1; y++) {
        double k = (double)(y - y0) / (y1 - y0);
        t.rect(x0, y, x1, y + 1, lit ? mix(light, light.scaled(.55), k) : mix({124, 88, 138}, glass, k));
    }
    t.rect((x0 + x1) / 2, y0, (x0 + x1) / 2 + 1, y1, {70, 62, 78});
    t.rect(x0, (y0 * 2 + y1) / 3, x1, (y0 * 2 + y1) / 3 + 1, {70, 62, 78});
    t.shade(x0 - 4, y1 + 2, x1 + 4, y1 + 4, 1.2);
    t.shade(x0 - 4, y1 + 4, x1 + 4, y1 + 6, .6);
}

static Canvas hotel(int w, int h, Color base, Color accent, int columns, unsigned seed) {
    Canvas t(w, h, base);
    Random r(seed);
    for (int i = 0; i < 4; i++) t.rect(0, 2 + i * 7, w, 5 + i * 7, accent);
    for (int y = 1; y < 30; y += 7) t.shade(0, y, w, y + 1, .7);
    const int row = 40, ground = h - 44, pilaster = std::max(10, w / 12);
    double cell = (double)w / columns;
    for (int y = 40; y + row <= ground; y += row) {
        t.rect(0, y - 4, w, y - 1, mix(base, {255, 255, 255}, .45));
        t.shade(0, y - 1, w, y + 1, .6);
        for (int c = 0; c < columns; c++) {
            int x = cell * c + cell / 2;
            if (std::abs(x - w / 2) < pilaster / 2 + 6) continue;
            double pick = r.uniform();
            window(t, x - 7, y + 7, x + 7, y + 28, pick < .45, pick < .1 ? pink : pick < .16 ? cyan : Color{255, 206, 124});
        }
    }
    int x0 = w / 2 - pilaster / 2;
    t.rect(x0, 0, x0 + pilaster, ground, accent);
    for (int x = x0 + 2; x < x0 + pilaster - 1; x += 4) t.shade(x, 0, x + 1, ground, .6);
    t.rect(0, ground, w, ground + 4, accent);
    t.shade(0, ground + 4, w, ground + 8, .5);
    t.rect(0, ground + 8, w, h - 4, mix(base, night, .55));
    for (int c = 0; c < columns; c++) {
        int x = cell * c + cell / 2;
        t.rect(x - 9, ground + 12, x + 9, h - 4, c % 2 ? Color{255, 190, 110} : glass);
        t.rect(x, ground + 12, x + 1, h - 4, night);
    }
    t.rect(0, h - 4, w, h, mix(base, night, .7));
    t.grime(seed, .06, w / 8);
    return t;
}

static Canvas neon_sign(const std::string& text, Color c, int w = 192, int h = 48, int size = 3) {
    Canvas mask(w, h), t(w, h, night);
    int width = (int)text.size() * 6 * size - size;
    mask.text((w - width) / 2, (h - 7 * size) / 2, text, {1, 1, 1}, size);
    for (int x = 4; x < w - 4; x++) mask.at(x, 4) = mask.at(x, h - 5) = {1, 1, 1};
    for (int y = 4; y < h - 4; y++) mask.at(4, y) = mask.at(w - 5, y) = {1, 1, 1};
    const int reach = 7;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            double lit = 1e9, dark = 1e9;
            for (int j = std::max(0, y - reach); j <= std::min(h - 1, y + reach); j++)
                for (int i = std::max(0, x - reach); i <= std::min(w - 1, x + reach); i++) {
                    double d = std::hypot(i - x, j - y);
                    if (mask.at(i, j).r > 0) lit = std::min(lit, d);
                    else dark = std::min(dark, d);
                }
            if (lit > 0) t.at(x, y) = mix(night, c, lit > reach ? 0 : .62 * std::exp(-(lit - 1) / 2.4));
            else t.at(x, y) = mix(c, {255, 255, 255}, dark > 1 ? .75 : .35);
        }
    return t;
}

static Canvas tube(Color c) { return Canvas(16, 16, mix(c, {255, 255, 255}, .35)); }

static Canvas fin() {
    Canvas t(48, 128, night);
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 48; x++) {
            double a = std::atan2(84.0 - y, x - 23.5), d = std::hypot(x - 23.5, y - 84);
            double ray = std::fabs(std::sin(a * 6));
            if (y < 84 && d > 20 && ray > .86) t.at(x, y) = mix(pink, gold, std::min(1.0, d / 80));
            if (y < 84 && d < 15) t.at(x, y) = mix(gold, {255, 255, 255}, .4);
        }
    for (int i = 0; i < 4; i++) t.rect(6 + i * 4, 90 + i * 8, 42 - i * 4, 94 + i * 8, mix(cyan, {255, 255, 255}, .3));
    for (int x : {1, 45}) t.rect(x, 2, x + 2, 126, mix(pink, {255, 255, 255}, .35));
    return t;
}

static Canvas pylon() {
    Canvas t(64, 128, {50, 44, 70});
    for (int x : {6, 54}) {
        t.rect(x, 0, x + 4, 128, {36, 30, 52});
        t.rect(x + 1, 0, x + 3, 128, mix(cyan, lilac, .5), .75);
    }
    for (int x = 14; x < 50; x += 6) {
        t.shade(x, 0, x + 2, 128, .6);
        t.shade(x + 2, 0, x + 3, 128, 1.3);
    }
    for (int y : {0, 64}) t.shade(0, y, 64, y + 3, 1.5);
    t.grime(94, .06, 6);
    return t;
}

static Canvas cafe() {
    Canvas t(192, 240, mix(coral, cream, .25));
    for (int i = 0; i < 3; i++) t.rect(0, 4 + i * 8, 192, 8 + i * 8, cream);
    for (int x : {24, 72, 120, 168}) window(t, x - 14, 44, x + 14, 92, x != 72, {255, 206, 124});
    t.rect(0, 104, 192, 110, cream);
    t.shade(0, 110, 192, 113, .6);
    for (int x = 0; x < 192; x += 16) t.rect(x, 134, x + 8, 158, {240, 232, 220});
    for (int x = 8; x < 192; x += 16) t.rect(x, 134, x + 8, 158, {196, 70, 78});
    t.shade(0, 152, 192, 158, .75);
    t.rect(10, 160, 182, 212, {58, 34, 30});
    for (int y = 162; y < 210; y++) t.rect(12, y, 180, y + 1, mix({255, 214, 138}, {196, 110, 60}, (y - 162) / 48.0));
    Random r(4);
    for (int x = 18; x < 174; x += 9) {
        int tall = r.between(6, 14);
        t.rect(x, 182 - tall, x + 5, 182, r.uniform() < .5 ? Color{120, 46, 40} : Color{74, 100, 88});
    }
    t.rect(12, 182, 180, 184, {84, 50, 36});
    for (int x : {66, 124}) t.rect(x, 160, x + 3, 212, {58, 34, 30});
    t.rect(0, 212, 192, 218, {240, 232, 220});
    t.shade(0, 218, 192, 240, .55);
    t.grime(41, .06, 12);
    return t;
}

static Canvas shelter() {
    Canvas t(128, 176, mix(mint, night, .15));
    for (int i = 0; i < 4; i++) t.rect(0, 2 + i * 5, 128, 4 + i * 5, cream);
    t.rect(8, 52, 120, 140, chrome);
    for (int y = 55; y < 137; y++) t.rect(11, y, 117, y + 1, mix({120, 196, 214}, {64, 74, 120}, (y - 55) / 82.0));
    for (int k = 0; k < 3; k++)
        for (int y = 55; y < 137; y++) t.rect(30 + k * 26 + (137 - y) / 3, y, 36 + k * 26 + (137 - y) / 3, y + 1, {220, 240, 250}, .25);
    t.rect(62, 52, 66, 140, chrome);
    t.rect(4, 140, 124, 148, {142, 106, 74});
    t.shade(4, 146, 124, 152, .5);
    t.shade(0, 160, 128, 176, .6);
    t.grime(42, .06, 10);
    return t;
}

static Canvas newsstand() {
    Canvas t(128, 160, cream);
    for (int x = 0; x < 128; x += 16) t.rect(x, 22, x + 8, 44, {64, 150, 160});
    t.shade(0, 40, 128, 46, .65);
    t.rect(6, 48, 122, 118, night);
    Random r(7);
    const Color covers[] = {coral, mint, gold, pink, cyan, lilac, {230, 230, 226}};
    for (int y = 52; y < 112; y += 21)
        for (int x = 10; x < 112; x += 14) {
            Color c = covers[r.below(7)];
            t.rect(x, y, x + 11, y + 17, c);
            t.rect(x + 1, y + 2, x + 10, y + 5, c.scaled(.4));
            t.rect(x + 3, y + 8, x + 8, y + 15, mix(c, {255, 255, 255}, .5));
        }
    t.rect(0, 118, 128, 126, {142, 106, 74});
    for (int y : {132, 140, 148}) groove(t, 0, 128, y);
    t.grime(43, .07, 10);
    return t;
}

static Canvas van_side() {
    Canvas t(176, 96, {150, 158, 172});
    t.rect(0, 44, 176, 58, {196, 148, 54});
    t.rect(0, 60, 176, 63, {60, 64, 78});
    t.text(22, 18, "SOL CARRIER", {44, 48, 62}, 2);
    for (int x : {1, 58, 116}) t.bevel(x, 2, x + 57, 94, 1.2, .65);
    for (int x = 6; x < 174; x += 14)
        for (int y : {6, 88}) t.shade(x, y, x + 2, y + 2, .5);
    t.rect(130, 70, 160, 78, {40, 42, 54});
    t.grime(44, .08, 10);
    return t;
}

static Canvas asphalt() {
    Canvas t(128, 128, {74, 72, 84});
    Random r(8);
    for (auto& p : t.px) p = p.scaled(.92 + .16 * r.uniform());
    for (int k = 0; k < 3; k++) {
        double x = r.below(128), y = r.below(128);
        for (int i = 0; i < 70; i++) {
            t.scale(((int)x + 128) % 128, ((int)y + 128) % 128, .66);
            x += r.uniform() * 2 - .7;
            y += r.uniform() * 2 - .9;
        }
    }
    t.grime(45, .09, 0);
    return t;
}

static Canvas lane() {
    Canvas t = asphalt();
    Canvas strip(128, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 128; x++) strip.at(x, y) = t.at(x, y);
    strip.rect(8, 5, 88, 11, {226, 190, 96}, .85);
    strip.grime(46, .12, 0);
    return strip;
}

static Canvas zebra() {
    Canvas t = asphalt();
    for (int y = 4; y < 128; y += 32) t.rect(0, y, 128, y + 16, {214, 208, 204}, .85);
    t.grime(47, .12, 0);
    return t;
}

static Canvas promenade() {
    Canvas t(128, 128, {186, 160, 150});
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++)
            if (std::sin(x * std::numbers::pi / 32) * 10 + (y % 64) > 24 && std::sin(x * std::numbers::pi / 32) * 10 + (y % 64) < 48)
                t.at(x, y) = {112, 92, 108};
    for (int i = 0; i < 128; i += 32) {
        t.shade(i, 0, i + 1, 128, .8);
        t.shade(0, i, 128, i + 1, .8);
    }
    t.grime(48, .08, 0);
    return t;
}

static void leaf_pixel(Canvas& t, int x, int y, Color c) {
    if (x < 0 || y < 0 || x >= t.w || y >= t.h) return;
    t.at(x, y) = c;
    t.transparent[y * t.w + x] = 0;
}

static void frond(Canvas& t, double x0, double y0, double x1, double y1, double sag, double width, double shade) {
    double length = std::hypot(x1 - x0, y1 - y0);
    Color green = Color{70, 128, 62}.scaled(shade), tip = Color{128, 156, 70}.scaled(shade);
    for (double s = 0; s <= 1; s += .35 / length) {
        double x = x0 + (x1 - x0) * s, y = y0 + (y1 - y0) * s + sag * (s * s - s * .6);
        double dx = x1 - x0, dy = y1 - y0 + sag * (2 * s - .6), l = std::hypot(dx, dy);
        double half = width * std::pow(std::sin(std::numbers::pi * std::min(1.0, s * .93 + .07)), .6);
        bool gap = (int)(s * length / 2.2) % 2;
        for (double k = -half; k <= half; k += .5) {
            if (gap && std::fabs(k) > half * .35) continue;
            double back = std::fabs(k) * .8;
            leaf_pixel(t, x - dy / l * k + dx / l * back, y + dx / l * k + dy / l * back,
                       std::fabs(k) < .6 ? Color{150, 160, 92}.scaled(shade) : mix(green, tip, s));
        }
    }
}

static Canvas palm_top() {
    Canvas t(128, 128, {70, 128, 62});
    t.transparent.assign(128 * 128, 1);
    for (int i = 0; i < 11; i++) {
        double a = i * 2 * std::numbers::pi / 11 + .2, r = i % 2 ? 60 : 52;
        frond(t, 64, 64, 64 + std::cos(a) * r, 64 + std::sin(a) * r, 0, 8, i % 2 ? 1 : .78);
    }
    return t;
}

static Canvas palm_side() {
    Canvas t(128, 64, {70, 128, 62});
    t.transparent.assign(128 * 64, 1);
    const struct { double x, y, sag, shade; } tips[] = {{4, 54, -34, .7},  {124, 54, -34, .7}, {20, 60, -30, .62}, {108, 60, -30, .62},
                                                        {10, 22, -44, 1}, {118, 22, -44, 1}, {36, 10, -18, .9},  {92, 10, -18, .9}};
    for (auto& p : tips) frond(t, 64, 34, p.x, p.y, p.sag, 6, p.shade);
    return t;
}

static Canvas trunk() {
    Canvas t(32, 32, {140, 112, 88});
    for (int y : {0, 11, 22}) {
        t.shade(0, y, 32, y + 2, .55);
        t.shade(0, y + 2, 32, y + 4, 1.2);
    }
    t.grime(49, .12, 0);
    return t;
}

static Canvas lit_window(bool bar) {
    Canvas t(64, 64, night);
    window(t, 5, 5, 59, 57, true, bar ? Color{255, 190, 96} : Color{255, 214, 150});
    for (int x = 6; x < 58; x += 4) t.shade(x, 5, x + 1, 57, .86);
    if (bar) t.rect(24, 24, 27, 57, {70, 40, 40});
    return t;
}

static Canvas club_wall() {
    Canvas t(64, 192, {58, 36, 78});
    for (int y = 0; y < 192; y++)
        for (int x = 0; x < 64; x++) {
            int a = (x + y) % 32, b = ((x - y) % 32 + 32) % 32;
            if (!a || !b) t.scale(x, y, .6);
            else if (a == 1 || b == 1) t.scale(x, y, 1.25);
        }
    t.rect(0, 0, 64, 10, {40, 24, 56});
    t.rect(0, 84, 64, 96, {30, 20, 44});
    t.rect(0, 176, 64, 192, {30, 20, 44});
    t.bevel(0, 84, 64, 96, 1.6, .6);
    t.grime(50, .06, 0);
    return t;
}

static Canvas checker(Color a, Color b, int size, unsigned seed) {
    Canvas t(128, 128);
    for (int y = 0; y < 128; y += size)
        for (int x = 0; x < 128; x += size) {
            t.rect(x, y, x + size, y + size, (x / size + y / size) % 2 ? a : b);
            t.bevel(x, y, x + size, y + size, 1.12, .8);
        }
    t.grime(seed, .06, 0);
    return t;
}

static Canvas brisa_wall() {
    Canvas t(64, 176, cream);
    t.rect(0, 0, 64, 8, coral);
    groove(t, 0, 64, 8);
    t.rect(0, 84, 64, 176, mint);
    for (int y = 92; y < 166; y += 16)
        for (int x = 0; x < 64; x += 16) t.bevel(x, y, x + 16, y + 16, 1.15, .78);
    t.rect(0, 84, 64, 92, coral);
    t.bevel(0, 84, 64, 92);
    t.rect(0, 166, 64, 176, {70, 60, 66});
    t.grime(51, .06, 6);
    return t;
}

static Canvas bank_wall() {
    Canvas t(128, 128, {206, 194, 180});
    Random r(9);
    for (int k = 0; k < 7; k++) {
        double x = r.below(128), y = r.below(128);
        for (int i = 0; i < 60; i++) {
            t.scale(((int)x + 128) % 128, ((int)y + 128) % 128, .88);
            x += r.uniform() * 2 - .4;
            y += r.uniform() * 2 - .8;
        }
    }
    for (int x : {0, 64}) t.bevel(x, 10, x + 64, 128, 1.1, .78);
    t.rect(0, 0, 128, 10, {176, 132, 58});
    t.bevel(0, 0, 128, 10, 1.5, .55);
    for (int x : {28, 92}) t.rect(x, 24, x + 4, 112, {176, 132, 58});
    t.grime(52, .05, 0);
    return t;
}

static Canvas wood_panel() {
    Canvas t(64, 48, {96, 58, 44});
    for (int x : {0, 32}) {
        t.bevel(x + 1, 4, x + 31, 44, 1.3, .6);
        t.bevel(x + 6, 10, x + 26, 38, .7, 1.25);
    }
    t.rect(0, 0, 64, 4, {176, 132, 58});
    t.grime(53, .08, 0);
    return t;
}

static void wander(Canvas& t, Random& r, int length, double dx, double dy, Color c, double alpha) {
    double x = r.below(t.w), y = r.below(t.h);
    for (int i = 0; i < length; i++) {
        int px = (((int)x % t.w) + t.w) % t.w, py = (((int)y % t.h) + t.h) % t.h;
        t.at(px, py) = mix(t.at(px, py), c, alpha);
        x += dx + r.uniform() * 2 - 1;
        y += dy + r.uniform() * 2 - 1;
    }
}

static Canvas water(Color deep, Color bright, unsigned seed) {
    Canvas t(128, 128, deep);
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            double u = x * 2 * std::numbers::pi / 128, v = y * 2 * std::numbers::pi / 128;
            double w = std::sin(3 * u + 2 * std::sin(2 * v)) + std::sin(4 * v + 1.6 * std::sin(3 * u + 1)) + .6 * std::sin(5 * u - 3 * v);
            double line = std::exp(-w * w * 7);
            t.at(x, y) = mix(mix(deep, bright, .18 + .08 * w), bright, line * .6);
        }
    t.grime(seed, .05, 0);
    return t;
}

static Canvas swamp() {
    Canvas t = water({54, 64, 42}, {112, 122, 70}, 60);
    Random r(61);
    for (int k = 0; k < 46; k++) {
        int x = r.below(128), y = r.below(128), size = r.between(2, 6);
        for (int j = -size; j <= size; j++)
            for (int i = -size; i <= size; i++)
                if (i * i + j * j <= size * size && !(i > 0 && std::abs(j) < i / 2))
                    t.at((x + i + 128) % 128, (y + j + 128) % 128) = mix({92, 128, 62}, {130, 150, 78}, r.uniform());
    }
    return t;
}

static Canvas concrete(unsigned seed) {
    Canvas t(128, 128, {160, 152, 150});
    Random r(seed);
    for (int k = 0; k < 5; k++) wander(t, r, 50, .4, .9, {110, 102, 104}, .5);
    for (int x : {0, 64}) t.bevel(x, 0, x + 64, 128, 1.1, .72);
    for (int x : {8, 54, 72, 118})
        for (int y : {16, 110}) t.shade(x, y, x + 3, y + 3, .6);
    t.grime(seed, .09, 14);
    return t;
}

static Canvas quay_side() {
    Canvas t(64, 96, {150, 142, 140});
    for (int y = 8; y < 96; y += 22) groove(t, 0, 64, y);
    t.rect(0, 0, 64, 7, {196, 184, 172});
    t.shade(0, 6, 64, 8, .55);
    for (int y = 62; y < 96; y++) t.rect(0, y, 64, y + 1, {58, 92, 78}, .25 + .6 * (y - 62) / 34.0);
    t.grime(62, .1, 18);
    return t;
}

static Canvas planks(Color base, int width, unsigned seed) {
    Canvas t(128, 128, base);
    Random r(seed);
    for (int x = 0; x < 128; x += width) {
        double k = .84 + .3 * r.uniform();
        t.shade(x, 0, x + width, 128, k);
        for (int i = 0; i < 3; i++) t.shade(x + 1 + r.below(width - 2), 0, x + 2 + r.below(width - 2), 128, .88);
        t.shade(x, 0, x + 1, 128, .45);
        int joint = r.below(128);
        t.shade(x, joint, x + width, joint + 1, .4);
        for (int y : {joint + 4, joint - 5})
            for (int n : {x + 3, x + width - 4}) t.scale(n, (y + 128) % 128, .45);
    }
    t.grime(seed, .1, 10);
    return t;
}

static Canvas corrugated(Color base, unsigned seed, bool rust) {
    Canvas t(128, 128, base);
    for (int x = 0; x < 128; x++) t.shade(x, 0, x + 1, 128, .84 + .26 * std::sin(x * 2 * std::numbers::pi / 8));
    for (int y : {0, 64}) t.shade(0, y, 128, y + 2, .6);
    Random r(seed);
    if (rust)
        for (int k = 0; k < 14; k++) wander(t, r, 60, 0, .9, {134, 78, 48}, .4);
    t.grime(seed, .12, 20);
    return t;
}

static Canvas bricks() {
    Canvas t(128, 128, {70, 58, 58});
    Random r(63);
    for (int y = 0; y < 128; y += 16)
        for (int x = 0; x < 128; x += 32) {
            int shift = y / 16 % 2 * 16;
            Color c = Color{126, 90, 78}.scaled(.82 + .34 * r.uniform());
            for (int j = 1; j < 15; j++)
                for (int i = 1; i < 31; i++) t.at((x + i + shift) % 128, y + j) = c.scaled(j == 1 ? 1.18 : j == 14 ? .75 : 1);
        }
    for (int k = 0; k < 4; k++) wander(t, r, 70, .1, 1, {70, 92, 66}, .45);
    t.grime(63, .1, 16);
    return t;
}

static Canvas crate_side() {
    Canvas t = planks({172, 130, 80}, 16, 64);
    Canvas c(64, 64);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) c.at(x, y) = t.at(x * 2 % 128, y);
    for (auto [x0, y0, x1, y1] : {std::array{0, 0, 64, 7}, {0, 57, 64, 64}, {0, 0, 7, 64}, {57, 0, 64, 64}}) {
        c.rect(x0, y0, x1, y1, {146, 104, 60});
        c.bevel(x0, y0, x1, y1);
    }
    c.text(17, 22, "ORO", {70, 38, 30}, 2);
    c.text(21, 42, "-23-", {70, 38, 30}, 1);
    c.grime(65, .1, 6);
    return c;
}

static Canvas shutter_steel() {
    Canvas t(128, 128, {176, 92, 70});
    for (int y = 0; y < 128; y += 8) {
        t.shade(0, y, 128, y + 2, 1.25);
        t.shade(0, y + 5, 128, y + 8, .62);
    }
    for (int x = 0; x < 128; x += 64) t.shade(x, 0, x + 3, 128, .6);
    t.grime(66, .1, 14);
    return t;
}

static Canvas kiosk() {
    Canvas t(192, 240, cream);
    for (int y = 0; y < 36; y += 12) t.rect(0, y + 4, 192, y + 8, {70, 170, 176});
    for (int x : {32, 96, 160}) {
        for (int y = 46; y < 100; y++)
            for (int i = x - 27; i < x + 27; i++) {
                double d = std::hypot(i - x, y - 73);
                if (d < 24) t.at(i, y) = d > 20 ? chrome : d < 1 || std::abs(i - x) < 1 || y == 73 ? Color{70, 62, 78} : mix({255, 212, 140}, {220, 132, 80}, (y - 50) / 46.0);
            }
    }
    t.rect(0, 108, 192, 114, coral);
    t.shade(0, 114, 192, 118, .6);
    for (int x = 0; x < 192; x += 16) t.rect(x, 122, x + 8, 144, {70, 170, 176});
    t.shade(0, 138, 192, 146, .7);
    t.rect(12, 148, 124, 206, {48, 44, 60});
    for (int y = 151; y < 203; y++) t.rect(15, y, 121, y + 1, mix({160, 226, 226}, {70, 110, 140}, (y - 151) / 52.0));
    for (int x : {50, 86}) t.rect(x, 148, x + 2, 206, {48, 44, 60});
    t.rect(140, 148, 178, 232, {54, 120, 128});
    t.bevel(140, 148, 178, 232);
    t.rect(146, 156, 172, 184, {160, 226, 226});
    t.rect(0, 232, 192, 240, {110, 96, 92});
    t.grime(67, .07, 14);
    return t;
}

static Canvas office(Color base, Color accent, unsigned seed) {
    Canvas t(160, 160, base);
    for (int y : {4, 12}) t.rect(0, y, 160, y + 4, accent);
    for (int x : {30, 80, 130}) {
        window(t, x - 17, 42, x + 17, 88, x != 130, {255, 214, 150});
        for (int y = 44; y < 88; y += 5) t.shade(x - 17, y, x + 17, y + 2, .78);
    }
    t.rect(0, 100, 160, 106, accent);
    t.rect(58, 112, 102, 156, mix(accent, night, .5));
    t.bevel(58, 112, 102, 156);
    t.rect(66, 120, 94, 138, glass);
    t.rect(0, 154, 160, 160, mix(base, night, .6));
    t.grime(seed, .08, 18);
    return t;
}

static Canvas roll_door() {
    Canvas t(176, 176);
    Canvas tin = corrugated({128, 146, 150}, 68, true);
    for (int y = 0; y < 176; y++)
        for (int x = 0; x < 176; x++) t.at(x, y) = tin.at(x % 128, y % 128);
    t.rect(20, 58, 156, 170, {70, 64, 76});
    for (int y = 62; y < 168; y += 9) {
        t.rect(24, y, 152, y + 8, {150, 160, 168});
        t.shade(24, y + 6, 152, y + 8, .6);
    }
    for (int x = 24; x < 152; x++)
        if ((x / 8) % 2) t.rect(x, 152, x + 1, 160, gold, .8);
    t.grime(69, .1, 20);
    return t;
}

static Canvas shack() {
    Canvas t(160, 240);
    Canvas tin = corrugated({134, 126, 116}, 70, true);
    for (int y = 0; y < 240; y++)
        for (int x = 0; x < 160; x++) t.at(x, y) = tin.at(x % 128, y % 128);
    t.rect(16, 48, 144, 96, {64, 46, 38});
    for (int y = 51; y < 93; y++) t.rect(20, y, 140, y + 1, mix({255, 204, 116}, {150, 84, 46}, (y - 51) / 42.0));
    for (int x = 30; x < 136; x += 18) {
        t.rect(x, 51, x + 1, 64, night);
        t.rect(x - 2, 64, x + 4, 78, {104, 124, 132});
    }
    t.rect(8, 96, 152, 104, {150, 108, 70});
    t.shade(8, 102, 152, 108, .5);
    for (int y = 120; y < 240; y += 40) t.rect(0, y, 160, y + 5, {104, 76, 54});
    for (int y = 200; y < 240; y++) t.rect(0, y, 160, y + 1, {50, 66, 42}, (y - 200) / 50.0);
    t.grime(71, .1, 24);
    return t;
}

static Canvas market() {
    Canvas t(128, 144, {70, 40, 66});
    for (int x = 0; x < 128; x += 16) {
        t.rect(x, 0, x + 8, 34, {214, 66, 110});
        t.rect(x + 8, 0, x + 16, 34, {250, 198, 96});
    }
    t.shade(0, 26, 128, 36, .7);
    for (int y = 38; y < 92; y++) t.rect(4, y, 124, y + 1, mix({255, 170, 90}, {120, 48, 70}, (y - 38) / 54.0));
    Random r(72);
    const Color goods[] = {cyan, pink, gold, mint, lilac};
    for (int x = 8; x < 120; x += 11) {
        int tall = r.between(8, 20);
        t.rect(x, 90 - tall, x + 8, 90, goods[r.below(5)].scaled(.8));
    }
    for (int x : {22, 64, 106})
        for (int y = 42; y < 58; y++)
            for (int i = x - 8; i < x + 8; i++)
                if (std::hypot(i - x, y - 50) < 7) t.at(i, y) = {255, 240, 200};
    t.rect(0, 90, 128, 98, {150, 108, 70});
    for (int x = 0; x < 128; x += 16) t.bevel(x, 98, x + 16, 144, 1.25, .6);
    t.grime(73, .08, 12);
    return t;
}

static Canvas billboard(const std::string& text) {
    Canvas t(176, 240, night);
    for (int y = 0; y < 160; y++) t.rect(3, y, 173, y + 1, mix({92, 52, 142}, {255, 148, 92}, y / 120.0));
    for (int y = 20; y < 120; y++)
        for (int x = 40; x < 136; x++)
            if (std::hypot(x - 88, y - 76) < 44 && !(y > 70 && y % 10 < (y - 66) / 8)) t.at(x, y) = mix({255, 232, 130}, {255, 92, 140}, (y - 34) / 84.0);
    for (int y = 120; y < 160; y++) t.rect(3, y, 173, y + 1, mix({40, 120, 150}, {30, 60, 110}, (y - 120) / 40.0));
    for (int x : {22, 150}) {
        for (int y = 50; y < 160; y++) t.rect(x + (y - 50) / 24, y, x + 5 + (y - 50) / 24, y + 1, {24, 18, 40});
        for (int k = 0; k < 7; k++) {
            double a = k * .52;
            for (double s = 0; s < 26; s += .4) {
                int px = x + 2 + std::cos(a) * s, py = 50 - std::sin(a) * s * .6 + s * s * .022;
                t.rect(px, py, px + 2, py + 4, {24, 18, 40});
            }
        }
    }
    int width = text.size() * 18 - 3;
    t.text((176 - width) / 2 + 2, 130, text, {70, 20, 90}, 3);
    t.text((176 - width) / 2, 128, text, {255, 250, 236}, 3);
    for (int x = 3; x < 173; x += 2)
        for (int y : {1, 158}) t.rect(x, y, x + 1, y + 2, pink);
    t.rect(0, 162, 176, 170, chrome.scaled(.5));
    for (int x : {30, 84, 138}) t.rect(x, 170, x + 8, 240, chrome.scaled(.42));
    for (int y = 170; y < 240; y++)
        for (int x : {38 + (y - 170) * 46 / 70, 137 - (y - 170) * 46 / 70}) t.rect(x, y, x + 3, y + 1, chrome.scaled(.34));
    return t;
}

static Canvas drums() {
    Canvas t(64, 64, night);
    const Color colors[] = {{46, 110, 120}, {190, 92, 60}, {190, 160, 70}, {96, 110, 80}};
    for (int k = 0; k < 4; k++) {
        int x0 = k % 2 * 32, y0 = k / 2 * 32;
        for (int x = 1; x < 31; x++) t.rect(x0 + x, y0 + 1, x0 + x + 1, y0 + 32, colors[k].scaled(.45 + .75 * std::sin(x * std::numbers::pi / 32)));
        for (int y : {1, 11, 21, 30}) t.shade(x0 + 1, y0 + y, x0 + 31, y0 + y + 1, 1.5);
    }
    t.grime(74, .14, 10);
    return t;
}

static Canvas cypress() {
    Canvas t(128, 256, {58, 70, 50});
    t.transparent.assign(128 * 256, 1);
    Random r(75);
    for (int k = 0; k < 90; k++) {
        double h = r.uniform(), reach = 14 + 46 * std::sin(std::numbers::pi * std::min(1.0, h * .9 + .12));
        int x0 = 64 + (r.uniform() * 2 - 1) * reach, y0 = 4 + h * 130, wide = r.between(5, 14), length = r.between(16, 64);
        Color c = mix({52, 70, 48}, {112, 116, 76}, r.uniform());
        for (int i = -wide; i <= wide; i++) {
            int tall = length * (1 - std::fabs((double)i / wide)) * (.4 + .6 * r.uniform()) + 5;
            for (int j = 0; j < tall; j++) leaf_pixel(t, x0 + i, y0 + j, c.scaled(1.1 - .6 * j / tall));
        }
    }
    for (int k = 0; k < 8; k++) {
        double side = k % 2 ? 1 : -1, y0 = 30 + k * 15;
        for (int s = 0; s < 44; s++)
            for (int j = 0; j < 3; j++) leaf_pixel(t, 64 + side * s, y0 - s * .5 + j, {84, 70, 58});
    }
    return t;
}

static Canvas fan() {
    Canvas t(64, 64, chrome);
    t.transparent.assign(64 * 64, 1);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            double d = std::hypot(x - 31.5, y - 31.5), a = std::atan2(y - 31.5, x - 31.5);
            if (std::fabs(d - 29) < 2 || std::fabs(d - 15) < 1) leaf_pixel(t, x, y, chrome);
            else if (d < 29 && std::fabs(std::sin(a * 4)) < 1.4 / std::max(d, 2.0)) leaf_pixel(t, x, y, chrome.scaled(.8));
            else if (d < 26 && std::fabs(std::sin(a - .5)) < .13) leaf_pixel(t, x, y, {150, 60, 50});
            if (d < 5) leaf_pixel(t, x, y, {70, 70, 82});
        }
    return t;
}

static Canvas hull_side() {
    Canvas t(128, 48, {236, 232, 226});
    t.rect(0, 0, 128, 5, {150, 100, 60});
    t.rect(0, 12, 128, 18, {206, 52, 70});
    t.rect(0, 21, 128, 23, {38, 70, 110});
    t.rect(0, 38, 128, 48, {38, 70, 110});
    t.grime(76, .07, 10);
    return t;
}

static Canvas painted_sign(const std::string& text, Color board, Color ink) {
    Canvas t(128, 32, board);
    t.bevel(0, 0, 128, 32);
    t.text((128 - (int)text.size() * 12 + 2) / 2, 9, text, ink, 2);
    t.grime(77, .06, 4);
    return t;
}

static Canvas vehicle_side(Color body, Color band, const std::string& text) {
    Canvas t(160, 48, body);
    t.rect(0, 20, 160, 34, band);
    t.shade(0, 3, 160, 4, 1.3);
    t.shade(0, 40, 160, 48, .55);
    for (int x : {52, 104}) t.shade(x, 2, x + 1, 42, .5);
    for (int x : {92, 144}) t.rect(x - 12, 9, x - 3, 11, chrome);
    if (!text.empty()) t.text((160 - (int)text.size() * 12 + 2) / 2, 21, text, {240, 240, 246}, 2);
    t.grime(78, .06, 6);
    return t;
}

static Canvas cargo_side(Color body, Color band) {
    Canvas t(128, 96, body);
    t.rect(0, 50, 128, 60, band);
    for (int x : {1, 64}) t.bevel(x, 2, x + 62, 94, 1.2, .65);
    Random r(79);
    for (int k = 0; k < 9; k++) {
        int x = r.between(8, 118), y = r.between(10, 84);
        t.rect(x, y, x + 3, y + 3, {24, 22, 30});
        t.shade(x - 1, y - 1, x + 4, y, 1.5);
    }
    t.grime(80, .09, 12);
    return t;
}

static Canvas booth() {
    Canvas t(64, 112, mint);
    t.rect(0, 2, 64, 8, cream);
    window(t, 8, 26, 56, 60, true, {255, 222, 160});
    t.rect(0, 68, 64, 74, coral);
    for (int x = 0; x < 64; x++)
        for (int y = 84; y < 104; y++) t.at(x, y) = (x + y) % 20 < 10 ? Color{240, 196, 70} : Color{40, 36, 46};
    t.grime(81, .07, 8);
    return t;
}

static Canvas coralia() {
    Canvas t(256, 128, cream);
    Random r(82);
    for (int i = 0; i < 3; i++) t.rect(0, 3 + i * 6, 256, 6 + i * 6, {92, 178, 176});
    for (int y : {26, 78}) {
        t.rect(0, y, 256, y + 3, {240, 232, 214});
        t.shade(0, y + 3, 256, y + 5, .6);
        for (int x = 16; x < 256; x += 32) {
            double pick = r.uniform();
            window(t, x - 8, y + 11, x + 8, y + 38, pick < .5, pick < .08 ? pink : Color{255, 206, 124});
        }
    }
    for (int x : {0, 128}) t.rect(x, 22, x + 5, 128, coral);
    t.grime(83, .06, 24);
    return t;
}

static Canvas court() {
    Canvas t(128, 160, cream);
    t.rect(0, 0, 128, 10, coral);
    t.shade(0, 10, 128, 12, .6);
    for (int x = 0; x < 128; x += 32) {
        for (int y = 30; y < 130; y++)
            for (int i = 4; i < 28; i++)
                if (y > 42 || std::hypot(i - 16, y - 42) < 12) t.at(x + i, y) = mix({112, 196, 186}, {70, 140, 150}, (y - 30) / 100.0);
        t.shade(x + 4, 42, x + 6, 130, .7);
    }
    t.rect(0, 134, 128, 160, {196, 132, 112});
    for (int x = 0; x < 128; x += 16) t.bevel(x, 134, x + 16, 160, 1.15, .75);
    t.grime(84, .07, 14);
    return t;
}

static Canvas lobby_wall() {
    Canvas t(128, 176, mix(coral, cream, .35));
    t.rect(0, 0, 128, 12, cream);
    for (int y : {12, 18, 24}) groove(t, 0, 128, y);
    for (int k = 0; k < 6; k++)
        for (int x = 0; x < 128; x++) {
            int y = 92 - 22 * std::fabs(std::sin(x * std::numbers::pi / 64)) - k * 5;
            t.rect(x, y, x + 1, y + 2, k % 2 ? gold : cream, .8);
        }
    t.rect(0, 108, 128, 168, {92, 170, 166});
    for (int x = 0; x < 128; x += 32) t.bevel(x + 2, 112, x + 30, 164, 1.2, .72);
    t.rect(0, 104, 128, 109, gold);
    t.rect(0, 168, 128, 176, {84, 58, 62});
    t.grime(85, .05, 8);
    return t;
}

static Canvas deposit_boxes() {
    Canvas t(128, 176, {88, 94, 110});
    t.rect(0, 0, 128, 10, {176, 132, 58});
    t.bevel(0, 0, 128, 10, 1.4, .6);
    for (int y = 14; y < 158; y += 18)
        for (int x = 0; x < 128; x += 32) {
            t.rect(x + 1, y, x + 31, y + 16, {140, 148, 164});
            t.bevel(x + 1, y, x + 31, y + 16, 1.3, .6);
            t.rect(x + 13, y + 6, x + 19, y + 10, {190, 150, 70});
            t.rect(x + 23, y + 7, x + 25, y + 9, night);
        }
    t.rect(0, 160, 128, 176, {60, 62, 76});
    t.grime(86, .07, 6);
    return t;
}

static Canvas cabana() {
    Canvas t(112, 128, mint);
    for (int x = 0; x < 112; x += 16) t.rect(x, 0, x + 8, 26, coral);
    t.shade(0, 20, 112, 28, .65);
    t.rect(8, 32, 104, 88, {70, 46, 50});
    for (int y = 35; y < 85; y++) t.rect(11, y, 101, y + 1, mix({255, 206, 130}, {170, 90, 70}, (y - 35) / 50.0));
    Random r(87);
    const Color bottles[] = {cyan, pink, mint, gold};
    for (int y : {58, 82})
        for (int x = 14; x < 98; x += 7) t.rect(x, y - r.between(8, 16), x + 4, y, bottles[r.below(4)].scaled(.75));
    for (int y : {58, 82}) t.rect(11, y, 101, y + 2, {70, 46, 50});
    t.rect(0, 88, 112, 95, cream);
    for (int x = 0; x < 112; x += 14) t.bevel(x, 96, x + 14, 128, 1.2, .7);
    t.grime(88, .06, 10);
    return t;
}

static Canvas gold_bars() {
    Canvas t(64, 32, {120, 84, 30});
    for (int y = 0; y < 32; y += 8)
        for (int x = -8; x < 64; x += 16) {
            int x0 = x + y / 8 % 2 * 8;
            t.rect(x0 + 1, y + 1, x0 + 15, y + 7, {236, 186, 74});
            t.bevel(x0 + 1, y + 1, x0 + 15, y + 7, 1.2, .65);
        }
    return t;
}

static Canvas glowing(Color c) {
    Canvas t(32, 32, Color{c.r * .45 + 150, c.g * .45 + 150, c.b * .45 + 150}.capped());
    t.bevel(0, 0, 32, 32, .6, .5);
    return t;
}

static Canvas button(Color c) {
    Canvas t(64, 64, {70, 72, 80});
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
            if (std::hypot(x - 31.5, y - 31.5) < 24) t.at(x, y) = c;
    return t;
}

static Canvas charger(Color c, bool health) {
    Canvas t(32, 48, {96, 100, 112});
    t.rect(4, 4, 28, 28, {16, 18, 24});
    t.rect(14, 8, 18, 24, c);
    if (health) t.rect(8, 14, 24, 18, c);
    return t;
}

std::vector<NamedTexture> map_textures() {
    std::vector<NamedTexture> T;
    T.push_back({"vm_road", asphalt()});
    T.push_back({"vm_lane", lane()});
    T.push_back({"vm_zebra", zebra()});
    T.push_back({"vm_walk", promenade()});
    T.push_back({"vm_concrete", concrete(2)});
    T.push_back({"vm_water", water({30, 116, 134}, {116, 224, 214}, 3)});
    T.push_back({"vm_swamp", swamp()});
    T.push_back({"vm_coral", plaster(coral, cream, 5)});
    T.push_back({"vm_mint", plaster(mint, coral, 6)});
    T.push_back({"vm_cream", plaster(cream, {96, 178, 176}, 7)});
    T.push_back({"vm_marble", tiled({200, 194, 190}, 64, 64, 8)});
    T.push_back({"vm_ceil", tiled({120, 114, 112}, 64, 64, 9)});
    T.push_back({"vm_roof", tiled({112, 98, 94}, 64, 64, 10)});
    T.push_back({"vm_timber", planks({150, 110, 76}, 16, 11)});
    T.push_back({"vm_tin", corrugated({134, 148, 150}, 12, true)});
    T.push_back({"vm_brick", bricks()});
    T.push_back({"vm_steel", tiled({112, 120, 136}, 64, 64, 14)});
    T.push_back({"vm_shutter", shutter_steel()});
    T.push_back({"vm_trim", tiled({206, 196, 186}, 32, 32, 16)});
    T.push_back({"vm_crate", crate_side()});
    T.push_back({"vm_dark", tiled({44, 40, 56}, 64, 64, 18)});

    T.push_back({"vm_hotel_mint", hotel(256, 224, mint, cream, 9, 21)});
    T.push_back({"vm_hotel_tower", hotel(224, 320, cream, {214, 112, 112}, 7, 22)});
    T.push_back({"vm_hotel_coral", hotel(208, 208, coral, cream, 7, 23)});
    T.push_back({"vm_hotel_west", hotel(192, 256, lilac, cream, 6, 24)});
    T.push_back({"vm_hotel_thin", hotel(96, 192, mix(coral, gold, .4), cream, 4, 25)});
    T.push_back({"vm_cafe", cafe()});
    T.push_back({"vm_shelter", shelter()});
    T.push_back({"vm_newsstand", newsstand()});
    T.push_back({"vm_van", van_side()});
    T.push_back({"vm_glass", Canvas(16, 16, {40, 44, 70})});
    T.push_back({"vm_tire", Canvas(16, 16, {26, 26, 32})});
    T.push_back({"vm_trunk", trunk()});
    T.push_back({"{vm_palmtop", palm_top()});
    T.push_back({"{vm_palmside", palm_side()});

    T.push_back({"vm_club", club_wall()});
    T.push_back({"vm_dance", checker({150, 62, 140}, {48, 40, 84}, 32, 54)});
    T.push_back({"vm_brisa", brisa_wall()});
    T.push_back({"vm_tiles", checker({226, 214, 196}, {110, 176, 162}, 32, 55)});
    T.push_back({"vm_bank", bank_wall()});
    T.push_back({"vm_bankfloor", checker({206, 194, 184}, {128, 92, 84}, 64, 56)});
    T.push_back({"vm_wood", wood_panel()});

    T.push_back({"~vm_s_bank", neon_sign("BANCO SOL", gold)});
    T.push_back({"~vm_s_club", neon_sign("CLUB MARES", pink)});
    T.push_back({"~vm_s_brisa", neon_sign("BAR BRISA", cyan)});
    T.push_back({"~vm_s_cafe", neon_sign("CAFE ORO", gold)});
    T.push_back({"~vm_s_veramar", neon_sign("VERAMAR", pink, 144)});
    T.push_back({"~vm_s_marina", neon_sign("MARINA >", cyan, 160)});
    T.push_back({"~vm_fin", fin()});
    T.push_back({"~vm_tpink", tube(pink)});
    T.push_back({"~vm_tcyan", tube(cyan)});
    T.push_back({"~vm_tgold", tube(gold)});
    T.push_back({"~vm_win", lit_window(false)});
    T.push_back({"~vm_winbar", lit_window(true)});

    T.push_back({"vm_quayside", quay_side()});
    T.push_back({"vm_kiosk", kiosk()});
    T.push_back({"vm_office", office(cream, coral, 90)});
    T.push_back({"vm_impound", office(coral, cream, 91)});
    T.push_back({"vm_rolldoor", roll_door()});
    T.push_back({"vm_shack", shack()});
    T.push_back({"vm_market", market()});
    T.push_back({"vm_drums", drums()});
    T.push_back({"{vm_cypress", cypress()});
    T.push_back({"{vm_fan", fan()});
    T.push_back({"vm_hull", hull_side()});
    T.push_back({"vm_patrol", vehicle_side({232, 234, 238}, {36, 150, 156}, "VPD 01")});
    T.push_back({"vm_sedan", vehicle_side({232, 124, 108}, {232, 124, 108}, "")});
    T.push_back({"vm_carwhite", Canvas(16, 16, {232, 234, 238})});
    T.push_back({"vm_carcoral", Canvas(16, 16, {232, 124, 108})});
    T.push_back({"vm_truck", cargo_side({58, 66, 92}, {196, 70, 90})});
    T.push_back({"vm_vanmint", cargo_side({142, 208, 186}, cream)});
    T.push_back({"vm_booth", booth()});
    T.push_back({"vm_coralia", coralia()});
    T.push_back({"vm_court", court()});
    T.push_back({"vm_terrace", checker({224, 206, 190}, {198, 140, 122}, 32, 92)});
    T.push_back({"vm_lobby", lobby_wall()});
    T.push_back({"vm_lobbyfloor", checker({230, 220, 208}, {86, 140, 142}, 32, 93)});
    T.push_back({"vm_vault", deposit_boxes()});
    T.push_back({"vm_cabana", cabana()});
    T.push_back({"vm_goldbars", gold_bars()});
    T.push_back({"vm_s_perla", painted_sign("LA PERLA", {236, 232, 226}, {38, 70, 110})});

    T.push_back({"~vm_s_coralia", neon_sign("HOTEL CORALIA", pink, 256)});
    T.push_back({"~vm_s_palma", neon_sign("PALMA MARINA", cyan, 224)});
    T.push_back({"~vm_s_boat", neon_sign("BOAT HOUSE", cyan)});
    T.push_back({"~vm_s_slip1", neon_sign("SLIP 1", gold, 128)});
    T.push_back({"~vm_s_slip2", neon_sign("SLIP 2", gold, 128)});
    T.push_back({"~vm_s_slip3", neon_sign("SLIP 3", gold, 128)});
    T.push_back({"~vm_s_viaduct", neon_sign("SOL VIADUCT", gold, 208)});
    T.push_back({"~vm_s_toll1", neon_sign("TOLL 01", gold, 144)});
    T.push_back({"~vm_s_toll2", neon_sign("TOLL 02", gold, 144)});
    T.push_back({"~vm_s_impound", neon_sign("IMPOUND 01", gold)});
    T.push_back({"~vm_s_bait", neon_sign("TITO BAIT - ICE", cyan, 192, 32, 2)});
    T.push_back({"~vm_s_market", neon_sign("NIGHT MARKET", pink, 160, 32, 2)});
    T.push_back({"~vm_s_alert1", neon_sign("ALERT 1", {255, 176, 40}, 144)});
    T.push_back({"~vm_s_alert2", neon_sign("ALERT 2", {255, 104, 84}, 144)});
    T.push_back({"~vm_s_alert3", neon_sign("ALERT 3", {236, 40, 70}, 144)});
    T.push_back({"~vm_s_vault", neon_sign("VAULT !", gold, 144)});
    T.push_back({"~vm_s_strip", neon_sign("STRIP >", pink, 144)});
    T.push_back({"~vm_s_roof", neon_sign("ROOF >", cyan, 128)});
    T.push_back({"~vm_s_drain", neon_sign("DRAIN >", mint, 144)});
    T.push_back({"~vm_s_drop", neon_sign("DROP >", mint, 128)});
    T.push_back({"~vm_board", billboard("VERAMAR")});
    T.push_back({"~vm_boardmire", billboard("MIRE EDGE")});
    T.push_back({"vm_pylon", pylon()});
    T.push_back({"~vm_mint", glowing({150, 255, 205})});
    T.push_back({"~vm_red", glowing({255, 50, 50})});
    T.push_back({"~vm_blue", glowing({70, 110, 255})});

    T.push_back({"vm_chev1", Canvas(16, 16, {255, 176, 40})});
    T.push_back({"vm_chev2", Canvas(16, 16, {255, 104, 84})});
    T.push_back({"vm_chev3", Canvas(16, 16, {236, 24, 60})});
    T.push_back({"~vm_white", glowing({215, 225, 255})});
    T.push_back({"~vm_gold", glowing(gold)});
    T.push_back({"~vm_pink", glowing(pink)});
    T.push_back({"~vm_cyan", glowing(cyan)});
    T.push_back({"+0vm_btn", button({255, 150, 40})});
    T.push_back({"+Avm_btn", button({255, 40, 40})});
    T.push_back({"+0vm_hp", charger({255, 48, 44}, true)});
    T.push_back({"+Avm_hp", charger({70, 20, 20}, true)});
    T.push_back({"+0vm_hev", charger(gold, false)});
    T.push_back({"+Avm_hev", charger({70, 54, 24}, false)});
    add_tool_textures(T);
    return T;
}
