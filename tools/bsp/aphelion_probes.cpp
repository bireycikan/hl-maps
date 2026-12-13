#include "checks.h"

const std::vector<Probe> aphelion_probes = {
    {"reactor pit", {0, -150, 40}},         {"reactor bridge", {200, 0, 230}},      {"control gallery", {0, 520, 230}},
    {"charger deck", {0, -480, 230}},       {"ring east", {450, 0, 230}},           {"ring west", {-450, 0, 230}},
    {"lower tunnel east", {450, 0, 40}},    {"lower tunnel west", {-450, 0, 40}},   {"upper deck", {0, -480, 420}},
    {"upper balcony east", {450, -200, 420}}, {"EVA pier", {192, 760, 230}},        {"gauss island", {0, 824, 230}},
    {"lift east", {592, 0, 200}},           {"stairwell", {0, -570, 380}},
};
