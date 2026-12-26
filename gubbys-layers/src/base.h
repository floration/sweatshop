// base.h - small helpers, and the big numbers.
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

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static u32 g_rng = 0x9E3779B9u;
static inline float frnd(float a, float b) { return a + (b - a) * rnd01(g_rng); }

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);

// An amount in the game is an Lg: its base-10 logarithm, so 1e400 is just 400. The logarithm is a Big (big.h) and may itself be a tower of tens.
#include "big.h"
typedef Big Lg;
static const Lg ZERO = Big(-1, Big::INF);
static inline Lg lg(double x) { return x > 0 ? Lg(log10(x)) : ZERO; }
static inline Lg lgB(const Big& x) { return x > 0 ? Big::logAbs(x) : ZERO; }
static inline double un(const Lg& a) { const double v = num(a); return v < -300 ? 0 : pow(10.0, tmin(v, 300.0)); }
static inline Lg ladd(Lg a, Lg b) { if (a < b) std::swap(a, b); if (b.inf()) return a; if (a.l | b.l) return a; return b.m < a.m - 17 ? a : Lg(a.m + log10(1 + pow(10.0, b.m - a.m))); }
static inline Lg lsub(const Lg& a, const Lg& b) { if (a.inf()) return a; if (a.l | b.l) return b >= a ? ZERO : a; if (b.m < a.m - 17) return a; const double r = 1 - pow(10.0, b.m - a.m); return r < 1e-12 ? ZERO : Lg(a.m + log10(r)); }
static inline bool can(const Lg& have, const Lg& cost) { return !have.inf() && have >= cost - 1e-10; }
static inline void lput(Lg& a, const Lg& b) { a = ladd(a, b); }
static int g_letters = 0;      // 0: 1.23e45, 1: 1.23ab
// 1,234   1.23e45   e1.23e9 (ten to the 1.23e9)   ee1.23e20   and for real towers 2.10F7: seven tens on top of each other, 2.10 on the last
static std::string fmt(const Lg& A, bool whole = false) {
    char b[96]; if (A < -2.5) return "0"; if (!A.l && A.m < 6 - 1e-9) {
        double v = pow(10.0, A.m); if (whole) v = floor(v + 1e-6);
        if (v < 1000) { snprintf(b, sizeof b, whole || v >= 100 || fabs(v - floor(v + .5)) < 0.005 ? "%.0f" : v < 10 ? "%.2f" : "%.1f", v); return b; }
        int n = (int)(v + 1e-6); snprintf(b, sizeof b, "%d,%03d", n / 1000, n % 1000); return b; }
    long long h = A.l; double a = A.m; while (a >= (h ? 1e6 : 1e4)) { a = log10(a); h++; }       // now the number is h tens and then 10^a
    if (h > 2) { h++; while (a >= 10) { a = log10(a); h++; } if (h < 1000000) snprintf(b, sizeof b, "%.2fF%lld", a, h); else snprintf(b, sizeof b, "%.2fF%s", a, fmt(Lg(log10((double)h))).c_str()); return b; }
    double e = floor(a + 1e-9), m = pow(10.0, a - e); if (m >= 9.995) { m = 1; e += 1; } const char* pre = h == 2 ? "ee" : h == 1 ? "e" : "";
    if (g_letters && !h) { const int g = (int)(e / 3); const double v = m * pow(10.0, e - g * 3); std::string s; if (g < 5) s = std::string(1, " KMBT"[g]); else { int k = g - 5, n = 2; long long c = 676; while (k >= c) { k -= (int)c; c *= 26; n++; } for (int i = 0; i < n; i++) { s.insert(s.begin(), (char)('a' + k % 26)); k /= 26; } } snprintf(b, sizeof b, v < 10 ? "%.2f%s" : v < 100 ? "%.1f%s" : "%.0f%s", v, s.c_str()); return b; }
    snprintf(b, sizeof b, "%s%.2fe%.0f", pre, m, e); return b;
}
static std::string cnt(const Big& n) { return fmt(lgB(n), true); }        // how many of something: a plain number, not a logarithm
static std::string fmtX(const Lg& a) { return "x" + fmt(a); }
static std::string fmtT(double s) { char b[48]; int t = (int)s; if (s < 60) snprintf(b, sizeof b, "%ds", t); else if (s < 3600) snprintf(b, sizeof b, "%dm %02ds", t / 60, t % 60); else snprintf(b, sizeof b, "%dh %02dm", t / 3600, t / 60 % 60); return b; }
