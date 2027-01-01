// base.h - math, rng, small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <chrono>
#include <vector>

static inline double clockMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t i32;

static const float PI = 3.14159265358979f;

template <class T> static inline T tmin(T a, T b) {
    return a < b ? a : b;
}
template <class T> static inline T tmax(T a, T b) {
    return a > b ? a : b;
}
static inline float clampf(float x, float a, float b) {
    return x < a ? a : (x > b ? b : x);
}
static inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}
static inline float smooth(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}
static inline float approach(float cur, float target, float rate) {
    return cur < target ? tmin(cur + rate, target) : tmax(cur - rate, target);
}
static inline float damp(float cur, float target, float k, float dt) {
    return lerpf(target, cur, expf(-k * dt));
}
static inline float wrapAngle(float a) {
    a = fmodf(a + PI, 2 * PI);
    if (a < 0) a += 2 * PI;
    return a - PI;
}

struct vec3 {
    float x, y, z;
};
static inline vec3 V(float x, float y, float z) {
    vec3 v = { x, y, z };
    return v;
}
static inline vec3 operator+(vec3 a, vec3 b) {
    return V(a.x + b.x, a.y + b.y, a.z + b.z);
}
static inline vec3 operator-(vec3 a, vec3 b) {
    return V(a.x - b.x, a.y - b.y, a.z - b.z);
}
static inline vec3 operator-(vec3 a) {
    return V(-a.x, -a.y, -a.z);
}
static inline vec3 operator*(vec3 a, float s) {
    return V(a.x * s, a.y * s, a.z * s);
}
static inline vec3 operator*(vec3 a, vec3 b) { // part by part, for colors
    return V(a.x * b.x, a.y * b.y, a.z * b.z);
}
static inline vec3& operator+=(vec3& a, vec3 b) {
    a = a + b;
    return a;
}
static inline vec3& operator-=(vec3& a, vec3 b) {
    a = a - b;
    return a;
}
static inline float dot(vec3 a, vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static inline vec3 cross(vec3 a, vec3 b) {
    return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float len(vec3 a) {
    return sqrtf(dot(a, a));
}
static inline vec3 norm(vec3 a) {
    float l = len(a);
    return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0);
}
static inline vec3 mix(vec3 a, vec3 b, float t) {
    return a + (b - a) * t;
}

// Rigid transform: columns x,y,z are the axes, t the origin.
struct Xf {
    vec3 x, y, z, t;
};
static inline Xf xfIdent() {
    Xf m = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) };
    return m;
}
static inline vec3 rot(const Xf& m, vec3 v) {
    return m.x * v.x + m.y * v.y + m.z * v.z;
}
static inline vec3 mul(const Xf& m, vec3 v) {
    return rot(m, v) + m.t;
}
static inline Xf mul(const Xf& a, const Xf& b) {
    Xf r = { rot(a, b.x), rot(a, b.y), rot(a, b.z), mul(a, b.t) };
    return r;
}
static inline vec3 rotAxis(vec3 v, vec3 k, float a) {
    float c = cosf(a), s = sinf(a);
    return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c));
}

// Conventions: y up, yaw 0 looks down -z (north), yaw grows turning right (east = +x).
static inline vec3 dirFrom(float yaw, float pitch) {
    float c = cosf(pitch);
    return V(sinf(yaw) * c, sinf(pitch), -cosf(yaw) * c);
}
static inline float yawOf(vec3 d) {
    return atan2f(d.x, -d.z);
}
static inline float pitchOf(vec3 d) {
    return asinf(clampf(d.y / tmax(len(d), 1e-6f), -1, 1));
}
static inline Xf xfLook(vec3 t, float yaw, float pitch) {
    vec3 f = dirFrom(yaw, pitch), r = V(cosf(yaw), 0, sinf(yaw));
    Xf m = { r, cross(r, f), -f, t };
    return m;
}

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}
static inline float rnd01(u32& s) {
    return (rnd32(s) >> 8) * (1.0f / 16777216.0f);
}
static inline float rnd() {
    return rnd01(g_rng);
}
static inline float rnd(float a, float b) {
    return a + (b - a) * rnd();
}
static inline float rndGauss() {
    return (rnd() + rnd() + rnd() + rnd() - 2.0f) * 0.866f * 1.0f;
}
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u;
    h ^= h >> 15;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    h ^= h >> 16;
    return h;
}

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
