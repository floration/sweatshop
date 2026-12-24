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
#include <memory>
#include <deque>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int16_t i16;
static const float PI = 3.14159265358979f, TAU = 6.28318530717959f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float cur, float target, float rate) { return cur < target ? tmin(cur + rate, target) : tmax(cur - rate, target); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, TAU); if (a < 0) a += TAU; return a - PI; }
static inline float gauss(float x, float s) { return expf(-x * x / (2 * s * s)); }

struct vec2 { float x, y; };
struct vec3 { float x, y, z; };
static inline vec2 V2(float x, float y) { vec2 v = { x, y }; return v; }
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 operator*(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }

// a rigid (or uniformly scaled) frame: where a part's own x, y, z axes and origin land in the world
struct X3 { vec3 x, y, z, p; vec3 pt(vec3 v) const { return x * v.x + y * v.y + z * v.z + p; } vec3 dir(vec3 v) const { return x * v.x + y * v.y + z * v.z; } };
static inline X3 xid() { X3 m = { V(1,0,0), V(0,1,0), V(0,0,1), V(0,0,0) }; return m; }
static inline X3 xat(vec3 p) { X3 m = xid(); m.p = p; return m; }
static inline X3 xmul(const X3& a, const X3& b) { X3 m = { a.dir(b.x), a.dir(b.y), a.dir(b.z), a.pt(b.p) }; return m; }
static inline X3 xrx(float a) { X3 m = xid(); float c = cosf(a), s = sinf(a); m.y = V(0, c, s); m.z = V(0, -s, c); return m; }
static inline X3 xry(float a) { X3 m = xid(); float c = cosf(a), s = sinf(a); m.x = V(c, 0, -s); m.z = V(s, 0, c); return m; }
static inline X3 xrz(float a) { X3 m = xid(); float c = cosf(a), s = sinf(a); m.x = V(c, s, 0); m.y = V(-s, c, 0); return m; }
static inline X3 xsc(float s) { X3 m = xid(); m.x = m.x * s; m.y = m.y * s; m.z = m.z * s; return m; }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return n <= 0 ? 0 : (int)(rnd32(g_rng) % (u32)n); }
static inline float hashf(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return (h >> 8) * (1.0f / 16777216.0f);
}
static float vnoise(float x, float y, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    return lerpf(lerpf(hashf(ix, iy, seed), hashf(ix + 1, iy, seed), fx), lerpf(hashf(ix, iy + 1, seed), hashf(ix + 1, iy + 1, seed), fx), fy);
}

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
