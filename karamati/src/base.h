// base.h - math, rng, small helpers. No dependencies beyond the C/C++ runtime.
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
#include <deque>
#include <algorithm>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;

static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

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
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-30f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline vec3 vmul(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }

// Affine transform: columns x,y,z are the (possibly scaled) axes, t the origin.
struct Xf { vec3 x, y, z, t; };
static inline Xf xfIdent() { Xf m = { V(1,0,0), V(0,1,0), V(0,0,1), V(0,0,0) }; return m; }
static inline vec3 rot(const Xf& m, vec3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline vec3 mul(const Xf& m, vec3 v) { return rot(m, v) + m.t; }
static inline Xf mul(const Xf& a, const Xf& b) { Xf r = { rot(a, b.x), rot(a, b.y), rot(a, b.z), mul(a, b.t) }; return r; }
static inline vec3 rotAxis(vec3 v, vec3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
// inverse of a pure rotation (orthonormal columns) applied to v
static inline vec3 rotT(const Xf& m, vec3 v) { return V(dot(m.x, v), dot(m.y, v), dot(m.z, v)); }
static inline Xf xfYaw(float yaw, vec3 t) { float c = cosf(yaw), s = sinf(yaw); Xf m = { V(c, 0, -s), V(0, 1, 0), V(s, 0, c), t }; return m; }
static inline Xf xfEuler(float rx, float ry, float rz) {   // degrees; applied z, then x, then y
    Xf m = xfIdent(); float a = rz * PI / 180, b = rx * PI / 180, c = ry * PI / 180;
    vec3 ax[3] = { V(1,0,0), V(0,1,0), V(0,0,1) };
    for (int i = 0; i < 3; i++) { vec3 v = ax[i]; v = rotAxis(v, V(0,0,1), a); v = rotAxis(v, V(1,0,0), b); v = rotAxis(v, V(0,1,0), c); ax[i] = v; }
    m.x = ax[0]; m.y = ax[1]; m.z = ax[2]; return m;
}
static inline void orthonormalize(Xf& m) { m.x = norm(m.x); m.y = norm(m.y - m.x * dot(m.x, m.y)); m.z = cross(m.x, m.y); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return (int)(rnd32(g_rng) % (u32)n); }
static inline u32 hashu(u32 h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
