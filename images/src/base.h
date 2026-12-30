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

typedef uint8_t u8; typedef uint32_t u32;
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float c, float t, float r) { return c < t ? tmin(c + r, t) : tmax(c - r, t); }

struct vec2 { float x, y; };
static inline vec2 V2(float x, float y) { vec2 v = { x, y }; return v; }
struct vec4f { float x, y, z, w; };
struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
// turn v around the unit axis k
static inline vec3 rotv(vec3 v, vec3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
// turn unit vector a towards unit vector b by at most r radians
static vec3 turnTo(vec3 a, vec3 b, float r) {
    float ang = acosf(clampf(dot(a, b), -1, 1)); if (ang <= r || ang < 1e-5f) return b;
    vec3 k = cross(a, b); if (len(k) < 1e-4f) k = cross(a, fabsf(a.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0));
    return norm(rotv(a, norm(k), r));
}

static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
struct Rng { u32 s = 0x9E3779B9u; float f() { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); } float f(float a, float b) { return a + (b - a) * f(); } };
static inline float hash1(int i, u32 seed) { u32 h = seed ^ (u32)i * 0x27d4eb2du; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return (h >> 8) * (1.0f / 16777216.0f); }
static inline float noise1(float x, u32 seed) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return lerpf(hash1(i, seed), hash1(i + 1, seed), f); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
static std::string fmt(const char* f, ...) { char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
