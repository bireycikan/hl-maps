#include <cstdlib>
#include <string>
#include "carver.h"
#include "map_program.h"

namespace {

const RGBi warm{255, 186, 116}, cool{196, 220, 255}, cyan{60, 200, 255}, alarm_red{255, 36, 24};
const RGBi violet{200, 150, 255}, green{170, 255, 205};

const std::vector<Extent> bay_openings = {
    {320, -64, 192, 352, 64, 320},   {-352, -64, 192, -320, 64, 320},   {-64, 320, 192, 64, 352, 320},
    {-64, -352, 192, 64, -320, 320}, {320, -64, 0, 352, 64, 128},       {-352, -64, 0, -320, 64, 128},
    {104, 320, 240, 208, 352, 304},  {-208, 320, 240, -104, 352, 304},  {104, -352, 240, 208, -320, 304},
    {-208, -352, 240, -104, -320, 304}, {-208, -352, 384, -72, -320, 512}, {-56, -352, 384, 56, -320, 512},
    {72, -352, 384, 208, -320, 512}, {320, -64, 384, 352, 64, 512},     {-352, -64, 384, -320, 64, 512}};

Extent same(const Extent& b) { return b; }

Skin room(const std::string& zone, double z0, const char* floor = "ap_floor", bool vent = false) {
    return Skin{{"side", Tex::aligned((vent ? "ap_wallv_" : "ap_wall_") + zone, z0 + 144)}, {"+z", floor}, {"-z", "ap_ceil"}};
}

const Skin door{{"side", "ap_trim"}, {"+z", "ap_hazard"}, {"-z", "ap_trim"}};
const Skin lift_shaft{{"side", Tex::aligned("ap_hull", 192)}, {"+z", "ap_hazard"}, {"-z", "~ap_white"}};
const Skin trim_box{{"*", "ap_trim"}, {"side", "ap_trim"}};

struct Aphelion {
    MapWriter m;
    RoomCarver carver;
    std::vector<Brush> world, detail, rails;

    void shell() {
        carver.air({-320, -320, 0, 320, 320, 640}, Skin{{"side", Tex::aligned("ap_hull", 192)}, {"+z", "ap_floor"}, {"-z", "sky"}});
        carver.air({-320, 352, 192, 320, 608, 336}, room("n", 192, "ap_floor", true));
        carver.air({-320, -608, 192, 320, -352, 336}, room("s", 192, "ap_floor", true));
        carver.air({352, -608, 192, 544, 608, 336}, room("e", 192));
        carver.air({-544, -608, 192, -352, 608, 336}, room("w", 192));
        for (const Extent& b : {Extent{320, 416, 192, 352, 544, 320}, Extent{320, -544, 192, 352, -416, 320}})
            for (auto& q : both(mirx, b)) carver.air(q, door);
        for (auto [f, z] : {std::pair{same, "e"}, std::pair{rotz, "w"}}) {
            carver.air(f({352, -288, 0, 544, 224, 144}), room(z, 0, "ap_floor", true));
            carver.air(f({448, -304, 0, 544, -288, 144}), room(z, 0));
            carver.air(f({448, -544, 0, 544, -304, 192}), room(z, 0));
        }
        carver.air({-544, -608, 384, 544, -352, 528}, room("w", 384, "ap_tile"));
        for (auto& q : both(mirx, {352, -352, 384, 544, 112, 528})) carver.air(q, room("w", 384, "ap_tile"));
        carver.air({-160, -512, 528, 160, -416, 560}, Skin{{"side", "ap_trim"}, {"*", "sky"}, {"+z", "ap_tile"}, {"-z", "sky"}});
        carver.air({-128, -608, 336, 96, -528, 384}, room("s", 192));
        for (auto& q : both(mirx, {544, -48, -32, 640, 48, 544})) carver.air(q, lift_shaft);
        for (auto& b : bay_openings) carver.air(b, door);
        carver.air({-544, 640, -192, 544, 1056, 640}, Skin{{"+y", "ap_ext"}, {"*", "sky"}, {"side", "sky"}});
        for (auto& q : both(mirx, {144, 608, 192, 240, 640, 320})) carver.air(q, door);
        carver.air({-80, 608, 240, 80, 640, 304}, door);
        for (auto [f, z] : {std::pair{same, "e"}, std::pair{rotz, "w"}})
            for (const Extent& b : {Extent{352, 160, 192, 400, 192, 336}, Extent{496, -192, 192, 544, -160, 336}, Extent{496, 272, 192, 544, 304, 336}})
                carver.solid(f(b), Skin{{"*", "ap_trim"}, {"side", Tex::aligned(std::string("ap_wallv_") + z, 336)}});
    }

    void add_stairs(double x, double y, double z, int dx, int dy, double w) {
        Stairs s = stairs(x, y, z, dx, dy, w, Skin{{"*", "ap_trim"}, {"+z", "ap_deck"}, {"side", "ap_trim"}});
        detail.insert(detail.end(), s.steps.begin(), s.steps.end());
        world.push_back(s.clip);
    }

    void rail(double x0, double y0, double x1, double y1, double z) {
        Tex mesh = Tex::aligned("{ap_rail", z + 32);
        if (x0 == x1) rails.push_back(box({x0 - 1, y0, z, x0 + 1, y1, z + 32}, Skin{{"*", "ap_trim"}, {"side", "NULL"}, {"+x", mesh}, {"-x", mesh}}));
        else rails.push_back(box({x0, y0 - 1, z, x1, y0 + 1, z + 32}, Skin{{"*", "ap_trim"}, {"side", "NULL"}, {"+y", mesh}, {"-y", mesh}}));
    }

    void sign(const std::string& tex, double x, double y, double z, const std::string& d, double w = 96, double h = 24) {
        Skin t = trim_box.with(d, Tex::fitted(tex));
        double s = d[0] == '+' ? 4 : -4;
        if (d[1] == 'x') detail.push_back(box({x, y - w / 2, z - h / 2, x + s, y + w / 2, z + h / 2}, t));
        else detail.push_back(box({x - w / 2, y, z - h / 2, x + w / 2, y + s, z + h / 2}, t));
    }

    void lamp(int x, int y, int z, RGBi c, int i, const char* tex = "~ap_amber", int sx = 32, int sy = 16, int drop = 28) {
        detail.push_back(box({double(x - sx), double(y - sy), double(z - 6), double(x + sx), double(y + sy), double(z)},
                             Skin{{"*", "ap_trim"}, {"side", "ap_trim"}, {"-z", tex}}));
        m.light(x, y, z - drop, c, i);
    }

    void crate(double x, double y, double z, double s = 48) {
        detail.push_back(box({x - s / 2, y - s / 2, z, x + s / 2, y + s / 2, z + s}, Tex::fitted("ap_crate")));
    }

    void decor() {
        for (int sx : {1, -1})
            for (int sy : {1, -1}) {
                world.push_back(prism({{sx * 320., sy * 320.}, {sx * 320., sy * 224.}, {sx * 224., sy * 320.}}, 'z', 0, 640,
                                      Skin{{"*", Tex::aligned("ap_hull", 192)}, {"side", Tex::aligned("ap_hull", 192)}}));
                double c = 272;
                detail.push_back(prism({{sx * (c - 8), sy * (c + 8)}, {sx * (c + 8), sy * (c - 8)}, {sx * (c + 4), sy * (c - 12)}, {sx * (c - 12), sy * (c + 4)}},
                                       'z', 48, 336, Skin{{"*", "ap_trim"}, {"side", "~ap_cyan"}}));
                m.light(sx * 232, sy * 232, 96, cyan, 90);
                m.light(sx * 232, sy * 232, 270, cyan, 70);
                std::vector<Point2> cell;
                for (auto [p, q] : {std::pair{136, 152}, {152, 136}, {192, 136}, {208, 152}, {208, 192}, {192, 208}, {152, 208}, {136, 192}})
                    cell.push_back({double(sx * p), double(sy * q)});
                detail.push_back(prism(cell, 'z', 0, 64, Skin{{"*", "ap_hazard"}, {"side", Tex::aligned("ap_crate", 64)}, {"+z", "ap_deck"}}));
            }
        world.push_back(prism(octagon(64, 24), 'z', 0, 304, Skin{{"*", "ap_trim"}, {"side", "~ap_core"}}));
        for (auto [r, z0, z1] : {std::tuple{80, 0, 24}, {72, 96, 108}, {72, 264, 276}, {80, 296, 320}})
            detail.push_back(prism(octagon(r, 28), 'z', z0, z1, trim_box));
        detail.push_back(prism(octagon(40, 14), 'z', 320, 328, Skin{{"*", "~ap_cyan"}, {"side", "~ap_cyan"}}));

        const Skin deck{{"*", "ap_ceil"}, {"side", "ap_trim"}, {"+z", "ap_deck"}};
        const Skin edge{{"*", "ap_trim"}, {"side", "ap_trim"}, {"+z", "ap_hazard"}};
        detail.push_back(prism(octagon(128, 52), 'z', 176, 192, deck));
        for (int s : {1, -1}) {
            detail.push_back(box({s * 128., -52, 176, s * 320., 52, 192}, deck));
            detail.push_back(box({-52, s * 128., 176, 52, s * 320., 192}, deck));
            for (int e : {1, -1}) {
                detail.push_back(box({s * 128., e * 52., 176, s * 320., e * 64., 192}, edge));
                detail.push_back(box({e * 52., s * 128., 176, e * 64., s * 320., 192}, edge));
            }
            m.light(s * 200, 0, 150, warm, 70);
            m.light(0, s * 200, 150, warm, 70);
            detail.push_back(box({s * 184., -16, 172, s * 216., 16, 176}, Skin{{"*", "ap_trim"}, {"-z", "~ap_amber"}}));
            detail.push_back(box({-16, s * 184., 172, 16, s * 216., 176}, Skin{{"*", "ap_trim"}, {"-z", "~ap_amber"}}));
        }
        const Skin lip{{"*", "ap_ceil"}, {"side", "ap_hazard"}, {"+z", "ap_tile"}};
        detail.push_back(box({-208, -320, 368, 208, -256, 384}, lip));
        for (int s : {1, -1}) detail.push_back(box({s * 256., -80, 368, s * 320., 80, 384}, lip));
        for (int s : {1, -1}) {
            detail.push_back(box({-224, s * 304., 604, 224, s * 320., 620}, "ap_trim"));
            detail.push_back(box({s * 304., -224, 604, s * 320., 224, 620}, "ap_trim"));
        }
        add_stairs(448, -288, 0, 0, -1, 96);
        add_stairs(-544, 288, 0, 0, 1, 96);
        add_stairs(128, -608, 192, -1, 0, 80);
        rail(448, -544, 448, -304, 192);
        rail(-448, 304, -448, 544, 192);
        rail(448, -304, 544, -304, 192);
        rail(-544, 304, -448, 304, 192);
        rail(-128, -528, 96, -528, 384);
        rail(96, -608, 96, -528, 384);

        detail.push_back(box({-56, 448, 192, 56, 480, 232}, Skin{{"*", "ap_trim"}, {"side", "ap_wallv_n"}, {"-y", "ap_hazard"}, {"+z", "ap_tile"}}));
        for (int s : {1, -1})
            detail.push_back(box({s * 20., 452, 232, s * 52., 460, 256}, trim_box.with("+y", Tex::fitted("~ap_screen")).with("-y", "ap_trim")));
        for (int s : {1, -1}) {
            detail.push_back(box({s * 88., 600, 232, s * 136., 608, 280}, Skin{{"*", "ap_trim"}, {"-y", Tex::fitted("~ap_screen")}, {"side", "ap_trim"}}));
            lamp(s * 200, 480, 336, cool, 150, "~ap_white");
            lamp(s * 72, 544, 336, cool, 110, "~ap_white");
            sign("ap_sg_airlock", s * 192, 608, 328, "-y", 64, 16);
            sign("ap_sg_control", s * 352, 384, 288, s > 0 ? "+x" : "-x", 56, 16);
            crate(s * 288, 384, 192);
        }
        m.light(0, 464, 290, warm, 80);

        for (int s : {1, -1}) {
            lamp(s * 216, -480, 336, green, 130, "~ap_white");
            crate(s * 288, -576, 192);
            crate(s * 288, -576, 240, 32);
            sign("ap_sg_charge", s * 352, -384, 288, s > 0 ? "+x" : "-x", 56, 16);
        }
        lamp(0, -440, 336, green, 130, "~ap_white");
        m.light(200, -580, 250, warm, 60);
        m.light(-200, -580, 250, warm, 60);

        for (auto [s, d] : {std::pair{1, "-x"}, std::pair{-1, "+x"}}) {
            for (int y : {-448, -256, 96, 448}) lamp(std::abs(y) < 400 ? s * 448 : s * 400, s * y, 336, warm, 140, "~ap_amber", 16, 40);
            for (int y : {-176, 0, 160}) lamp(s * 448, s * y, 144, warm, 120, "~ap_amber", 16, 32);
            m.light(s * 496, -s * 340, 110, warm, 80);
            m.light(s * 496, -s * 480, 280, warm, 90);
            sign("ap_sg_reactor", s * 352, 104, 288, s > 0 ? "+x" : "-x", 64, 16);
            sign("ap_sg_reactor", s * 352, 104, 104, s > 0 ? "+x" : "-x", 64, 16);
            for (int z : {104, 296, 488}) sign("ap_sg_lift", s * 544, 88, z, d, 64, 16);
            crate(s * 520, s * 184, 0);
            crate(s * 376, -s * 248, 0);
            crate(s * 376, -s * 248, 48, 32);
            for (int y : {-48, 48}) {
                double e = y < 0 ? 4 : -4;
                detail.push_back(box({s * 636., double(y), -32, s * 640., y + e, 544}, Skin{{"*", "~ap_cyan"}, {"side", "~ap_cyan"}}));
            }
            for (int z : {20, 150, 360, 500}) m.light(s * 612, 0, z, cyan, 90);
        }

        for (int x : {-448, -300, 300, 448}) lamp(x, -480, 528, violet, 130, "~ap_white");
        for (int s : {1, -1}) {
            lamp(s * 448, -224, 528, violet, 130, "~ap_white", 16, 32);
            lamp(s * 448, 32, 528, violet, 120, "~ap_white", 16, 32);
            crate(s * 512, -320, 384);
            crate(s * 240, -576, 384);
        }
        m.light(0, -464, 500, cool, 110);
        sign("ap_sg_upper", 176, -608, 296, "+y", 80, 20);
        detail.push_back(box({-160, -470, 528, 160, -458, 536}, "ap_trim"));

        const Skin hull{{"*", "ap_ext"}, {"side", "ap_trim"}, {"+z", "ap_deck"}};
        const Skin warn{{"*", "ap_ext"}, {"side", "ap_hazard"}, {"+z", "ap_hazard"}};
        for (int s : {1, -1}) {
            detail.push_back(box({s * 136., 640, 176, s * 248., 880, 192}, hull));
            detail.push_back(box({s * 128., 640, 176, s * 136., 880, 192}, warn));
            detail.push_back(box({s * 248., 640, 176, s * 256., 880, 192}, warn));
            detail.push_back(box({s * 184., 640, 152, s * 200., 872, 176}, "ap_trim"));
            detail.push_back(box({s * 144., 640, 320, s * 240., 648, 328}, "~ap_white"));
            m.light(s * 192, 680, 300, cool, 140);
            m.light(s * 192, 840, 250, cyan, 60);
            detail.push_back(box({s * 352., 690, 296, s * 528., 978, 302}, Skin{{"*", "ap_trim"}, {"+z", "ap_solar"}, {"-z", "ap_solar"}}));
            detail.push_back(box({s * 432., 640, 284, s * 448., 978, 296}, "ap_trim"));
            detail.push_back(box({s * 280., 640, 60, s * 312., 664, 420}, "ap_trim"));
            detail.push_back(box({s * 400., 640, 80, s * 480., 656, 180}, "ap_hull"));
        }
        detail.push_back(box({-56, 768, 176, 56, 880, 192}, hull));
        for (int s : {1, -1}) detail.push_back(box({s * 56., 768, 176, s * 64., 880, 192}, warn));
        detail.push_back(box({-12, 812, 120, 12, 836, 176}, "ap_trim"));
        detail.push_back(box({-8, 640, 96, 8, 836, 120}, "ap_trim"));
        detail.push_back(box({-100, 640, 336, 100, 660, 352}, "ap_trim"));
        detail.push_back(box({-100, 656, 340, 100, 661, 348}, "~ap_cyan"));
        detail.push_back(box({-4, 640, 440, 4, 648, 632}, "ap_trim"));
        m.light(0, 824, 290, cyan, 110);
    }

    static Extent thin(const Extent& b, double t) {
        if (b[3] - b[0] == 32) {
            double c = (b[0] + b[3]) / 2;
            return {c - t / 2, b[1], b[2], c + t / 2, b[4], b[5]};
        }
        double c = (b[1] + b[4]) / 2;
        return {b[0], c - t / 2, b[2], b[3], c + t / 2, b[5]};
    }

    void item(const std::string& cls, int x, int y, int z) { m.point(cls, x, y, z + 16); }

    void entities() {
        m.ent("func_detail", detail, {{"zhlt_detaillevel", "1"}});
        m.ent("func_wall", rails, {{"rendermode", "4"}, {"renderamt", "255"}});
        m.ent("func_wall", {box({-80, 622, 240, 80, 626, 304}, Skin{{"*", "NULL"}, {"side", "NULL"}, {"+y", "ap_glass"}, {"-y", "ap_glass"}})},
              {{"rendermode", "2"}, {"renderamt", "70"}});
        m.ent("func_wall", {box({-160, -512, 536, 160, -416, 540}, Skin{{"*", "ap_glass"}, {"side", "NULL"}})}, {{"rendermode", "2"}, {"renderamt", "50"}});
        for (auto& q : both(mirx, {144, 622, 192, 240, 626, 320}))
            m.ent("func_illusionary", {box(q, Skin{{"*", "NULL"}, {"side", "NULL"}, {"+y", "ap_field"}, {"-y", "ap_field"}})},
                  {{"rendermode", "5"}, {"renderamt", "60"}});
        m.ent("func_healthcharger", {box({-216, -608, 224, -184, -600, 272}, trim_box.with("+y", Tex::fitted("+0ap_hp")))}, {{"dmdelay", "1"}});
        m.ent("func_recharge", {box({184, -608, 224, 216, -600, 272}, trim_box.with("+y", Tex::fitted("+0ap_hev")))}, {{"dmdelay", "1"}});
        m.ent("func_button", {box({-14, 450, 232, 14, 478, 238}, Skin{{"*", "ap_trim"}, {"side", "ap_hazard"}, {"+z", Tex::fitted("+0ap_btn")}})},
              {{"target", "mm_breach"}, {"spawnflags", "1"}, {"wait", "60"}, {"sounds", "9"}, {"speed", "5"}, {"angles", "0 0 0"}});

        std::vector<std::pair<char, std::vector<Extent>>> groups = {{'n', {}}, {'s', {}}, {'e', {}}, {'w', {}}, {'u', {}}};
        for (auto& b : bay_openings) {
            char g = b[2] == 384 ? 'u' : b[1] >= 320 ? 'n' : b[4] <= -320 ? 's' : b[0] > 0 ? 'e' : 'w';
            for (auto& [name, list] : groups)
                if (name == g) list.push_back(b);
        }
        for (auto& [name, list] : groups) {
            std::vector<Brush> shields, hurts;
            for (auto& b : list) {
                shields.push_back(box(thin(b, 16), "ap_shield"));
                hurts.push_back(box(thin(b, 16), "AAATRIGGER"));
            }
            m.ent("func_wall_toggle", shields, {{"targetname", "shield_bay"}, {"spawnflags", "1"}, {"rendermode", "5"}, {"renderamt", "190"}});
            m.ent("trigger_hurt", hurts, {{"targetname", "hurt_door"}, {"spawnflags", "2"}, {"dmg", "500"}, {"damagetype", "0"}});
        }
        m.ent("func_wall_toggle", {prism(octagon(304, 92), 'z', 612, 616, Skin{{"*", "ap_field"}, {"side", "NULL"}})},
              {{"targetname", "field_top"}, {"rendermode", "5"}, {"renderamt", "50"}});
        Brush bay = box({-320, -320, 0, 320, 320, 640}, "AAATRIGGER");
        m.ent("trigger_push", {bay}, {{"targetname", "push_breach"}, {"spawnflags", "2"}, {"speed", "1500"}, {"angles", "-90 0 0"}});
        m.ent("trigger_hurt", {bay}, {{"targetname", "hurt_breach"}, {"spawnflags", "2"}, {"dmg", "150"}, {"damagetype", "0"}});
        m.ent("multi_manager", {}, {{"targetname", "mm_breach"}, {"origin", "0 560 300"}, {"snd_siren", "0"}, {"lt_alarm", "0"}, {"txt_warn", "0"},
                                    {"txt_warn2", "5"}, {"shield_bay", "8"}, {"field_top", "8"}, {"hurt_door", "8"}, {"snd_vent", "8"},
                                    {"shake", "8"}, {"hurt_door#1", "8.4"}, {"push_breach", "8.4"}, {"hurt_breach", "9.2"}, {"mm_clear", "13.5"}});
        m.ent("multi_manager", {}, {{"targetname", "mm_clear"}, {"origin", "32 560 300"}, {"push_breach", "0"}, {"hurt_breach", "0"},
                                    {"snd_vent", "0.1"}, {"snd_siren", "0.1"}, {"field_top", "0.3"}, {"shield_bay", "0.6"},
                                    {"lt_alarm", "0.6"}, {"txt_clear", "0.6"}});
        m.point("ambient_generic", 0, 0, 400, {{"targetname", "snd_siren"}, {"message", "ambience/siren.wav"}, {"spawnflags", "17"}, {"health", "7"}, {"pitch", "100"}});
        m.point("ambient_generic", 0, 0, 300, {{"targetname", "snd_vent"}, {"message", "ambience/wind2.wav"}, {"spawnflags", "17"}, {"health", "10"}, {"pitch", "130"}});
        m.point("env_shake", 0, 0, 200, {{"targetname", "shake"}, {"spawnflags", "1"}, {"amplitude", "8"}, {"duration", "5"}, {"frequency", "40"}, {"radius", "1"}});
        auto text = [&](int x, const char* name, const char* message, const char* hold, const char* color) {
            m.point("game_text", x, 560, 300, {{"targetname", name}, {"message", message}, {"y", "0.22"}, {"holdtime", hold}, {"color", color},
                                               {"channel", "1"}, {"x", "-1"}, {"effect", "0"}, {"fadein", "0.2"}, {"fadeout", "0.6"}, {"spawnflags", "1"}});
        };
        text(64, "txt_warn", "HULL BREACH!  LEAVE THE REACTOR BAY", "4.5", "255 60 30");
        text(96, "txt_warn2", "SHIELDS CLOSING: 3 SECONDS", "2.6", "255 160 20");
        text(128, "txt_clear", "PRESSURE RESTORED", "2.5", "60 210 255");
        for (auto [x, y, z] : {std::tuple{0, 208, 420}, {0, -208, 340}, {208, 0, 340}, {-208, 0, 340}, {0, 400, 300}, {0, -420, 300}, {400, 0, 300},
                               {-400, 0, 300}, {400, 0, 110}, {-400, 0, 110}})
            m.light(x, y, z, alarm_red, 170, {{"targetname", "lt_alarm"}, {"spawnflags", "1"}});

        m.ent("trigger_gravity", {box({-224, -224, 0, 224, 224, 288}, "AAATRIGGER")}, {{"gravity", "0.3"}});
        for (const Extent& b : {Extent{352, -608, 192, 544, 608, 336}, Extent{-544, -608, 192, -352, 608, 336}, Extent{-320, 352, 192, 320, 608, 336},
                                Extent{-320, -608, 192, 320, -352, 336}, Extent{352, -288, 0, 544, 224, 144}, Extent{-544, -224, 0, -352, 288, 144},
                                Extent{448, -544, 0, 544, -288, 190}, Extent{-544, 288, 0, -448, 544, 190}, Extent{-544, -608, 384, 544, -352, 528},
                                Extent{352, -352, 384, 544, 112, 528}, Extent{-544, -352, 384, -352, 112, 528}, Extent{-208, -320, 384, 208, -256, 512},
                                Extent{256, -80, 384, 320, 80, 512}, Extent{-320, -80, 384, -256, 80, 512}, Extent{-256, 640, 192, 256, 880, 400}})
            m.ent("trigger_gravity", {box(b, "AAATRIGGER")}, {{"gravity", "1"}});
        for (auto& q : both(mirx, {544, -48, -32, 640, 48, 400})) m.ent("trigger_push", {box(q, "AAATRIGGER")}, {{"speed", "1060"}, {"angles", "-90 0 0"}});
        for (int s : {1, -1})
            m.ent("trigger_push", {box({s * 544., -48, 460, s * 640., 48, 544}, "AAATRIGGER")}, {{"speed", "230"}, {"angles", s > 0 ? "0 180 0" : "0 0 0"}});
        m.ent("trigger_hurt", {box({-544, 640, -192, 544, 1056, -96}, "AAATRIGGER")}, {{"dmg", "1000"}, {"damagetype", "32"}});

        m.point("light_environment", 0, 0, 560, {{"_light", "214 226 255 150"}, {"_diffuse_light", "70 90 150 40"}, {"pitch", "-55"}, {"angles", "0 142 0"}});
        m.ent("info_texlights", {}, {{"origin", "0 0 600"}, {"~ap_cyan", "60 200 255 900"}, {"~ap_amber", "255 180 100 900"}, {"~ap_white", "205 225 255 900"},
                                     {"~ap_core", "50 190 255 500"}, {"~ap_screen", "50 170 220 200"}});
        m.point("info_target", 0, 0, 330, {{"targetname", "core_a"}});
        m.point("info_target", 0, 0, 608, {{"targetname", "core_b"}});
        m.point("env_beam", 0, 0, 340, {{"targetname", "core_beam"}, {"LightningStart", "core_a"}, {"LightningEnd", "core_b"}, {"texture", "sprites/laserbeam.spr"},
                                        {"life", "0"}, {"BoltWidth", "70"}, {"NoiseAmplitude", "4"}, {"TextureScroll", "35"}, {"rendercolor", "60 210 255"},
                                        {"renderamt", "170"}, {"spawnflags", "1"}});
        m.point("ambient_generic", 0, 0, 120, {{"message", "ambience/labdrone2.wav"}, {"spawnflags", "4"}, {"health", "4"}, {"pitch", "80"}});
        for (int s : {1, -1})
            m.point("ambient_generic", s * 592, 0, 200, {{"message", "ambience/labdrone2.wav"}, {"spawnflags", "2"}, {"health", "4"}, {"pitch", "150"}});
        m.point("env_glow", 0, 644, 634, {{"model", "sprites/flare6.spr"}, {"rendermode", "3"}, {"renderamt", "200"}, {"rendercolor", "255 40 30"}, {"scale", "0.6"}});

        item("weapon_gauss", 0, 824, 192);
        item("ammo_gaussclip", 192, 850, 192);
        item("ammo_gaussclip", -192, 850, 192);
        item("weapon_crossbow", 0, -288, 384);
        item("ammo_crossbow", 450, -100, 384);
        item("ammo_crossbow", -450, -100, 384);
        item("item_healthkit", 180, -288, 384);
        item("item_healthkit", -180, -288, 384);
        item("weapon_rpg", 0, -224, 192);
        item("ammo_rpgclip", 0, 224, 192);
        item("item_longjump", 0, 108, 0);
        item("item_battery", 108, 0, 0);
        item("item_battery", -108, 0, 0);
        item("weapon_357", 400, -150, 0);
        item("ammo_357", 520, 120, 0);
        item("ammo_buckshot", 376, 190, 0);
        item("weapon_shotgun", -400, 150, 0);
        item("ammo_buckshot", -520, -120, 0);
        item("weapon_satchel", -376, -190, 0);
        for (int s : {1, -1}) {
            item("weapon_shotgun", s * 500, s * 400, 192);
            item("weapon_9mmAR", s * 400, -s * 300, 192);
            item("ammo_9mmAR", s * 400, s * 100, 192);
            item("ammo_buckshot", s * 520, s * 200, 192);
            item("ammo_ARgrenades", s * 400, -s * 570, 192);
        }
        item("weapon_handgrenade", 384, 570, 192);
        item("weapon_9mmAR", 0, 576, 192);
        item("item_battery", -270, 576, 192);
        item("weapon_tripmine", 270, 576, 192);
        item("weapon_handgrenade", -270, -400, 192);
        item("ammo_357", 270, -400, 192);
        item("ammo_9mmAR", 0, -400, 192);
        item("weapon_hornetgun", 448, -560, 384);
        item("weapon_snark", -448, -560, 384);
        item("ammo_9mmAR", 0, -380, 384);

        m.point("info_player_start", 440, 240, 229, {{"angles", "0 270 0"}});
        for (auto [x, y, z, a] : {std::tuple{440, 340, 192, 270}, {440, -70, 192, 180}, {400, -560, 192, 90}, {-440, -340, 192, 90}, {-440, 70, 192, 0},
                                  {-400, 560, 192, 270}, {450, 190, 0, 270}, {440, -130, 0, 90}, {-450, -190, 0, 90}, {-440, 130, 0, 270},
                                  {256, 520, 192, 180}, {-256, -500, 192, 0}, {200, -520, 384, 90}, {-448, -400, 384, 45}})
            m.point("info_player_deathmatch", x, y, z + 37, {{"angles", "0 " + std::to_string(a) + " 0"}});
    }
};

}

MapWriter build_map() {
    Aphelion a;
    a.shell();
    a.decor();
    a.entities();
    a.m.worldspawn = {{"wad", "aphelion.wad"}, {"message", "Aphelion"}, {"skyname", "aphelion"}, {"MaxRange", "4096"}};
    a.m.world = a.carver.brushes();
    a.m.world.insert(a.m.world.end(), a.world.begin(), a.world.end());
    return a.m;
}
