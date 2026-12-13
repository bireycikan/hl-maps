#include "carver.h"
#include <algorithm>
#include <optional>
#include <set>
#include <stdexcept>
#include <tuple>

using Cell = std::array<int, 3>;

struct Signature {
    bool sky = false;
    std::map<std::string, Tex> faces;
};

static bool same_look(const Tex& a, const Tex& b) { return a.name == b.name && a.top == b.top && a.scale == b.scale; }

static std::optional<Signature> merge(const Signature& a, const Signature& b) {
    if (a.sky != b.sky) return std::nullopt;
    Signature m = a;
    for (auto& [d, t] : b.faces) {
        auto it = a.faces.find(d);
        if (it != a.faces.end() && !same_look(it->second, t)) return std::nullopt;
        m.faces.insert_or_assign(d, t);
    }
    return m;
}

std::vector<Brush> RoomCarver::brushes() const {
    std::array<std::vector<double>, 3> cs;
    for (int i = 0; i < 3; i++) {
        std::set<double> values;
        for (auto& op : ops) {
            values.insert(op.extent[i]);
            values.insert(op.extent[i + 3]);
        }
        std::vector<double> c(values.begin(), values.end());
        cs[i] = {c.front() - 32, c.front() - 16};
        cs[i].insert(cs[i].end(), c.begin(), c.end());
        cs[i].push_back(c.back() + 16);
        cs[i].push_back(c.back() + 32);
    }
    Cell N{(int)cs[0].size() - 1, (int)cs[1].size() - 1, (int)cs[2].size() - 1};
    auto index = [&](int i, double v) { return (int)(std::lower_bound(cs[i].begin(), cs[i].end(), v) - cs[i].begin()); };

    std::map<Cell, const Op*> cells;
    for (auto& op : ops) {
        Cell lo, hi;
        for (int i = 0; i < 3; i++) {
            lo[i] = index(i, op.extent[i]);
            hi[i] = index(i, op.extent[i + 3]);
        }
        for (int x = lo[0]; x < hi[0]; x++)
            for (int y = lo[1]; y < hi[1]; y++)
                for (int z = lo[2]; z < hi[2]; z++) cells[{x, y, z}] = &op;
    }
    auto is_air = [&](Cell k) {
        auto it = cells.find(k);
        return it != cells.end() && it->second->air;
    };

    std::map<Cell, Signature> signatures;
    for (int x = 0; x < N[0]; x++)
        for (int y = 0; y < N[1]; y++)
            for (int z = 0; z < N[2]; z++) {
                Cell k{x, y, z};
                if (is_air(k)) {
                    for (int i = 0; i < 3; i++)
                        if (k[i] <= 0 || k[i] >= N[i] - 1) throw std::runtime_error("air reaches the outside");
                    continue;
                }
                Signature s;
                for (auto& [d, n] : directions) {
                    Cell q{x + (int)n.x, y + (int)n.y, z + (int)n.z};
                    if (!is_air(q)) continue;
                    auto own = cells.find(k);
                    const Skin& skin = own != cells.end() ? own->second->skin : cells.at(q)->skin;
                    s.faces.insert_or_assign(d, skin.pick(d));
                }
                if (s.faces.empty()) {
                    bool near_air = false;
                    for (int a = -1; a <= 1 && !near_air; a++)
                        for (int b = -1; b <= 1 && !near_air; b++)
                            for (int c = -1; c <= 1 && !near_air; c++) near_air = is_air({x + a, y + b, z + c});
                    if (!near_air) continue;
                }
                std::set<std::string> names;
                for (auto& [d, t] : s.faces) names.insert(t.name);
                s.sky = names.count("sky") > 0;
                if (s.sky && names.size() > 1) throw std::runtime_error("sky and wall on one cell");
                signatures[k] = s;
            }

    std::vector<Cell> order;
    for (auto& [k, s] : signatures) order.push_back(k);
    std::sort(order.begin(), order.end(), [](const Cell& a, const Cell& b) {
        return std::tie(a[2], a[1], a[0]) < std::tie(b[2], b[1], b[0]);
    });
    std::set<Cell> used;
    std::vector<Brush> out;
    for (const Cell& k : order) {
        if (used.count(k)) continue;
        Cell lo = k, hi{k[0] + 1, k[1] + 1, k[2] + 1};
        Signature S = signatures.at(k);
        for (bool grown = true; grown;) {
            grown = false;
            for (int ax = 0; ax < 3; ax++) {
                if (hi[ax] >= N[ax]) continue;
                Cell from = lo, to = hi;
                from[ax] = hi[ax];
                to[ax] = hi[ax] + 1;
                std::optional<Signature> M = S;
                for (int x = from[0]; x < to[0] && M; x++)
                    for (int y = from[1]; y < to[1] && M; y++)
                        for (int z = from[2]; z < to[2] && M; z++) {
                            Cell q{x, y, z};
                            auto it = signatures.find(q);
                            M = used.count(q) || it == signatures.end() ? std::nullopt : merge(*M, it->second);
                        }
                if (M) {
                    S = *M;
                    hi[ax]++;
                    grown = true;
                }
            }
        }
        for (int x = lo[0]; x < hi[0]; x++)
            for (int y = lo[1]; y < hi[1]; y++)
                for (int z = lo[2]; z < hi[2]; z++) used.insert({x, y, z});
        Extent e{cs[0][lo[0]], cs[1][lo[1]], cs[2][lo[2]], cs[0][hi[0]], cs[1][hi[1]], cs[2][hi[2]]};
        if (S.sky) out.push_back(box(e, "sky"));
        else {
            Skin skin{{"*", "NULL"}, {"side", "NULL"}};
            for (auto& [d, t] : S.faces) skin = skin.with(d, t);
            out.push_back(box(e, skin));
        }
    }
    return out;
}
