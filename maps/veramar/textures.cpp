#include <cmath>
#include <string>
#include "map_program.h"

static const Color coral{226, 128, 108}, mint{140, 204, 180}, cream{226, 210, 178}, gold{255, 196, 92}, pink{255, 84, 168}, cyan{70, 220, 250};

static Canvas tiled(Color base, int tile_w, int tile_h, unsigned seed) {
    Canvas t(128, 128, base);
    for (int y = 0; y < 128; y += tile_h)
        for (int x = 0; x < 128; x += tile_w) t.bevel(x, y, x + tile_w, y + tile_h, 1.15, .75);
    t.grime(seed, .08, 0);
    return t;
}

static Canvas glowing(Color c) {
    Canvas t(32, 32, Color{c.r * .45 + 150, c.g * .45 + 150, c.b * .45 + 150}.capped());
    t.bevel(0, 0, 32, 32, .6, .5);
    return t;
}

static Canvas button(Color c) {
    Canvas t(64, 64, {70, 72, 80});
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
            if (std::hypot(x - 31.5, y - 31.5) < 24) t.at(x, y) = c;
    return t;
}

static Canvas charger(Color c, bool health) {
    Canvas t(32, 48, {96, 100, 112});
    t.rect(4, 4, 28, 28, {16, 18, 24});
    t.rect(14, 8, 18, 24, c);
    if (health) t.rect(8, 14, 24, 18, c);
    return t;
}

std::vector<NamedTexture> map_textures() {
    std::vector<NamedTexture> T;
    T.push_back({"vm_road", tiled({86, 84, 94}, 128, 128, 1)});
    T.push_back({"vm_concrete", tiled({158, 152, 148}, 64, 64, 2)});
    T.push_back({"vm_water", tiled({56, 160, 168}, 128, 128, 3)});
    T.push_back({"vm_swamp", tiled({84, 96, 58}, 128, 128, 4)});
    T.push_back({"vm_coral", tiled(coral, 64, 128, 5)});
    T.push_back({"vm_mint", tiled(mint, 64, 128, 6)});
    T.push_back({"vm_cream", tiled(cream, 64, 128, 7)});
    T.push_back({"vm_marble", tiled({200, 194, 190}, 64, 64, 8)});
    T.push_back({"vm_ceil", tiled({120, 114, 112}, 64, 64, 9)});
    T.push_back({"vm_roof", tiled({112, 98, 94}, 64, 64, 10)});
    T.push_back({"vm_timber", tiled({142, 106, 74}, 16, 128, 11)});
    T.push_back({"vm_tin", tiled({124, 136, 138}, 8, 128, 12)});
    T.push_back({"vm_brick", tiled({122, 92, 80}, 32, 16, 13)});
    T.push_back({"vm_steel", tiled({112, 120, 136}, 64, 64, 14)});
    T.push_back({"vm_shutter", tiled({150, 92, 70}, 128, 8, 15)});
    T.push_back({"vm_trim", tiled({178, 168, 160}, 32, 32, 16)});
    T.push_back({"vm_crate", tiled({166, 126, 78}, 64, 64, 17)});
    T.push_back({"vm_dark", tiled({44, 40, 56}, 64, 64, 18)});
    T.push_back({"vm_chev1", Canvas(16, 16, {255, 176, 40})});
    T.push_back({"vm_chev2", Canvas(16, 16, {255, 104, 84})});
    T.push_back({"vm_chev3", Canvas(16, 16, {236, 24, 60})});
    T.push_back({"~vm_white", glowing({215, 225, 255})});
    T.push_back({"~vm_gold", glowing(gold)});
    T.push_back({"~vm_pink", glowing(pink)});
    T.push_back({"~vm_cyan", glowing(cyan)});
    T.push_back({"+0vm_btn", button({255, 150, 40})});
    T.push_back({"+Avm_btn", button({255, 40, 40})});
    T.push_back({"+0vm_hp", charger({255, 48, 44}, true)});
    T.push_back({"+Avm_hp", charger({70, 20, 20}, true)});
    T.push_back({"+0vm_hev", charger(gold, false)});
    T.push_back({"+Avm_hev", charger({70, 54, 24}, false)});
    add_tool_textures(T);
    return T;
}
