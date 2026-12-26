// base.h - math, random numbers, small helpers. Nothing beyond the C/C++ runtime.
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
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int8_t i8;
static const float PI = 3.14159265358979f;
template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }
static inline float dampAngle(float a, float b, float k, float dt) { return a + wrapAngle(b - a) * (1 - expf(-k * dt)); }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline float dist2(vec3 a, vec3 b) { return hypotf(a.x - b.x, a.z - b.z); }      // seen from above
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
// y up, north is -z, east is +x. Models look to +z; an angle a turns them to (sin a, cos a)
static inline vec3 dirOf(float a) { return V(sinf(a), 0, cosf(a)); }
static inline float angOf(vec3 d) { return atan2f(d.x, d.z); }

// a place and three axes
struct Mat { vec3 x, y, z, t; };
static inline Mat mI() { return { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) }; }
static inline vec3 mDir(const Mat& m, vec3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline vec3 mPt(const Mat& m, vec3 v) { return mDir(m, v) + m.t; }
static inline Mat operator*(const Mat& a, const Mat& b) { return { mDir(a, b.x), mDir(a, b.y), mDir(a, b.z), mPt(a, b.t) }; }
static inline Mat mT(float x, float y, float z) { Mat m = mI(); m.t = V(x, y, z); return m; }
static inline Mat mT(vec3 v) { return mT(v.x, v.y, v.z); }
static inline Mat mS(float s) { return { V(s, 0, 0), V(0, s, 0), V(0, 0, s), V(0, 0, 0) }; }
static inline Mat mX(float a) { float c = cosf(a), s = sinf(a); return { V(1, 0, 0), V(0, c, s), V(0, -s, c), V(0, 0, 0) }; }
static inline Mat mY(float a) { float c = cosf(a), s = sinf(a); return { V(c, 0, -s), V(0, 1, 0), V(s, 0, c), V(0, 0, 0) }; }
static inline Mat mZ(float a) { float c = cosf(a), s = sinf(a); return { V(c, s, 0), V(-s, c, 0), V(0, 0, 1), V(0, 0, 0) }; }

static u32 g_rng = 0x9E3779B9u;
static inline float rnd01(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return tmin(n - 1, (int)(rnd() * n)); }
void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
