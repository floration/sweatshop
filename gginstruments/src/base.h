// base.h - math, rng, small helpers.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _USE_MATH_DEFINES
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <functional>
#include <atomic>
#include <immintrin.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const float PI = 3.14159265358979f, TAU = 6.28318530717959f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float sq(float x) { return x * x; }
static inline float dbToLin(float d) { return powf(10.0f, d * 0.05f); }
static inline float linToDb(float x) { return 20.0f * log10f(tmax(x, 1e-12f)); }
static inline float noteHz(float n) { return 440.0f * powf(2.0f, (n - 69.0f) / 12.0f); }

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
// yaw 0 looks along +z, positive yaw turns towards +x; pitch up is positive
static inline vec3 dirOf(float yaw, float pitch) { return V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); }
static inline vec3 rotY(vec3 v, float yaw) { float c = cosf(yaw), s = sinf(yaw); return V(v.x * c + v.z * s, v.y, -v.x * s + v.z * c); }

static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rndS(u32& s) { return rnd01(s) * 2 - 1; }
static inline float rndG(u32& s) { float a = 0; for (int i = 0; i < 6; i++) a += rnd01(s); return (a - 3) * 1.41421f; }
static inline u32 seedOf(u32 a, u32 b = 0) { u32 h = a * 2654435761u ^ (b + 0x9E3779B9u) * 1597334677u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return h | 1; }

static inline u32 rgba(float r, float g, float b, float a = 1) { auto k = [](float v) { return (u32)(clampf(v, 0, 1) * 255 + 0.5f); }; return k(r) | k(g) << 8 | k(b) << 16 | k(a) << 24; }
static inline u32 hexc(u32 rgb, float a = 1) { return (rgb >> 16 & 255) | (rgb & 0xff00) | (rgb & 255) << 16 | (u32)(clampf(a, 0, 1) * 255 + 0.5f) << 24; }
static inline u32 withA(u32 c, float a) { return (c & 0xffffff) | (u32)(clampf(a, 0, 1) * (c >> 24) + 0.5f) << 24; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
