#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <functional>
#include "project.h"
template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static inline T tclamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; }

static FILE* g_logf = nullptr;
static void LOG(const char* f, ...) { if (!g_logf) return; va_list a; va_start(a, f); vfprintf(g_logf, f, a); va_end(a); fputc('\n', g_logf); fflush(g_logf); }

static u32 g_seed = 12345;
static u32 rnd() { g_seed ^= g_seed << 13; g_seed ^= g_seed >> 17; g_seed ^= g_seed << 5; return g_seed; }
static int rnd(int n) { return n > 0 ? (int)(rnd() % (u32)n) : 0; }

static unsigned g_tick = 0;      // 60 a second
static Project P;                // the art, the world and the numbers
static FontArt g_font;
