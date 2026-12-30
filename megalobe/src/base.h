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
#include <thread>
#include <atomic>
#include <chrono>
#ifdef _MSC_VER
#include <intrin.h>
#endif

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
static const float PI = 3.14159265358979f;
static const float VX = 0.25f; // one voxel, in meters

template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}
static inline float damp(float cur, float target, float k, float dt) { return lerpf(target, cur, expf(-k * dt)); }
static inline float toward(float a, float b, float s) { return a < b ? tmin(a + s, b) : tmax(a - s, b); }
static inline float wrapAngle(float a) {
    a = fmodf(a + PI, 2 * PI);
    if (a < 0) a += 2 * PI;
    return a - PI;
}
static inline int ifloor(float x) { return (int)floorf(x); }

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
static inline vec3 rotY(vec3 v, float a) { float c = cosf(a), s = sinf(a); return V(v.x * c - v.z * s, v.y, v.x * s + v.z * c); }

static u32 g_rng = 0x9E3779B9u;
static inline float rnd01(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd01(g_rng); }
// The same sums as in common.glsl: what stands where must come out alike for the picture and for whoever walks into it.
static inline u32 hs(u32 x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
static inline u32 hs3(u32 a, u32 b, u32 c) { return hs(a + 0x9e3779b9u * hs(b + 0x85ebca6bu * hs(c + 1u))); }
static inline float hf(u32 a, u32 b, u32 c) { return (hs3(a, b, c) >> 8) * (1.0f / 16777216.0f); }

static inline int ctz64(u64 v) { // the lowest bit that is set. v is not 0
#ifdef _MSC_VER
    unsigned long i; _BitScanForward64(&i, v); return (int)i;
#else
    return __builtin_ctzll(v);
#endif
}

// Runs f(i) for i in 0..n-1 on a few threads. Never more than half the PC.
template <class F> static void spread(int n, F f) {
    int k = tmin(10, tmax(1, (int)std::thread::hardware_concurrency() / 2));
    std::atomic<int> at(0);
    std::atomic<bool> full(false); // out of memory: said once everyone is back, a thread may not throw it itself
    std::vector<std::thread> t;
    for (int i = 0; i < k; i++)
        t.emplace_back([&] { try { for (int j; !full && (j = at++) < n;) f(j); } catch (const std::bad_alloc&) { full = true; } });
    for (auto& x : t) x.join();
    if (full) throw std::bad_alloc();
}

// Throws dice for one thing after the other until there are enough that fit, at most so many times. Whether they fit is looked up on several threads,
// but what comes out, and where the dice are afterwards, is the same as one by one. make must always throw as many dice
template <class T, class M, class O> static void choose(u32& r, int tries, size_t want, std::vector<T>& out, M make, O fits) {
    const int B = 1024; std::vector<T> c; std::vector<u32> after; std::vector<u8> good;
    for (int n = 0; n < tries && out.size() < want; n += B) {
        const int k = tmin(B, tries - n); c.clear(); after.clear(); good.assign(k, 0); u32 q = r; for (int i = 0; i < k; i++) c.push_back(make(q)), after.push_back(q);
        spread((k + 15) / 16, [&](int s) { for (int i = s * 16; i < tmin(k, s * 16 + 16); i++) good[i] = fits(c[i]); });
        for (int i = 0; i < k && out.size() < want; i++) { r = after[i]; if (good[i]) out.push_back(c[i]); }
    }
}

struct Laps { // how long each part of something took, all in one line
    std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now(); std::string s;
    float ms() const { return std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t).count(); }
    void operator()(const char* name) { char b[64]; snprintf(b, sizeof b, "%s%s %.0f", s.empty() ? "" : ", ", name, ms()); s += b; t = std::chrono::steady_clock::now(); }
};

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
