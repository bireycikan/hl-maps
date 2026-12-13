#pragma once
#include <string>
#include <vector>
#include "bsp.h"

struct Probe {
    std::string name;
    Vec pos;
};

extern const std::vector<Probe> aphelion_probes;

void check_limits(const Bsp& b);
void check_textures(const Bsp& b);
void check_links(const Bsp& b);
void check_placement(const Bsp& b);
void check_lighting(const Bsp& b, const std::vector<Probe>& probes);
void check_resources(const Bsp& b, const std::string& bsp_path, const std::string& game);
