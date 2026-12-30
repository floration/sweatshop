// base.h - math, rng, noise, small helpers. Y is up, a body looks along +Z, +X is its left.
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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int64_t i64; typedef int16_t i16;
static const float PI = 3.14159265358979f;
template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float c, float t, float r) { return c < t ? tmin(c + r, t) : tmax(c - r, t); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }
static inline float fract(float x) { return x - floorf(x); }
static inline int ifloor(float x) { return (int)floorf(x); }
// closes the distance to a goal at the same pace whatever the frame rate
static inline float ease(float c, float t, float rate, float dt) { return t + (c - t) * expf(-rate * dt); }
// critically damped spring
static inline void spring(float& x, float& v, float goal, float w, float dt) { float e = expf(-w * dt), d = x - goal, q = (v + w * d) * dt; v = (v - w * q) * e; x = goal + (d + q) * e; }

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
static inline vec3 ease(vec3 c, vec3 t, float rate, float dt) { return t + (c - t) * expf(-rate * dt); }

struct quat { float x, y, z, w; };
static inline quat Q(float x, float y, float z, float w) { quat q = { x, y, z, w }; return q; }
static inline quat operator*(quat a, quat b) { return Q(a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z); }
static inline quat conj(quat a) { return Q(-a.x, -a.y, -a.z, a.w); }
static inline vec3 rot(quat q, vec3 v) { vec3 u = V(q.x, q.y, q.z), t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static inline quat qn(quat q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return l > 1e-8f ? Q(q.x / l, q.y / l, q.z / l, q.w / l) : Q(0, 0, 0, 1); }
static inline quat qX(float a) { return Q(sinf(a / 2), 0, 0, cosf(a / 2)); }
static inline quat qY(float a) { return Q(0, sinf(a / 2), 0, cosf(a / 2)); }
static inline quat qZ(float a) { return Q(0, 0, sinf(a / 2), cosf(a / 2)); }
static inline quat slerp(quat a, quat b, float t) { float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; if (d < 0) { b = Q(-b.x, -b.y, -b.z, -b.w); d = -d; } if (d > .9995f) return qn(Q(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t), lerpf(a.w, b.w, t))); float o = acosf(d), s = 1 / sinf(o), p = sinf((1 - t) * o) * s, r = sinf(t * o) * s; return Q(a.x * p + b.x * r, a.y * p + b.y * r, a.z * p + b.z * r, a.w * p + b.w * r); }
// the shortest turn that brings direction a onto b
static inline quat qBetween(vec3 a, vec3 b) { a = norm(a); b = norm(b); float d = dot(a, b); if (d < -.9999f) return Q(1, 0, 0, 0); vec3 c = cross(a, b); return qn(Q(c.x, c.y, c.z, 1 + d)); }

// a rigid or scaled frame: three columns and a position
struct M34 { vec3 x, y, z, t; };
static inline M34 mI() { M34 m = { {1,0,0},{0,1,0},{0,0,1},{0,0,0} }; return m; }
static inline vec3 mdir(const M34& m, vec3 p) { return m.x * p.x + m.y * p.y + m.z * p.z; }
static inline vec3 mpt(const M34& m, vec3 p) { return mdir(m, p) + m.t; }
static inline M34 operator*(const M34& a, const M34& b) { M34 r = { mdir(a, b.x), mdir(a, b.y), mdir(a, b.z), mpt(a, b.t) }; return r; }
static inline M34 mT(float x, float y, float z) { M34 m = mI(); m.t = V(x, y, z); return m; }
static inline M34 mS(float x, float y, float z) { M34 m = { {x,0,0},{0,y,0},{0,0,z},{0,0,0} }; return m; }
static inline M34 mS(float s) { return mS(s, s, s); }
static inline M34 mRX(float a) { float c = cosf(a), s = sinf(a); M34 m = { {1,0,0},{0,c,s},{0,-s,c},{0,0,0} }; return m; }
static inline M34 mRY(float a) { float c = cosf(a), s = sinf(a); M34 m = { {c,0,-s},{0,1,0},{s,0,c},{0,0,0} }; return m; }
static inline M34 mRZ(float a) { float c = cosf(a), s = sinf(a); M34 m = { {c,s,0},{-s,c,0},{0,0,1},{0,0,0} }; return m; }

// 4x4, column major, for the GPU
struct M44 { float m[16]; };
static inline M44 mul44(const M44& a, const M44& b) { M44 r; for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) { float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k]; r.m[c * 4 + i] = s; } return r; }
static inline M44 look44(vec3 eye, vec3 r, vec3 u, vec3 f) { M44 m = { { r.x, u.x, -f.x, 0, r.y, u.y, -f.y, 0, r.z, u.z, -f.z, 0, -dot(r, eye), -dot(u, eye), dot(f, eye), 1 } }; return m; }
static inline M44 persp44(float fovy, float asp, float n, float f) { float t = 1 / tanf(fovy / 2); M44 m = { { t / asp, 0, 0, 0, 0, -t, 0, 0, 0, 0, f / (n - f), -1, 0, 0, n * f / (n - f), 0 } }; return m; }
static inline M44 ortho44(float hw, float hh, float n, float f) { M44 m = { { 1 / hw, 0, 0, 0, 0, -1 / hh, 0, 0, 0, 0, 1 / (n - f), 0, 0, 0, n / (n - f), 1 } }; return m; }

static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
struct Rng { u32 s = 0x9E3779B9u; float f() { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); } float f(float a, float b) { return a + (b - a) * f(); } int i(int n) { return n <= 0 ? 0 : (int)(rnd32(s) % (u32)n); } };
// slow wandering value in -1..1
static inline float wander(float t, u32 seed) { int i = ifloor(t); float f = t - i; f = f * f * (3 - 2 * f); auto h = [&](int k) { u32 s = (u32)k * 0x9E3779B1u ^ seed * 0x85ebca6bu; s ^= s >> 15; s *= 0x27d4eb2du; s ^= s >> 13; return (s >> 8) * (2.0f / 16777216.0f) - 1; }; return lerpf(h(i), h(i + 1), f); }
static inline u32 HEX(u32 h, float a = 1) { return (h >> 16 & 255) | (h & 0xff00) | (h & 255) << 16 | (u32)(clampf(a, 0, 1) * 255 + 0.5f) << 24; }
static inline u32 withA(u32 c, float a) { return (c & 0xffffff) | (u32)(clampf(a, 0, 1) * 255 + 0.5f) << 24; }
static inline vec3 LIN(u32 h) { auto f = [](u32 v) { float x = (v & 255) / 255.0f; return x <= .04045f ? x / 12.92f : powf((x + .055f) / 1.055f, 2.4f); }; return V(f(h >> 16), f(h >> 8), f(h)); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
