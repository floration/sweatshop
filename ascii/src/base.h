#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdarg>
#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <functional>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static inline T tclamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; }

static FILE* g_logf = nullptr;
static void LOG(const char* f, ...) {
    if (!g_logf) return;
    va_list a; va_start(a, f); vfprintf(g_logf, f, a); va_end(a); fputc('\n', g_logf); fflush(g_logf);
}

// wall clock in seconds; runs and travel are stamped with it so progress continues while the game is closed
static double wallSec() {
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    u64 t = ((u64)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    return (double)(t / 10000ull) / 1000.0;
}
static unsigned g_frame = 0;   // frames drawn (drawAll counts them)
static double g_now = 0;   // the game's clock (wall clock, or a fake one in --shots mode)

static inline u32 hash32(u32 x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
struct Rng {
    u64 s;
    explicit Rng(u64 seed = 1) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) {}
    u32 next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (u32)(s >> 11); }
    float f() { return (next() & 0xffffff) / 16777216.0f; }
    int range(int a, int b) { return a + (int)(next() % (u32)(b - a + 1)); }
};
static Rng g_rng(GetTickCount64());

static std::string fmt(const char* f, ...) {
    char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b;
}
