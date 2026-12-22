// base.h - small math, random numbers, logging and a thread pool.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#undef near
#undef far
#undef small
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const float PI = 3.14159265f, TAU = 6.2831853f;

void logf_(const char* fmt, ...);
void fatal(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline int clampi(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { x = clampf((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }

struct vec3 {
    float x, y, z;
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
};
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 operator*(float s, vec3 a) { return a * s; }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
static inline vec3& operator*=(vec3& a, float s) { a = a * s; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len2(vec3 a) { return dot(a, a); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-12f ? a * (1 / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline vec3 vmin(vec3 a, vec3 b) { return V(tmin(a.x, b.x), tmin(a.y, b.y), tmin(a.z, b.z)); }
static inline vec3 vmax(vec3 a, vec3 b) { return V(tmax(a.x, b.x), tmax(a.y, b.y), tmax(a.z, b.z)); }
static inline vec3 vabs(vec3 a) { return V(fabsf(a.x), fabsf(a.y), fabsf(a.z)); }
static inline float maxc(vec3 a) { return tmax(a.x, tmax(a.y, a.z)); }
static inline vec3 anyPerp(vec3 n) { return norm(cross(n, fabsf(n.y) < .8f ? V(0, 1, 0) : V(1, 0, 0))); }

// rows
struct mat3 { vec3 r[3]; };
static inline mat3 M3(vec3 a, vec3 b, vec3 c) { mat3 m; m.r[0] = a; m.r[1] = b; m.r[2] = c; return m; }
static inline mat3 ident() { return M3(V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)); }
static inline vec3 operator*(const mat3& m, vec3 v) { return V(dot(m.r[0], v), dot(m.r[1], v), dot(m.r[2], v)); }
static inline vec3 tmul(const mat3& m, vec3 v) { return m.r[0] * v.x + m.r[1] * v.y + m.r[2] * v.z; }
static inline mat3 transpose(const mat3& m) { return M3(V(m.r[0].x, m.r[1].x, m.r[2].x), V(m.r[0].y, m.r[1].y, m.r[2].y), V(m.r[0].z, m.r[1].z, m.r[2].z)); }
static inline mat3 operator*(const mat3& a, const mat3& b) { mat3 o; for (int i = 0; i < 3; i++) o.r[i] = b.r[0] * a.r[i].x + b.r[1] * a.r[i].y + b.r[2] * a.r[i].z; return o; }
static inline mat3 operator+(const mat3& a, const mat3& b) { return M3(a.r[0] + b.r[0], a.r[1] + b.r[1], a.r[2] + b.r[2]); }
static inline mat3 operator*(const mat3& a, float s) { return M3(a.r[0] * s, a.r[1] * s, a.r[2] * s); }
static inline mat3 outer(vec3 a, vec3 b) { return M3(b * a.x, b * a.y, b * a.z); }
static inline mat3 inverse(const mat3& m) {
    vec3 c0 = cross(m.r[1], m.r[2]), c1 = cross(m.r[2], m.r[0]), c2 = cross(m.r[0], m.r[1]);
    float d = dot(m.r[0], c0); if (fabsf(d) < 1e-30f) return ident();
    return transpose(M3(c0, c1, c2) * (1 / d));
}
static inline mat3 rotAxis(vec3 a, float t) {
    float c = cosf(t), s = sinf(t), k = 1 - c;
    return M3(V(c + a.x * a.x * k, a.x * a.y * k - a.z * s, a.x * a.z * k + a.y * s), V(a.y * a.x * k + a.z * s, c + a.y * a.y * k, a.y * a.z * k - a.x * s), V(a.z * a.x * k - a.y * s, a.z * a.y * k + a.x * s, c + a.z * a.z * k));
}
static inline mat3 rotX(float t) { return rotAxis(V(1, 0, 0), t); }
static inline mat3 rotY(float t) { return rotAxis(V(0, 1, 0), t); }
static inline mat3 rotZ(float t) { return rotAxis(V(0, 0, 1), t); }

struct quat { float x, y, z, w; };
static inline quat Q(float x, float y, float z, float w) { quat q = { x, y, z, w }; return q; }
static inline quat operator*(quat a, quat b) { return Q(a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z); }
static inline quat qnorm(quat q) { float l = 1 / sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-20f); return Q(q.x * l, q.y * l, q.z * l, q.w * l); }
static inline quat qaxis(vec3 a, float t) { float s = sinf(t * .5f); return Q(a.x * s, a.y * s, a.z * s, cosf(t * .5f)); }
static inline mat3 qmat(quat q) {
    float x = q.x, y = q.y, z = q.z, w = q.w;
    return M3(V(1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)), V(2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)), V(2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)));
}
static inline quat qfrom(const mat3& m) {
    float t = m.r[0].x + m.r[1].y + m.r[2].z;
    if (t > 0) { float s = sqrtf(t + 1) * 2; return Q((m.r[2].y - m.r[1].z) / s, (m.r[0].z - m.r[2].x) / s, (m.r[1].x - m.r[0].y) / s, s / 4); }
    if (m.r[0].x > m.r[1].y && m.r[0].x > m.r[2].z) { float s = sqrtf(1 + m.r[0].x - m.r[1].y - m.r[2].z) * 2; return Q(s / 4, (m.r[0].y + m.r[1].x) / s, (m.r[0].z + m.r[2].x) / s, (m.r[2].y - m.r[1].z) / s); }
    if (m.r[1].y > m.r[2].z) { float s = sqrtf(1 + m.r[1].y - m.r[0].x - m.r[2].z) * 2; return Q((m.r[0].y + m.r[1].x) / s, s / 4, (m.r[1].z + m.r[2].y) / s, (m.r[0].z - m.r[2].x) / s); }
    float s = sqrtf(1 + m.r[2].z - m.r[0].x - m.r[1].y) * 2; return Q((m.r[0].z + m.r[2].x) / s, (m.r[1].z + m.r[2].y) / s, s / 4, (m.r[1].x - m.r[0].y) / s);
}

// rigid transform: world = R * p + t
struct Xf { mat3 R; vec3 t; };
static inline Xf X(const mat3& R, vec3 t) { Xf x; x.R = R; x.t = t; return x; }
static inline Xf X(vec3 t) { return X(ident(), t); }
static inline vec3 operator*(const Xf& a, vec3 p) { return a.R * p + a.t; }
static inline Xf operator*(const Xf& a, const Xf& b) { return X(a.R * b.R, a.R * b.t + a.t); }
static inline vec3 inv(const Xf& a, vec3 p) { return tmul(a.R, p - a.t); }

static u32 g_rng = 0x1234567;
static inline u32 rndu(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd() { return (rndu(g_rng) >> 8) * (1.f / 16777216.f); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline int rndi(int n) { return n > 0 ? (int)(rnd() * n) % n : 0; }
static inline vec3 rndDir() { float z = rnd(-1, 1), a = rnd(0, TAU), r = sqrtf(tmax(0.f, 1 - z * z)); return V(r * cosf(a), z, r * sinf(a)); }
static inline float hash1(int x, int y = 0, int z = 0) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)z * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffffff) / 16777216.f; }
static inline float vnoise(vec3 p) {
    int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z); float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz); float v = 0;
    for (int i = 0; i < 8; i++) v += hash1(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2)) * ((i & 1) ? fx : 1 - fx) * ((i & 2) ? fy : 1 - fy) * ((i & 4) ? fz : 1 - fz);
    return v;
}
static inline u32 rgb(float r, float g, float b, float a = 1) { return (u32)(clampf(r, 0, 1) * 255 + .5f) | (u32)(clampf(g, 0, 1) * 255 + .5f) << 8 | (u32)(clampf(b, 0, 1) * 255 + .5f) << 16 | (u32)(clampf(a, 0, 1) * 255 + .5f) << 24; }
static inline u32 tint(u32 c, float k) { return rgb((c & 255) / 255.f * k, (c >> 8 & 255) / 255.f * k, (c >> 16 & 255) / 255.f * k, (c >> 24) / 255.f); }

// A plain fork-join pool: parallelFor(n, f) calls f(i, worker) for every i and returns when all are done.
struct Pool {
    std::vector<std::thread> th; std::mutex m; std::condition_variable cv, done; std::function<void(int, int)> fn; std::atomic<int> next{ 0 }; int n = 0, gen = 0, busy = 0; bool quit = false;
    void start() { int k = clampi((int)std::thread::hardware_concurrency() / 2, 1, 8) - 1; for (int i = 0; i < k; i++) th.emplace_back([this, i] { loop(i + 1); }); }
    int workers() const { return (int)th.size() + 1; }
    void loop(int id) {
        int seen = 0;
        for (;;) {
            { std::unique_lock<std::mutex> l(m); cv.wait(l, [&] { return quit || gen != seen; }); if (quit) return; seen = gen; }
            work(id);
            { std::lock_guard<std::mutex> l(m); if (--busy == 0) done.notify_one(); }
        }
    }
    void work(int id) { for (;;) { int i = next.fetch_add(1); if (i >= n) break; fn(i, id); } }
    void parallelFor(int count, const std::function<void(int, int)>& f) {
        if (th.empty() || count < 2) { for (int i = 0; i < count; i++) f(i, 0); return; }
        { std::lock_guard<std::mutex> l(m); fn = f; n = count; next = 0; busy = (int)th.size(); gen++; }
        cv.notify_all(); work(0);
        std::unique_lock<std::mutex> l(m); done.wait(l, [&] { return busy == 0; });
    }
    void stop() { { std::lock_guard<std::mutex> l(m); quit = true; } cv.notify_all(); for (auto& t : th) t.join(); th.clear(); }
};
static Pool g_pool;
