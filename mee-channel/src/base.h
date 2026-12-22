// base.h - math, noise, random numbers, small helpers.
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
#include <functional>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const float PI = 3.14159265358979f;
static const float GRAV = 9.81f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float c, float t, float r) { return c < t ? tmin(c + r, t) : tmax(c - r, t); }
static inline int ifloor(float x) { return (int)floorf(x); }
static inline float wrapPi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }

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

// columns: where the x, y and z axes end up
struct mat3 { vec3 x, y, z; };
static inline mat3 ident() { mat3 m = { V(1,0,0), V(0,1,0), V(0,0,1) }; return m; }
static inline vec3 operator*(const mat3& m, vec3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline mat3 operator*(const mat3& a, const mat3& b) { mat3 o = { a * b.x, a * b.y, a * b.z }; return o; }
static inline vec3 tmul(const mat3& m, vec3 v) { return V(dot(m.x, v), dot(m.y, v), dot(m.z, v)); }
static inline vec3 rotv(vec3 v, vec3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
static inline mat3 rotm(vec3 k, float a) { mat3 m = { rotv(V(1,0,0), k, a), rotv(V(0,1,0), k, a), rotv(V(0,0,1), k, a) }; return m; }
static inline mat3 orth(mat3 m) { m.y = norm(m.y); m.x = norm(m.x - m.y * dot(m.x, m.y)); m.z = cross(m.x, m.y); return m; }
static inline mat3 mixm(const mat3& a, const mat3& b, float t) { mat3 m = { mixv(a.x, b.x, t), mixv(a.y, b.y, t), mixv(a.z, b.z, t) }; return orth(m); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnds(u32& s, float a, float b) { return a + (b - a) * rnd01(s); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline u32 hash2(int x, int y, u32 s = 0) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + s * 2147483647u + 1013904223u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return h ? h : 1; }
static inline float hashf(int x, int y, u32 s = 0) { return (hash2(x, y, s) & 0xffffff) * (1.0f / 16777216.0f); }
static inline float noise2(float x, float y, u32 s = 0) {
    int ix = ifloor(x), iy = ifloor(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    return lerpf(lerpf(hashf(ix, iy, s), hashf(ix + 1, iy, s), fx), lerpf(hashf(ix, iy + 1, s), hashf(ix + 1, iy + 1, s), fx), fy);
}
static inline float fbm2(float x, float y, u32 s = 0) { float a = 0.5f, r = 0; for (int i = 0; i < 4; i++) { r += a * noise2(x, y, s + i); x *= 2.03f; y *= 2.03f; a *= 0.5f; } return r; }

static inline u32 rgba(float r, float g, float b, float a = 1) { auto k = [](float v) { return (u32)(clampf(v, 0, 1) * 255 + 0.5f); }; return k(r) | k(g) << 8 | k(b) << 16 | k(a) << 24; }
static inline u32 withA(u32 c, float a) { return (c & 0xffffff) | (u32)(clampf(a, 0, 1) * (c >> 24) + 0.5f) << 24; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
