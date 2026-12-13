#include <algorithm>
#include <string>
#include "carver.h"
#include "map_program.h"

namespace {

const RGBi warm{255, 190, 120}, cool{190, 210, 255}, pink{255, 90, 170}, cyan{70, 220, 255}, gold{255, 200, 90}, alarm_red{255, 36, 24};

const double street = 192;

Tex wide(const std::string& name) { return Tex::scaled(name, 2); }

Skin outdoors(const std::string& ground) { return Skin("sky").top(wide(ground)); }

Skin room(const std::string& wall, const std::string& floor) { return Skin().sides(wall).top(floor).bottom("vm_ceil"); }

Skin facade(const std::string& wall) { return Skin(wide(wall)).top(wide("vm_roof")); }

const Skin doorway("vm_trim");
const Skin concrete(wide("vm_concrete"));
const Skin road_deck = Skin(wide("vm_concrete")).top(wide("vm_road"));
const Skin timber(wide("vm_timber"));
const Skin crate("vm_crate");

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

        carver.air({144, 592, 192, 368, 976, 384}, room("vm_mint", "vm_marble"));
        carver.air({-1264, 144, 192, -656, 304, 368}, room("vm_cream", "vm_marble"));
        carver.air({-624, -64, 192, -16, 304, 448}, room("vm_cream", "vm_marble"));
        carver.air({-448, -304, 192, -96, -80, 368}, room("vm_steel", "vm_concrete"));
        carver.air({0, -304, 192, 368, 304, 368}, room("vm_coral", "vm_marble"));
        carver.air({464, -304, 192, 784, -144, 352}, room("vm_timber", "vm_concrete"));
        carver.air({-624, -304, 192, -464, -80, 352}, room("vm_tin", "vm_timber"));
        carver.air({-576, -304, 0, -192, 640, 160}, room("vm_brick", "vm_concrete"));
        carver.air({-192, 64, 0, 368, 192, 160}, room("vm_brick", "vm_concrete"));

        carver.air({0, -304, 384, 368, 304, 544}, Skin(wide("vm_cream")).top(wide("vm_marble")));
        carver.air({0, -304, 544, 368, 304, 896}, "sky");
        for (const Extent& roof :
             {Extent{-624, 64, 480, -16, 320, 896}, Extent{-1280, 224, 416, -640, 320, 896}, Extent{-1280, 128, 416, -640, 192, 896},
              Extent{128, 592, 432, 240, 992, 896}, Extent{272, 592, 432, 384, 992, 896}, Extent{384, -208, 464, 896, -128, 896},
              Extent{384, -320, 464, 896, -240, 896}, Extent{-640, -320, 464, -256, -192, 896}, Extent{-192, -320, 464, -16, -192, 896}})
            carver.air(roof, outdoors("vm_roof"));
    }

    void walls() {
        carver.solid({-1280, 304, 192, -640, 320, 416}, facade("vm_mint").face(Face::NegY, "vm_cream"));
        carver.solid({-1280, 128, 0, -640, 144, 416}, facade("vm_mint").face(Face::PosY, "vm_cream"));
        carver.solid({-624, 304, 192, -16, 320, 480}, facade("vm_coral").face(Face::NegY, "vm_cream"));
        carver.solid({-640, -192, 0, -624, 320, 480}, facade("vm_coral").face(Face::PosX, "vm_cream"));
        carver.solid({-640, -320, 0, -624, -192, 464}, facade("vm_tin").face(Face::PosX, "vm_tin"));
        carver.solid({-624, -320, 0, -256, -304, 464}, facade("vm_tin").face(Face::PosY, "vm_tin"));
        carver.solid({-192, -320, 192, -16, -304, 464}, facade("vm_coral").face(Face::PosY, "vm_steel"));

        carver.solid({128, 576, 192, 144, 992, 432}, facade("vm_coral").face(Face::PosX, "vm_mint"));
        carver.solid({368, 576, 0, 384, 992, 432}, facade("vm_coral").face(Face::NegX, "vm_mint"));
        carver.solid({128, 576, 192, 384, 592, 432}, facade("vm_coral").face(Face::PosY, "vm_mint"));

        carver.solid({-16, 304, 192, 384, 320, 384}, facade("vm_cream").face(Face::NegY, "vm_coral"));
        carver.solid({-16, -320, 192, 384, -304, 384}, facade("vm_cream").face(Face::PosY, "vm_coral"));
        carver.solid({-16, -304, 192, 0, 304, 384}, facade("vm_cream").face(Face::PosX, "vm_coral"));
        carver.solid({368, -320, 0, 384, 320, 384}, facade("vm_cream").face(Face::NegX, "vm_coral"));
        for (const Extent& parapet : {Extent{-16, 304, 384, 384, 320, 544}, Extent{-16, -320, 384, 384, -304, 544},
                                      Extent{-16, -304, 384, 0, 304, 544}, Extent{368, -304, 384, 384, 304, 544}})
            carver.solid(parapet, facade("vm_cream"));

        carver.solid({384, -144, 0, 896, -128, 464}, facade("vm_mint").face(Face::NegY, "vm_timber"));
        carver.solid({384, -320, 192, 896, -304, 464}, facade("vm_cream").face(Face::PosY, "vm_timber"));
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

    void neon_strip() {
        const Extent cafe_oro{-960, 416, 192, -768, 608, 480};
        const Extent bus_shelter{-128, 416, 192, 0, 592, 368};
        const Extent newsstand{-512, 768, 192, -384, 896, 352};
        const Extent cash_van{-912, 672, 192, -704, 768, 304};

        prop({-384, 320, 368, 128, 416, 384}, road_deck);
        prop({-160, 368, 384, -144, 416, 512}, facade("vm_coral"));
        prop({128, 320, 368, 320, 416, 384}, road_deck);
        prop({128, 320, 384, 144, 368, 512}, facade("vm_coral"));
        block(cafe_oro, facade("vm_coral"));
        block(bus_shelter, facade("vm_mint"));
        block(newsstand, facade("vm_cream"));
        prop(cash_van, "vm_steel");
        prop({-976, 672, 192, -912, 736, 240}, crate);
        prop({-1120, 480, 192, -1024, 608, 224}, "vm_concrete");
        prop({-224, 784, 192, -128, 880, 224}, "vm_concrete");
        prop({-464, 448, 192, -448, 640, 224}, "vm_concrete");
        prop({-320, 448, 192, -304, 640, 224}, "vm_concrete");

        prop({-1184, 928, 192, -800, 976, 544}, facade("vm_mint"));
        prop({-704, 928, 192, -352, 976, 672}, facade("vm_cream"));
        prop({-256, 928, 192, 64, 976, 496}, facade("vm_coral"));
        prop({-1264, 416, 192, -1216, 704, 576}, facade("vm_cream"));
        prop({-1264, 768, 192, -1216, 912, 480}, facade("vm_coral"));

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

        prop(club_bar, "vm_marble");
        prop(club_stage, "vm_marble");
        prop(brisa_bar, "vm_marble");
        prop(bank_teller, "vm_marble");
        prop(alarm_pedestal, "vm_steel");

        prop(roof_cabana, facade("vm_mint"));
        prop(roof_pool, Skin("vm_marble").top("~vm_cyan"));
        prop({112, -208, 384, 128, -16, 416}, "vm_concrete");
        stair(64, 48, street, 0, -1, 96, "vm_marble");

        block({-336, -304, 0, -240, -192, 64}, "vm_concrete");
        block({-576, -304, 0, -464, -208, 64}, "vm_concrete");
        prop({-416, 256, 0, -352, 320, 160}, "vm_brick");
        prop({64, 112, 0, 96, 144, 160}, "vm_brick");
    }

    void marina() {
        const Extent fuel_kiosk{768, 320, 192, 960, 592, 480};
        const Extent hoist_shed{896, 128, 192, 1072, 240, 368};
        const Extent barge{928, 688, 0, 1088, 784, 64};
        const Extent customs_gatehouse{1040, -256, 192, 1248, -192, 368};

        block({384, 320, 0, 640, 992, 192}, concrete);
        prop({384, 0, 176, 576, 320, 192}, timber);
        block({384, -128, 0, 624, 0, 192}, timber);
        block({624, -128, 0, 640, 64, 384}, facade("vm_mint"));
        block({784, -128, 0, 800, 64, 384}, facade("vm_mint"));
        block({640, -128, 0, 784, -32, 96}, timber);
        block({768, 320, 0, 1024, 672, 192}, concrete);
        block(fuel_kiosk, facade("vm_coral"));
        prop({640, 592, 176, 768, 672, 192}, timber);
        block({896, -128, 0, 1280, 320, 192}, concrete);
        block(hoist_shed, facade("vm_tin"));
        block({1024, 320, 0, 1280, 384, 192}, concrete);
        const std::vector<Point2> smuggling_boat = {{640, 160}, {720, 160}, {768, 224}, {720, 288}, {640, 288}};
        detail.push_back(prism(smuggling_boat, 'z', 0, 48, "vm_cream"));
        prop({800, 160, 0, 848, 224, 48}, crate);
        prop(barge, timber);
        prop({1248, -128, 192, 1264, 384, 240}, concrete);
        prop({1248, 384, 0, 1264, 960, 240}, concrete);
        prop({384, 960, 192, 640, 976, 240}, concrete);
        prop({640, 960, 0, 1264, 976, 240}, concrete);
        prop({1248, -320, 192, 1264, -128, 240}, concrete);
        block(customs_gatehouse, facade("vm_cream"));
        stair(1088, 640, 0, 0, -1, 128, concrete);
        stair(896, 864, 0, -1, 0, 96, concrete);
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

        prop({-192, -672, 368, 896, -480, 384}, road_deck);
        prop({128, -480, 368, 288, -320, 384}, road_deck);
        prop(toll_booth, facade("vm_mint"));
        prop(toll_gantry, "vm_steel");
        prop(getaway_truck, "vm_steel");
        prop(abandoned_van, "vm_mint");
        for (double x : {0, 480, 784}) prop({x, -608, 192, x + 64, -544, 368}, concrete);
        block(impound_office, facade("vm_coral"));
        block(impound_shelter, facade("vm_tin"));
        prop(patrol_car, "vm_cream");
        prop(getaway_sedan, "vm_coral");
        prop({-192, -976, 192, 64, -960, 240}, concrete);
        prop({832, -976, 192, 1264, -960, 240}, concrete);
        prop({1248, -960, 192, 1264, -320, 240}, concrete);
        stair(1152, -576, street, -1, 0, 192, road_deck);
        stair(352, -928, street, 0, 1, 128, concrete);
    }

    void mire() {
        const Extent cypress_north{-1264, -160, 0, -1232, -32, 304};
        const Extent cypress_south{-1264, -864, 0, -1232, -736, 320};
        const Extent billboard{-1024, -672, 192, -992, -496, 512};
        const Extent bait_shack{-1248, -512, 0, -1088, -320, 320};
        const Extent night_market{-960, -896, 192, -832, -768, 336};
        const Extent oil_drums{-512, -704, 0, -448, -640, 64};

        prop({-1024, -320, 176, -640, 128, 192}, timber);
        prop({-1264, 0, 176, -1024, 128, 192}, timber);
        prop({-976, -160, 0, -912, -96, 48}, crate);
        prop(cypress_north, "vm_timber");
        prop({-1024, -992, 176, -640, -320, 192}, timber);
        block({-1264, -992, 0, -1024, -896, 192}, timber);
        prop({-640, -896, 176, -256, -736, 192}, timber);
        prop({-384, -672, 368, -256, -480, 384}, road_deck);
        prop(billboard, facade("vm_steel"));
        block(bait_shack, facade("vm_tin"));
        block(night_market, facade("vm_tin"));
        const std::vector<Point2> airboat = {{-832, -480}, {-736, -480}, {-704, -432}, {-736, -384}, {-832, -384}};
        detail.push_back(prism(airboat, 'z', 0, 48, "vm_steel"));
        prop(oil_drums, "vm_steel");
        prop(cypress_south, "vm_timber");
        stair(-640, -576, street, 1, 0, 128, concrete);
        stair(-1120, -640, 0, 0, -1, 128, timber);
        stair(-1120, -256, 0, 0, 1, 128, timber);
        stair(-384, -944, 0, -1, 0, 96, timber);
    }

    void lamp(int x, int y, int z, RGBi c, int intensity, const char* tex) {
        prop({x - 32., y - 16., z - 6., x + 32., y + 16., double(z)}, Skin("vm_trim").bottom(tex));
        m.light(x, y, z - 28, c, intensity);
    }

    void lights() {
        m.point("light_environment", 208, 0, 700,
                {{"_light", "255 165 95 170"}, {"_diffuse_light", "95 105 155 90"}, {"pitch", "-14"}, {"angles", "0 12 0"}});
        m.ent("info_texlights", {}, {{"origin", "208 0 720"}, {"~vm_white", "215 225 255 900"}, {"~vm_gold", "255 200 100 900"},
                                     {"~vm_pink", "255 90 170 900"}, {"~vm_cyan", "70 220 255 400"}});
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
        for (int y : {-160, 32, 224, 400}) lamp(-384, y, 160, cool, 120, "~vm_white");
        lamp(-528, -160, 160, cool, 90, "~vm_white");
        for (int x : {-96, 160, 304}) lamp(x, 128, 160, cool, 110, "~vm_white");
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
        prop(e, "vm_dark");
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
    v.walls();
    v.openings();
    v.neon_strip();
    v.interiors();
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
