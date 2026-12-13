#pragma once
#include <string>
#include <vector>

struct Image {
    int w = 0, h = 0;
    std::vector<unsigned char> rgb;
};

bool read_ppm(const std::string& path, Image& im);
void write_ppm(const std::string& path, const Image& im);
bool read_tga(const std::string& path, Image& im);
void write_tga(const std::string& path, const Image& im);
