// base.h - small helpers. No dependencies beyond the C/C++ runtime.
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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int8_t i8;

static const float PI = 3.14159265358979f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline double clampd(double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

static u32 g_rng = 0x9E3779B9u;
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline float rnd() { return rnd01(g_rng); }
static inline float rnd(float a, float b) { return a + (b - a) * rnd(); }
static inline u32 hash2(int x, int y, u32 seed) {
    u32 h = seed ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h;
}
static inline float hashf(int x, int y, u32 seed) { return (hash2(x, y, seed) >> 8) * (1.0f / 16777216.0f); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);

// colours are packed as bytes r,g,b,a in memory (little-endian u32)
static inline u32 RGBA(int r, int g, int b, int a = 255) { return (u32)(r & 255) | (u32)(g & 255) << 8 | (u32)(b & 255) << 16 | (u32)(a & 255) << 24; }
static inline u32 HEX(u32 rgb, int a = 255) { return RGBA(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, a); }
static inline int CR(u32 c) { return c & 255; } static inline int CG(u32 c) { return c >> 8 & 255; } static inline int CB(u32 c) { return c >> 16 & 255; } static inline int CA(u32 c) { return c >> 24 & 255; }
static inline u32 cmix(u32 a, u32 b, float t) { t = clampf(t, 0, 1); return RGBA((int)lerpf((float)CR(a), (float)CR(b), t), (int)lerpf((float)CG(a), (float)CG(b), t), (int)lerpf((float)CB(a), (float)CB(b), t), (int)lerpf((float)CA(a), (float)CA(b), t)); }
static inline u32 cmul(u32 a, float k) { return RGBA(tmin(255, (int)(CR(a) * k)), tmin(255, (int)(CG(a) * k)), tmin(255, (int)(CB(a) * k)), CA(a)); }
static inline u32 calpha(u32 a, int al) { return (a & 0x00ffffffu) | (u32)(al & 255) << 24; }

// number formatting: 3 significant figures with K, M, B, T, Qa ... suffixes
static const char* fmtN(double v) {
    static char ring[24][40]; static int k = 0; char* b = ring[k = (k + 1) % 24];
    const char* sg = ""; if (v < 0) { sg = "-"; v = -v; }
    if (v != v) { snprintf(b, 40, "?"); return b; }
    if (v < 1000) {
        if (v == floor(v) || v >= 100) snprintf(b, 40, "%s%.0f", sg, v);
        else if (v >= 10) snprintf(b, 40, "%s%.1f", sg, v);
        else if (v >= 0.01 || v == 0) snprintf(b, 40, "%s%.2f", sg, v);
        else snprintf(b, 40, "%s<0.01", sg);
        return b;
    }
    static const char* SUF[] = { "", "K", "M", "B", "T", "Qa", "Qi", "Sx", "Sp", "Oc", "No", "Dc", "Ud", "Dd", "Td" };
    int e = (int)floor(log10(v) / 3); if (e >= 15) { snprintf(b, 40, "%s%.2e", sg, v); return b; }
    double m = v / pow(1000.0, e); if (m >= 999.5) { m /= 1000; e++; }
    if (m < 10) snprintf(b, 40, "%s%.2f%s", sg, m, SUF[e]); else if (m < 100) snprintf(b, 40, "%s%.1f%s", sg, m, SUF[e]); else snprintf(b, 40, "%s%.0f%s", sg, m, SUF[e]);
    return b;
}
static const char* fmtM(double v) { static char ring[16][48]; static int k = 0; char* b = ring[k = (k + 1) % 16]; if (v < 0) snprintf(b, 48, "-$%s", fmtN(-v)); else snprintf(b, 48, "$%s", fmtN(v)); return b; }
static const char* fmtT(double secs) {
    static char ring[8][32]; static int k = 0; char* b = ring[k = (k + 1) % 8]; if (secs < 0) secs = 0;
    if (secs < 60) snprintf(b, 32, "%ds", (int)secs); else if (secs < 3600) snprintf(b, 32, "%dm %02ds", (int)secs / 60, (int)secs % 60);
    else if (secs < 86400 * 3) snprintf(b, 32, "%dh %02dm", (int)(secs / 3600), (int)fmod(secs / 60, 60)); else snprintf(b, 32, "%s days", fmtN(secs / 86400)); return b;
}
