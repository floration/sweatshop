#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#undef IN
#undef far
#undef near
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>

static const float PI = 3.14159265f, TAU = 6.2831853f;
typedef uint32_t Col;  // 0xAABBGGRR: r in the low byte, matches R8G8B8A8

template <class T> static T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static T tclamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float len2(float x, float y) { return x * x + y * y; }

static Col rgb(int hex, float a = 1) {
    return (Col)((hex >> 16) & 255) | (Col)((hex >> 8) & 255) << 8 | (Col)(hex & 255) << 16 | (Col)(tclamp(a, 0.f, 1.f) * 255 + 0.5f) << 24;
}
static Col fade(Col c, float a) { return (c & 0xFFFFFF) | (Col)((c >> 24) * tclamp(a, 0.f, 1.f)) << 24; }
static Col mixc(Col a, Col b, float t) {
    Col o = 0;
    for (int i = 0; i < 32; i += 8) o |= (Col)(lerpf((float)((a >> i) & 255), (float)((b >> i) & 255), t) + 0.5f) << i;
    return o;
}
static Col dark(Col c, float k) { return mixc(c, (c & 0xFF000000) | 0x181410, k); }
static Col light(Col c, float k) { return mixc(c, (c & 0xFF000000) | 0xFFFFFF, k); }

struct Rng {
    uint32_t s = 1;
    uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (u() & 0xFFFFFF) / 16777216.0f; }
    float r(float a, float b) { return a + (b - a) * f(); }
};
static Rng g_fxr = {77};

static std::string fmt(const char* f, ...) {
    char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b;
}
static std::string money(double v) {
    std::string s = fmt("%.0f", floor(v)); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ","); return "$" + s;
}
static FILE* g_log = 0;
static void LOG(const char* f, ...) {
    if (!g_log) return;
    va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a); fputc('\n', g_log); fflush(g_log);
}
