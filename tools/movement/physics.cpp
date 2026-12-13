#include "physics.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <numbers>

static constexpr double frame = .01;
static constexpr double sv_gravity = 800;

void Sim::build(const MapData& map) {
    world.build(map);
    triggers.clear();
    for (auto& b : map.brushes) {
        if (!b.trigger) continue;
        const Entity& e = map.ents[b.ent];
        std::string c = e.cls();
        Trigger t;
        t.hull = expanded_planes(b);
        if (c == "trigger_gravity") t.kind = TriggerKind::Gravity;
        else if (c == "trigger_push") t.kind = e.has("targetname") ? TriggerKind::BreachPush : TriggerKind::Push;
        else t.kind = e.has("targetname") ? TriggerKind::None : TriggerKind::Fatal;
        if (e.has("angles")) {
            double pitch = 0, yaw = 0;
            std::sscanf(e.get("angles").c_str(), "%lf %lf", &pitch, &yaw);
            pitch *= std::numbers::pi / 180;
            yaw *= std::numbers::pi / 180;
            t.dir = {std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch)};
            if (std::fabs(t.dir.z) < .01) t.dir.z = 0;
        }
        t.value = std::atof(e.get(c == "trigger_gravity" ? "gravity" : "speed").c_str());
        triggers.push_back(t);
    }
}

void Sim::touch(Player& p, bool breach) const {
    p.push = 0;
    p.base = Vec{};
    for (auto& t : triggers) {
        if (!t.hull.contains(p.o)) continue;
        switch (t.kind) {
        case TriggerKind::Push:
            if (t.dir.z > 0) p.push += t.value;
            else p.base = p.base + t.dir * t.value;
            break;
        case TriggerKind::BreachPush:
            if (breach) p.push += t.value;
            break;
        case TriggerKind::Gravity:
            p.gravity = t.value;
            break;
        case TriggerKind::Fatal:
            p.dead = true;
            break;
        case TriggerKind::None:
            break;
        }
    }
}

void Sim::categorize(Player& p) const {
    if (p.v.z > 180) {
        p.on_ground = false;
        return;
    }
    Trace t = world.trace(p.o, p.o - Vec{0, 0, 2});
    if (t.fraction == 1 || t.normal.z < .7) p.on_ground = false;
    else {
        p.on_ground = true;
        if (!t.start_solid) p.o = t.end;
    }
}

void Sim::fly(Player& p, double dt) const {
    double left = dt;
    Vec original = p.v;
    std::vector<Vec> planes;
    for (int i = 0; i < 4 && len(p.v) > 0; i++) {
        Trace t = world.trace(p.o, p.o + p.v * left);
        if (t.fraction > 0) p.o = t.end;
        if (t.fraction == 1) return;
        left -= left * t.fraction;
        planes.push_back(t.normal);
        Vec v;
        bool ok = false;
        for (auto& n : planes) {
            v = p.v - n * dot(p.v, n);
            ok = true;
            for (auto& m : planes)
                if (dot(v, m) < -1e-6) ok = false;
            if (ok) break;
        }
        if (!ok) {
            if (planes.size() != 2) {
                p.v = {};
                return;
            }
            Vec d = cross(planes[0], planes[1]);
            double l = len(d);
            if (l < 1e-6) {
                p.v = {};
                return;
            }
            d = d * (1 / l);
            v = d * dot(d, p.v);
        }
        p.v = v;
        if (dot(p.v, original) <= 0) {
            p.v = {};
            return;
        }
    }
}

void Sim::step(Player& p, Vec wish, bool jump, bool breach) const {
    const double dt = frame;
    Vec base = p.base;
    if (len(base) == 0 && len(p.last_base) > 0) p.v = p.v + p.last_base;
    p.last_base = base;
    categorize(p);
    Vec w{wish.x, wish.y, 0};
    double wish_speed = len(w) > 0 ? 270 : 0;
    if (wish_speed) w = nrm(w);
    p.v.z -= p.gravity * sv_gravity * .5 * dt;
    p.v.z += p.push * dt;
    if (jump && p.on_ground) {
        p.on_ground = false;
        p.v.z = std::sqrt(2 * 800 * 45.);
        p.v.z -= p.gravity * sv_gravity * .5 * dt;
    }
    auto accelerate = [&](double cap, double a) {
        double add = std::min(wish_speed, cap) - dot(p.v, w);
        if (add <= 0 || !wish_speed) return;
        p.v = p.v + w * std::min(add, a * dt * wish_speed);
    };
    if (p.on_ground) {
        p.v.z = 0;
        double s = len(p.v);
        if (s > .1) {
            double ns = std::max(0., s - std::max(s, 100.) * 4 * dt);
            p.v = p.v * (ns / s);
        }
        accelerate(1e9, 10);
        p.v.z = 0;
        Vec o = p.o;
        Trace t = world.trace(p.o, p.o + p.v * dt);
        if (t.fraction == 1) p.o = t.end;
        else {
            Player flat = p;
            fly(flat, dt);
            Player stepped = p;
            Trace up = world.trace(stepped.o, stepped.o + Vec{0, 0, 18});
            stepped.o = up.end;
            fly(stepped, dt);
            Trace down = world.trace(stepped.o, stepped.o - Vec{0, 0, 18});
            if (down.fraction < 1 && down.normal.z >= .7) {
                stepped.o = down.end;
                Vec da = flat.o - o, db = stepped.o - o;
                p = (da.x * da.x + da.y * da.y > db.x * db.x + db.y * db.y) ? flat : stepped;
            } else p = flat;
        }
    } else {
        accelerate(30, 10);
        p.v = p.v + base;
        fly(p, dt);
        p.v = p.v - base;
    }
    bool was_on_ground = p.on_ground;
    double vz = p.v.z;
    categorize(p);
    if (!p.on_ground) p.v.z -= p.gravity * sv_gravity * .5 * dt;
    else {
        if (!was_on_ground) p.fall = std::max(p.fall, -vz);
        p.v.z = 0;
    }
    touch(p, breach);
}

Player Sim::run(Vec start, double seconds, const Control& control, bool breach) const {
    Player p;
    p.o = start;
    touch(p, breach);
    for (double t = 0; t < seconds && !p.dead; t += frame) {
        Vec wish;
        bool jump = false;
        control(p, t, wish, jump);
        step(p, wish, jump, breach);
    }
    return p;
}
