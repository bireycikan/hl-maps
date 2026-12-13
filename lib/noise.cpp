#include "noise.h"

static unsigned hash3(int x, int y, int z) {
    unsigned h = x * 374761393u + y * 668265263u + z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    h *= 2246822519u;
    return h ^ (h >> 13);
}

double lattice(int x, int y, int z) { return hash3(x, y, z) / 4294967295.0; }

double value_noise(Vec p) {
    int X = std::floor(p.x), Y = std::floor(p.y), Z = std::floor(p.z);
    double fx = p.x - X, fy = p.y - Y, fz = p.z - Z;
    auto smooth = [](double t) { return t * t * (3 - 2 * t); };
    fx = smooth(fx);
    fy = smooth(fy);
    fz = smooth(fz);
    double r = 0;
    for (int i = 0; i < 8; i++) {
        int a = i & 1, b = i >> 1 & 1, c = i >> 2 & 1;
        r += lattice(X + a, Y + b, Z + c) * (a ? fx : 1 - fx) * (b ? fy : 1 - fy) * (c ? fz : 1 - fz);
    }
    return r;
}

double fbm(Vec p, int octaves) {
    double r = 0, a = .5;
    while (octaves--) {
        r += a * value_noise(p);
        p = p * 2.03 + Vec{1.7, 9.2, 3.3};
        a *= .5;
    }
    return r;
}
