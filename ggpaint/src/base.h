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
#include <emmintrin.h>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <map>
#include <set>
#include <ctime>
#include <deque>
#include <random>
#include <chrono>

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
    IRect clipped(int w, int h) const { IRect r; r.x0 = tmax(x0, 0); r.y0 = tmax(y0, 0); r.x1 = tmin(x1, w); r.y1 = tmin(y1, h); return r.empty() ? IRect() : r; }   // all of it outside: w() and h() are 0, never negative
    bool has(int x, int y) const { return x >= x0 && y >= y0 && x < x1 && y < y1; }
};
static inline IRect mkRect(int x, int y, int w, int h) { IRect r; r.x0 = x; r.y0 = y; r.x1 = x + w; r.y1 = y + h; return r; }

// ---- big pixel loops on several cores ----
// parRows(y0, y1, width, fn) calls fn(ya, yb) for bands of rows, on at most 10 (and at most half) of the PC's threads; small
// jobs just run here. Every row must only write its own pixels, so the result is exactly the same however it's split.
struct ParPool { std::mutex m; std::condition_variable go, fin; const std::function<void(int)>* job = nullptr; std::atomic<int> next{ 0 }; int count = 0, busy = 0, threads = 0; u64 gen = 0; };
static bool g_parOff = false;               // the self-test compares with one core doing it all
static thread_local bool t_inPar = false;   // a job inside a job runs where it is
static ParPool& parPool() {
    static ParPool* P = nullptr; if (P) return *P;
    P = new ParPool();   // never deleted: the workers sleep in it until the program ends
    P->threads = tclamp((int)std::thread::hardware_concurrency() / 2, 1, 10);
    for (int i = 1; i < P->threads; i++) std::thread([]() {
        ParPool& Q = *P; t_inPar = true; u64 seen = 0; std::unique_lock<std::mutex> l(Q.m);
        for (;;) {
            Q.go.wait(l, [&]() { return Q.gen != seen; }); seen = Q.gen;
            const std::function<void(int)>* f = Q.job; if (!f) continue;   // too late, it's done already
            int n = Q.count; Q.busy++; l.unlock();
            for (int k; (k = Q.next++) < n;) (*f)(k);
            l.lock(); if (--Q.busy == 0) Q.fin.notify_all();
        }
    }).detach();
    return *P;
}
static void parJobs(int count, const std::function<void(int)>& fn) {   // fn(0) .. fn(count - 1), in any order
    if (count <= 1 || t_inPar || g_parOff || parPool().threads < 2) { for (int k = 0; k < count; k++) fn(k); return; }
    ParPool& P = parPool();
    { std::lock_guard<std::mutex> l(P.m); P.job = &fn; P.count = count; P.next = 0; P.gen++; }
    P.go.notify_all(); t_inPar = true;
    for (int k; (k = P.next++) < count;) fn(k);
    t_inPar = false;
    std::unique_lock<std::mutex> l(P.m); P.job = nullptr; P.fin.wait(l, [&]() { return P.busy == 0; });
}
static int parBands(int rows, i64 width) { return rows <= 0 ? 0 : (i64)rows * width < 30000 || t_inPar || g_parOff ? 1 : tmin(rows, parPool().threads * 4); }
template <class F> static void parRows(int y0, int y1, i64 width, const F& fn) {
    const int n = parBands(y1 - y0, width), h = y1 - y0; if (n <= 0) return;
    if (n == 1) { fn(y0, y1); return; }
    parJobs(n, [&](int k) { fn(y0 + (int)((i64)h * k / n), y0 + (int)((i64)h * (k + 1) / n)); });
}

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
