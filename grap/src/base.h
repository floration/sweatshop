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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int16_t i16; typedef int32_t i32;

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
static inline vec3 operator*(float s, vec3 a) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 hmul(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline float len2(vec3 a) { return dot(a, a); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline float comp(vec3 v, int i) { return i == 0 ? v.x : i == 1 ? v.y : v.z; }
static inline vec3 vabs(vec3 v) { return V(fabsf(v.x), fabsf(v.y), fabsf(v.z)); }

// 3x3 matrix stored as columns
struct m3 { vec3 c[3]; };
static inline vec3 mul(const m3& m, vec3 v) { return m.c[0] * v.x + m.c[1] * v.y + m.c[2] * v.z; }
static inline vec3 mulT(const m3& m, vec3 v) { return V(dot(m.c[0], v), dot(m.c[1], v), dot(m.c[2], v)); }

struct quat { float x, y, z, w; };
static inline quat Q(float x, float y, float z, float w) { quat q = { x, y, z, w }; return q; }
static inline quat qident() { return Q(0, 0, 0, 1); }
static inline quat qmul(quat a, quat b) { return Q(a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z); }
static inline quat qnorm(quat q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (l < 1e-9f) return qident(); float k = 1 / l; return Q(q.x * k, q.y * k, q.z * k, q.w * k); }
static inline quat qaxis(vec3 a, float ang) { float s = sinf(ang * .5f); a = norm(a); return Q(a.x * s, a.y * s, a.z * s, cosf(ang * .5f)); }
static inline vec3 qrot(quat q, vec3 v) { vec3 u = V(q.x, q.y, q.z); vec3 t = cross(u, v) * 2.0f; return v + t * q.w + cross(u, t); }
static inline m3 qmat(quat q) { m3 m; m.c[0] = qrot(q, V(1, 0, 0)); m.c[1] = qrot(q, V(0, 1, 0)); m.c[2] = qrot(q, V(0, 0, 1)); return m; }
static inline quat qslerp(quat a, quat b, float t) {   // nlerp is plenty for smoothing network updates
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; if (d < 0) { b = Q(-b.x, -b.y, -b.z, -b.w); }
    return qnorm(Q(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t));
}

// Conventions: y up, yaw 0 looks down -z, yaw grows turning right (toward +x).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(u32& s, int n) { return n > 0 ? (int)(rnd32(s) % (u32)n) : 0; }
static inline vec3 rndDir() { for (;;) { vec3 v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); float l = len2(v); if (l > .01f && l <= 1) return v * (1 / sqrtf(l)); } }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
