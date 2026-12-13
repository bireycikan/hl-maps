#include <algorithm>
#include <string>
#include "carver.h"
#include "map_program.h"

namespace {

const RGBi warm{255, 190, 120}, cool{190, 210, 255}, pink{255, 90, 170}, cyan{70, 220, 255}, gold{255, 200, 90}, sewer{150, 255, 200}, alarm_red{255, 36, 24};

const double street = 192;

Tex wide(const std::string& name) { return Tex::scaled(name, 2); }

Skin outdoors(const std::string& ground) { return Skin("sky").top(wide(ground)); }

Skin room(const std::string& wall, const std::string& floor) { return Skin().sides(wall).top(floor).bottom("vm_ceil"); }

Skin facade(const std::string& wall) { return Skin(wide(wall)).top(wide("vm_roof")); }

Skin deco(const std::string& wall, double top) { return Skin(wide("vm_roof")).sides(Tex::aligned(wall, top)); }

const Skin doorway("vm_trim");
const Skin concrete(wide("vm_concrete"));
const Skin road_deck = Skin(wide("vm_concrete")).top(wide("vm_road"));
const Skin timber(wide("vm_timber"));
const Tex crate = Tex::fitted("vm_crate");

Tex tall(const std::string& name, double top, double scale) {
    Tex t = Tex::aligned(name, top);
    t.scale = scale;
    return t;
}

const Skin quay = Skin(wide("vm_concrete")).sides(tall("vm_quayside", 192, 2));
const Tex hotel_base = tall("vm_cream", 384, 2), hotel_crown = tall("vm_coralia", 544, 1.25), court = Tex::aligned("vm_court", 544);
const Tex lobby_wall = Tex::aligned("vm_lobby", 368), vault_wall = Tex::aligned("vm_vault", 368);
const Tex club_wall = Tex::aligned("vm_club", 384), brisa_wall = Tex::aligned("vm_brisa", 368), bank_wall = Tex::aligned("vm_bank", 448);

struct Side {
    Face face;
    int axis;
    int out;
};

const Side north{Face::PosY, 1, 1}, south{Face::NegY, 1, -1}, east{Face::PosX, 0, 1}, west{Face::NegX, 0, -1};

struct Shutter {
    const char* name;
    Extent frame;
    int light_x, light_y;
};

const std::vector<Shutter> shutters = {
    {"shutter_boathouse", {528, -144, 192, 624, -128, 304}, 576, -80},
    {"shutter_roof", {160, 304, 384, 256, 320, 512}, 208, 368},
    {"shutter_shed", {-640, -240, 192, -624, -144, 304}, -688, -192},
    {"shutter_express", {160, -320, 384, 256, -304, 512}, 208, -368},
    {"shutter_vault", {-336, -80, 192, -240, -64, 304}, -288, -16},
    {"shutter_vault", {-176, -320, 192, -112, -304, 304}, -144, -368},
};

struct Veramar {
    MapWriter m;
    RoomCarver carver;
    std::vector<MapBrush> world, detail;

    void block(const Extent& e, const Skin& skin) { world.push_back(box(e, skin)); }
    void prop(const Extent& e, const Skin& skin) { detail.push_back(box(e, skin)); }

    void rooms() {
        carver.air({-1280, 320, 192, 128, 992, 896}, outdoors("vm_road"));
        carver.air({128, 320, 192, 384, 576, 896}, outdoors("vm_road"));
        carver.air({384, -128, 0, 1280, 992, 896}, outdoors("vm_water"));
        carver.air({896, -320, 192, 1280, -128, 896}, outdoors("vm_road"));
        carver.air({-192, -992, 192, 1280, -320, 896}, outdoors("vm_road"));
        carver.air({-1280, -992, 0, -256, -320, 896}, outdoors("vm_swamp"));
        carver.air({-1280, -320, 0, -640, 128, 896}, outdoors("vm_swamp"));

        carver.air({144, 592, 192, 368, 976, 384}, Skin().sides(club_wall).top("vm_dance").bottom("vm_dark"));
        carver.air({-1264, 144, 192, -656, 304, 368}, Skin().sides(brisa_wall).top("vm_tiles").bottom("vm_ceil"));
        carver.air({-624, -64, 192, -16, 304, 448}, Skin().sides(bank_wall).top("vm_bankfloor").bottom("vm_ceil"));
        carver.air({-448, -304, 192, -96, -80, 368}, Skin().sides(vault_wall).top("vm_concrete").bottom("vm_ceil"));
        carver.air({0, -304, 192, 368, 304, 368}, Skin().sides(lobby_wall).top("vm_lobbyfloor").bottom("vm_ceil"));
        carver.air({464, -304, 192, 784, -144, 352}, room("vm_timber", "vm_concrete"));
        carver.air({-624, -304, 192, -464, -80, 352}, room("vm_tin", "vm_timber"));
        carver.air({-576, -304, 0, -192, 640, 160}, room("vm_brick", "vm_concrete"));
        carver.air({-192, 64, 0, 368, 192, 160}, room("vm_brick", "vm_concrete"));

        carver.air({0, -304, 384, 368, 304, 544}, Skin(court).top(wide("vm_terrace")));
        carver.air({0, -304, 544, 368, 304, 896}, "sky");
        for (const Extent& roof :
             {Extent{-624, 64, 480, -16, 320, 896}, Extent{-1280, 224, 416, -640, 320, 896}, Extent{-1280, 128, 416, -640, 192, 896},
              Extent{128, 592, 432, 240, 992, 896}, Extent{272, 592, 432, 384, 992, 896}, Extent{384, -208, 464, 896, -128, 896},
              Extent{384, -320, 464, 896, -240, 896}, Extent{-640, -320, 464, -256, -192, 896}, Extent{-192, -320, 464, -16, -192, 896}})
            carver.air(roof, outdoors("vm_roof"));
    }

    void pavement() {
        const Skin walk("vm_walk");
        carver.solid({-1280, 864, 176, 128, 992, 192}, walk);
        carver.solid({-1280, 320, 176, 128, 416, 192}, walk);
        carver.solid({-1280, 416, 176, -1168, 864, 192}, walk);
        carver.solid({32, 416, 176, 128, 864, 192}, walk);
        carver.solid({-1168, 640, 176, 32, 656, 192}, "vm_lane");
        carver.solid({-624, 656, 176, -560, 864, 192}, "vm_zebra");
    }

    void walls() {
        carver.solid({-1280, 304, 192, -640, 320, 416}, deco("vm_mint", 416).face(Face::NegY, brisa_wall));
        carver.solid({-1280, 128, 0, -640, 144, 416}, facade("vm_mint").face(Face::PosY, brisa_wall));
        carver.solid({-624, 304, 192, -16, 320, 480}, deco("vm_coral", 480).face(Face::NegY, bank_wall));
        carver.solid({-640, -192, 0, -624, 320, 480}, deco("vm_coral", 480).face(Face::PosX, bank_wall));
        carver.solid({-640, -320, 0, -624, -192, 464}, facade("vm_tin").face(Face::PosX, "vm_tin"));
        carver.solid({-624, -320, 0, -256, -304, 464}, facade("vm_tin").face(Face::PosY, "vm_tin"));
        carver.solid({-448, -320, 192, -256, -304, 464}, facade("vm_tin").face(Face::PosY, vault_wall));
        carver.solid({-192, -320, 192, -16, -304, 464}, deco("vm_coral", 464).face(Face::PosY, vault_wall));

        carver.solid({128, 576, 192, 144, 992, 432}, deco("vm_coral", 432).face(Face::PosX, club_wall));
        carver.solid({368, 576, 0, 384, 992, 432}, deco("vm_coral", 432).face(Face::NegX, club_wall));
        carver.solid({128, 576, 192, 384, 592, 432}, deco("vm_coral", 432).face(Face::PosY, club_wall));

        const Skin base = Skin(wide("vm_roof")).sides(hotel_base), crown = Skin(wide("vm_roof")).sides(hotel_crown);
        auto inward = [](Skin skin, Face face, const Tex& tex) { return skin.face(face, tex); };
        carver.solid({-16, 304, 192, 384, 320, 384}, inward(base, Face::NegY, lobby_wall));
        carver.solid({-16, -320, 192, 384, -304, 384}, inward(base, Face::PosY, lobby_wall));
        carver.solid({-16, -304, 192, 0, 304, 384}, inward(base, Face::PosX, lobby_wall));
        carver.solid({368, -320, 0, 384, 320, 384}, inward(base, Face::NegX, lobby_wall));
        carver.solid({-16, 304, 384, 384, 320, 544}, inward(crown, Face::NegY, court));
        carver.solid({-16, -320, 384, 384, -304, 544}, inward(crown, Face::PosY, court));
        carver.solid({-16, -304, 384, 0, 304, 544}, inward(crown, Face::PosX, court));
        carver.solid({368, -304, 384, 384, 304, 544}, inward(crown, Face::NegX, court));
        carver.solid({-16, -64, 192, 0, 304, 384}, Skin(lobby_wall).face(Face::NegX, bank_wall));
        carver.solid({-16, -64, 384, 0, 304, 448}, Skin(court).face(Face::NegX, bank_wall));

        carver.solid({384, -144, 0, 896, -128, 464}, deco("vm_mint", 464).face(Face::NegY, "vm_timber"));
        carver.solid({384, -320, 192, 896, -304, 464}, deco("vm_cream", 464).face(Face::PosY, "vm_timber"));
        carver.solid({880, -304, 192, 896, -144, 464}, facade("vm_mint"));
        carver.solid({896, -144, 0, 1280, -128, 192}, road_deck);
        carver.solid({368, 320, 0, 384, 576, 192}, road_deck);
        carver.solid({-256, -992, 0, -192, -320, 368}, concrete);
        carver.solid({-256, -688, 0, -192, -464, 544}, concrete);
    }

    void openings() {
        for (const Extent& door :
             {Extent{128, 640, 192, 144, 768, 304}, Extent{368, 816, 192, 384, 944, 304}, Extent{-1152, 304, 192, -1024, 320, 304},
              Extent{-896, 128, 192, -768, 144, 304}, Extent{-384, 304, 192, -256, 320, 320}, Extent{-640, -32, 192, -624, 64, 304},
              Extent{-16, 64, 192, 0, 192, 304}, Extent{144, 304, 192, 272, 320, 304}, Extent{368, -32, 192, 384, 64, 304},
              Extent{144, -320, 192, 272, -304, 304}, Extent{16, -208, 368, 112, -16, 384}, Extent{368, 112, 384, 384, 208, 512},
              Extent{688, -144, 192, 752, -128, 304}, Extent{-544, -288, 160, -480, -224, 192}, Extent{-320, -272, 160, -256, -208, 192},
              Extent{-448, 448, 160, -320, 640, 192}, Extent{-448, -320, 0, -320, -304, 128}, Extent{368, 64, 0, 384, 192, 128},
              Extent{-256, -640, 384, -192, -512, 512}, Extent{-256, -896, 192, -192, -768, 320}})
            carver.air(door, doorway);
        for (auto& s : shutters) carver.air(s.frame, doorway);
    }

    void stair(double x, double y, double z, int dx, int dy, double width, const Skin& skin) {
        Stairs s = stairs(dx ? x : x - width / 2, dy ? y : y - width / 2, z, dx, dy, width, skin);
        detail.insert(detail.end(), s.steps.begin(), s.steps.end());
        world.push_back(s.clip);
    }

    void guard(const Extent& e) { block(e, "CLIP"); }

    void plate(const Side& side, const Tex& tex, double x, double y, double z, double width, double height, double depth, const Skin& rest) {
        Vec center{x, y, z};
        Extent e;
        for (int k = 0; k < 3; k++) {
            double half = k == 2 ? height / 2 : width / 2;
            e[k] = k == side.axis ? std::min(center[k], center[k] + side.out * depth) : center[k] - half;
            e[k + 3] = k == side.axis ? std::max(center[k], center[k] + side.out * depth) : center[k] + half;
        }
        Skin skin = rest;
        prop(e, skin.face(side.face, tex));
    }

    void sign(const Side& side, const std::string& tex, double x, double y, double z, double width, double height) {
        plate(side, Tex::fitted(tex), x, y, z, width, height, 2, "NULL");
    }

    void neon(const Extent& e, const std::string& tex) { prop(e, Tex::scaled(tex, 4)); }

    void lit_window(const Side& side, const std::string& tex, double x, double y, double z) { plate(side, Tex::fitted(tex), x, y, z, 48, 48, 2, "NULL"); }

    void palm(double x, double y, double ground, double height, double radius, double lean) {
        const int joints = 2;
        for (int i = 0; i < joints; i++) {
            const double r = 9 - i, cx = x + lean * i;
            const std::vector<Point2> ring = {{cx - r, y}, {cx - r / 2, y - r}, {cx + r / 2, y - r}, {cx + r, y}, {cx + r / 2, y + r}, {cx - r / 2, y + r}};
            detail.push_back(prism(ring, 'z', ground + height * i / joints, ground + height * (i + 1) / joints, Skin("vm_trunk").bottom("NULL")));
        }
        guard({std::min(x, x + lean) - 9, y - 9, ground, std::max(x, x + lean) + 9, y + 9, ground + height});
        double cx = x + lean * (joints - 1), top = ground + height + 14, drop = radius * .6;
        const Skin leaves = Skin("NULL").top("{vm_palmtop").bottom("{vm_palmtop");
        std::vector<MapBrush> along_x, along_y;
        for (double s : {-1., 1.}) {
            along_x.push_back(prism({{cx, top}, {cx + s * radius, top - drop}, {cx + s * radius, top - drop - 1}, {cx, top - 1}}, 'y', y - radius, y + radius, leaves));
            along_y.push_back(prism({{y, top + 6}, {y + s * radius, top + 6 - drop}, {y + s * radius, top + 5 - drop}, {y, top + 5}}, 'x', cx - radius, cx + radius, leaves));
        }
        for (auto* half : {&along_x, &along_y})
            for (auto& b : *half)
                for (auto& f : b) {
                    f.scale_u = f.scale_v = radius / 64;
                    f.offset_u = 64 - cx / f.scale_u;
                    f.offset_v = 64 + y / f.scale_v;
                }
        const Tex side = Tex::fitted("{vm_palmside");
        const std::vector<MapBrush> fans = {box({cx - radius, y, top - radius * .5, cx + radius, y + 1, top + radius * .5}, Skin("NULL").face(Face::PosY, side).face(Face::NegY, side)),
                                            box({cx, y - radius, top - radius * .5, cx + 1, y + radius, top + radius * .5}, Skin("NULL").face(Face::PosX, side).face(Face::NegX, side))};
        for (auto& leaves : {along_x, along_y, fans}) m.ent("func_illusionary", leaves, {{"rendermode", "4"}, {"renderamt", "255"}});
    }

    Extent slab(const Side& side, double wall, double from, double to, double z0, double z1, double depth) {
        Extent e;
        e[side.axis] = std::min(wall, wall + side.out * depth);
        e[side.axis + 3] = std::max(wall, wall + side.out * depth);
        e[1 - side.axis] = from;
        e[4 - side.axis] = to;
        e[2] = z0;
        e[5] = z1;
        return e;
    }

    void cornice(const Side& side, double wall, double from, double to, double roof, const std::string& tube) {
        prop(slab(side, wall, from, to, roof - 10, roof, 8), "vm_trim");
        neon(slab(side, wall, from, to, roof - 18, roof - 13, 3), tube);
    }

    void roofline(const Side& side, double wall, double from, double to, double roof, const std::string& tube) {
        cornice(side, wall, from, to, roof, tube);
        guard(slab(side, wall, from, to, 308, 896, 8));
    }

    void canopy(const Side& side, double wall, double from, double to, const std::string& tube) {
        prop(slab(side, wall, from, to, 308, 316, 24), "vm_trim");
        neon(slab(side, wall + side.out * 24, from, to, 309, 315, 2), tube);
    }

    void wheels(const Extent& e) {
        prop({e[0] + 4, e[1] + 4, e[2], e[3] - 4, e[4] - 4, e[2] + 10}, "vm_tire");
        for (double x : {e[0] + 30, e[3] - 36})
            for (double y : {e[1] - 1, e[4]}) {
                std::vector<Point2> wheel = octagon(16, 9);
                for (auto& p : wheel) p = {p[0] + x, p[1] + e[2] + 16};
                detail.push_back(prism(wheel, 'y', y, y + 1, Skin("NULL").face(y < e[1] ? Face::NegY : Face::PosY, "vm_tire")));
            }
        for (double y : {e[1] + 14, e[4] - 14}) {
            plate(west, "~vm_tgold", e[0], y, e[2] + 24, 14, 8, 1, "NULL");
            plate(east, "~vm_red", e[3], y, e[2] + 24, 14, 8, 1, "NULL");
        }
    }

    void van(const Extent& e, const std::string& side, const std::string& paint) {
        const double cab = e[0] + 36, floor = e[2] + 10;
        prop({cab, e[1], floor, e[3], e[4], e[5]}, Skin(paint).face(Face::PosY, Tex::fitted(side)).face(Face::NegY, Tex::fitted(side)));
        detail.push_back(prism({{e[0], floor}, {e[0], floor + 34}, {e[0] + 22, e[5] - 8}, {cab, e[5] - 8}, {cab, floor}}, 'y', e[1], e[4], Skin(paint).top("vm_glass")));
        wheels(e);
    }

    void car(const Extent& e, const std::string& side, const std::string& paint) {
        const double waist = e[2] + (e[5] - e[2]) * .55;
        prop({e[0], e[1], e[2] + 10, e[3], e[4], waist}, Skin(paint).face(Face::PosY, Tex::fitted(side)).face(Face::NegY, Tex::fitted(side)));
        detail.push_back(prism({{e[0] + 34, waist}, {e[0] + 54, e[5] - 4}, {e[3] - 42, e[5] - 4}, {e[3] - 20, waist}}, 'y', e[1] + 6, e[4] - 6, "vm_glass"));
        prop({e[0] + 54, e[1] + 6, e[5] - 4, e[3] - 42, e[4] - 6, e[5]}, Skin(paint));
        wheels(e);
    }

    void lamp_post(int x, int y, int ground) {
        prop({x - 2., y - 2., double(ground), x + 2., y + 2., ground + 112.}, "vm_dark");
        prop({x - 8., y - 8., ground + 112., x + 8., y + 8., ground + 122.}, Skin("~vm_gold").top("vm_dark"));
        m.light(x, y, ground + 100, gold, 110);
    }

    void piles(std::vector<double> xs, std::vector<double> ys) {
        for (double x : xs)
            for (double y : ys) prop({x - 6, y - 6, 0, x + 6, y + 6, 176}, "vm_timber");
    }

    void cypress(double x, double y, double height) {
        detail.push_back(prism({{x - 15, y - 7}, {x - 7, y - 15}, {x + 7, y - 15}, {x + 15, y - 7}, {x + 15, y + 7}, {x + 7, y + 15}, {x - 7, y + 15}, {x - 15, y + 7}},
                               'z', 0, height - 40, Skin("vm_trunk").bottom("NULL")));
        const Tex moss = Tex::fitted("{vm_cypress");
        m.ent("func_illusionary",
              {box({x - 70, y, 40, x + 70, y + 1, height + 20}, Skin("NULL").face(Face::PosY, moss).face(Face::NegY, moss)),
               box({x, y - 70, 40, x + 1, y + 70, height + 20}, Skin("NULL").face(Face::PosX, moss).face(Face::NegX, moss))},
              {{"rendermode", "4"}, {"renderamt", "255"}});
    }

    void front(const Extent& e, const Side& side, const std::string& tex, const std::string& wall, const std::string& glow) {
        prop(e, deco(wall, e[5]).face(side.face, Tex::fitted(tex)));
        Extent crown = e, light = e;
        int along = 1 - side.axis;
        double inset = (e[along + 3] - e[along]) / 4;
        crown[along] += inset;
        crown[along + 3] -= inset;
        crown[2] = e[5];
        crown[5] = e[5] + 40;
        prop(crown, deco(wall, crown[5]));
        int face = side.out > 0 ? side.axis + 3 : side.axis;
        light[side.axis] = std::min(e[face], e[face] + side.out * 3);
        light[side.axis + 3] = std::max(e[face], e[face] + side.out * 3);
        light[2] = e[5] - 6;
        light[5] = e[5];
        neon(light, glow);
        light[along] = crown[along];
        light[along + 3] = crown[along + 3];
        light[2] = crown[5] - 6;
        light[5] = crown[5];
        neon(light, glow);
    }

    void neon_strip() {
        const Extent cafe_oro{-960, 416, 192, -768, 608, 480};
        const Extent bus_shelter{-128, 416, 192, 0, 592, 368};
        const Extent newsstand{-512, 768, 192, -384, 896, 352};
        const Extent cash_van{-912, 672, 192, -704, 768, 304};

        const Skin walkway = Skin("vm_trim").top("vm_walk").bottom("vm_ceil");
        const Skin marquee = Skin("vm_dark").face(Face::PosX, Tex::fitted("~vm_fin")).face(Face::NegX, Tex::fitted("~vm_fin"));
        prop({-384, 320, 368, 128, 416, 384}, walkway);
        prop({-160, 368, 384, -144, 416, 512}, marquee);
        prop({128, 320, 368, 320, 416, 384}, walkway);
        prop({128, 320, 384, 144, 368, 512}, marquee);
        neon({-384, 416, 373, 128, 418, 379}, "~vm_tcyan");
        neon({128, 416, 373, 320, 418, 379}, "~vm_tpink");

        block(cafe_oro, Skin(wide("vm_roof")).sides(Tex::fitted("vm_cafe")));
        prop({-968, 408, 350, -760, 616, 356}, "vm_trim");
        guard({-968, 408, 350, -760, 616, 480});
        prop({-924, 452, 480, -804, 572, 500}, deco("vm_coral", 500));
        for (const Side& s : {north, south, east, west}) {
            double x = s.axis ? -864 : s.out > 0 ? -768 : -960, y = s.axis ? (s.out > 0 ? 608 : 416) : 512;
            sign(s, "~vm_s_cafe", x, y, 376, 144, 36);
        }

        block(bus_shelter, Skin(wide("vm_roof")).sides(Tex::fitted("vm_shelter")));
        sign(north, "~vm_s_veramar", -64, 592, 344, 108, 36);
        sign(west, "~vm_s_veramar", -128, 504, 344, 108, 36);
        sign(south, "~vm_s_marina", -64, 416, 344, 120, 36);
        block(newsstand, Skin(wide("vm_roof")).sides(Tex::fitted("vm_newsstand")));
        prop({-518, 762, 352, -378, 902, 358}, "vm_trim");
        van(cash_van, "vm_van", "vm_steel");
        prop({-976, 672, 192, -912, 736, 240}, crate);
        const Skin planter = Skin("vm_trim").top(wide("vm_swamp"));
        prop({-1120, 480, 192, -1024, 608, 224}, planter);
        prop({-224, 784, 192, -128, 880, 224}, planter);
        prop({-464, 448, 192, -448, 640, 224}, "vm_trim");
        prop({-320, 448, 192, -304, 640, 224}, "vm_trim");
        palm(-1072, 516, 224, 190, 84, 6);
        palm(-1072, 576, 224, 150, 72, -5);
        palm(-176, 832, 224, 180, 84, 5);
        palm(-752, 912, 192, 220, 72, 4);
        palm(-304, 912, 192, 200, 72, -4);
        palm(-1248, 736, 192, 210, 72, 2);

        front({-1184, 928, 192, -800, 976, 544}, south, "vm_hotel_mint", "vm_mint", "~vm_tcyan");
        front({-704, 928, 192, -352, 976, 672}, south, "vm_hotel_tower", "vm_cream", "~vm_tpink");
        front({-256, 928, 192, 64, 976, 496}, south, "vm_hotel_coral", "vm_coral", "~vm_tgold");
        front({-1264, 416, 192, -1216, 704, 576}, east, "vm_hotel_west", "vm_cream", "~vm_tcyan");
        front({-1264, 768, 192, -1216, 912, 480}, east, "vm_hotel_thin", "vm_coral", "~vm_tpink");

        roofline(north, 320, -640, -16, 480, "~vm_tgold");
        sign(north, "~vm_s_bank", -320, 320, 432, 176, 44);
        sign(north, "~vm_s_bank", -320, 320, 344, 144, 36);
        for (int x : {-224, -64}) lit_window(north, "~vm_win", x, 320, 264);

        roofline(north, 320, -1280, -640, 416, "~vm_tcyan");
        canopy(north, 320, -1168, -1008, "~vm_tpink");
        sign(north, "~vm_s_brisa", -1088, 320, 348, 176, 44);
        guard({-1168, 320, 316, -1008, 344, 416});
        for (int x : {-1216, -944, -848, -752}) lit_window(north, "~vm_winbar", x, 320, 264);

        roofline(west, 128, 576, 992, 432, "~vm_tpink");
        canopy(west, 128, 624, 784, "~vm_tpink");
        for (double y : {634, 768}) neon({125, y, 192, 128, y + 6, 308}, "~vm_tcyan");
        sign(west, "~vm_s_club", 128, 704, 352, 176, 44);
        guard({104, 624, 316, 128, 784, 432});
        for (int y : {608, 832, 912}) lit_window(west, "~vm_win", 128, y, 264);

        stair(-384, 384, 0, 0, 1, 128, concrete);
        stair(-640, 368, street, 1, 0, 96, concrete);
    }

    void interiors() {
        const Extent club_bar{224, 720, 192, 288, 848, 232};
        const Extent club_stage{288, 592, 192, 352, 672, 208};
        const Extent brisa_bar{-1024, 192, 192, -928, 256, 232};
        const Extent bank_teller{-448, 112, 192, -192, 144, 232};
        const Extent alarm_pedestal{-344, 80, 192, -296, 112, 232};
        const Extent roof_cabana{192, -80, 384, 304, 80, 512};
        const Extent roof_pool{160, 128, 384, 320, 240, 400};

        const Skin counter = Skin("vm_marble").sides(Tex::aligned("vm_wood", 232));
        prop(club_bar, counter);
        neon({222, 720, 224, 224, 848, 228}, "~vm_tpink");
        neon({288, 720, 224, 290, 848, 228}, "~vm_tcyan");
        prop(club_stage, Skin("vm_dark").top("vm_dance"));
        neon({352, 592, 200, 354, 672, 204}, "~vm_tpink");
        neon({288, 672, 200, 352, 674, 204}, "~vm_tpink");
        neon({144, 592, 296, 147, 640, 300}, "~vm_tpink");
        neon({144, 768, 296, 147, 976, 300}, "~vm_tpink");
        neon({365, 592, 296, 368, 816, 300}, "~vm_tcyan");
        neon({147, 973, 296, 365, 976, 300}, "~vm_tpink");
        prop(brisa_bar, counter);
        neon({-1024, 256, 226, -928, 258, 230}, "~vm_tcyan");
        sign(south, "~vm_s_brisa", -880, 304, 340, 144, 36);
        prop(bank_teller, counter);
        sign(south, "~vm_s_bank", -160, 304, 392, 176, 44);
        prop(alarm_pedestal, "vm_steel");

        prop(roof_cabana, Skin(wide("vm_roof")).sides(Tex::fitted("vm_cabana")));
        prop(roof_pool, Skin("vm_marble").top("~vm_cyan"));
        prop({112, -208, 384, 128, -16, 416}, "vm_trim");
        stair(64, 48, street, 0, -1, 96, "vm_marble");

        block({-336, -304, 0, -240, -192, 64}, "vm_concrete");
        block({-576, -304, 0, -464, -208, 64}, "vm_concrete");
        prop({-416, 256, 0, -352, 320, 160}, "vm_brick");
        prop({64, 112, 0, 96, 144, 160}, "vm_brick");
    }

    void hotel() {
        cornice(north, 320, -16, 384, 544, "~vm_tpink");
        cornice(south, -320, -16, 384, 544, "~vm_tpink");
        cornice(east, 384, -128, 320, 544, "~vm_tpink");
        canopy(north, 320, 132, 284, "~vm_tcyan");
        canopy(south, -320, 132, 284, "~vm_tcyan");
        canopy(east, 384, -44, 76, "~vm_tcyan");
        sign(east, "~vm_s_coralia", 384, -20, 440, 220, 44);
        sign(south, "~vm_s_coralia", 72, -320, 440, 168, 34);
        sign(north, "~vm_s_coralia", 320, 320, 474, 124, 26);
        sign(north, "~vm_s_alert1", 300, 320, 432, 78, 26);
        sign(south, "~vm_s_alert2", 320, -320, 440, 90, 30);
        sign(north, "~vm_s_strip", 336, 320, 342, 84, 28);
        sign(north, "~vm_s_roof", 168, 50, 352, 80, 30);
        palm(300, 276, 384, 130, 56, 3);
        palm(340, -280, 384, 136, 56, -3);

        roofline(south, 576, 128, 384, 432, "~vm_tpink");
        sign(south, "~vm_s_marina", 256, 576, 344, 140, 38);
        for (int x : {160, 352}) lit_window(south, "~vm_win", x, 576, 264);

        sign(north, "~vm_s_vault", -288, -64, 344, 110, 36);
        sign(north, "~vm_s_alert3", -180, -64, 344, 84, 28);
        sign(north, "~vm_s_drop", -288, -304, 300, 72, 24);
        sign(north, "~vm_s_drop", -512, -304, 290, 64, 24);
        sign(south, "~vm_s_drop", 656, -144, 284, 56, 22);
        prop({-440, -300, 192, -392, -268, 216}, "vm_goldbars");
        prop({-432, -294, 216, -400, -274, 232}, "vm_goldbars");
        for (double y : {-296, -262}) prop({736, y, 192, 768, y + 30, 224}, crate);
    }

    void marina() {
        const Extent fuel_kiosk{768, 320, 192, 960, 592, 480};
        const Extent hoist_shed{896, 128, 192, 1072, 240, 368};
        const Extent barge{928, 688, 0, 1088, 784, 64};
        const Extent customs_gatehouse{1040, -256, 192, 1248, -192, 368};

        block({384, 320, 0, 640, 992, 192}, quay);
        prop({384, 0, 176, 576, 320, 192}, timber);
        piles({394, 566}, {40, 210, 300});
        block({384, -128, 0, 624, 0, 192}, timber);
        block({624, -128, 0, 640, 64, 384}, facade("vm_mint"));
        block({784, -128, 0, 800, 64, 384}, facade("vm_mint"));
        block({640, -128, 0, 784, -32, 96}, timber);
        block({768, 320, 0, 1024, 672, 192}, quay);
        block(fuel_kiosk, Skin(wide("vm_roof")).sides(Tex::fitted("vm_kiosk")));
        prop({640, 592, 176, 768, 672, 192}, timber);
        block({896, -128, 0, 1280, 320, 192}, quay);
        block(hoist_shed, Skin(wide("vm_tin")).sides(Tex::fitted("vm_rolldoor")));
        block({1024, 320, 0, 1280, 384, 192}, quay);

        const std::vector<Point2> smuggling_boat = {{640, 160}, {720, 160}, {768, 224}, {720, 288}, {640, 288}};
        detail.push_back(prism(smuggling_boat, 'z', 0, 48, Skin(wide("vm_timber")).sides(Tex::aligned("vm_hull", 48))));
        plate(west, Tex::fitted("vm_s_perla"), 640, 224, 32, 72, 16, 1, "vm_trim");
        prop({800, 160, 0, 848, 224, 48}, crate);
        prop(barge, timber);

        prop({1248, -128, 192, 1264, 384, 240}, concrete);
        prop({1248, 384, 0, 1264, 960, 240}, quay);
        prop({384, 960, 192, 640, 976, 240}, concrete);
        prop({640, 960, 0, 1264, 976, 240}, quay);
        prop({1248, -320, 192, 1264, -128, 240}, concrete);
        block(customs_gatehouse, Skin(wide("vm_roof")).sides(Tex::aligned("vm_office", 360)));
        stair(1088, 640, 0, 0, -1, 128, concrete);
        stair(896, 864, 0, -1, 0, 96, concrete);

        sign(west, "~vm_s_palma", 768, 456, 452, 184, 40);
        sign(north, "~vm_s_palma", 864, 592, 452, 184, 40);
        sign(south, "~vm_s_palma", 864, 320, 452, 184, 40);
        sign(east, "~vm_s_slip1", 960, 456, 452, 108, 40);
        sign(north, "~vm_s_slip2", 984, 240, 346, 92, 34);
        sign(south, "~vm_s_slip3", 984, 128, 346, 92, 34);
        sign(east, "~vm_s_drain", 384, 32, 104, 60, 20);

        roofline(north, -128, 384, 896, 464, "~vm_tcyan");
        sign(north, "~vm_s_boat", 504, -128, 376, 176, 44);
        sign(north, "~vm_s_alert1", 576, -128, 326, 78, 26);
        lit_window(north, "~vm_win", 432, -128, 264);
        roofline(east, 384, 576, 992, 432, "~vm_tpink");
        canopy(east, 384, 800, 960, "~vm_tcyan");
        sign(east, "~vm_s_club", 384, 880, 356, 176, 44);
        for (int y : {640, 720}) lit_window(east, "~vm_win", 384, y, 264);

        palm(608, 772, 192, 190, 76, -5);
        palm(608, 556, 192, 170, 72, 5);
        palm(1216, 60, 192, 190, 76, -5);
        palm(1216, 352, 192, 170, 72, -4);
        lamp_post(608, 944, 192);
        lamp_post(996, 336, 192);
        lamp_post(912, -300, 192);
    }

    void viaduct() {
        const Extent toll_booth{480, -608, 384, 544, -544, 496};
        const Extent toll_gantry{480, -672, 496, 544, -480, 544};
        const Extent getaway_truck{192, -672, 384, 320, -592, 480};
        const Extent abandoned_van{608, -560, 384, 736, -480, 480};
        const Extent impound_office{64, -976, 192, 224, -736, 352};
        const Extent impound_shelter{640, -976, 192, 832, -768, 352};
        const Extent patrol_car{928, -864, 192, 1088, -768, 272};
        const Extent getaway_sedan{160, -624, 192, 320, -544, 256};

        prop({-192, -672, 368, 896, -584, 384}, road_deck);
        prop({-192, -584, 368, 896, -568, 384}, Skin(wide("vm_concrete")).top("vm_lane"));
        prop({-192, -568, 368, 896, -480, 384}, road_deck);
        prop({128, -480, 368, 288, -320, 384}, road_deck);
        neon({-192, -480, 373, 128, -478, 379}, "~vm_tgold");
        neon({288, -480, 373, 500, -478, 379}, "~vm_tgold");
        neon({700, -480, 373, 896, -478, 379}, "~vm_tgold");
        neon({-192, -674, 373, 288, -672, 379}, "~vm_tgold");
        neon({416, -674, 373, 560, -672, 379}, "~vm_tgold");
        neon({760, -674, 373, 896, -672, 379}, "~vm_tgold");
        prop(toll_booth, Skin(wide("vm_roof")).sides(Tex::fitted("vm_booth")));
        prop(toll_gantry, "vm_dark");
        for (const Side& s : {east, west}) {
            double x = s.out > 0 ? 544 : 480;
            sign(s, "~vm_s_toll1", x, -512, 520, 62, 24);
            sign(s, "~vm_s_toll2", x, -640, 520, 62, 24);
        }
        van(getaway_truck, "vm_truck", "vm_steel");
        van(abandoned_van, "vm_vanmint", "vm_mint");
        for (double x : {0, 480, 784}) prop({x, -608, 192, x + 64, -544, 368}, concrete);
        block(impound_office, Skin(wide("vm_roof")).sides(Tex::fitted("vm_impound")));
        block(impound_shelter, Skin(wide("vm_tin")).sides(Tex::fitted("vm_rolldoor")));
        car(patrol_car, "vm_patrol", "vm_carwhite");
        prop({1010, -846, 272, 1022, -818, 278}, "~vm_red");
        prop({1010, -814, 272, 1022, -786, 278}, "~vm_blue");
        car(getaway_sedan, "vm_sedan", "vm_carcoral");
        prop({-192, -976, 192, 64, -960, 240}, concrete);
        prop({832, -976, 192, 1264, -960, 240}, concrete);
        prop({1248, -960, 192, 1264, -320, 240}, concrete);
        stair(1152, -576, street, -1, 0, 192, road_deck);
        stair(352, -928, street, 0, 1, 128, concrete);

        sign(north, "~vm_s_viaduct", 600, -480, 376, 200, 44);
        sign(south, "~vm_s_viaduct", 660, -672, 376, 200, 44);
        sign(north, "~vm_s_impound", 144, -736, 332, 144, 36);
        sign(north, "~vm_s_impound", 736, -768, 332, 160, 40);
        roofline(south, -320, 384, 896, 464, "~vm_tgold");
        for (int x : {448, 576, 704, 832}) lit_window(south, "~vm_win", x, -320, 264);
        roofline(south, -320, -192, -16, 464, "~vm_tgold");
        sign(south, "~vm_s_vault", -136, -320, 372, 104, 34);
        sign(south, "~vm_s_alert3", -144, -320, 328, 84, 28);

        palm(1208, -392, 192, 180, 76, -4);
        palm(1208, -712, 192, 200, 76, -5);
        palm(-152, -924, 192, 190, 72, 4);
        lamp_post(880, -400, 192);
        lamp_post(-120, -420, 192);
        lamp_post(480, -930, 192);
    }

    void mire() {
        const Extent billboard{-1024, -672, 192, -992, -496, 512};
        const Extent bait_shack{-1248, -512, 0, -1088, -320, 320};
        const Extent night_market{-960, -896, 192, -832, -768, 336};
        const Extent oil_drums{-512, -704, 0, -448, -640, 64};

        prop({-1024, -320, 176, -640, 128, 192}, timber);
        prop({-1264, 0, 176, -1024, 128, 192}, timber);
        prop({-1024, -992, 176, -640, -320, 192}, timber);
        block({-1264, -992, 0, -1024, -896, 192}, timber);
        prop({-640, -896, 176, -256, -736, 192}, timber);
        prop({-384, -672, 368, -256, -480, 384}, road_deck);
        piles({-1010, -654}, {-700, -460, -200, -20});
        piles({-560, -400}, {-886, -746});

        prop(billboard, Skin("vm_dark").face(Face::PosX, Tex::fitted("~vm_board")).face(Face::NegX, Tex::fitted("~vm_boardmire")));
        block(bait_shack, Skin(wide("vm_tin")).sides(Tex::fitted("vm_shack")));
        block(night_market, Skin(wide("vm_tin")).sides(Tex::fitted("vm_market")));
        const std::vector<Point2> airboat = {{-832, -480}, {-736, -480}, {-704, -432}, {-736, -384}, {-832, -384}};
        detail.push_back(prism(airboat, 'z', 0, 48, "vm_steel"));
        const Tex blades = Tex::fitted("{vm_fan");
        m.ent("func_illusionary", {box({-826, -472, 40, -825, -392, 120}, Skin("NULL").face(Face::PosX, blades).face(Face::NegX, blades))},
              {{"rendermode", "4"}, {"renderamt", "255"}});
        prop(oil_drums, Tex::fitted("vm_drums"));
        prop({-976, -160, 0, -912, -96, 48}, crate);
        cypress(-1248, -104, 300);
        cypress(-1248, -808, 320);
        cypress(-1248, -600, 280);
        cypress(-600, -380, 290);
        cypress(-300, -700, 270);

        stair(-640, -576, street, 1, 0, 128, concrete);
        stair(-1120, -640, 0, 0, -1, 128, timber);
        stair(-1120, -256, 0, 0, 1, 128, timber);
        stair(-384, -944, 0, -1, 0, 96, timber);

        sign(east, "~vm_s_bait", -1088, -416, 296, 180, 30);
        sign(north, "~vm_s_bait", -1168, -320, 296, 150, 26);
        sign(north, "~vm_s_market", -896, -768, 320, 124, 26);
        sign(east, "~vm_s_market", -832, -832, 320, 124, 26);
        roofline(south, 128, -1280, -640, 416, "~vm_tpink");
        canopy(south, 128, -912, -752, "~vm_tcyan");
        sign(south, "~vm_s_brisa", -832, 128, 348, 176, 44);
        for (int x : {-1216, -1088, -976, -688}) lit_window(south, "~vm_winbar", x, 128, 264);
        sign(west, "~vm_s_bank", -640, 16, 344, 144, 36);
        sign(west, "~vm_s_alert2", -640, -192, 328, 84, 28);
        sign(south, "~vm_s_drain", -512, -320, 84, 84, 28);
        lamp_post(-660, 108, 192);
        lamp_post(-1010, -340, 192);
        lamp_post(-300, -880, 192);
    }

    void lamp(int x, int y, int z, RGBi c, int intensity, const char* tex) {
        prop({x - 32., y - 16., z - 6., x + 32., y + 16., double(z)}, Skin("vm_trim").bottom(tex));
        m.light(x, y, z - 28, c, intensity);
    }

    void lights() {
        m.point("light_environment", 208, 0, 700,
                {{"_light", "255 165 95 170"}, {"_diffuse_light", "95 105 155 90"}, {"pitch", "-14"}, {"angles", "0 12 0"}});
        Keys glow = {{"origin", "208 0 720"}};
        auto glows = [&](const char* color, int strength, std::initializer_list<const char*> names) {
            for (const char* name : names) glow.push_back({std::string("~vm_") + name, color + (" " + std::to_string(strength))});
        };
        const char *white_glow = "215 225 255", *gold_glow = "255 195 90", *pink_glow = "255 75 165", *cyan_glow = "65 215 255";
        glows(white_glow, 900, {"white"});
        glows(gold_glow, 900, {"gold"});
        glows("150 255 205", 700, {"mint"});
        glows(pink_glow, 900, {"pink"});
        glows(cyan_glow, 400, {"cyan"});
        glows(gold_glow, 450, {"tgold"});
        glows(pink_glow, 500, {"tpink"});
        glows(cyan_glow, 450, {"tcyan"});
        glows(gold_glow, 200, {"s_bank", "s_cafe", "s_slip1", "s_slip2", "s_slip3", "s_viaduct", "s_toll1", "s_toll2", "s_impound", "s_vault", "s_alert1"});
        glows(pink_glow, 220, {"s_club", "s_veramar", "s_coralia", "s_market", "s_strip"});
        glows(cyan_glow, 220, {"s_brisa", "s_marina", "s_palma", "s_boat", "s_bait", "s_roof", "s_drain", "s_drop"});
        glows("255 70 70", 220, {"s_alert2", "s_alert3", "red"});
        glows("80 120 255", 220, {"blue"});
        glows("255 190 120", 120, {"win", "winbar"});
        glows("255 130 140", 110, {"fin", "board", "boardmire"});
        m.ent("info_texlights", {}, glow);
        lamp(256, 896, 384, pink, 150, "~vm_pink");
        lamp(256, 680, 384, cyan, 150, "~vm_white");
        for (int x : {-1152, -960, -768}) lamp(x, 224, 368, gold, 140, "~vm_gold");
        for (int x : {-528, -320, -112})
            for (int y : {16, 224}) lamp(x, y, 448, warm, 170, "~vm_gold");
        for (int x : {-368, -176}) lamp(x, -192, 368, cool, 150, "~vm_white");
        for (int y : {-240, 208}) lamp(208, y, 368, warm, 160, "~vm_gold");
        lamp(304, 0, 368, warm, 130, "~vm_gold");
        for (int x : {560, 700}) lamp(x, -224, 352, warm, 140, "~vm_gold");
        lamp(-544, -160, 352, warm, 140, "~vm_gold");
        for (int y : {-160, 32, 224, 400}) lamp(-384, y, 160, sewer, 120, "~vm_mint");
        lamp(-528, -160, 160, sewer, 90, "~vm_mint");
        for (int x : {-96, 160, 304}) lamp(x, 128, 160, sewer, 110, "~vm_mint");
        for (int x : {-320, -32, 224}) lamp(x, 368, 368, pink, 120, "~vm_pink");
        for (int x : {-96, 144, 400, 672}) lamp(x, -576, 368, warm, 130, "~vm_gold");
    }

    void chevron(const char* name, const char* tex, const Extent& pylon, double z, const std::vector<Face>& sides) {
        std::vector<MapBrush> brushes;
        for (Face side : sides) {
            int axis = side == Face::PosX || side == Face::NegX ? 0 : 1;
            bool positive = side == Face::PosX || side == Face::PosY;
            double near = positive ? pylon[axis + 3] : pylon[axis] - 4;
            double center = (pylon[1 - axis] + pylon[4 - axis]) / 2;
            for (int s : {-1, 1})
                brushes.push_back(prism({{center + s * 44, z}, {center, z + 28}, {center, z + 52}, {center + s * 44, z + 24}}, axis ? 'y' : 'x', near, near + 4,
                                        Skin("NULL").face(side, tex)));
        }
        m.ent("func_wall_toggle", brushes, {{"targetname", name}, {"spawnflags", "1"}, {"rendermode", "5"}, {"renderamt", "255"}});
    }

    void pylon(const Extent& e, double first, const std::vector<Face>& sides) {
        prop(e, Skin("vm_dark").sides(Tex::aligned("vm_pylon", e[5])));
        m.point("env_glow", (e[0] + e[3]) / 2, (e[1] + e[4]) / 2, e[5] + 10,
                {{"model", "sprites/flare6.spr"}, {"rendermode", "3"}, {"renderamt", "200"}, {"rendercolor", "255 70 150"}, {"scale", "0.6"}});
        chevron("chevron1", "vm_chev1", e, first, sides);
        chevron("chevron2", "vm_chev2", e, first + 72, sides);
        chevron("chevron3", "vm_chev3", e, first + 144, sides);
    }

    void heat() {
        pylon({-256, 80, 480, -128, 256, 768}, 544, {Face::PosY});
        pylon({800, 400, 480, 928, 528, 736}, 512, {Face::NegX, Face::NegY, Face::PosX});
        pylon({480, -640, 544, 544, -512, 768}, 552, {Face::NegX, Face::PosX});
        pylon({-1232, -480, 320, -1104, -352, 576}, 352, {Face::PosX, Face::PosY});

        for (auto& s : shutters) {
            const Extent& f = s.frame;
            Extent panel = f;
            int axis = f[3] - f[0] == 16 ? 0 : 1;
            panel[axis] += 4;
            panel[axis + 3] -= 4;
            m.ent("func_wall_toggle", {box(panel, "vm_shutter")}, {{"targetname", s.name}});
            m.ent("trigger_hurt", {box(f, "AAATRIGGER")}, {{"targetname", "hurt_shutter"}, {"spawnflags", "2"}, {"dmg", "2000"}, {"damagetype", "0"}});
            int z = f[5] - 16;
            m.point("ambient_generic", s.light_x, s.light_y, z,
                    {{"targetname", s.name}, {"message", "doors/doormove2.wav"}, {"spawnflags", "56"}, {"health", "8"}, {"pitch", "90"}});
            m.light(s.light_x, s.light_y, z, alarm_red, 170, {{"targetname", "lt_shutter"}, {"spawnflags", "1"}});
        }
        m.light(-272, -192, 320, alarm_red, 200, {{"targetname", "lt_vault"}, {"spawnflags", "1"}});

        m.ent("func_button", {box({-334, 82, 232, -306, 110, 238}, Skin("vm_trim").top(Tex::fitted("+0vm_btn")))},
              {{"target", "mm_heat1"}, {"spawnflags", "1"}, {"wait", "75"}, {"sounds", "3"}, {"speed", "5"}, {"angles", "0 0 0"}});
        m.ent("multi_manager", {}, {{"targetname", "mm_heat1"}, {"origin", "-320 0 400"}, {"snd_siren", "0"}, {"chevron1", "0"}, {"txt_alert1", "0"},
                                    {"shutter_boathouse", "0"}, {"shutter_roof", "0"}, {"mm_heat2", "15"}, {"mm_heat3", "30"}, {"snd_bell", "50"},
                                    {"lt_shutter", "50"}, {"txt_closing", "50"}, {"mm_heat_clear", "55"}});
        m.ent("multi_manager", {}, {{"targetname", "mm_heat2"}, {"origin", "-288 0 400"}, {"chevron2", "0"}, {"txt_alert2", "0"},
                                    {"shutter_shed", "0"}, {"shutter_express", "0"}});
        m.ent("multi_manager", {}, {{"targetname", "mm_heat3"}, {"origin", "-256 0 400"}, {"chevron3", "0"}, {"txt_alert3", "0"},
                                    {"shutter_vault", "0"}, {"lt_vault", "0"}});
        m.ent("multi_manager", {}, {{"targetname", "mm_heat_clear"}, {"origin", "-224 0 400"}, {"shutter_boathouse", "0"}, {"shutter_roof", "0"},
                                    {"shutter_shed", "0"}, {"shutter_express", "0"}, {"shutter_vault", "0"}, {"hurt_shutter", "0"},
                                    {"snd_siren", "0"}, {"chevron1", "0"}, {"chevron2", "0"}, {"chevron3", "0"}, {"hurt_shutter#1", "0.4"},
                                    {"lt_shutter", "0.4"}, {"lt_vault", "0.4"}, {"txt_clear", "0.4"}});
        auto text = [&](int x, const char* name, const char* message, const char* hold, const char* color) {
            m.point("game_text", x, 32, 400, {{"targetname", name}, {"message", message}, {"y", "0.22"}, {"holdtime", hold}, {"color", color},
                                              {"channel", "1"}, {"x", "-1"}, {"effect", "0"}, {"fadein", "0.2"}, {"fadeout", "0.6"}, {"spawnflags", "1"}});
        };
        text(-320, "txt_alert1", "ALERT 1 - BOAT HOUSE AND ROOF GATE OPEN", "5", "255 190 60");
        text(-288, "txt_alert2", "ALERT 2 - SMUGGLER SHED AND VIADUCT GATE OPEN", "5", "255 120 90");
        text(-256, "txt_alert3", "ALERT 3 - BANCO SOL VAULT OPEN!", "5", "255 50 60");
        text(-224, "txt_closing", "SHUTTERS CLOSING: 5 SECONDS", "4.4", "255 160 20");
        text(-192, "txt_clear", "HEAT CLEARED", "2.5", "60 210 255");
    }

    void sounds() {
        auto sound = [&](int x, int y, int z, const char* file, const char* flags, const char* volume, const char* name = "") {
            Keys keys = {{"message", file}, {"spawnflags", flags}, {"health", volume}, {"pitch", "100"}};
            if (*name) keys.push_back({"targetname", name});
            m.point("ambient_generic", x, y, z, keys);
        };
        sound(-320, 96, 420, "ambience/siren.wav", "17", "6", "snd_siren");
        sound(-320, 64, 420, "buttons/bell1.wav", "49", "10", "snd_bell");
        sound(208, 0, 560, "ambience/wind2.wav", "8", "3");
        sound(-384, -64, 120, "ambience/drips.wav", "2", "5");
        sound(-384, 352, 120, "ambience/drips.wav", "2", "5");
    }

    void item(const char* cls, int x, int y, int floor) { m.point(cls, x, y, floor + 16); }

    void pickups() {
        m.ent("func_recharge", {box({-104, -160, 224, -96, -128, 272}, Skin("vm_trim").face(Face::NegX, Tex::fitted("+0vm_hev")))}, {{"dmdelay", "1"}});
        m.ent("func_healthcharger", {box({-448, -240, 224, -440, -208, 272}, Skin("vm_trim").face(Face::PosX, Tex::fitted("+0vm_hp")))},
              {{"dmdelay", "1"}});

        item("weapon_rpg", 624, -224, 192);
        item("ammo_rpgclip", 544, -224, 192);
        item("item_battery", 704, -224, 192);
        item("item_longjump", -544, -128, 192);
        item("weapon_crossbow", -576, -176, 192);
        item("ammo_crossbow", -496, -144, 192);
        item("weapon_gauss", -288, -144, 192);
        item("ammo_gaussclip", -208, -144, 192);

        item("weapon_shotgun", -1024, 672, 192);
        item("ammo_buckshot", -1024, 736, 192);
        item("weapon_9mmAR", -640, 800, 192);
        item("ammo_9mmAR", -576, 800, 192);
        item("ammo_357", -1120, 864, 192);
        item("weapon_handgrenade", -224, 368, 384);
        item("item_healthkit", -864, 368, 192);
        item("item_battery", -224, 544, 192);
        item("weapon_9mmAR", 224, 656, 192);
        item("ammo_9mmAR", 192, 656, 192);
        item("ammo_ARgrenades", 192, 768, 192);
        item("item_healthkit", -832, 224, 192);
        item("item_battery", -720, 224, 192);
        item("ammo_buckshot", -128, 224, 192);
        item("item_healthkit", -544, 48, 192);
        item("weapon_tripmine", 192, -192, 192);
        item("item_battery", 288, 192, 192);
        item("weapon_357", 80, 176, 384);
        item("ammo_357", 80, 240, 384);
        item("item_battery", 224, -192, 384);
        item("item_healthkit", 320, -192, 384);

        item("weapon_handgrenade", 1088, -64, 192);
        item("item_battery", 1152, 256, 192);
        item("item_healthkit", 992, 624, 192);
        item("ammo_9mmAR", 480, 640, 192);
        item("ammo_gaussclip", 704, 224, 48);
        item("weapon_shotgun", 832, 96, 0);
        item("ammo_buckshot", 832, 32, 0);
        item("item_battery", 992, 896, 0);
        item("item_healthkit", 1152, 768, 0);

        item("weapon_shotgun", 848, -624, 384);
        item("ammo_buckshot", 784, -624, 384);
        item("ammo_rpgclip", 128, -576, 384);
        item("item_battery", 384, -544, 384);
        item("weapon_357", 480, -832, 192);
        item("ammo_357", 544, -832, 192);
        item("weapon_9mmAR", 48, -416, 192);
        item("ammo_9mmAR", -16, -416, 192);
        item("item_healthkit", 992, -416, 192);
        item("item_battery", 1184, -832, 192);

        item("weapon_9mmAR", -832, -160, 192);
        item("ammo_9mmAR", -768, -160, 192);
        item("weapon_hornetgun", -512, -832, 192);
        item("item_battery", -832, -640, 192);
        item("weapon_shotgun", -768, -560, 0);
        item("ammo_buckshot", -704, -560, 0);
        item("item_healthkit", -384, -448, 0);
        item("item_battery", -960, 0, 0);

        item("weapon_satchel", -384, 128, 0);
        item("item_healthkit", -496, 320, 0);
        item("item_battery", -32, 128, 0);
        item("ammo_crossbow", 224, 128, 0);
    }

    void spawns() {
        m.point("info_player_start", -640, 640, 229, {{"angles", "0 0 0"}});
        for (auto [x, y, z, yaw] :
             {std::tuple{-1088, 768, 192, 0}, {-768, 864, 192, 270}, {-32, 752, 192, 225}, {192, 896, 192, 270}, {512, 832, 192, 270}, {512, 448, 192, 0},
              {1152, 128, 192, 180}, {960, -224, 192, 270}, {928, -912, 192, 180}, {-64, -832, 192, 90}, {624, -640, 384, 180}, {-736, -832, 192, 0},
              {-832, -384, 192, 90}, {-1088, 224, 192, 0}, {-512, 192, 192, 0}, {256, 0, 192, 180}})
            m.point("info_player_deathmatch", x, y, z + 37, {{"angles", "0 " + std::to_string(yaw) + " 0"}});
    }
};

}

MapWriter build_map() {
    Veramar v;
    v.rooms();
    v.pavement();
    v.walls();
    v.openings();
    v.neon_strip();
    v.interiors();
    v.hotel();
    v.marina();
    v.viaduct();
    v.mire();
    v.lights();
    v.heat();
    v.sounds();
    v.pickups();
    v.spawns();
    v.m.ent("func_detail", v.detail, {{"zhlt_detaillevel", "1"}});
    v.m.worldspawn = {{"wad", "veramar.wad"}, {"message", "Veramar"}, {"skyname", "veramar"}, {"MaxRange", "4096"}};
    v.m.world = v.carver.brushes();
    v.m.world.insert(v.m.world.end(), v.world.begin(), v.world.end());
    return v.m;
}
