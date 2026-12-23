// base.h - math and small helpers.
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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float c, float t, float rate, float dt) { return t + (c - t) * expf(-rate * dt); }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-12f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * t; }

// An affine transform: three columns and an origin.
struct Aff { vec3 x, y, z, o; };
static inline Aff ident() { Aff a = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) }; return a; }
static inline vec3 xdir(const Aff& a, vec3 v) { return a.x * v.x + a.y * v.y + a.z * v.z; }
static inline vec3 xpt(const Aff& a, vec3 v) { return xdir(a, v) + a.o; }
static inline Aff mul(const Aff& a, const Aff& b) { Aff r = { xdir(a, b.x), xdir(a, b.y), xdir(a, b.z), xpt(a, b.o) }; return r; }
static inline Aff inv(const Aff& a) {
    float d = dot(a.x, cross(a.y, a.z)); if (fabsf(d) < 1e-30f) d = 1e-30f; float k = 1 / d;
    vec3 r0 = cross(a.y, a.z) * k, r1 = cross(a.z, a.x) * k, r2 = cross(a.x, a.y) * k;
    Aff r = { V(r0.x, r1.x, r2.x), V(r0.y, r1.y, r2.y), V(r0.z, r1.z, r2.z), V(-dot(r0, a.o), -dot(r1, a.o), -dot(r2, a.o)) }; return r;
}
static inline Aff moveTo(vec3 p) { Aff a = ident(); a.o = p; return a; }
static inline Aff scaleBy(float x, float y, float z) { Aff a = { V(x, 0, 0), V(0, y, 0), V(0, 0, z), V(0, 0, 0) }; return a; }
static inline Aff spinY(float a) { float c = cosf(a), s = sinf(a); Aff r = { V(c, 0, s), V(0, 1, 0), V(-s, 0, c), V(0, 0, 0) }; return r; } // positive turns clockwise seen from above (z is south)
static inline Aff spinX(float a) { float c = cosf(a), s = sinf(a); Aff r = { V(1, 0, 0), V(0, c, s), V(0, -s, c), V(0, 0, 0) }; return r; }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float hashf(int x, int y, u32 seed) { u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return (h >> 8) * (1.0f / 16777216.0f); }
static inline u32 rgba(float r, float g, float b, float a = 1) { auto k = [](float v) { return (u32)(clampf(v, 0, 1) * 255 + 0.5f); }; return k(r) | k(g) << 8 | k(b) << 16 | k(a) << 24; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
