#include "image.h"
#include <cstdio>
#include <fstream>

bool read_ppm(const std::string& path, Image& im) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::string magic;
    int maxval;
    f >> magic >> im.w >> im.h >> maxval;
    f.get();
    im.rgb.resize(im.w * im.h * 3);
    f.read(reinterpret_cast<char*>(im.rgb.data()), im.rgb.size());
    return true;
}

void write_ppm(const std::string& path, const Image& im) {
    FILE* f = std::fopen(path.c_str(), "wb");
    std::fprintf(f, "P6\n%d %d\n255\n", im.w, im.h);
    std::fwrite(im.rgb.data(), 1, im.rgb.size(), f);
    std::fclose(f);
}

bool read_tga(const std::string& path, Image& im) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    unsigned char header[18];
    f.read(reinterpret_cast<char*>(header), 18);
    im.w = header[12] | header[13] << 8;
    im.h = header[14] | header[15] << 8;
    im.rgb.resize(im.w * im.h * 3);
    for (int y = im.h - 1; y >= 0; y--)
        for (int x = 0; x < im.w; x++) {
            char bgr[3];
            f.read(bgr, 3);
            for (int k = 0; k < 3; k++) im.rgb[(y * im.w + x) * 3 + k] = bgr[2 - k];
        }
    return true;
}

void write_tga(const std::string& path, const Image& im) {
    unsigned char header[18] = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                (unsigned char)(im.w & 255), (unsigned char)(im.w >> 8),
                                (unsigned char)(im.h & 255), (unsigned char)(im.h >> 8), 24, 0};
    std::vector<unsigned char> body;
    body.reserve(im.rgb.size());
    for (int y = im.h - 1; y >= 0; y--)
        for (int x = 0; x < im.w; x++)
            for (int k = 2; k >= 0; k--) body.push_back(im.rgb[(y * im.w + x) * 3 + k]);
    FILE* f = std::fopen(path.c_str(), "wb");
    std::fwrite(header, 1, 18, f);
    std::fwrite(body.data(), 1, body.size(), f);
    std::fclose(f);
}
