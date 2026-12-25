// base.h - small math, colour and rng helpers. Nothing beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <algorithm>
#include <string>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;

static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }

static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline int rndi(u32& s, int n) { return (int)(rnd01(s) * n) % n; }

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col mixc(Col x, Col y, float t) { return C(lerpf(x.r, y.r, t), lerpf(x.g, y.g, t), lerpf(x.b, y.b, t), lerpf(x.a, y.a, t)); }
static inline Col mul(Col c, float k) { return C(c.r * k, c.g * k, c.b * k, c.a); }
static inline Col alpha(Col c, float a) { return C(c.r, c.g, c.b, a); }
static inline Col hsv(float h, float s, float v) {
    h = h - floorf(h); float r = fabsf(h * 6 - 3) - 1, g = 2 - fabsf(h * 6 - 2), b = 2 - fabsf(h * 6 - 4);
    r = clampf(r, 0, 1); g = clampf(g, 0, 1); b = clampf(b, 0, 1);
    return C(v * lerpf(1, r, s), v * lerpf(1, g, s), v * lerpf(1, b, s));
}

void fatal(const char* fmt, ...);
