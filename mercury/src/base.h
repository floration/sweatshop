// base.h - math, rng, small helpers.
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
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float c, float t, float r) { return c < t ? tmin(c + r, t) : tmax(c - r, t); }
static inline int ifloor(float x) { return (int)floorf(x); }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * t; }

struct mat3 { vec3 r[3]; };   // rows
static inline vec3 operator*(const mat3& m, vec3 v) { return V(dot(m.r[0], v), dot(m.r[1], v), dot(m.r[2], v)); }
static inline vec3 tmul(const mat3& m, vec3 v) { return m.r[0] * v.x + m.r[1] * v.y + m.r[2] * v.z; }
static inline mat3 operator*(const mat3& a, const mat3& b) { mat3 o; for (int i = 0; i < 3; i++) o.r[i] = tmul(b, a.r[i]); return o; }
static inline mat3 rotX(float a) { float c = cosf(a), s = sinf(a); mat3 m = { { V(1, 0, 0), V(0, c, -s), V(0, s, c) } }; return m; }
static inline mat3 rotZ(float a) { float c = cosf(a), s = sinf(a); mat3 m = { { V(c, -s, 0), V(s, c, 0), V(0, 0, 1) } }; return m; }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline u32 rgba(float r, float g, float b, float a = 1) { auto k = [](float v) { return (u32)(clampf(v, 0, 1) * 255 + 0.5f); }; return k(r) | k(g) << 8 | k(b) << 16 | k(a) << 24; }
static inline u32 withA(u32 c, float a) { return (c & 0xffffff) | (u32)(clampf(a, 0, 1) * (c >> 24) + 0.5f) << 24; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
