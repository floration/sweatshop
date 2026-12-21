// base.h - math, rng, noise, small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <vector>
#include <algorithm>
#include <string>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int8_t i8; typedef int64_t i64;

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
static inline vec3 operator*(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline float len2d(float x, float z) { return sqrtf(x * x + z * z); }

// quaternions (body orientation)
struct quat { float w, x, y, z; };
static inline quat qmul(quat a, quat b) { quat r = { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w }; return r; }
static inline vec3 qrot(quat q, vec3 v) { vec3 u = V(q.x, q.y, q.z); vec3 t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static inline quat qconj(quat q) { quat r = { q.w, -q.x, -q.y, -q.z }; return r; }
static inline quat qnorm(quat q) { float l = sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); if (l < 1e-8f) { quat i = { 1, 0, 0, 0 }; return i; } quat r = { q.w / l, q.x / l, q.y / l, q.z / l }; return r; }
static inline quat qaxis(vec3 ax, float a) { ax = norm(ax); float s = sinf(a * 0.5f); quat r = { cosf(a * 0.5f), ax.x * s, ax.y * s, ax.z * s }; return r; }
static inline quat qyaw(float yaw) { return qaxis(V(0, 1, 0), -yaw); }   // yaw 0 looks down -z, grows turning right

// Conventions: y up, yaw 0 looks down -z (north), yaw grows turning right (east = +x).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }
static inline float yawOf(vec3 d) { return atan2f(d.x, -d.z); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline float rndr(u32& s, float a, float b) { return a + (b - a) * rnd01(s); }
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline u32 hash3(int x, int y, int z, u32 seed) { return hash2(x, (int)hash2(y, z, seed ^ 0x5bd1e995u), seed); }
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }

// value noise over doubles (the world is unbounded; the integer lattice wraps harmlessly through the hash)
static inline float vnoise(double x, double y, u32 seed) {
    double fx0 = floor(x), fy0 = floor(y); int ix = (int)(i64)fx0, iy = (int)(i64)fy0; float fx = (float)(x - fx0), fy = (float)(y - fy0);
    fx = fx * fx * fx * (fx * (fx * 6 - 15) + 10); fy = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    float a = hashf(ix, iy, seed), b = hashf(ix + 1, iy, seed), c = hashf(ix, iy + 1, seed), d = hashf(ix + 1, iy + 1, seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static inline float fbm(double x, double y, u32 seed, int oct) {
    float s = 0, a = 0.5f, n = 0; for (int i = 0; i < oct; i++) { s += a * vnoise(x, y, seed + i * 1013); n += a; a *= 0.5f; x = x * 2.03 + 17.1; y = y * 2.03 - 9.7; } return s / n;
}
static inline float ridged(double x, double y, u32 seed, int oct) {
    float s = 0, a = 0.5f, n = 0, w = 1; for (int i = 0; i < oct; i++) { float v = 1 - fabsf(vnoise(x, y, seed + i * 7919) * 2 - 1); v *= v; s += a * v * w; w = clampf(v * 1.6f, 0, 1); n += a; a *= 0.5f; x = x * 2.1 + 3.3; y = y * 2.1 - 5.1; } return s / n;
}

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
