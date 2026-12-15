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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int8_t i8;

static const float PI = 3.14159265358979f;
static const float DEG = PI / 180.0f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float cur, float target, float rate) { return cur < target ? tmin(cur + rate, target) : tmax(cur - rate, target); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }
static inline float signf(float x) { return x < 0 ? -1.0f : 1.0f; }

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

// World: y up, north is -z, east is +x. Aircraft body frame: +x right wing, +y up, +z nose.
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }
static inline float yawOf(vec3 d) { return atan2f(d.x, -d.z); }
static inline float pitchOf(vec3 d) { return asinf(clampf(d.y / tmax(len(d), 1e-6f), -1, 1)); }
static inline vec3 rotY(vec3 p, float a) { float c = cosf(a), s = sinf(a); return V(p.x * c - p.z * s, p.y, p.x * s + p.z * c); }

struct quat { float w, x, y, z; };
static inline quat Q(float w, float x, float y, float z) { quat q = { w, x, y, z }; return q; }
static inline quat operator*(quat a, quat b) { return Q(a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w); }
static inline quat qnorm(quat q) { float l = sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); if (l < 1e-9f) return Q(1, 0, 0, 0); l = 1 / l; return Q(q.w * l, q.x * l, q.y * l, q.z * l); }
static inline quat qaxis(vec3 a, float ang) { a = norm(a); float s = sinf(ang * 0.5f); return Q(cosf(ang * 0.5f), a.x * s, a.y * s, a.z * s); }
static inline vec3 qrot(quat q, vec3 v) { vec3 u = V(q.x, q.y, q.z); vec3 t = cross(u, v) * 2.0f; return v + t * q.w + cross(u, t); }
static inline vec3 qinv(quat q, vec3 v) { return qrot(Q(q.w, -q.x, -q.y, -q.z), v); }
static quat qbasis(vec3 r, vec3 u, vec3 f) {   // columns: where body x, y, z go
    float m00 = r.x, m01 = u.x, m02 = f.x, m10 = r.y, m11 = u.y, m12 = f.y, m20 = r.z, m21 = u.z, m22 = f.z; float t = m00 + m11 + m22; quat q;
    if (t > 0) { float s = sqrtf(t + 1) * 2; q = Q(0.25f * s, (m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s); }
    else if (m00 > m11 && m00 > m22) { float s = sqrtf(1 + m00 - m11 - m22) * 2; q = Q((m21 - m12) / s, 0.25f * s, (m01 + m10) / s, (m02 + m20) / s); }
    else if (m11 > m22) { float s = sqrtf(1 + m11 - m00 - m22) * 2; q = Q((m02 - m20) / s, (m01 + m10) / s, 0.25f * s, (m12 + m21) / s); }
    else { float s = sqrtf(1 + m22 - m00 - m11) * 2; q = Q((m10 - m01) / s, (m02 + m20) / s, (m12 + m21) / s, 0.25f * s); }
    return qnorm(q);
}
static inline quat headingQ(float hdg) { vec3 f = V(sinf(hdg), 0, -cosf(hdg)); vec3 u = V(0, 1, 0); return qbasis(cross(u, f), u, f); }

struct mat3 { float m[3][3]; };
static inline vec3 mul(const mat3& a, vec3 v) { return V(a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z, a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z, a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z); }
static mat3 inverse(const mat3& a) {
    const float(*m)[3] = a.m; mat3 r; float det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    float id = fabsf(det) > 1e-12f ? 1 / det : 0;
    r.m[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) * id; r.m[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * id; r.m[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * id;
    r.m[1][0] = (m[1][2] * m[2][0] - m[1][0] * m[2][2]) * id; r.m[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * id; r.m[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * id;
    r.m[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) * id; r.m[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * id; r.m[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * id;
    return r;
}

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }
static float vnoise(float x, float y, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hashf(ix, iy, seed), b = hashf(ix + 1, iy, seed), c = hashf(ix, iy + 1, seed), d = hashf(ix + 1, iy + 1, seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm(float x, float y, u32 seed, int oct) { float s = 0, a = 0.5f, n = 0; for (int i = 0; i < oct; i++) { s += vnoise(x, y, seed + i * 31) * a; n += a; a *= 0.5f; x = x * 2.03f + 7.1f; y = y * 2.03f - 3.7f; } return s / n; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
