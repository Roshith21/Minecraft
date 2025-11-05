#ifndef UTILS_H
#define UTILS_H

#include <cmath>

inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

#endif

