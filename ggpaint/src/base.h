#pragma once
// ggpaint: shared basics (types, small math, logging, colours).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <memory>
#include <thread>
#include <map>
#include <set>
#include <ctime>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int64_t i64;

template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static inline T tclamp(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

static FILE* g_logf = 0;
static void LOG(const char* f, ...) {
    if (!g_logf) return;
    va_list a; va_start(a, f); vfprintf(g_logf, f, a); va_end(a); fputc('\n', g_logf); fflush(g_logf);
}
static std::string fmt(const char* f, ...) {
    char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b;
}

// colours are stored as bytes R,G,B,A in memory, i.e. 0xAABBGGRR as a little-endian u32
static inline u32 RGBA(int r, int g, int b, int a = 255) { return (u32)(r & 255) | (u32)(g & 255) << 8 | (u32)(b & 255) << 16 | (u32)(a & 255) << 24; }
static inline u32 HEX(u32 rgb) { return RGBA(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255); }
static inline int CR(u32 c) { return c & 255; }
static inline int CG(u32 c) { return c >> 8 & 255; }
static inline int CB(u32 c) { return c >> 16 & 255; }
static inline int CA(u32 c) { return c >> 24 & 255; }
static inline u32 withA(u32 c, int a) { return (c & 0xffffff) | (u32)(a & 255) << 24; }

struct IRect {
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // half open: [x0,x1) x [y0,y1)
    bool empty() const { return x1 <= x0 || y1 <= y0; }
    int w() const { return x1 - x0; }
    int h() const { return y1 - y0; }
    void add(int x, int y) { if (empty()) { x0 = x; y0 = y; x1 = x + 1; y1 = y + 1; } else { x0 = tmin(x0, x); y0 = tmin(y0, y); x1 = tmax(x1, x + 1); y1 = tmax(y1, y + 1); } }
    void add(const IRect& r) { if (r.empty()) return; if (empty()) { *this = r; return; } x0 = tmin(x0, r.x0); y0 = tmin(y0, r.y0); x1 = tmax(x1, r.x1); y1 = tmax(y1, r.y1); }
    IRect clipped(int w, int h) const { IRect r; r.x0 = tmax(x0, 0); r.y0 = tmax(y0, 0); r.x1 = tmin(x1, w); r.y1 = tmin(y1, h); return r; }
    bool has(int x, int y) const { return x >= x0 && y >= y0 && x < x1 && y < y1; }
};
static inline IRect mkRect(int x, int y, int w, int h) { IRect r; r.x0 = x; r.y0 = y; r.x1 = x + w; r.y1 = y + h; return r; }

// ---- HSV ----
static void rgb2hsv(int r, int g, int b, float& h, float& s, float& v) {
    float R = r / 255.f, G = g / 255.f, B = b / 255.f;
    float mx = tmax(R, tmax(G, B)), mn = tmin(R, tmin(G, B)), d = mx - mn;
    v = mx; s = mx > 0 ? d / mx : 0; h = 0;
    if (d > 0) {
        if (mx == R) h = (G - B) / d; else if (mx == G) h = 2 + (B - R) / d; else h = 4 + (R - G) / d;
        h /= 6; if (h < 0) h += 1;
    }
}
static u32 hsv2rgbU(float h, float s, float v, int a = 255) {
    h = h - floorf(h); float r = fabsf(h * 6 - 3) - 1, g = 2 - fabsf(h * 6 - 2), b = 2 - fabsf(h * 6 - 4);
    r = tclamp(r, 0.f, 1.f); g = tclamp(g, 0.f, 1.f); b = tclamp(b, 0.f, 1.f);
    r = ((r - 1) * s + 1) * v; g = ((g - 1) * s + 1) * v; b = ((b - 1) * s + 1) * v;
    return RGBA((int)lroundf(r * 255), (int)lroundf(g * 255), (int)lroundf(b * 255), a);
}

static std::string lowerStr(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static std::string fileExt(const std::string& p) { size_t d = p.find_last_of('.'), s = p.find_last_of("/\\"); if (d == std::string::npos || (s != std::string::npos && d < s)) return ""; return lowerStr(p.substr(d + 1)); }
static std::string fileName(const std::string& p) { size_t s = p.find_last_of("/\\"); return s == std::string::npos ? p : p.substr(s + 1); }
static std::string fileDir(const std::string& p) { size_t s = p.find_last_of("/\\"); return s == std::string::npos ? std::string() : p.substr(0, s); }
