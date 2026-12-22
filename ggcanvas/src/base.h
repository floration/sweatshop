// base.h - small types, logging, PNG writer, and a little LZ packer for saved paintings.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;

struct v2 { float x, y; };
static v2 operator+(v2 a, v2 b) { return { a.x + b.x, a.y + b.y }; }
static v2 operator-(v2 a, v2 b) { return { a.x - b.x, a.y - b.y }; }
static v2 operator*(v2 a, float s) { return { a.x * s, a.y * s }; }
static float len(v2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
template <class T> static T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static T clampv(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }

static FILE* g_log = 0;
static void LOG(const char* f, ...) { if (!g_log) return; va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
static bool g_quiet = false;
static void fatal(const char* f, ...) {
    char s[2048]; va_list a; va_start(a, f); vsnprintf(s, sizeof s, f, a); va_end(a); LOG("FATAL: %s", s);
    if (!g_quiet) MessageBoxA(0, s, "ggcanvas", MB_ICONERROR); ExitProcess(1);
}
static double nowSec() { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }

static float halfToFloat(u16 h) {
    u32 e = h >> 10 & 31, m = h & 1023; float v = e == 0 ? ldexpf((float)m, -24) : e == 31 ? 65504.0f : ldexpf((float)(m | 1024), (int)e - 25); return h & 0x8000 ? -v : v;
}

static bool writePng(const char* path, const u8* rgb, int w, int h) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    auto crc = [&](const u8* d, size_t n, u32 c) { c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; };
    std::vector<u8> raw; raw.reserve((size_t)h * (w * 3 + 1)); for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (;;) { size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size(); z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break; }
    u32 ad = (b << 16) | a; for (int i = 3; i >= 0; i--) z.push_back((u8)(ad >> (i * 8)));
    FILE* f = fopen(path, "wb"); if (!f) return false;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); };
    auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc((const u8*)ty, 4, 0); c = crc(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); bool ok = !ferror(f); return fclose(f) == 0 && ok;
}

// Byte-oriented LZ: [literal count][literals][match length][distance], counts as 7-bit varints. A match length of 0 ends it.
static void putVar(std::vector<u8>& o, u32 v) { while (v > 127) { o.push_back((u8)(v | 128)); v >>= 7; } o.push_back((u8)v); }
static std::vector<u8> pack(const u8* d, size_t n) {
    std::vector<u8> o; std::vector<int> head(1 << 16, -1); size_t i = 0, lit = 0;
    while (i + 4 <= n) {
        u32 k; memcpy(&k, d + i, 4); u32 hh = (k * 2654435761u) >> 16; int c = head[hh]; head[hh] = (int)i; size_t m = 0;
        if (c >= 0) while (i + m < n && d[c + m] == d[i + m]) m++;
        if (m >= 6) { putVar(o, (u32)(i - lit)); o.insert(o.end(), d + lit, d + i); putVar(o, (u32)m); putVar(o, (u32)(i - c)); i += m; lit = i; } else i++;
    }
    putVar(o, (u32)(n - lit)); o.insert(o.end(), d + lit, d + n); putVar(o, 0); return o;
}
static bool unpack(const std::vector<u8>& s, u8* d, size_t n) {
    size_t p = 0, i = 0; auto var = [&](u32& v) { v = 0; for (int sh = 0; sh < 35; sh += 7) { if (p >= s.size()) return false; u8 b = s[p++]; v |= (u32)(b & 127) << sh; if (!(b & 128)) return true; } return false; };
    for (;;) {
        u32 l, m, q; if (!var(l) || l > n - i || l > s.size() - p) return false; if (l) memcpy(d + i, s.data() + p, l); i += l; p += l;
        if (!var(m)) return false; if (!m) return i == n; if (!var(q) || m > n - i || !q || q > i) return false; for (u32 k = 0; k < m; k++, i++) d[i] = d[i - q];
    }
}
