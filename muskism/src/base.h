// base.h - tiny math, hashing and logging. Nothing in here knows about Vulkan or the game.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include <string>

typedef uint8_t u8; typedef uint32_t u32; typedef uint64_t u64;
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float sat(float x) { return clampf(x, 0, 1); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float x) { x = sat(x); return x * x * (3 - 2 * x); }
static inline float sq(float x) { return x * x; }
static inline float wrapA(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static inline float damp(float rate, float dt) { return 1 - expf(-rate * dt); }

struct v2 { float x, y; };
static inline v2 V2(float x, float y) { v2 r = { x, y }; return r; }
static inline v2 operator+(v2 a, v2 b) { return V2(a.x + b.x, a.y + b.y); }
static inline v2 operator-(v2 a, v2 b) { return V2(a.x - b.x, a.y - b.y); }
static inline v2 operator*(v2 a, float s) { return V2(a.x * s, a.y * s); }
static inline v2 operator-(v2 a) { return V2(-a.x, -a.y); }
static inline v2& operator+=(v2& a, v2 b) { a.x += b.x; a.y += b.y; return a; }
static inline v2& operator-=(v2& a, v2 b) { a.x -= b.x; a.y -= b.y; return a; }
static inline v2& operator*=(v2& a, float s) { a.x *= s; a.y *= s; return a; }
static inline float dot(v2 a, v2 b) { return a.x * b.x + a.y * b.y; }
static inline float cross(v2 a, v2 b) { return a.x * b.y - a.y * b.x; }
static inline float len(v2 a) { return sqrtf(dot(a, a)); }
static inline v2 norm(v2 a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : V2(1, 0); }
static inline v2 dir(float a) { return V2(cosf(a), sinf(a)); }
static inline v2 perp(v2 a) { return V2(-a.y, a.x); }
static inline float segDist(v2 p, v2 a, v2 b) { v2 ab = b - a; float l2 = dot(ab, ab); float t = l2 > 0 ? clampf(dot(p - a, ab) / l2, 0, 1) : 0; return len(p - (a + ab * t)); }

static inline u32 hash32(u32 x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static inline u32 hash3(u32 a, u32 b, u32 c) { return hash32(a * 0x9E3779B1u ^ hash32(b * 0x85EBCA77u ^ hash32(c + 0x165667B1u))); }
static inline float h01(u32 h) { return (h >> 8) * (1.0f / 16777216.0f); }
struct Rng { u32 s; u32 next() { s = s * 1664525u + 1013904223u; return hash32(s); } float f() { return h01(next()); } float r(float a, float b) { return a + (b - a) * f(); } };

static inline float vnoise(float x) { float i = floorf(x), f = x - i; u32 a = (u32)(int)i; float u = f * f * (3 - 2 * f); return lerpf(h01(hash32(a * 0x9E3779B1u + 17u)), h01(hash32((a + 1u) * 0x9E3779B1u + 17u)), u); }
static inline float fbm(float x) { return vnoise(x) * .55f + vnoise(x * 2.13f + 5.2f) * .28f + vnoise(x * 4.37f + 11.7f) * .17f; }
static inline float easeOutBack(float t) { t = sat(t); float c1 = 1.70158f, c3 = c1 + 1; return 1 + c3 * powf(t - 1, 3) + c1 * powf(t - 1, 2); }
static inline float easeOutCubic(float t) { t = sat(t); return 1 - powf(1 - t, 3); }

struct Vx { float x, y, u, v, r, g, b, a, m, s; };   // one vertex of the 2D triangle list; m/s = SDF edge and softness (m < 0: flat)

static FILE* g_log = 0;
static void LOG(const char* f, ...) { if (!g_log) return; va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
static void fatal(const char* f, ...) { char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); MessageBoxA(0, b, "MUSKISM", MB_ICONERROR); ExitProcess(1); }
static std::string fmt(const char* f, ...) { char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
