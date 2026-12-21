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
#include <functional>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int8_t i8;
static const float PI = 3.14159265358979f, DEG = PI / 180.0f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

struct vec3 { float x, y, z; float& operator[](int i) { return (&x)[i]; } float operator[](int i) const { return (&x)[i]; } };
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

// y up. yaw 0 looks down -z, yaw grows turning right (east = +x).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }

struct mat3 { vec3 a, b, c; };   // columns
static inline vec3 operator*(const mat3& m, vec3 v) { return m.a * v.x + m.b * v.y + m.c * v.z; }
static inline mat3 operator*(const mat3& m, const mat3& n) { mat3 r = { m * n.a, m * n.b, m * n.c }; return r; }
static inline mat3 eulerDeg(vec3 r) {   // Ry * Rx * Rz
    float cy = cosf(r.y * DEG), sy = sinf(r.y * DEG), cx = cosf(r.x * DEG), sx = sinf(r.x * DEG), cz = cosf(r.z * DEG), sz = sinf(r.z * DEG);
    mat3 Y = { V(cy, 0, -sy), V(0, 1, 0), V(sy, 0, cy) }, X = { V(1, 0, 0), V(0, cx, sx), V(0, -sx, cx) }, Z = { V(cz, sz, 0), V(-sz, cz, 0), V(0, 0, 1) };
    return Y * X * Z;
}
static inline mat3 scaled(const mat3& m, vec3 s) { mat3 r = { m.a * s.x, m.b * s.y, m.c * s.z }; return r; }
static inline mat3 normalMat(const mat3& m) { mat3 r = { cross(m.b, m.c), cross(m.c, m.a), cross(m.a, m.b) }; if (dot(m.a, r.a) < 0) { r.a = -r.a; r.b = -r.b; r.c = -r.c; } return r; }
static inline mat3 inverse(const mat3& m) {
    vec3 x = cross(m.b, m.c), y = cross(m.c, m.a), z = cross(m.a, m.b); float d = dot(m.a, x); d = fabsf(d) < 1e-12f ? 1e12f : 1 / d;
    mat3 r = { V(x.x, y.x, z.x) * d, V(x.y, y.y, z.y) * d, V(x.z, y.z, z.z) * d }; return r;
}
struct Xf { mat3 m; vec3 t; };
static inline vec3 operator*(const Xf& x, vec3 p) { return x.m * p + x.t; }
static inline Xf operator*(const Xf& p, const Xf& q) { Xf r = { p.m * q.m, p.m * q.t + p.t }; return r; }
static inline Xf makeXf(vec3 pos, vec3 rot, vec3 scl) { Xf r = { scaled(eulerDeg(rot), scl), pos }; return r; }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline u32 hash2(int x, int y, u32 seed) { u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h; }
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }
// value noise that repeats every `per` cells, so generated textures tile
static float tnoise(float x, float y, int per, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto w = [&](int v) { v %= per; return v < 0 ? v + per : v; };
    float a = hashf(w(ix), w(iy), seed), b = hashf(w(ix + 1), w(iy), seed), c = hashf(w(ix), w(iy + 1), seed), d = hashf(w(ix + 1), w(iy + 1), seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
