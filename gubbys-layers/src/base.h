// base.h - small helpers, and the big numbers.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <string>
#include <algorithm>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static u32 g_rng = 0x9E3779B9u;
static inline float frnd(float a, float b) { return a + (b - a) * rnd01(g_rng); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);

// A big number is kept as its base-10 logarithm, so 1e400 is just 400. Multiplying is adding, and nothing ever overflows.
typedef double Lg;
static const Lg ZERO = -1e30;
static inline Lg lg(double x) { return x > 0 ? log10(x) : ZERO; }
static inline double un(Lg a) { return a < -300 ? 0 : pow(10.0, tmin(a, 300.0)); }
static inline Lg ladd(Lg a, Lg b) { if (a < b) std::swap(a, b); return b < a - 17 ? a : a + log10(1 + pow(10.0, b - a)); }
static inline Lg lsub(Lg a, Lg b) { if (b < a - 17) return a; double r = 1 - pow(10.0, b - a); return r < 1e-12 ? ZERO : a + log10(r); }
static inline bool can(Lg have, Lg cost) { return have >= cost - 1e-10; }
static inline void lput(Lg& a, Lg b) { a = ladd(a, b); }
static std::string fmt(Lg a, bool whole = false) {
    char b[64]; if (a < -2.5) return "0"; if (a < 6 - 1e-9) {
        double v = pow(10.0, a); if (whole) v = floor(v + 1e-6);
        if (v < 1000) { snprintf(b, sizeof b, whole || v >= 100 || fabs(v - floor(v + .5)) < 0.005 ? "%.0f" : v < 10 ? "%.2f" : "%.1f", v); return b; }
        int n = (int)(v + 1e-6); snprintf(b, sizeof b, "%d,%03d", n / 1000, n % 1000); return b; }
    double e = floor(a + 1e-9), m = pow(10.0, a - e); if (m >= 9.995) { m = 1; e += 1; } if (e < 1e6) snprintf(b, sizeof b, "%.2fe%.0f", m, e); else snprintf(b, sizeof b, "e%.3e", a); return b;
}
static std::string fmtX(Lg a) { return "x" + fmt(a); }
static std::string fmtT(double s) { char b[48]; int t = (int)s; if (s < 60) snprintf(b, sizeof b, "%ds", t); else if (s < 3600) snprintf(b, sizeof b, "%dm %02ds", t / 60, t % 60); else snprintf(b, sizeof b, "%dh %02dm", t / 3600, t / 60 % 60); return b; }
