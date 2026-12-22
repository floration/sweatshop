#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int8_t s8; typedef int16_t s16;
template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static inline T tclamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; }

static FILE* g_logf = nullptr;
static void LOG(const char* f, ...) { if (!g_logf) return; char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); fprintf(g_logf, "%s\n", b); fflush(g_logf); }

// integer random numbers, so a seed builds the same level everywhere
struct Rng { u32 s; Rng(u32 a = 1) : s(a * 2654435761u ^ 0x9E3779B9u) { if (!s) s = 1; next(); next(); } u32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } int operator()(int n) { return n > 0 ? (int)(next() % (u32)n) : 0; } int range(int a, int b) { return a + (*this)(b - a + 1); } bool chance(int pct) { return (*this)(100) < pct; } };

// the picture: 384x216, five times over is 1920x1080
static const int W = 384, H = 216, g_vw = W, g_vh = H;
static u32 FB[W * H];
