// base.h - math (vectors, quaternions, 3x3 matrices), rng, small helpers. No dependencies beyond the C/C++ runtime.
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
#include <map>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int8_t i8;

static const float PI = 3.14159265358979f;
static const float INCH = 0.0254f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float cur, float target, float rate) { return cur < target ? tmin(cur + rate, target) : tmax(cur - rate, target); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

struct vec3 { float x, y, z; float& operator[](int i) { return (&x)[i]; } float operator[](int i) const { return (&x)[i]; } };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 operator*(float s, vec3 a) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 operator*(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 operator/(vec3 a, float s) { return a * (1.0f / s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline vec3& operator*=(vec3& a, float s) { a = a * s; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline float len2(vec3 a) { return dot(a, a); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline vec3 vmin(vec3 a, vec3 b) { return V(tmin(a.x, b.x), tmin(a.y, b.y), tmin(a.z, b.z)); }
static inline vec3 vmax(vec3 a, vec3 b) { return V(tmax(a.x, b.x), tmax(a.y, b.y), tmax(a.z, b.z)); }
static inline vec3 vabs(vec3 a) { return V(fabsf(a.x), fabsf(a.y), fabsf(a.z)); }
static inline void basis(vec3 n, vec3& t1, vec3& t2) { t1 = fabsf(n.x) > 0.6f ? norm(cross(n, V(0, 1, 0))) : norm(cross(n, V(1, 0, 0))); t2 = cross(n, t1); }

// Conventions: y up, yaw 0 looks down -z (north), yaw grows turning right (east = +x).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }

struct quat { float w, x, y, z; };
static inline quat Q(float w, float x, float y, float z) { quat q = { w, x, y, z }; return q; }
static inline quat qmul(quat a, quat b) { return Q(a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w); }
static inline quat qnorm(quat q) { float l = sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); if (l < 1e-12f) return Q(1, 0, 0, 0); float i = 1 / l; return Q(q.w * i, q.x * i, q.y * i, q.z * i); }
static inline quat qconj(quat q) { return Q(q.w, -q.x, -q.y, -q.z); }
static inline vec3 qrot(quat q, vec3 v) { vec3 u = V(q.x, q.y, q.z); vec3 t = cross(u, v) * 2.0f; return v + t * q.w + cross(u, t); }
static inline quat qaxis(vec3 a, float ang) { float s = sinf(ang * 0.5f); vec3 n = norm(a); return Q(cosf(ang * 0.5f), n.x * s, n.y * s, n.z * s); }
static inline quat qintegrate(quat q, vec3 w, float dt) { quat d = qmul(Q(0, w.x, w.y, w.z), q); q.w += 0.5f * dt * d.w; q.x += 0.5f * dt * d.x; q.y += 0.5f * dt * d.y; q.z += 0.5f * dt * d.z; return qnorm(q); }

struct mat3 { float m[3][3]; };   // m[row][col]; columns of a rotation are the rotated basis vectors
static inline mat3 M3(vec3 c0, vec3 c1, vec3 c2) { mat3 r; for (int i = 0; i < 3; i++) { r.m[i][0] = c0[i]; r.m[i][1] = c1[i]; r.m[i][2] = c2[i]; } return r; }
static inline mat3 mident() { return M3(V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)); }
static inline mat3 mzero() { mat3 r; memset(&r, 0, sizeof r); return r; }
static inline vec3 mcol(const mat3& a, int c) { return V(a.m[0][c], a.m[1][c], a.m[2][c]); }
static inline vec3 operator*(const mat3& a, vec3 v) { return V(a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z, a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z, a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z); }
static inline vec3 mtmul(const mat3& a, vec3 v) { return V(a.m[0][0] * v.x + a.m[1][0] * v.y + a.m[2][0] * v.z, a.m[0][1] * v.x + a.m[1][1] * v.y + a.m[2][1] * v.z, a.m[0][2] * v.x + a.m[1][2] * v.y + a.m[2][2] * v.z); }
static inline mat3 operator*(const mat3& a, const mat3& b) { mat3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j]; return r; }
static inline mat3 operator+(const mat3& a, const mat3& b) { mat3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i][j] = a.m[i][j] + b.m[i][j]; return r; }
static inline mat3 mtrans(const mat3& a) { mat3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i][j] = a.m[j][i]; return r; }
static inline mat3 mscale(const mat3& a, float s) { mat3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i][j] = a.m[i][j] * s; return r; }
static inline mat3 minv(const mat3& a) {
    // worked out in double, and scaled first: the inertia of a million tons of tower, or its inverse, is beyond what a float's exponent holds when cubed
    double big = 0; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) big = fmax(big, fabs((double)a.m[i][j])); if (!(big > 1e-36)) return mzero(); double m[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[i][j] = a.m[i][j] / big;
    double c00 = m[1][1] * m[2][2] - m[1][2] * m[2][1], c01 = m[1][2] * m[2][0] - m[1][0] * m[2][2], c02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
    double det = m[0][0] * c00 + m[0][1] * c01 + m[0][2] * c02; if (fabs(det) < 1e-14) return mzero(); double id = 1 / det / big; mat3 r;
    r.m[0][0] = (float)(c00 * id); r.m[0][1] = (float)((m[0][2] * m[2][1] - m[0][1] * m[2][2]) * id); r.m[0][2] = (float)((m[0][1] * m[1][2] - m[0][2] * m[1][1]) * id);
    r.m[1][0] = (float)(c01 * id); r.m[1][1] = (float)((m[0][0] * m[2][2] - m[0][2] * m[2][0]) * id); r.m[1][2] = (float)((m[0][2] * m[1][0] - m[0][0] * m[1][2]) * id);
    r.m[2][0] = (float)(c02 * id); r.m[2][1] = (float)((m[0][1] * m[2][0] - m[0][0] * m[2][1]) * id); r.m[2][2] = (float)((m[0][0] * m[1][1] - m[0][1] * m[1][0]) * id); return r;
}
static inline mat3 qmat(quat q) { return M3(qrot(q, V(1, 0, 0)), qrot(q, V(0, 1, 0)), qrot(q, V(0, 0, 1))); }
static inline quat matq(const mat3& a) {
    const float (*m)[3] = a.m; float tr = m[0][0] + m[1][1] + m[2][2]; quat q;
    if (tr > 0) { float s = sqrtf(tr + 1) * 2; q = Q(0.25f * s, (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s); }
    else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) { float s = sqrtf(1 + m[0][0] - m[1][1] - m[2][2]) * 2; q = Q((m[2][1] - m[1][2]) / s, 0.25f * s, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s); }
    else if (m[1][1] > m[2][2]) { float s = sqrtf(1 + m[1][1] - m[0][0] - m[2][2]) * 2; q = Q((m[0][2] - m[2][0]) / s, (m[0][1] + m[1][0]) / s, 0.25f * s, (m[1][2] + m[2][1]) / s); }
    else { float s = sqrtf(1 + m[2][2] - m[0][0] - m[1][1]) * 2; q = Q((m[1][0] - m[0][1]) / s, (m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, 0.25f * s); }
    return qnorm(q);
}
static inline mat3 outer(vec3 a, vec3 b) { return M3(a * b.x, a * b.y, a * b.z); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline vec3 rndDir() { for (;;) { vec3 v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); float l = len2(v); if (l > 0.01f && l <= 1) return v / sqrtf(l); } }
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
