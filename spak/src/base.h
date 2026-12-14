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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;

static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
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
static inline Xf xfT(float x, float y, float z) { Xf m = xfIdent(); m.t = V(x, y, z); return m; }
static inline Xf xfS(vec3 t, float sx, float sy, float sz) { Xf m = { V(sx,0,0), V(0,sy,0), V(0,0,sz), t }; return m; }
static inline Xf xfYaw(float yaw, vec3 t) { float c = cosf(yaw), s = sinf(yaw); Xf m = { V(c, 0, -s), V(0, 1, 0), V(s, 0, c), t }; return m; }
static inline Xf xfRotX(float a) { float c = cosf(a), s = sinf(a); Xf m = { V(1,0,0), V(0,c,s), V(0,-s,c), V(0,0,0) }; return m; }
static inline Xf xfRotY(float a) { float c = cosf(a), s = sinf(a); Xf m = { V(c,0,-s), V(0,1,0), V(s,0,c), V(0,0,0) }; return m; }
static inline Xf xfRotZ(float a) { float c = cosf(a), s = sinf(a); Xf m = { V(c,s,0), V(-s,c,0), V(0,0,1), V(0,0,0) }; return m; }
// a frame whose local +Y points along dir
static inline Xf xfAlong(vec3 from, vec3 to, float radius) {
    vec3 d = to - from; float l = len(d); vec3 y = l > 1e-6f ? d * (1 / l) : V(0, 1, 0);
    vec3 a = fabsf(y.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0); vec3 x = norm(cross(a, y)), z = cross(x, y);
    Xf m = { x * radius, y * l, z * radius, (from + to) * 0.5f }; return m;
}

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return (int)(rnd32(g_rng) % (u32)n); }
static inline u32 hashu(u32 h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h; }
static inline float hashf(u32 h) { return (hashu(h) & 0xffffff) / 16777215.0f; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);

static std::string strf(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return b; }
