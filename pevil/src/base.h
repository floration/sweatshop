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
#include <utility>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;

static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float cur, float target, float rate) { return cur < target ? tmin(cur + rate, target) : tmax(cur - rate, target); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 vmul(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline float len2(vec3 a) { return dot(a, a); }
static inline float lenXZ(vec3 a) { return sqrtf(a.x * a.x + a.z * a.z); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline vec3 flat(vec3 a) { return V(a.x, 0, a.z); }

// Affine transform: columns x,y,z are the (possibly scaled) axes, t the origin.
struct Xf { vec3 x, y, z, t; };
static inline Xf xfIdent() { Xf m = { V(1,0,0), V(0,1,0), V(0,0,1), V(0,0,0) }; return m; }
static inline vec3 rot(const Xf& m, vec3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline vec3 mul(const Xf& m, vec3 v) { return rot(m, v) + m.t; }
static inline Xf mul(const Xf& a, const Xf& b) { Xf r = { rot(a, b.x), rot(a, b.y), rot(a, b.z), mul(a, b.t) }; return r; }
static inline vec3 rotAxis(vec3 v, vec3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
static inline Xf xfAt(vec3 t, float sx, float sy, float sz) { Xf m = { V(sx,0,0), V(0,sy,0), V(0,0,sz), t }; return m; }
static inline Xf xfYaw(vec3 t, float yaw, float sx, float sy, float sz) {   // yaw 0 = -z forward, grows turning right
    float c = cosf(yaw), s = sinf(yaw); Xf m = { V(c, 0, s) * sx, V(0, sy, 0), V(-s, 0, c) * sz, t }; return m;
}
static inline Xf xfScale(Xf m, float sx, float sy, float sz) { m.x = m.x * sx; m.y = m.y * sy; m.z = m.z * sz; return m; }
// A frame whose +y points along d (unit), origin o.
static inline Xf xfAlong(vec3 o, vec3 d, vec3 hint = V(0, 1, 0)) {
    vec3 y = norm(d); vec3 h = fabsf(dot(hint, y)) > 0.95f ? V(1, 0, 0) : hint; if (fabsf(dot(h, y)) > 0.95f) h = V(0, 0, 1);
    vec3 x = norm(cross(y, h)); vec3 z = cross(x, y); Xf m = { x, y, z, o }; return m;
}
// Cylinder/cone mesh (radius .5, y 0..1) stretched from a to b with radius r.
static inline Xf xfSeg(vec3 a, vec3 b, float r) { vec3 d = b - a; float l = len(d); Xf m = xfAlong(a, l > 1e-5f ? d * (1 / l) : V(0, 1, 0)); m.x = m.x * (2 * r); m.z = m.z * (2 * r); m.y = m.y * l; return m; }

// Conventions: y up, yaw 0 looks down -z (north), yaw grows turning right (east = +x).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }
static inline float yawOf(vec3 d) { return atan2f(d.x, -d.z); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return (int)(rnd32(g_rng) % (u32)n); }
static inline vec3 rndDir() { for (;;) { vec3 v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); float l = len2(v); if (l > 0.01f && l < 1) return v * (1 / sqrtf(l)); } }
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }
static inline float vnoise(float x, float y, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hashf(ix, iy, seed), b = hashf(ix + 1, iy, seed), c = hashf(ix, iy + 1, seed), d = hashf(ix + 1, iy + 1, seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static inline float fbm(float x, float y, u32 seed, int oct) { float s = 0, a = 0.5f, n = 0; for (int i = 0; i < oct; i++) { s += vnoise(x, y, seed + i * 101) * a; n += a; a *= 0.5f; x *= 2.03f; y *= 2.03f; } return s / n; }

static inline u32 rgba(float r, float g, float b, float a = 1) { return (u32)(clampf(r, 0, 1) * 255 + .5f) | (u32)(clampf(g, 0, 1) * 255 + .5f) << 8 | (u32)(clampf(b, 0, 1) * 255 + .5f) << 16 | (u32)(clampf(a, 0, 1) * 255 + .5f) << 24; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
