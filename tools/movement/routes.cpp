#include <cmath>
#include <cstdio>
#include <stdexcept>
#include "checks.h"
#include "records.h"

namespace {

struct Condition {
    enum Kind { Ground, Air, Alive, Dead, Stage, After, Above, Below, Near } kind;
    int axis = 0;
    double value = 0;

    bool holds(const Player& p, double t, int stage) const {
        switch (kind) {
        case Ground: return p.on_ground;
        case Air: return !p.on_ground;
        case Alive: return !p.dead;
        case Dead: return p.dead;
        case Stage: return stage == (int)value;
        case After: return t > value;
        case Above: return p.o[axis] > value;
        case Below: return p.o[axis] < value;
        case Near: return std::fabs(p.o[axis] - value) < 3;
        }
        return false;
    }
};

using Conditions = std::vector<Condition>;

bool all_hold(const Conditions& cs, const Player& p, double t, int stage) {
    for (auto& c : cs)
        if (!c.holds(p, t, stage)) return false;
    return true;
}

struct Move {
    enum Kind { Stand, Walk, Toward } kind = Stand;
    double a = 0, b = 0;
    Conditions when;
};

struct StageStep {
    int from, to;
    Conditions when;
};

struct Route {
    bool report = false;
    std::string name;
    Vec start;
    double seconds = 4;
    bool breach = false;
    std::vector<StageStep> stages;
    std::vector<Move> moves;
    std::vector<Conditions> jumps, crouches;
    Conditions expect;
};

Condition parse_condition(const std::string& w, const std::string& where) {
    if (w == "ground") return {Condition::Ground};
    if (w == "air") return {Condition::Air};
    if (w == "alive") return {Condition::Alive};
    if (w == "dead") return {Condition::Dead};
    if (w.rfind("stage=", 0) == 0) return {Condition::Stage, 0, std::stod(w.substr(6))};
    if (w.size() > 2 && w[0] == 't' && w[1] == '>') return {Condition::After, 0, std::stod(w.substr(2))};
    if (w.size() > 2 && (w[0] == 'x' || w[0] == 'y' || w[0] == 'z')) {
        int axis = w[0] - 'x';
        double v = std::stod(w.substr(2));
        if (w[1] == '>') return {Condition::Above, axis, v};
        if (w[1] == '<') return {Condition::Below, axis, v};
        if (w[1] == '~') return {Condition::Near, axis, v};
    }
    throw std::runtime_error(where + ": unknown condition " + w);
}

Conditions parse_conditions(const Record& r, size_t from) {
    Conditions cs;
    for (size_t i = from; i < r.words.size(); i++) cs.push_back(parse_condition(r.words[i], r.where));
    return cs;
}

size_t after_when(const Record& r, size_t from) {
    if (from >= r.words.size()) return from;
    if (r.words[from] != "when") throw std::runtime_error(r.where + ": expected 'when'");
    return from + 1;
}

struct RoutesFile {
    std::vector<Route> routes;
    std::vector<ClosedPlace> closed;
};

RoutesFile read_routes(const std::string& path) {
    RoutesFile file;
    std::vector<Route>& routes = file.routes;
    for (const Record& r : read_records(path)) {
        const std::string& key = r.words[0];
        if (key == "check" || key == "report") {
            routes.push_back({});
            routes.back().report = key == "report";
            routes.back().name = r.rest(1);
            continue;
        }
        if (key == "closed") {
            file.closed.push_back({r.rest(7), {r.number(1), r.number(2), r.number(3)}, {r.number(4), r.number(5), r.number(6)}});
            continue;
        }
        if (routes.empty()) throw std::runtime_error(r.where + ": a route starts with 'check' or 'report'");
        Route& route = routes.back();
        if (key == "start") route.start = {r.number(1), r.number(2), r.number(3)};
        else if (key == "time") route.seconds = r.number(1);
        else if (key == "breach") route.breach = true;
        else if (key == "stage") route.stages.push_back({(int)r.number(1), (int)r.number(2), parse_conditions(r, after_when(r, 3))});
        else if (key == "jump") route.jumps.push_back(parse_conditions(r, after_when(r, 1)));
        else if (key == "crouch") route.crouches.push_back(parse_conditions(r, after_when(r, 1)));
        else if (key == "expect") route.expect = parse_conditions(r, 1);
        else if (key == "move") {
            Move m;
            size_t next = 2;
            const std::string& how = r.words.at(1);
            if (how == "walk" || how == "toward") {
                m.kind = how == "walk" ? Move::Walk : Move::Toward;
                m.a = r.number(2);
                m.b = r.number(3);
                next = 4;
            } else if (how != "stand") throw std::runtime_error(r.where + ": move stand, walk or toward");
            m.when = parse_conditions(r, after_when(r, next));
            route.moves.push_back(m);
        } else throw std::runtime_error(r.where + ": unknown line " + key);
    }
    return file;
}

Vec steer(const Player& p, Vec target) {
    Vec d = target - p.o;
    d.z = 0;
    Vec w = d - Vec{p.v.x, p.v.y, 0} * .35;
    w.z = 0;
    return len(w) < 3 ? Vec{} : w;
}

}

std::vector<ClosedPlace> check_routes(const Sim& sim, const std::string& path) {
    std::puts("player movement:");
    RoutesFile file = read_routes(path);
    for (const Route& route : file.routes) {
        int stage = 0;
        Player p = sim.run(route.start, route.seconds, [&](const Player& p, double t, Input& input) {
            for (auto& s : route.stages)
                if (stage == s.from && all_hold(s.when, p, t, stage)) stage = s.to;
            for (auto& m : route.moves)
                if (all_hold(m.when, p, t, stage)) {
                    if (m.kind == Move::Walk) input.wish = {m.a, m.b, 0};
                    if (m.kind == Move::Toward) input.wish = steer(p, {m.a, m.b, 0});
                    break;
                }
            for (auto& j : route.jumps)
                if (all_hold(j, p, t, stage)) input.jump = true;
            for (auto& c : route.crouches)
                if (all_hold(c, p, t, stage)) input.crouch = true;
        }, route.breach);
        if (route.report) {
            sim.touch(p, false);
            std::printf("  info: %s ends at %.0f %.0f %.0f, gravity %.2f\n", route.name.c_str(), p.o.x, p.o.y, p.height(), p.gravity);
        } else expect(route.name.c_str(), all_hold(route.expect, p, route.seconds, stage), p);
    }
    return file.closed;
}
