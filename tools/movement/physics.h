#pragma once
#include <functional>
#include <vector>
#include "trace.h"

enum class TriggerKind { None, Gravity, Push, BreachPush, Fatal };

struct Trigger {
    Hull hull;
    TriggerKind kind = TriggerKind::None;
    double value = 0;
    Vec dir;
};

struct Player {
    Vec o, v;
    bool on_ground = false;
    double gravity = 1;
    double push = 0;
    Vec base, last_base;
    bool dead = false;
    double fall = 0;
};

using Control = std::function<void(Player&, double time, Vec& wish, bool& jump)>;

struct Sim {
    PlayerWorld world;
    std::vector<Trigger> triggers;
    void build(const MapData& map);
    void touch(Player& p, bool breach) const;
    Player run(Vec start, double seconds, const Control& control, bool breach = false) const;

private:
    void categorize(Player& p) const;
    void fly(Player& p, double dt) const;
    void step(Player& p, Vec wish, bool jump, bool breach) const;
};
