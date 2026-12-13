#include "canvas.h"
#include <algorithm>
#include <array>
#include <map>
#include "random.h"

Color Color::capped() const { return {std::min(r, 255.0), std::min(g, 255.0), std::min(b, 255.0)}; }

Canvas::Canvas(int w, int h, Color fill) : w(w), h(h), px(w * h, fill) {}

void Canvas::scale(int x, int y, double k) { at(x, y) = at(x, y).scaled(k); }

void Canvas::rect(int x0, int y0, int x1, int y1, Color c, double a) {
    for (int y = std::max(0, y0); y < std::min(h, y1); y++)
        for (int x = std::max(0, x0); x < std::min(w, x1); x++) {
            Color& q = at(x, y);
            q = {q.r + (c.r - q.r) * a, q.g + (c.g - q.g) * a, q.b + (c.b - q.b) * a};
        }
}

void Canvas::shade(int x0, int y0, int x1, int y1, double k) {
    for (int y = std::max(0, y0); y < std::min(h, y1); y++)
        for (int x = std::max(0, x0); x < std::min(w, x1); x++) scale(x, y, k);
}

void Canvas::bevel(int x0, int y0, int x1, int y1, double hi, double lo) {
    shade(x0, y0, x1, y0 + 1, hi);
    shade(x0, y0 + 1, x0 + 1, y1, hi);
    shade(x0, y1 - 1, x1, y1, lo);
    shade(x1 - 1, y0, x1, y1 - 1, lo);
}

void Canvas::plate(int x0, int y0, int x1, int y1, Color c, bool rivets, bool inset) {
    rect(x0, y0, x1, y1, c);
    if (inset) bevel(x0, y0, x1, y1, 0.6, 1.35);
    else bevel(x0, y0, x1, y1, 1.35, 0.6);
    if (rivets && x1 - x0 > 20 && y1 - y0 > 20)
        for (int x : {x0 + 4, x1 - 6})
            for (int y : {y0 + 4, y1 - 6}) {
                shade(x, y, x + 2, y + 2, 1.5);
                shade(x + 1, y + 1, x + 2, y + 2, 0.45);
            }
}

void Canvas::grime(unsigned seed, double amount, int streaks) {
    Random r(seed);
    std::vector<std::vector<double>> grids;
    for (int n : {4, 8, 16}) {
        std::vector<double> g(n * n);
        for (auto& v : g) v = r.uniform();
        grids.push_back(g);
    }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            double v = 0;
            for (size_t k = 0; k < grids.size(); k++) {
                int n = 4 << k;
                const std::vector<double>& g = grids[k];
                double fx = (double)x / w * n, fy = (double)y / h * n;
                int ix = (int)fx, iy = (int)fy;
                double tx = fx - ix, ty = fy - iy;
                tx = tx * tx * (3 - 2 * tx);
                ty = ty * ty * (3 - 2 * ty);
                auto cell = [&](int cx, int cy) { return g[(cy % n) * n + cx % n]; };
                double top = cell(ix, iy) + (cell(ix + 1, iy) - cell(ix, iy)) * tx;
                double bottom = cell(ix, iy + 1) + (cell(ix + 1, iy + 1) - cell(ix, iy + 1)) * tx;
                v += (top * (1 - ty) + bottom * ty - .5) / (k + 1);
            }
            scale(x, y, 1 + v * amount * 2 + (r.uniform() - .5) * amount * .7);
        }
    for (int s = 0; s < streaks; s++) {
        int x = r.below(w), y = r.below(h), length = r.between(10, 50);
        for (int k = 0; k < length && y + k < h; k++) scale(x, y + k, 1 - .18 * (1 - (double)k / length));
    }
}

static const std::map<char, std::array<int, 7>>& font() {
    static const std::map<char, std::array<int, 7>> glyphs = {
        {' ', {0, 0, 0, 0, 0, 0, 0}},        {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}},
        {'C', {14, 17, 16, 16, 16, 17, 14}}, {'D', {30, 17, 17, 17, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}},
        {'F', {31, 16, 16, 30, 16, 16, 16}}, {'G', {14, 17, 16, 23, 17, 17, 14}}, {'H', {17, 17, 17, 31, 17, 17, 17}},
        {'I', {14, 4, 4, 4, 4, 4, 14}},      {'J', {7, 2, 2, 2, 2, 18, 12}},      {'K', {17, 18, 20, 24, 20, 18, 17}},
        {'L', {16, 16, 16, 16, 16, 16, 31}}, {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 25, 21, 19, 17, 17, 17}},
        {'O', {14, 17, 17, 17, 17, 17, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}}, {'R', {30, 17, 17, 30, 20, 18, 17}},
        {'S', {15, 16, 16, 14, 1, 1, 30}},   {'T', {31, 4, 4, 4, 4, 4, 4}},       {'U', {17, 17, 17, 17, 17, 17, 14}},
        {'V', {17, 17, 17, 17, 17, 10, 4}},  {'Y', {17, 17, 10, 4, 4, 4, 4}},     {'Z', {31, 1, 2, 4, 8, 16, 31}},
        {'0', {14, 17, 19, 21, 25, 17, 14}}, {'1', {4, 12, 4, 4, 4, 4, 14}},      {'2', {14, 17, 1, 6, 8, 16, 31}},
        {'3', {30, 1, 1, 14, 1, 1, 30}},     {'-', {0, 0, 0, 31, 0, 0, 0}},       {'>', {8, 4, 2, 1, 2, 4, 8}},
        {'!', {4, 4, 4, 4, 4, 0, 4}}};
    return glyphs;
}

void Canvas::text(int x, int y, const std::string& s, Color c, int sc) {
    for (char ch : s) {
        const auto& rows = font().at(ch);
        for (int r = 0; r < 7; r++)
            for (int b = 0; b < 5; b++)
                if (rows[r] >> (4 - b) & 1) rect(x + b * sc, y + r * sc, x + (b + 1) * sc, y + (r + 1) * sc, c);
        x += 6 * sc;
    }
}

void add_tool_textures(std::vector<NamedTexture>& textures) {
    textures.push_back({"sky", Canvas(16, 16, {60, 120, 200})});
    textures.push_back({"NULL", Canvas(16, 16, {255, 0, 255})});
    textures.push_back({"AAATRIGGER", Canvas(16, 16, {220, 120, 20})});
    textures.push_back({"CLIP", Canvas(16, 16, {200, 40, 40})});
}
