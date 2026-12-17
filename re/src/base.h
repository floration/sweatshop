// base.h - math, rng, small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <algorithm>
#include <string>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int64_t i64; typedef int8_t i8; typedef int16_t i16;

static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
template<class T> static inline T tclamp(T x, T a, T b) { return x < a ? a : (x > b ? b : x); }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }

struct vec3 { float x, y, z; };
static inline vec3 V(float x, float y, float z) { vec3 v = { x, y, z }; return v; }
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator-(vec3 a) { return V(-a.x, -a.y, -a.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 operator*(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0); }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline float vmax(vec3 a) { return tmax(a.x, tmax(a.y, a.z)); }

struct P2 { float x, z; };
static inline P2 P(float x, float z) { P2 p = { x, z }; return p; }

// 3x3 matrix, row major: m[r][c]. Columns are the rotated x, y, z axes.
struct mat3 { float m[3][3]; };
static inline mat3 mident() { mat3 r = { { {1,0,0},{0,1,0},{0,0,1} } }; return r; }
static inline mat3 mmul(const mat3& a, const mat3& b) { mat3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j]; return r; }
static inline vec3 mvec(const mat3& a, vec3 v) { return V(a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z, a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z, a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z); }
static inline vec3 mtvec(const mat3& a, vec3 v) { return V(a.m[0][0] * v.x + a.m[1][0] * v.y + a.m[2][0] * v.z, a.m[0][1] * v.x + a.m[1][1] * v.y + a.m[2][1] * v.z, a.m[0][2] * v.x + a.m[1][2] * v.y + a.m[2][2] * v.z); }
static inline mat3 rotX(float a) { float c = cosf(a), s = sinf(a); mat3 r = { { {1,0,0},{0,c,-s},{0,s,c} } }; return r; }
static inline mat3 rotY(float a) { float c = cosf(a), s = sinf(a); mat3 r = { { {c,0,s},{0,1,0},{-s,0,c} } }; return r; }
static inline mat3 rotZ(float a) { float c = cosf(a), s = sinf(a); mat3 r = { { {c,-s,0},{s,c,0},{0,0,1} } }; return r; }
// yaw for actors: yaw 0 faces -z, yaw grows turning right (towards +x)
static inline mat3 yawMat(float yaw) { return rotY(-yaw); }
static inline vec3 fwdOf(float yaw) { return V(sinf(yaw), 0, -cosf(yaw)); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }
static float vnoise(float x, float y, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hashf(ix, iy, seed), b = hashf(ix + 1, iy, seed), c = hashf(ix, iy + 1, seed), d = hashf(ix + 1, iy + 1, seed);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm(float x, float y, u32 seed, int oct = 4) { float s = 0, a = .5f, f = 1; for (int i = 0; i < oct; i++) { s += a * vnoise(x * f, y * f, seed + i * 77); a *= .5f; f *= 2.03f; } return s; }

static inline u32 fnv(const void* d, size_t n, u32 h = 2166136261u) { const u8* p = (const u8*)d; for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; } return h; }

// RGBA8 pixels as stored in memory (R first)
static inline u32 RGBc(int r, int g, int b) { return (u32)tclamp(r, 0, 255) | (u32)tclamp(g, 0, 255) << 8 | (u32)tclamp(b, 0, 255) << 16 | 0xff000000u; }
static inline u32 rgbf(vec3 c) { return RGBc((int)(c.x * 255 + .5f), (int)(c.y * 255 + .5f), (int)(c.z * 255 + .5f)); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);

// Uncompressed PNG writer (stored deflate blocks), RGBA input, scaled up k times with nearest filtering.
static bool writePng(const char* path, const u32* px, int W, int H, int K = 1) {
    int w = W * K, h = H * K; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { u32 c = px[(y / K) * W + x / K]; raw.push_back((u8)c); raw.push_back((u8)(c >> 8)); raw.push_back((u8)(c >> 16)); } }
    static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
    auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
    while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
    u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
    FILE* f = fopen(path, "wb"); if (!f) return false; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); return true;
}
