#pragma once
#include <string>
#include <vector>
#include "canvas.h"

size_t write_wad(const std::vector<NamedTexture>& textures, const std::string& path, const std::string& texture_dir);
