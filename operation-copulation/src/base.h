// base.h - math, rng, small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <algorithm>
#include <string>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;

static const float PI = 3.14159265358979f;
static const double ARCSEC_PER_RAD = 206264.806;
static const float SIDEREAL = 15.041f;   // arcsec of sky rotation per second of time

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float sq(float x) { return x * x; }
static inline float deg2rad(float d) { return d * PI / 180.0f; }
static inline float rad2deg(float r) { return r * 180.0f / PI; }

struct RNG {
    u64 s;
    explicit RNG(u64 seed = 0x9E3779B97F4A7C15ull) { s = seed ? seed : 1; }
    inline u32 next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (u32)(s >> 16); }
    inline float f() { return (next() >> 8) * (1.0f / 16777216.0f); }
    inline float f(float a, float b) { return a + (b - a) * f(); }
    inline int i(int n) { return (int)(f() * n) % (n > 0 ? n : 1); }
    // standard normal (Box-Muller, cached)
    bool has = false; float spare = 0;
    inline float gauss() {
        if (has) { has = false; return spare; }
        float u, v, r;
        do { u = f() * 2 - 1; v = f() * 2 - 1; r = u * u + v * v; } while (r >= 1 || r == 0);
        float m = sqrtf(-2 * logf(r) / r); spare = v * m; has = true; return u * m;
    }
    // Poisson sample; exact for small means, normal approximation above.
    inline float poisson(float lam) {
        if (lam <= 0) return 0;
        if (lam > 30) return tmax(0.0f, lam + sqrtf(lam) * gauss());
        float L = expf(-lam), p = 1; int k = 0;
        do { k++; p *= f(); } while (p > L);
        return (float)(k - 1);
    }
};

static inline u32 hash3(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, u32 seed) { return (hash3(x, y, seed) >> 8) * (1.0f / 16777216.0f); }
static float vnoise(float x, float y, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hashf(ix, iy, seed), b = hashf(ix + 1, iy, seed), c = hashf(ix, iy + 1, seed), d = hashf(ix + 1, iy + 1, seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm(float x, float y, u32 seed, int oct = 5) {
    float s = 0, a = 0.5f, n = 0;
    for (int i = 0; i < oct; i++) { s += a * vnoise(x, y, seed + i * 101); n += a; x = x * 2.03f + 17.1f; y = y * 2.03f - 3.7f; a *= 0.5f; }
    return s / n;
}

static std::string fmt(const char* f, ...) {
    char b[1024]; va_list ap; va_start(ap, f); vsnprintf(b, sizeof b, f, ap); va_end(ap); return b;
}

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
