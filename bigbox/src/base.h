// base.h - small helpers. Nothing beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <string>
typedef uint8_t u8; typedef uint32_t u32; typedef int32_t i32;
static const float PI = 3.14159265f;
template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
struct vec2 { float x, y; }; struct vec4 { float x, y, z, w; };
static inline vec2 V2(float x, float y) { vec2 v = { x, y }; return v; }
static inline vec4 V4(float x, float y, float z, float w) { vec4 v = { x, y, z, w }; return v; }
static inline vec2 operator+(vec2 a, vec2 b) { return V2(a.x + b.x, a.y + b.y); }
static inline vec2 operator-(vec2 a, vec2 b) { return V2(a.x - b.x, a.y - b.y); }
static inline vec2 operator*(vec2 a, float s) { return V2(a.x * s, a.y * s); }
static inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
static inline float len(vec2 a) { return sqrtf(dot(a, a)); }
static u32 g_rng = 0x9E3779B9u;
static inline float rnd01(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline vec4 rgb(u32 c, float a = 1) { return V4((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f, a); }
void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
