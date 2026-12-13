#pragma once
#include <functional>
#include <vector>
#include "trace.h"

enum class TriggerKind { None, Gravity, Push, BreachPush, Fatal };

struct Trigger {
    Hull standing, crouching;
    TriggerKind kind = TriggerKind::None;
    double value = 0;
    Vec dir;
};

struct Player {
    Vec o, v;
    bool on_ground = false;
    bool crouched = false;
    double height() const { return o.z - (crouched ? crouching_half_size.z : standing_half_size.z); }
    double gravity = 1;
    double push = 0;
    Vec base, last_base;
    bool dead = false;
    double fall = 0;
};

struct Input {
    Vec wish;
    bool jump = false;
    bool crouch = false;
};

using Control = std::function<void(const Player&, double time, Input& input)>;

struct Sim {
    PlayerWorld standing[2], crouching[2];
    std::vector<Trigger> triggers;
    void build(const MapData& map);
    void touch(Player& p, bool breach) const;
    Player run(Vec start, double seconds, const Control& control, bool breach = false) const;

private:
    const PlayerWorld& world(const Player& p, bool breach) const { return p.crouched ? crouching[breach] : standing[breach]; }
    void categorize(Player& p, bool breach) const;
    void crouch(Player& p, bool wanted, bool breach) const;
    void fly(Player& p, double dt, bool breach) const;
    void step(Player& p, const Input& input, bool breach) const;
};
