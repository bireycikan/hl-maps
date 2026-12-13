#pragma once
#include "vec.h"

double lattice(int x, int y, int z);
double value_noise(Vec p);
double fbm(Vec p, int octaves);
