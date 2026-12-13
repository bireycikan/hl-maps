#include "checks.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include "records.h"
#include "report.h"

namespace fs = std::filesystem;

static std::string get(const EntityKeys& e, const std::string& key) {
    auto it = e.find(key);
    return it == e.end() ? std::string() : it->second;
}

static Vec parse_vec(const std::string& s) {
    Vec v;
    std::istringstream in(s);
    in >> v.x >> v.y >> v.z;
    return v;
}

static bool starts_with(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }

static bool is_spawn(const std::string& c) { return c == "info_player_deathmatch" || c == "info_player_start"; }

std::vector<Probe> read_probes(const std::string& path) {
    std::vector<Probe> probes;
    for (const Record& r : read_records(path)) {
        if (r.words[0] != "probe" || r.words.size() < 5) throw std::runtime_error(r.where + ": probe <x> <y> <z> <name>");
        probes.push_back({r.rest(4), {r.number(1), r.number(2), r.number(3)}});
    }
    return probes;
}

void check_limits(const Bsp& b) {
    std::puts("limits (engine):");
    const std::tuple<const char*, Lump, int, int> limits[] = {
        {"models", Lump::Models, 64, 512},
        {"planes", Lump::Planes, 20, 32767},
        {"vertexes", Lump::Vertexes, 12, 65535},
        {"nodes", Lump::Nodes, 24, 32767},
        {"texinfo", Lump::Texinfo, 40, 8192},
        {"faces", Lump::Faces, 20, 65535},
        {"clipnodes", Lump::Clipnodes, 8, 32767},
        {"leafs", Lump::Leafs, 28, 8192},
        {"marksurfaces", Lump::Marksurfaces, 2, 65535},
        {"edges", Lump::Edges, 4, 256000},
        {"surfedges", Lump::Surfedges, 4, 512000},
    };
    std::vector<std::tuple<double, std::string, int, int>> worst;
    for (auto [name, lump, size, max] : limits) {
        int count = b.lump(lump).size() / size;
        worst.push_back({(double)count / max, name, count, max});
        if (count > max) report_error(std::string(name) + ": " + std::to_string(count) + " > " + std::to_string(max));
    }
    std::sort(worst.rbegin(), worst.rend());
    std::string line = " ";
    for (int i = 0; i < 4; i++) {
        auto& [ratio, name, count, max] = worst[i];
        char buf[128];
        std::snprintf(buf, sizeof buf, "%s %s %d/%d (%.1f%%)", i ? "," : "", name.c_str(), count, max, 100 * ratio);
        line += buf;
    }
    std::puts(line.c_str());
    std::printf("  lightdata %zu KiB, entdata %zu bytes\n", b.lump(Lump::Lighting).size() / 1024, b.lump(Lump::Entities).size());
}

void check_textures(const Bsp& b) {
    const std::vector<unsigned char>& t = b.lump(Lump::Textures);
    auto read_int = [&](size_t at) {
        int v;
        std::memcpy(&v, t.data() + at, 4);
        return v;
    };
    int n = read_int(0);
    std::vector<std::string> missing;
    for (int i = 0; i < n; i++) {
        int o = read_int(4 + 4 * i);
        if (o < 0) {
            missing.push_back("?");
            continue;
        }
        std::string name(reinterpret_cast<const char*>(t.data() + o), strnlen(reinterpret_cast<const char*>(t.data() + o), 16));
        if (read_int(o + 24) == 0) missing.push_back(name);
    }
    std::printf("textures: %d in the bsp, %zu not embedded\n", n, missing.size());
    if (!missing.empty()) {
        std::string list;
        for (auto& m : missing) list += (list.empty() ? "" : ", ") + m;
        report_error("textures not embedded (players would need the .wad): " + list);
    }
}

void check_links(const Bsp& b) {
    std::set<std::string> names;
    for (auto& e : b.ents)
        if (e.count("targetname")) names.insert(e.at("targetname"));
    for (auto& e : b.ents) {
        std::vector<std::string> targets;
        if (e.count("target")) targets.push_back(e.at("target"));
        if (get(e, "classname") == "multi_manager") {
            std::vector<std::string> keys;
            for (auto& [k, v] : e)
                if (k != "classname" && k != "targetname" && k != "origin") keys.push_back(k);
            if (keys.size() > 16)
                report_error("multi_manager " + get(e, "targetname") + " has " + std::to_string(keys.size()) + " targets (max 16)");
            for (auto& k : keys) targets.push_back(k.substr(0, k.find('#')));
        }
        for (const char* k : {"LightningStart", "LightningEnd"})
            if (e.count(k)) targets.push_back(e.at(k));
        for (auto& t : targets)
            if (!names.count(t)) report_error(get(e, "classname") + " targets unknown \"" + t + "\"");
        std::string model = get(e, "model");
        if (starts_with(model, "*")) {
            int m = std::atoi(model.c_str() + 1);
            if (!(0 < m && m < (int)b.models.size())) report_error(get(e, "classname") + " uses missing model " + model);
        }
    }
    if (error_count() == 0) std::printf("entities: %zu, %zu names, links ok\n", b.ents.size(), names.size());
}

void check_placement(const Bsp& b) {
    std::vector<int> solids = {0};
    const std::set<std::string> solid_classes = {"func_wall", "func_button", "func_healthcharger", "func_recharge", "func_door", "func_breakable"};
    for (auto& e : b.ents) {
        std::string model = get(e, "model"), c = get(e, "classname");
        if (!starts_with(model, "*")) continue;
        if (solid_classes.count(c) || (c == "func_wall_toggle" && !(std::atoi(get(e, "spawnflags").c_str()) & 1)))
            solids.push_back(std::atoi(model.c_str() + 1));
    }
    std::puts("spawns and pickups (compiled hulls):");
    int spawns = 0, items = 0;
    std::vector<Vec> deathmatch;
    for (auto& e : b.ents) {
        std::string c = get(e, "classname"), origin = get(e, "origin");
        if (is_spawn(c)) {
            spawns++;
            Vec o = parse_vec(origin);
            if (c == "info_player_deathmatch") deathmatch.push_back(o);
            o.z += 1;
            if (b.solid(o, hull_stand, solids)) {
                report_error(c + " at " + origin + " is stuck in a wall");
                continue;
            }
            bool floor = false;
            for (int z = 1; z < 19 && !floor; z++) floor = b.solid({o.x, o.y, o.z - z}, hull_stand, solids);
            if (!floor) report_error(c + " at " + origin + " is floating");
        }
        std::string prefix = c.substr(0, c.find('_'));
        if (prefix == "weapon" || prefix == "ammo" || prefix == "item") {
            items++;
            Vec o = parse_vec(origin);
            bool weapon = starts_with(c, "weapon_");
            int hull = weapon ? hull_point : hull_crouch;
            Vec p{o.x, o.y, o.z + (weapon ? 0 : 18)};
            if (b.solid(p, hull, solids)) {
                report_error(c + " at " + origin + " starts in a wall and will be removed");
                continue;
            }
            bool floor = false;
            for (int z = 1; z < 257 && !floor; z++) floor = b.solid({p.x, p.y, p.z - z}, hull, solids);
            if (!floor) report_error(c + " at " + origin + " has no floor below");
        }
    }
    for (size_t i = 0; i < deathmatch.size(); i++)
        for (size_t j = i + 1; j < deathmatch.size(); j++) {
            Vec d = deathmatch[i] - deathmatch[j];
            if (dot(d, d) < 100 * 100) {
                char buf[160];
                std::snprintf(buf, sizeof buf, "spawns closer than 100 units: (%g %g %g) / (%g %g %g)", deathmatch[i].x, deathmatch[i].y,
                              deathmatch[i].z, deathmatch[j].x, deathmatch[j].y, deathmatch[j].z);
                report_error(buf);
            }
        }
    std::printf("  %d spawns, %d pickups checked\n", spawns, items);
}

void check_lighting(const Bsp& b, const std::vector<Probe>& probes) {
    std::puts("light level (what a player model standing there is lit with):");
    std::vector<Probe> points = probes;
    for (auto& e : b.ents)
        if (is_spawn(get(e, "classname"))) points.push_back({get(e, "classname"), parse_vec(get(e, "origin"))});
    size_t width = 0;
    for (auto& p : points) width = std::max(width, p.name.size());
    std::vector<std::string> dark;
    for (auto& p : points) {
        auto c = b.light_at({p.pos.x, p.pos.y, p.pos.z + 8});
        double v = c ? ((*c)[0] + (*c)[1] + (*c)[2]) / 3.0 : -1;
        if (0 <= v && v < 12) dark.push_back(p.name);
        std::string bar = v >= 0 ? std::string((int)(v / 8), '#') : "no floor";
        std::printf("  %-*s %5d %5d %4d  %5.0f  %s\n", (int)width, p.name.c_str(), (int)p.pos.x, (int)p.pos.y, (int)p.pos.z, v, bar.c_str());
    }
    const std::vector<unsigned char>& light = b.lump(Lump::Lighting);
    double sum = 0;
    long long count = 0, black = 0, blown = 0;
    for (size_t f = 0; f < b.faces.size(); f++) {
        int offset = b.faces[f].light_offset;
        if (offset < 0) continue;
        FaceExtent x = b.face_extent(f);
        size_t end = offset + 3 * (size_t)(x.size[0] / 16 + 1) * (x.size[1] / 16 + 1);
        if (end > light.size()) {
            report_error("face " + std::to_string(f) + " has light data past the end of the lump");
            continue;
        }
        for (size_t i = offset; i < end; i += 3) {
            double v = (light[i] + light[i + 1] + light[i + 2]) / 3.0;
            sum += v;
            count++;
            black += v < 6;
            blown += v > 250;
        }
    }
    std::printf("  whole map: mean %.0f, %.1f%% near black, %.1f%% blown out\n", sum / count, 100.0 * black / count, 100.0 * blown / count);
    for (auto& n : dark) report_error(n + " is close to pitch black");
}

void check_resources(const Bsp& b, const std::string& bsp_path, const std::string& game) {
    std::set<std::string> need;
    std::string sky;
    for (auto& e : b.ents) {
        std::string c = get(e, "classname");
        if (c == "worldspawn") sky = get(e, "skyname");
        if (c == "ambient_generic" && e.count("message")) need.insert("sound/" + e.at("message"));
        if (c == "env_beam" && e.count("texture")) need.insert(e.at("texture"));
        if ((c == "env_glow" || c == "env_sprite") && e.count("model")) need.insert(e.at("model"));
        for (const char* k : {"noise", "noise1", "noise2", "noise3"})
            if (e.count(k) && e.at(k).find('.') != std::string::npos) need.insert("sound/" + e.at(k));
    }
    fs::path valve = fs::absolute(bsp_path).parent_path().parent_path();
    std::vector<std::string> missing;
    for (auto& f : need)
        if (!fs::is_regular_file(fs::path(game) / f)) missing.push_back(f);
    for (const char* s : {"up", "dn", "lf", "rt", "ft", "bk"}) {
        std::string f = "gfx/env/" + sky + s + ".tga";
        if (!fs::is_regular_file(valve / f)) missing.push_back(f);
    }
    std::printf("resources: %zu files and 6 sky faces checked, %zu missing\n", need.size(), missing.size());
    for (auto& f : missing) report_error("missing file " + f);
}
