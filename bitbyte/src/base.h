// base.h - math, random numbers, small helpers. Nothing beyond the C/C++ runtime.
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

typedef uint8_t u8; typedef uint32_t u32; typedef int8_t i8;
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline vec3 flat(vec3 a) { return V(a.x, 0, a.z); }
static const vec3 UP = { 0, 1, 0 };

// y up; yaw 0 looks down -z and grows turning right. The right-hand side of a direction d on the ground is cross(d, UP).
static inline vec3 dirFrom(float yaw, float pitch) { float c = cosf(pitch); return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c); }
static inline float yawOf(vec3 d) { return atan2f(d.x, -d.z); }
// turning a thing by yaw: its own -z ends up pointing along dirFrom(yaw, 0). Same formula as in world.vert
static inline vec3 rotY(vec3 v, float a) { float c = cosf(a), s = sinf(a); return V(v.x * c - v.z * s, v.y, v.x * s + v.z * c); }

static u32 g_rng = 0x9E3779B9u;
static inline float rnd01(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd01(g_rng); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
