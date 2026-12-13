#include <algorithm>
#include <cmath>
#include <string>
#include "map_program.h"
#include "random.h"

static const Color slate{62, 74, 92}, slate2{46, 55, 70}, titan{128, 140, 156};
static const Color dark{24, 28, 36}, amber{236, 132, 34}, cyan{40, 214, 255}, red{255, 48, 44};

static Color zone_color(char zone) {
    switch (zone) {
    case 'n': return {40, 170, 230};
    case 's': return {70, 200, 120};
    case 'e': return {236, 132, 34};
    default: return {176, 92, 230};
    }
}

static Canvas wall(char zone, unsigned seed, bool vent) {
    Canvas t(128, 144, dark);
    for (int i : {0, 64}) {
        t.plate(i + 1, 10, i + 63, 62, slate);
        t.plate(i + 1, 76, i + 63, 124, slate2);
    }
    t.rect(0, 0, 128, 9, titan);
    t.bevel(0, 0, 128, 9);
    t.rect(0, 64, 128, 74, dark);
    t.rect(0, 66, 128, 72, zone_color(zone));
    t.shade(0, 70, 128, 72, .65);
    for (int x = 0; x < 128; x += 32) t.rect(x, 66, x + 3, 72, dark);
    t.rect(0, 126, 128, 144, {36, 40, 48});
    t.bevel(0, 126, 128, 144);
    for (int x = 6; x < 128; x += 16) t.shade(x, 131, x + 8, 139, .55);
    if (vent) {
        t.plate(72, 82, 120, 118, slate2, false, true);
        for (int y = 86; y < 116; y += 5) t.shade(75, y, 117, y + 3, .4);
        t.plate(10, 18, 54, 54, dark, false, true);
        const Color lamps[] = {cyan, amber, {90, 230, 120}};
        for (int k = 0; k < 3; k++) t.rect(15, 24 + k * 9, 24 + k * 8, 28 + k * 9, lamps[k]);
        t.rect(44, 24, 49, 48, {70, 84, 100});
    }
    t.grime(seed, .13, 14);
    return t;
}

static Canvas hull(unsigned seed) {
    Canvas t(128, 192, {34, 41, 52});
    t.plate(0, 0, 128, 16, titan, false);
    t.shade(0, 12, 128, 15, .7);
    t.plate(1, 18, 80, 92, slate);
    t.plate(82, 18, 127, 60, slate2);
    t.plate(82, 62, 127, 128, slate);
    t.plate(1, 94, 48, 190, slate2);
    t.plate(50, 94, 80, 190, slate);
    t.plate(82, 130, 127, 190, slate2);
    for (int y = 138; y < 182; y += 7) t.shade(90, y, 119, y + 4, .5);
    t.rect(8, 100, 12, 184, {70, 84, 100});
    t.rect(84, 76, 125, 79, amber, .8);
    t.grime(seed, .15, 24);
    return t;
}

static Canvas exterior(unsigned seed) {
    Canvas t(128, 128, {70, 78, 88});
    const struct { int x0, y0, x1, y1; double k; } panels[] = {
        {0, 0, 64, 40, 1}, {64, 0, 128, 64, .88}, {0, 40, 64, 128, .94}, {64, 64, 96, 128, 1.04}, {96, 64, 128, 128, .84}};
    for (auto& p : panels) t.plate(p.x0, p.y0, p.x1 - 1, p.y1 - 1, Color{118, 126, 136}.scaled(p.k));
    t.rect(8, 60, 56, 63, amber, .75);
    t.rect(8, 66, 34, 68, {60, 66, 74});
    for (int x = 72; x < 124; x += 8) t.shade(x, 12, x + 4, 30, .6);
    t.grime(seed, .10, 10);
    return t;
}

static Canvas floor_plate(unsigned seed) {
    Canvas t(64, 64, {58, 64, 74});
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            int u = x % 16, v = y % 16;
            bool a = std::abs((u - 4) - (v - 4)) <= 1 && 1 <= u && u <= 7 && 1 <= v && v <= 7;
            bool b = std::abs((u - 12) + (v - 12)) <= 1 && 9 <= u && u <= 15 && 9 <= v && v <= 15;
            if (a || b) t.scale(x, y, 1.28);
        }
    t.bevel(0, 0, 64, 64, 1.15, .6);
    t.grime(seed, .12, 0);
    return t;
}

static Canvas deck(unsigned seed) {
    Canvas t(64, 64, {40, 45, 54});
    for (int x = 2; x < 64; x += 8) {
        t.rect(x, 2, x + 5, 62, {84, 93, 106});
        t.shade(x + 4, 2, x + 5, 62, .6);
    }
    t.rect(0, 30, 64, 34, {66, 74, 86});
    t.grime(seed, .10, 0);
    return t;
}

static Canvas tile(unsigned seed) {
    Canvas t(128, 128, {40, 46, 56});
    for (int y : {0, 64})
        for (int x : {0, 64}) {
            double k = (x + y) % 128 ? 1.0 : .86;
            t.plate(x + 1, y + 1, x + 63, y + 63, Color{84, 92, 104}.scaled(k), false);
            t.plate(x + 12, y + 12, x + 52, y + 52, Color{84, 92, 104}.scaled(k * .9), false);
        }
    t.grime(seed, .10, 0);
    return t;
}

static Canvas ceiling(unsigned seed) {
    Canvas t(128, 128, {30, 35, 43});
    t.plate(1, 1, 127, 62, {52, 60, 72}, false);
    t.plate(1, 65, 127, 127, {46, 53, 64}, false);
    for (int x = 10; x < 120; x += 12) t.shade(x, 74, x + 6, 118, .55);
    t.rect(0, 30, 128, 36, {80, 88, 98});
    t.shade(0, 35, 128, 36, .5);
    t.grime(seed, .12, 0);
    return t;
}

static Canvas hazard() {
    Canvas t(64, 64);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) t.at(x, y) = (x + y) % 32 < 16 ? Color{232, 150, 28} : Color{28, 28, 30};
    t.grime(5, .16, 8);
    return t;
}

static Canvas trim() {
    Canvas t(64, 16, titan);
    t.bevel(0, 0, 64, 16);
    t.shade(0, 6, 64, 10, .72);
    for (int x : {4, 36}) t.shade(x, 7, x + 3, 9, .4);
    t.grime(6, .08, 0);
    return t;
}

static Canvas light_panel(Color c, int w = 32, int h = 32) {
    Canvas t(w, h, Color{c.r * .55 + 110, c.g * .55 + 110, c.b * .55 + 110}.capped());
    t.rect(0, 0, w, h, c, .35);
    t.rect(3, 3, w - 3, h - 3, Color{c.r * .45 + 150, c.g * .45 + 150, c.b * .45 + 150}.capped());
    t.bevel(0, 0, w, h, .5, .4);
    return t;
}

static Canvas core() {
    Canvas t(160, 64, {30, 36, 46});
    for (int x = 0; x < 160; x += 32) {
        t.plate(x + 1, 0, x + 31, 64, slate2, false);
        t.rect(x + 11, 0, x + 21, 64, {16, 90, 120});
        t.rect(x + 13, 0, x + 19, 64, cyan);
        t.rect(x + 15, 0, x + 17, 64, {225, 252, 255});
    }
    for (int x = 0; x < 160; x += 32) {
        t.rect(x + 2, 28, x + 30, 36, titan);
        t.bevel(x + 2, 28, x + 30, 36);
    }
    t.grime(7, .06, 0);
    return t;
}

static int wrap64(int v) { return ((v + 32) % 64 + 64) % 64 - 32; }

static Canvas shield(Color c) {
    Canvas t(64, 64, c.scaled(.16));
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            double d[16];
            int n = 0;
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++) {
                    int cx = i * 16 + (j % 2) * 8, cy = j * 16;
                    d[n++] = std::hypot(wrap64(x - cx), wrap64(y - cy));
                }
            std::sort(d, d + 16);
            double edge = d[1] - d[0];
            if (edge < 2.4) {
                double k = 1 - edge / 2.4;
                Color& q = t.at(x, y);
                q = Color{q.r + c.r * k, q.g + c.g * k, q.b + c.b * k}.capped();
            }
        }
    return t;
}

static Canvas glass() {
    Canvas t(64, 64, {70, 110, 130});
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
            if ((x + y) % 64 >= 8 && (x + y) % 64 < 16) t.at(x, y) = {110, 150, 170};
    return t;
}

static Canvas crate() {
    Canvas t(64, 64, {70, 78, 90});
    t.plate(0, 0, 64, 64, {84, 94, 108}, false);
    t.plate(6, 6, 58, 58, {54, 62, 74}, false, true);
    t.rect(6, 28, 58, 38, amber);
    t.text(20, 30, "FUEL", dark, 1);
    for (int x : {12, 46}) {
        t.plate(x, 11, x + 6, 25, titan, false);
        t.plate(x, 41, x + 6, 55, titan, false);
    }
    t.grime(8, .14, 6);
    return t;
}

static Canvas button(bool on) {
    Color c = on ? red : amber;
    Canvas t(64, 64, {50, 56, 66});
    t.plate(0, 0, 64, 64, {72, 80, 92}, false);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            double d = std::hypot(x - 31.5, y - 31.5);
            if (d < 24) t.at(x, y) = {22, 24, 28};
            if (d < 20) {
                double k = 1.15 - d / 40, add = on ? 50 : 18;
                t.at(x, y) = Color{c.r * k + add, c.g * k + add, c.b * k + add}.capped();
            }
        }
    return t;
}

static Canvas screen() {
    Canvas t(128, 64, {8, 18, 26});
    Random r(3);
    t.plate(0, 0, 128, 64, {44, 50, 60}, false);
    t.rect(4, 4, 124, 60, {6, 22, 34});
    for (int y = 9; y < 56; y += 5)
        for (int x = 8; x < 58;) {
            int n = r.between(3, 14);
            t.rect(x, y, std::min(60, x + n), y + 2, r.uniform() < .75 ? cyan : amber, .8);
            x += n + 3;
        }
    for (int y = 0; y < 64; y++)
        for (int x = 64; x < 124; x++) {
            double d = std::hypot(x - 94, y - 32);
            if (std::fabs(d - 22) < .8 || std::fabs(d - 12) < .7) t.at(x, y) = {40, 200, 235};
            if (d < 5) t.at(x, y) = {255, 120, 60};
        }
    return t;
}

static Canvas solar() {
    Canvas t(64, 64, {14, 22, 52});
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            double k = .8 + .5 * ((x + y) % 64) / 64;
            t.at(x, y) = (x % 16 && y % 16 ? Color{22, 38, 92} : Color{130, 140, 160}).scaled(k);
        }
    return t;
}

static Canvas sign(const std::string& text, Color c) {
    Canvas t(128, 32, dark);
    t.plate(0, 0, 128, 32, {22, 26, 34}, false);
    t.rect(3, 3, 125, 5, c);
    t.rect(3, 27, 125, 29, c);
    int w = text.size() * 12 - 2;
    t.text((128 - w) / 2, 9, text, Color{c.r * .7 + 80, c.g * .7 + 80, c.b * .7 + 80}.capped(), 2);
    return t;
}

static Canvas charger(bool health, bool on) {
    Color c = health ? red : amber;
    Canvas t(32, 48, {60, 68, 80});
    t.plate(0, 0, 32, 48, {96, 106, 120}, false);
    t.rect(4, 4, 28, 28, {14, 18, 24});
    Color cc = on ? c : c.scaled(.25);
    if (health) {
        t.rect(13, 7, 19, 25, cc);
        t.rect(7, 13, 25, 19, cc);
    } else {
        for (int i = 0; i < 9; i++) {
            t.rect(18 - i, 6 + i, 22 - i, 7 + i, cc);
            t.rect(20 - i, 15 + i, 24 - i, 16 + i, cc);
        }
        t.rect(10, 14, 22, 17, cc);
    }
    for (int y = 32; y < 44; y += 4) t.rect(6, y, 26, y + 2, on ? Color{90, 230, 130} : Color{40, 50, 44});
    return t;
}

static Canvas rail() {
    Canvas t(64, 32);
    t.transparent.assign(64 * 32, 1);
    auto bar = [&](int x0, int y0, int x1, int y1, Color c) {
        t.rect(x0, y0, x1, y1, c);
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) t.transparent[y * 64 + x] = 0;
    };
    bar(0, 0, 64, 5, {196, 130, 34});
    bar(0, 16, 64, 19, {110, 120, 134});
    bar(0, 0, 4, 32, {110, 120, 134});
    bar(32, 0, 36, 32, {110, 120, 134});
    t.shade(0, 4, 64, 5, .6);
    return t;
}

std::vector<NamedTexture> map_textures() {
    std::vector<NamedTexture> T;
    unsigned i = 0;
    for (char z : std::string("nsew")) {
        T.push_back({std::string("ap_wall_") + z, wall(z, 10 + i, false)});
        T.push_back({std::string("ap_wallv_") + z, wall(z, 20 + i, true)});
        i++;
    }
    T.push_back({"ap_hull", hull(1)});
    T.push_back({"ap_ext", exterior(2)});
    T.push_back({"ap_floor", floor_plate(3)});
    T.push_back({"ap_deck", deck(4)});
    T.push_back({"ap_tile", tile(9)});
    T.push_back({"ap_ceil", ceiling(11)});
    T.push_back({"ap_hazard", hazard()});
    T.push_back({"ap_trim", trim()});
    T.push_back({"~ap_cyan", light_panel(cyan)});
    T.push_back({"~ap_amber", light_panel({255, 176, 88})});
    T.push_back({"~ap_white", light_panel({205, 228, 255}, 64, 32)});
    T.push_back({"~ap_red", light_panel(red)});
    T.push_back({"~ap_core", core()});
    T.push_back({"ap_shield", shield({255, 120, 40})});
    T.push_back({"ap_field", shield(cyan)});
    T.push_back({"ap_glass", glass()});
    T.push_back({"ap_crate", crate()});
    T.push_back({"+0ap_btn", button(false)});
    T.push_back({"+Aap_btn", button(true)});
    T.push_back({"~ap_screen", screen()});
    T.push_back({"ap_solar", solar()});
    T.push_back({"+0ap_hp", charger(true, true)});
    T.push_back({"+Aap_hp", charger(true, false)});
    T.push_back({"+0ap_hev", charger(false, true)});
    T.push_back({"+Aap_hev", charger(false, false)});
    T.push_back({"{ap_rail", rail()});
    T.push_back({"ap_sg_reactor", sign("REACTOR", cyan)});
    T.push_back({"ap_sg_airlock", sign("AIRLOCK", {230, 240, 255})});
    T.push_back({"ap_sg_lift", sign("LIFT", zone_color('e'))});
    T.push_back({"ap_sg_control", sign("CONTROL", zone_color('n'))});
    T.push_back({"ap_sg_charge", sign("CHARGERS", zone_color('s'))});
    T.push_back({"ap_sg_upper", sign("UPPER DECK", zone_color('w'))});
    add_tool_textures(T);
    return T;
}
