#pragma once
#include <string>
#include <vector>
#include "mapfile.h"
#include "skybox.h"

struct Camera {
    const char* name;
    Vec eye, target;
    double fov;
    bool breach;
};

extern const std::vector<Camera> aphelion_cameras;

struct Light {
    Vec pos, color;
    double intensity;
    bool alarm;
};

class Renderer {
public:
    Renderer(const MapData& map, const Skybox& sky);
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
    std::vector<Node> nodes;
    std::vector<char> pass;
    std::vector<Light> lights;
    Vec sun_dir, sun_color;
    bool breach = false;

    int build(std::vector<int> ix);
    void cast(Vec o, Vec d, Hit& h, bool translucent, double tmin) const;
    Vec texel(const Side& s, Vec p) const;
    bool occluded(Vec p, Vec q) const;
    Vec direct(Vec p, Vec n) const;
    Vec shade(Vec o, Vec d) const;
};
