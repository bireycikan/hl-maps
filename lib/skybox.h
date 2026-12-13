#pragma once
#include <string>
#include "image.h"
#include "vec.h"

struct SkyFace {
    const char* suffix;
    Vec forward, right, up;
};

extern const SkyFace sky_faces[6];

void write_skybox(const std::string& prefix, Vec (*shade)(Vec direction));

struct Skybox {
    Image faces[6];
    bool load(const std::string& prefix);
    Vec sample(Vec d) const;
};
