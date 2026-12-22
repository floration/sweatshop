// base.h - math, rng, noise, small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int16_t i16;
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float cur, float target, float rate) { return cur < target ? tmin(cur + rate, target) : tmax(cur - rate, target); }
static inline int ifloor(float x) { int i = (int)x; return i > x ? i - 1 : i; }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
struct iv3 { int x, y, z; };
static inline iv3 fl(vec3 p) { iv3 r = { ifloor(p.x), ifloor(p.y), ifloor(p.z) }; return r; }
static inline vec3 ctr(iv3 p) { return V(p.x + 0.5f, p.y + 0.5f, p.z + 0.5f); }

// y up, yaw 0 looks down -z, yaw grows turning right (east = +x).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return n > 0 ? (int)(rnd32(g_rng) % (u32)n) : 0; }
static inline vec3 rndv() { return V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); }

static inline u32 hash3(int x, int y, int z, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u ^ (u32)z * 0x9E3779B1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, int z, u32 seed) { return (hash3(x, y, z, seed) >> 8) * (1.0f / 16777216.0f); }
static inline float fade(float t) { return t * t * (3 - 2 * t); }
// Value noise in [-1,1].
static float noise2(float x, float z, u32 seed) {
    int xi = ifloor(x), zi = ifloor(z); float fx = fade(x - xi), fz = fade(z - zi);
    float a = hashf(xi, 0, zi, seed), b = hashf(xi + 1, 0, zi, seed), c = hashf(xi, 0, zi + 1, seed), d = hashf(xi + 1, 0, zi + 1, seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fz) * 2 - 1;
}
static float noise3(float x, float y, float z, u32 seed) {
    int xi = ifloor(x), yi = ifloor(y), zi = ifloor(z); float fx = fade(x - xi), fy = fade(y - yi), fz = fade(z - zi); float v[2][2][2];
    for (int k = 0; k < 2; k++) for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) v[k][j][i] = hashf(xi + i, yi + j, zi + k, seed);
    float y0 = lerpf(lerpf(v[0][0][0], v[0][0][1], fx), lerpf(v[0][1][0], v[0][1][1], fx), fy), y1 = lerpf(lerpf(v[1][0][0], v[1][0][1], fx), lerpf(v[1][1][0], v[1][1][1], fx), fy);
    return lerpf(y0, y1, fz) * 2 - 1;
}

static inline u32 rgba(int r, int g, int b, int a = 255) { return (u32)clampi(r, 0, 255) | (u32)clampi(g, 0, 255) << 8 | (u32)clampi(b, 0, 255) << 16 | (u32)clampi(a, 0, 255) << 24; }
static inline u32 hexc(u32 rgb, int a = 255) { return rgba(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, a); }
static inline u32 shade(u32 c, float m) { return rgba((int)((c & 255) * m), (int)((c >> 8 & 255) * m), (int)((c >> 16 & 255) * m), c >> 24); }
static inline u32 mixc(u32 a, u32 b, float t) { return rgba((int)lerpf(a & 255, b & 255, t), (int)lerpf(a >> 8 & 255, b >> 8 & 255, t), (int)lerpf(a >> 16 & 255, b >> 16 & 255, t), (int)lerpf(a >> 24, b >> 24, t)); }
static inline u32 withA(u32 c, float a) { return (c & 0xffffff) | (u32)clampi((int)((c >> 24) * a), 0, 255) << 24; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
