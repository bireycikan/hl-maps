#pragma once
#include <string>
#include <vector>

struct Color {
    double r = 0, g = 0, b = 0;
    double operator[](int i) const { return i == 0 ? r : i == 1 ? g : b; }
    Color scaled(double k) const { return {r * k, g * k, b * k}; }
    Color capped() const;
};

class Canvas {
public:
    int w, h;
    std::vector<Color> px;
    std::vector<unsigned char> transparent;

    Canvas(int w, int h, Color fill = {});
    Color& at(int x, int y) { return px[y * w + x]; }
    const Color& at(int x, int y) const { return px[y * w + x]; }
    void scale(int x, int y, double k);
    void rect(int x0, int y0, int x1, int y1, Color c, double a = 1.0);
    void shade(int x0, int y0, int x1, int y1, double k);
    void bevel(int x0, int y0, int x1, int y1, double hi = 1.35, double lo = 0.6);
    void plate(int x0, int y0, int x1, int y1, Color c, bool rivets = true, bool inset = false);
    void grime(unsigned seed, double amount = 0.10, int streaks = 10);
    void text(int x, int y, const std::string& s, Color c, int scale = 2);
};

struct NamedTexture {
    std::string name;
    Canvas canvas;
};

void add_tool_textures(std::vector<NamedTexture>& textures);
