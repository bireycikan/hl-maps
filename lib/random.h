#pragma once
#include <cstdint>
#include <random>

class Random {
public:
    explicit Random(uint32_t seed) : engine(seed) {}
    double uniform() { return engine() / 4294967296.0; }
    int below(int n) { return static_cast<int>(uniform() * n); }
    int between(int lo, int hi) { return lo + below(hi - lo); }

private:
    std::mt19937 engine;
};
