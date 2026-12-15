// base.h - 2D math, rng and small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <algorithm>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int8_t i8;

static const float PI = 3.14159265358979f;
static const float DEG = PI / 180.0f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

struct v2 { float x, y; };
static inline v2 P(float x, float y) { v2 v = { x, y }; return v; }
static inline v2 operator+(v2 a, v2 b) { return P(a.x + b.x, a.y + b.y); }
static inline v2 operator-(v2 a, v2 b) { return P(a.x - b.x, a.y - b.y); }
static inline v2 operator-(v2 a) { return P(-a.x, -a.y); }
static inline v2 operator*(v2 a, float s) { return P(a.x * s, a.y * s); }
static inline v2& operator+=(v2& a, v2 b) { a = a + b; return a; }
static inline v2& operator-=(v2& a, v2 b) { a = a - b; return a; }
static inline float dot(v2 a, v2 b) { return a.x * b.x + a.y * b.y; }
static inline float cross(v2 a, v2 b) { return a.x * b.y - a.y * b.x; }
static inline float len(v2 a) { return sqrtf(dot(a, a)); }
static inline v2 norm(v2 a) { float l = len(a); return l > 1e-9f ? a * (1.0f / l) : P(1, 0); }
static inline v2 perp(v2 a) { return P(-a.y, a.x); }
static inline v2 dirOf(float ang) { return P(cosf(ang), sinf(ang)); }
static inline v2 rotv(v2 v, float ang) { float c = cosf(ang), s = sinf(ang); return P(v.x * c - v.y * s, v.x * s + v.y * c); }
static inline v2 lerpv(v2 a, v2 b, float t) { return a + (b - a) * t; }

struct c3 { float r, g, b; };
static inline c3 C(float r, float g, float b) { c3 c = { r, g, b }; return c; }
static inline c3 operator*(c3 a, float s) { return C(a.r * s, a.g * s, a.b * s); }
static inline c3 operator+(c3 a, c3 b) { return C(a.r + b.r, a.g + b.g, a.b + b.b); }
static inline c3 mulc(c3 a, c3 b) { return C(a.r * b.r, a.g * b.g, a.b * b.b); }
static inline c3 mixc(c3 a, c3 b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t)); }

static inline u32 hash32(u32 h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h; }
static inline float hashf(u32 h) { return (hash32(h) >> 8) * (1.0f / 16777216.0f); }
static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float rnd() { return (rnd32() >> 8) * (1.0f / 16777216.0f); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
