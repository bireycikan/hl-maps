#pragma once
#include <vector>
#include "canvas.h"
#include "map_writer.h"
#include "vec.h"

Vec sky_shade(Vec direction);
std::vector<NamedTexture> map_textures();
MapWriter build_map();
