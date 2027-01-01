// base.h - math and small helpers. x is right, y is up, z comes out of the screen.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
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
static const float PI = 3.14159265f, RAD = PI / 180;
template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline int clampi(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float c, float t, float r) { return c < t ? tmin(c + r, t) : tmax(c - r, t); }
static inline int iround(float x) { return (int)floorf(x + .5f); }

struct vec3 { float x, y, z; };
static inline vec3 V3(float x, float y, float z = 0) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, float s) { return V3(a.x * s, a.y * s, a.z * s); }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-7f ? a * (1 / l) : V3(0, 1, 0); }
static inline vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * t; }

struct Rng { u32 s = 0x9E3779B9u; u32 u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (u() >> 8) * (1.0f / 16777216.0f); } float f(float a, float b) { return a + (b - a) * f(); } int i(int n) { return (int)(u() % (u32)n); } };

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
