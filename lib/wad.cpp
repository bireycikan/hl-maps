#include "wad.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <map>
#include "mapfile.h"

using RGB = std::array<int, 3>;

struct ColorCount {
    RGB color;
    long long count;
};

struct Box {
    std::vector<ColorCount> colors;
    int spread = 0, axis = 0;
    long long total = 0;
};

static int channel_byte(double v) { return (int)std::clamp(std::lround(v), 0L, 255L); }

static Box make_box(std::vector<ColorCount> colors) {
    Box b;
    b.colors = std::move(colors);
    for (int i = 0; i < 3; i++) {
        int lo = 255, hi = 0;
        for (auto& c : b.colors) {
            lo = std::min(lo, c.color[i]);
            hi = std::max(hi, c.color[i]);
        }
        if (hi - lo >= b.spread) {
            b.spread = hi - lo;
            b.axis = i;
        }
    }
    for (auto& c : b.colors) b.total += c.count;
    return b;
}

static std::vector<RGB> median_cut(const std::vector<RGB>& pixels, int size) {
    std::map<RGB, long long> counts;
    for (auto& p : pixels) counts[p]++;
    std::vector<ColorCount> all;
    for (auto& [color, n] : counts) all.push_back({color, n});
    std::vector<Box> boxes{make_box(all)};
    while ((int)boxes.size() < size) {
        auto widest = std::max_element(boxes.begin(), boxes.end(), [](const Box& a, const Box& b) {
            return a.spread * std::pow((double)a.total, .35) < b.spread * std::pow((double)b.total, .35);
        });
        if (widest->spread == 0) break;
        std::vector<ColorCount> colors = widest->colors;
        int axis = widest->axis;
        std::stable_sort(colors.begin(), colors.end(), [axis](const ColorCount& a, const ColorCount& b) { return a.color[axis] < b.color[axis]; });
        long long half = 0;
        size_t m = 1;
        for (; m < colors.size() - 1; m++) {
            half += colors[m - 1].count;
            if (half * 2 >= widest->total) break;
        }
        *widest = make_box(std::vector<ColorCount>(colors.begin(), colors.begin() + m));
        boxes.push_back(make_box(std::vector<ColorCount>(colors.begin() + m, colors.end())));
    }
    std::vector<RGB> palette;
    for (auto& b : boxes) {
        RGB col;
        for (int i = 0; i < 3; i++) {
            long long sum = 0;
            for (auto& c : b.colors) sum += (long long)c.color[i] * c.count;
            col[i] = channel_byte((double)sum / b.total);
        }
        palette.push_back(col);
    }
    return palette;
}

static void put32(std::vector<unsigned char>& out, uint32_t v) {
    for (int k = 0; k < 4; k++) out.push_back((v >> (8 * k)) & 255);
}

static void put_name(std::vector<unsigned char>& out, const std::string& name) {
    for (int k = 0; k < 16; k++) out.push_back(k < (int)name.size() ? name[k] : 0);
}

struct Miptex {
    std::vector<unsigned char> data;
    std::vector<RGB> palette;
    std::vector<unsigned char> level0;
};

static Miptex miptex(const std::string& name, const Canvas& t) {
    bool masked = !t.transparent.empty();
    std::vector<RGB> opaque_pixels;
    for (int p = 0; p < t.w * t.h; p++)
        if (!masked || !t.transparent[p]) opaque_pixels.push_back({channel_byte(t.px[p].r), channel_byte(t.px[p].g), channel_byte(t.px[p].b)});
    Miptex mip;
    mip.palette = median_cut(opaque_pixels, masked ? 255 : 256);
    std::map<RGB, int> nearest_cache;
    auto nearest = [&](RGB k) {
        auto it = nearest_cache.find(k);
        if (it != nearest_cache.end()) return it->second;
        int best = 0;
        long long best_d = -1;
        for (int i = 0; i < (int)mip.palette.size(); i++) {
            long long d = 0;
            for (int j = 0; j < 3; j++) d += (long long)(mip.palette[i][j] - k[j]) * (mip.palette[i][j] - k[j]);
            if (best_d < 0 || d < best_d) {
                best_d = d;
                best = i;
            }
        }
        return nearest_cache[k] = best;
    };
    std::vector<std::vector<unsigned char>> levels;
    for (int m = 0; m < 4; m++) {
        int s = 1 << m;
        std::vector<unsigned char> out;
        for (int y = 0; y < t.h; y += s)
            for (int x = 0; x < t.w; x += s) {
                Color sum;
                int cells = 0, opaque = 0;
                for (int yy = y; yy < y + s; yy++)
                    for (int xx = x; xx < x + s; xx++) {
                        cells++;
                        if (masked && t.transparent[yy * t.w + xx]) continue;
                        const Color& c = t.at(xx, yy);
                        sum = {sum.r + c.r, sum.g + c.g, sum.b + c.b};
                        opaque++;
                    }
                if (masked && opaque * 2 < cells) {
                    out.push_back(255);
                    continue;
                }
                out.push_back(nearest({channel_byte(sum.r / opaque), channel_byte(sum.g / opaque), channel_byte(sum.b / opaque)}));
            }
        levels.push_back(out);
    }
    mip.level0 = levels[0];
    mip.palette.resize(256, RGB{0, 0, 0});
    if (masked) mip.palette[255] = {0, 0, 255};
    std::vector<unsigned char>& d = mip.data;
    put_name(d, name);
    put32(d, t.w);
    put32(d, t.h);
    uint32_t offset = 40;
    for (auto& l : levels) {
        put32(d, offset);
        offset += l.size();
    }
    for (auto& l : levels) d.insert(d.end(), l.begin(), l.end());
    d.push_back(0);
    d.push_back(1);
    for (auto& c : mip.palette)
        for (int v : c) d.push_back(v);
    while (d.size() % 4) d.push_back(0);
    return mip;
}

size_t write_wad(const std::vector<NamedTexture>& textures, const std::string& path, const std::string& texture_dir) {
    std::filesystem::create_directories(texture_dir);
    std::vector<unsigned char> body, entries;
    uint32_t pos = 12;
    for (auto& [name, t] : textures) {
        Miptex mip = miptex(name, t);
        put32(entries, pos);
        put32(entries, mip.data.size());
        put32(entries, mip.data.size());
        for (unsigned char b : {0x43, 0, 0, 0}) entries.push_back(b);
        put_name(entries, name);
        body.insert(body.end(), mip.data.begin(), mip.data.end());
        pos += mip.data.size();
        FILE* f = std::fopen((texture_dir + "/" + texture_file_name(name) + ".ppm").c_str(), "wb");
        std::fprintf(f, "P6\n%d %d\n255\n", t.w, t.h);
        for (unsigned char i : mip.level0)
            for (int v : mip.palette[i]) std::fputc(v, f);
        std::fclose(f);
    }
    std::vector<unsigned char> head = {'W', 'A', 'D', '3'};
    put32(head, textures.size());
    put32(head, pos);
    FILE* f = std::fopen(path.c_str(), "wb");
    std::fwrite(head.data(), 1, head.size(), f);
    std::fwrite(body.data(), 1, body.size(), f);
    std::fwrite(entries.data(), 1, entries.size(), f);
    std::fclose(f);
    return pos;
}
