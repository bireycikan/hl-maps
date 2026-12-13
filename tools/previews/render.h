#pragma once
#include <set>
#include <string>
#include <vector>
#include "mapfile.h"
#include "skybox.h"

struct Camera {
    std::string name;
    Vec eye, target;
    double fov;
    bool breach;
};

struct PreviewSet {
    std::vector<Camera> cameras;
    std::set<std::string> glowing;
};

PreviewSet read_previews(const std::string& path);

struct Light {
    Vec pos, color;
    double intensity;
    bool alarm;
};

class Renderer {
public:
    Renderer(const MapData& map, const Skybox& sky, const std::set<std::string>& glowing);
    void render(const std::string& path, const Camera& cam, int width, int height);

private:
    struct Hit {
        double t = 1e18;
        int brush = -1, side = -1;
    };
    struct Node {
        Vec lo, hi;
        int left = -1, right = -1;
        std::vector<int> brushes;
    };
    const MapData& map;
    const Skybox& sky;
    std::set<std::string> glowing;
    std::vector<Node> nodes;
    std::vector<char> pass;
    std::vector<Light> lights;
    Vec sun_dir, sun_color, sky_color;
    bool breach = false;

    int build(std::vector<int> ix);
    void cast(Vec o, Vec d, Hit& h, bool translucent, double tmin) const;
    Vec texel(const Side& s, Vec p) const;
    bool occluded(Vec p, Vec q) const;
    Vec direct(Vec p, Vec n) const;
    Vec skylight(Vec p, Vec n, unsigned& seed) const;
    Vec lit(const Side& s, Vec p, unsigned& seed) const;
    Vec shade(Vec o, Vec d, unsigned& seed) const;
    bool emissive(const std::string& t) const { return t[0] == '~' || glowing.count(t); }
};
