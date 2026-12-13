#include <cmath>
#include <cstdio>
#include "checks.h"

static Vec steer(const Player& p, Vec target) {
    Vec d = target - p.o;
    d.z = 0;
    Vec w = d - Vec{p.v.x, p.v.y, 0} * .35;
    w.z = 0;
    return len(w) < 3 ? Vec{} : w;
}

void check_aphelion_routes(const Sim& sim) {
    std::puts("player movement:");
    char m[99];
    for (int s : {1, -1}) {
        const char* side = s > 0 ? "east" : "west";
        Player p = sim.run({s * 450., 0, 37}, 4, [&](Player& p, double, Vec& w, bool&) {
            w = {p.o.z > 384 + 37 ? -1. * s : 1. * s, 0, 0};
            if (p.on_ground && p.o.z > 400) w = {};
        });
        std::snprintf(m, 99, "lift %s: pit level -> upper deck", side);
        expect(m, p.on_ground && std::fabs(p.o.z - 420) < 3, p);

        p = sim.run({s * 450., 0, 229}, 4, [&](Player& p, double, Vec& w, bool&) {
            w = {p.o.z > 384 + 37 ? -1. * s : 1. * s, 0, 0};
            if (p.on_ground && p.o.z > 400) w = {};
        });
        std::snprintf(m, 99, "lift %s: ring -> upper deck", side);
        expect(m, p.on_ground && std::fabs(p.o.z - 420) < 3, p);

        p = sim.run({s * 450., 0, 37}, 4, [&](Player& p, double, Vec& w, bool&) {
            w = {p.o.z > 192 + 30 ? -1. * s : 1. * s, 0, 0};
            if (p.on_ground && p.o.z > 220) w = {};
        });
        std::printf("  info: trying to leave lift %s at the ring level ends at z=%.0f (express lift by design)\n", side, p.o.z - 36);

        p = sim.run({s * 496., -s * 250., 37}, 4, [&](Player&, double, Vec& w, bool&) { w = {0, -1. * s, 0}; });
        std::snprintf(m, 99, "stairs %s: lower spine -> ring (no jumping)", side);
        expect(m, p.on_ground && std::fabs(p.o.z - 228) < 3, p);

        p = sim.run({s * 200., 824, 229}, 4, [&](Player& p, double, Vec& w, bool& j) {
            w = steer(p, {0, 824, 0});
            j = p.o.x * s < 142 && p.o.x * s > 118;
        });
        std::snprintf(m, 99, "EVA %s: jump to the gauss island", side);
        expect(m, !p.dead && p.on_ground && std::fabs(p.o.x) < 64 && std::fabs(p.o.z - 228) < 3, p);

        p = sim.run({s * 192., 824, 229}, 5, [&](Player&, double, Vec& w, bool&) { w = {-1. * s, 0, 0}; });
        std::snprintf(m, 99, "EVA %s: walking off without jumping is fatal", side);
        expect(m, p.dead, p);

        int stage = 0;
        p = sim.run({s * 95., 95, 37}, 9, [&](Player& p, double t, Vec& w, bool& j) {
            if (stage == 0 && p.on_ground && std::fabs(p.o.z - 101) < 3) stage = 1;
            if (stage == 1 && p.on_ground && p.o.z > 220) stage = 2;
            if (stage == 0) {
                w = steer(p, {s * 172., 172, 0});
                j = p.on_ground && t > .05;
            } else if (stage == 1) {
                w = {0, -1, 0};
                j = p.on_ground && p.o.y < 150;
            } else w = steer(p, {s * 172., 0, 0});
        });
        std::snprintf(m, 99, "low-g %s: pit -> fuel cell -> bridge", side);
        expect(m, p.on_ground && std::fabs(p.o.z - 228) < 3, p);
    }
    Player p = sim.run({200, -568, 229}, 4, [&](Player& p, double, Vec& w, bool&) {
        w = {-1, 0, 0};
        if (p.o.x < -150) w = {};
    });
    expect("stairs south: charger deck -> upper deck", p.on_ground && std::fabs(p.o.z - 420) < 3, p);

    p = sim.run({0, -280, 421}, 4, [&](Player&, double, Vec& w, bool&) { w = {1, 1, 0}; });
    expect("drop from upper lip to pit, hull clear", !p.dead && p.on_ground, p);

    p = sim.run({160, -440, 229}, 4, [&](Player& p, double, Vec& w, bool& j) {
        w = {0, 1, 0};
        j = p.o.y > -400 && p.o.y < -380;
    });
    std::printf("  info: jumping at a ring window ends at %.0f %.0f %.0f\n", p.o.x, p.o.y, p.o.z - 36);

    p = sim.run({200, 60, 229}, 3, [&](Player&, double, Vec&, bool&) {});
    sim.touch(p, false);
    std::printf("  info: gravity standing on bridge edge = %.2f\n", p.gravity);

    p = sim.run({100, 200, 120}, 1.2, [&](Player&, double, Vec&, bool&) {}, true);
    expect("breach: airborne player is sucked up to the field", p.o.z > 450, p);
}
