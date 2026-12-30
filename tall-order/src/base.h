// base.h - math, rng, noise, small helpers.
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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int64_t i64; typedef int16_t i16;
static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float approach(float c, float t, float r) { return c < t ? tmin(c + r, t) : tmax(c - r, t); }
static inline float wrapAngle(float a) { a = fmodf(a + PI, 2 * PI); if (a < 0) a += 2 * PI; return a - PI; }
static inline int ifloor(float x) { return (int)floorf(x); }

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

// a rigid or scaled frame: three columns and a position
struct M34 { vec3 x, y, z, t; };
static inline M34 mI() { M34 m = { {1,0,0},{0,1,0},{0,0,1},{0,0,0} }; return m; }
static inline vec3 mdir(const M34& m, vec3 p) { return m.x * p.x + m.y * p.y + m.z * p.z; }
static inline vec3 mpt(const M34& m, vec3 p) { return mdir(m, p) + m.t; }
static inline M34 operator*(const M34& a, const M34& b) { M34 r = { mdir(a, b.x), mdir(a, b.y), mdir(a, b.z), mpt(a, b.t) }; return r; }
static inline M34 mT(float x, float y, float z) { M34 m = mI(); m.t = V(x, y, z); return m; }
static inline M34 mS(float x, float y, float z) { M34 m = { {x,0,0},{0,y,0},{0,0,z},{0,0,0} }; return m; }
static inline M34 mS(float s) { return mS(s, s, s); }
static inline M34 mRX(float a) { float c = cosf(a), s = sinf(a); M34 m = { {1,0,0},{0,c,s},{0,-s,c},{0,0,0} }; return m; }
static inline M34 mRY(float a) { float c = cosf(a), s = sinf(a); M34 m = { {c,0,-s},{0,1,0},{s,0,c},{0,0,0} }; return m; }
static inline M34 mRZ(float a) { float c = cosf(a), s = sinf(a); M34 m = { {c,s,0},{-s,c,0},{0,0,1},{0,0,0} }; return m; }

// 4x4, column major, for the GPU
struct M44 { float m[16]; };
static inline M44 mul44(const M44& a, const M44& b) { M44 r; for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) { float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k]; r.m[c * 4 + i] = s; } return r; }
static inline M44 look44(vec3 eye, vec3 r, vec3 u, vec3 f) { M44 m = { { r.x, u.x, -f.x, 0, r.y, u.y, -f.y, 0, r.z, u.z, -f.z, 0, -dot(r, eye), -dot(u, eye), dot(f, eye), 1 } }; return m; }
static inline M44 persp44(float fovy, float asp, float n, float f) { float t = 1 / tanf(fovy / 2); M44 m = { { t / asp, 0, 0, 0, 0, -t, 0, 0, 0, 0, f / (n - f), -1, 0, 0, n * f / (n - f), 0 } }; return m; }
static inline M44 ortho44(float hw, float hh, float n, float f) { M44 m = { { 1 / hw, 0, 0, 0, 0, -1 / hh, 0, 0, 0, 0, 1 / (n - f), 0, 0, 0, n / (n - f), 1 } }; return m; }

static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
struct Rng { u32 s = 0x9E3779B9u; float f() { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); } float f(float a, float b) { return a + (b - a) * f(); } int i(int n) { return n <= 0 ? 0 : (int)(rnd32(s) % (u32)n); } };
static inline u32 hash3(int x, int y, int z, u32 seed) { u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u ^ (u32)z * 0x9E3779B1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h; }
static inline float hashf(int x, int y, int z, u32 seed) { return (hash3(x, y, z, seed) >> 8) * (1.0f / 16777216.0f); }
static float noise3(vec3 p, u32 seed) {
    int x = ifloor(p.x), y = ifloor(p.y), z = ifloor(p.z); float a = p.x - x, b = p.y - y, c = p.z - z; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c); float r[2];
    for (int k = 0; k < 2; k++) r[k] = lerpf(lerpf(hashf(x, y, z + k, seed), hashf(x + 1, y, z + k, seed), a), lerpf(hashf(x, y + 1, z + k, seed), hashf(x + 1, y + 1, z + k, seed), a), b);
    return lerpf(r[0], r[1], c);
}
static inline u32 HEX(u32 h, float a = 1) { return (h >> 16 & 255) | (h & 0xff00) | (h & 255) << 16 | (u32)(clampf(a, 0, 1) * 255 + 0.5f) << 24; }
static inline u32 withA(u32 c, float a) { return (c & 0xffffff) | (u32)(clampf(a, 0, 1) * 255 + 0.5f) << 24; }
static inline u32 cmix(u32 a, u32 b, float t) { u32 r = 0; for (int i = 0; i < 32; i += 8) r |= (u32)(lerpf((float)(a >> i & 255), (float)(b >> i & 255), clampf(t, 0, 1)) + 0.5f) << i; return r; }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
static std::string fmt(const char* f, ...) { char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
// $1,234,567
static std::string money(i64 v) { char b[40]; snprintf(b, sizeof b, "%lld", (long long)(v < 0 ? -v : v)); std::string s = b, o; int n = (int)s.size(); for (int i = 0; i < n; i++) { o += s[i]; if ((n - 1 - i) % 3 == 0 && i != n - 1) o += ','; } return (v < 0 ? "-$" : "$") + o; }
