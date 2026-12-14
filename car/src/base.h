// base.h - math and small helpers shared by every module.
// World axes: +X right, +Y up, -Z forward (right-handed). A yaw angle turns counter-clockwise seen from above,
// so heading yaw = 0 faces -Z and positive yaw turns left.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>

typedef uint8_t u8; typedef uint32_t u32;
static const float PI = 3.14159265f, DEG = PI / 180.0f;

static void fatal(const char* fmt, ...) {
    char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    MessageBoxA(0, b, "car", MB_ICONERROR); ExitProcess(1);
}

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return { x, y, z }; }
static inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline V3 operator-(V3 a) { return { -a.x, -a.y, -a.z }; }
static inline V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static inline V3& operator+=(V3& a, V3 b) { a = a + b; return a; }
static inline V3& operator-=(V3& a, V3 b) { a = a - b; return a; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-9f ? a * (1.0f / l) : v3(0, 1, 0); }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline V3 lerp3(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline float sgn(float v) { return v > 0 ? 1.0f : v < 0 ? -1.0f : 0.0f; }
static inline float smooth01(float e0, float e1, float x) { float t = clampf((x - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t); }
static inline float wrapPi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
// frame-rate independent exponential approach: rate is "per second" stiffness
static inline float expo(float rate, float dt) { return 1.0f - expf(-rate * dt); }
static inline float moveTo(float v, float target, float step) { return v < target ? std::min(v + step, target) : std::max(v - step, target); }

// heading helpers (see axes above)
static inline V3 fwdOf(float yaw) { return { -sinf(yaw), 0, -cosf(yaw) }; }
static inline V3 rightOf(float yaw) { return { cosf(yaw), 0, -sinf(yaw) }; }

// 3x3 rotation as three column vectors: x = local right, y = local up, z = local back (forward is -z)
struct M3 { V3 x, y, z; };
static inline M3 m3id() { return { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }; }
static inline V3 mulv(const M3& m, V3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline M3 mulm(const M3& a, const M3& b) { return { mulv(a, b.x), mulv(a, b.y), mulv(a, b.z) }; }
static M3 rotAxis(V3 a, float ang) {
    a = norm(a); float c = cosf(ang), s = sinf(ang), t = 1 - c;
    return { { t * a.x * a.x + c, t * a.x * a.y + s * a.z, t * a.x * a.z - s * a.y },
             { t * a.x * a.y - s * a.z, t * a.y * a.y + c, t * a.y * a.z + s * a.x },
             { t * a.x * a.z + s * a.y, t * a.y * a.z - s * a.x, t * a.z * a.z + c } };
}
// basis from a forward direction and an up direction (re-orthogonalised)
static M3 basisFromFwdUp(V3 fwd, V3 up) {
    V3 z = norm(-fwd); V3 x = norm(cross(up, z)); V3 y = cross(z, x); return { x, y, z };
}
static void orthonormalize(M3& m) { m.y = norm(m.y); m.x = norm(cross(m.y, m.z)); m.z = cross(m.x, m.y); }

static u32 hash3(int a, int b, int c) {
    u32 h = (u32)a * 374761393u + (u32)b * 668265263u + (u32)c * 2147483647u + 0x9e3779b9u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
static float hashf(int a, int b, int c) { return (hash3(a, b, c) & 0xffffff) / 16777216.0f; }
static u32 g_rng = 12345u;
static float frand() { g_rng = g_rng * 1664525u + 1013904223u; return (g_rng >> 8) / 16777216.0f; }
static float frand2() { return frand() * 2 - 1; }

static char g_exeDir[MAX_PATH];
static FILE* g_log = 0;
static void LOG(const char* fmt, ...) {
    if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log);
}
