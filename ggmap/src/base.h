// base.h - small shared pieces: math, random numbers, tileable noise, worker threads, log, PNG writing
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#undef edt1   // dialog ids from dlgs.h
#undef edt2
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <thread>
#include <atomic>
#include <algorithm>
#include <functional>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const float PI = 3.14159265f;

static FILE* g_log = nullptr;
static void LOG(const char* f, ...) {
    if (!g_log) return;
    va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a); fputc('\n', g_log); fflush(g_log);
}

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float sat(float v) { return clampf(v, 0, 1); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float t) { t = sat(t); return t * t * (3 - 2 * t); }
static inline float fractf(float v) { return v - floorf(v); }
static inline float wrapf(float v, float m) { v = fmodf(v, m); if (v < 0) v += m; if (v >= m) v -= m; return v; }
static inline float len2(float x, float y) { return sqrtf(x * x + y * y); }

struct vec3 { float x = 0, y = 0, z = 0; vec3() {} vec3(float a) : x(a), y(a), z(a) {} vec3(float a, float b, float c) : x(a), y(b), z(c) {} };
static inline vec3 operator+(vec3 a, vec3 b) { return vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, vec3 b) { return vec3(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 operator*(vec3 a, float s) { return vec3(a.x * s, a.y * s, a.z * s); }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 norm(vec3 a) { float l = sqrtf(dot(a, a)); return l > 0 ? a * (1 / l) : a; }
static inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline vec3 hexc(u32 h) { return vec3((h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f); }

struct Rng {
    u32 s;
    explicit Rng(u32 seed = 1) { s = seed * 2654435761u ^ 0x9E3779B9u; if (!s) s = 1; for (int i = 0; i < 4; i++) next(); }
    u32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.f / 16777216.f); }
    float range(float a, float b) { return a + (b - a) * f(); }
    int i(int n) { return n > 0 ? (int)(next() >> 4) % n : 0; }
    bool chance(float p) { return f() < p; }
};

static inline u32 hash2(int x, int y, u32 s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static inline float hashf(int x, int y, u32 s) { return (hash2(x, y, s) & 0xFFFFFF) * (1.f / 16777216.f); }
// value noise that repeats every px by py cells
static float tnoise(float x, float y, int px, int py, u32 seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    int x0 = ((ix % px) + px) % px, x1 = (x0 + 1) % px, y0 = ((iy % py) + py) % py, y1 = (y0 + 1) % py;
    return lerpf(lerpf(hashf(x0, y0, seed), hashf(x1, y0, seed), fx), lerpf(hashf(x0, y1, seed), hashf(x1, y1, seed), fx), fy);
}

// Splits [0,n) into chunks over at most 10 threads, so the PC stays usable while a set renders
template <class F> static void parallelFor(int n, int chunk, F fn) {
    int hw = (int)std::thread::hardware_concurrency(); int nt = std::max(1, std::min(10, hw / 2)); nt = std::min(nt, (n + chunk - 1) / chunk);
    if (nt <= 1) { if (n > 0) fn(0, n); return; }
    std::atomic<int> at(0);
    auto work = [&]() { for (;;) { int a = at.fetch_add(chunk); if (a >= n) break; fn(a, std::min(n, a + chunk)); } };
    std::vector<std::thread> th; for (int i = 1; i < nt; i++) th.emplace_back(work);
    work(); for (auto& t : th) t.join();
}

static double nowMs() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / f.QuadPart; }

static std::wstring widen(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, 0, 0); std::wstring w(n > 0 ? n : 1, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); w.resize(wcslen(w.c_str())); return w; }
static std::string narrow(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, 0, 0, 0, 0); std::string w(n > 0 ? n : 1, 0); WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, &w[0], n, 0, 0); w.resize(strlen(w.c_str())); return w; }
static bool readFile(const std::string& p, std::vector<u8>& out) {
    FILE* f = _wfopen(widen(p).c_str(), L"rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); out.resize(n > 0 ? n : 0); size_t g = n > 0 ? fread(out.data(), 1, n, f) : 0; fclose(f); return g == out.size();
}
static bool writeFile(const std::string& p, const void* d, size_t n) { FILE* f = _wfopen(widen(p).c_str(), L"wb"); if (!f) return false; size_t w = fwrite(d, 1, n, f); return fclose(f) == 0 && w == n; }

// ---- PNG: LZ77 + fixed Huffman codes, a filter picked per row ----
struct BitOut {
    std::vector<u8>& o; u32 b = 0; int n = 0; explicit BitOut(std::vector<u8>& v) : o(v) {}
    void put(u32 v, int c) { b |= v << n; n += c; while (n >= 8) { o.push_back((u8)b); b >>= 8; n -= 8; } }
    void huff(u32 v, int c) { u32 r = 0; for (int i = 0; i < c; i++) r |= (v >> i & 1) << (c - 1 - i); put(r, c); }
    void flush() { if (n > 0) o.push_back((u8)b); b = 0; n = 0; }
};
static void deflateFixed(const std::vector<u8>& in, std::vector<u8>& out) {
    static const int LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, LE[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const int DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 }, DE[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    out.push_back(0x78); out.push_back(1); BitOut w(out); w.put(1, 1); w.put(1, 2);
    auto lit = [&](int v) { if (v < 144) w.huff(0x30 + v, 8); else if (v < 256) w.huff(0x190 + v - 144, 9); else if (v < 280) w.huff(v - 256, 7); else w.huff(0xC0 + v - 280, 8); };
    const int N = (int)in.size(); std::vector<int> head(65536, -1), prev(N > 0 ? N : 1, -1);
    auto H = [&](int i) { return (int)(((in[i] | in[i + 1] << 8 | in[i + 2] << 16) * 2654435761u) >> 16); };
    int i = 0;
    while (i < N) {
        int bl = 0, bd = 0;
        if (i + 3 <= N) {
            int c = head[H(i)], tries = 24;
            while (c >= 0 && i - c <= 32768 && tries--) {
                int l = 0, m = std::min(258, N - i); while (l < m && in[c + l] == in[i + l]) l++;
                if (l > bl) { bl = l; bd = i - c; if (l == m) break; }
                c = prev[c];
            }
        }
        int step = 1;
        if (bl >= 3) {
            int k = 28; while (LB[k] > bl) k--; lit(257 + k); w.put(bl - LB[k], LE[k]);
            int d = 29; while (DB[d] > bd) d--; w.huff(d, 5); w.put(bd - DB[d], DE[d]); step = bl;
        } else lit(in[i]);
        for (int k = 0; k < step; k++, i++) if (i + 3 <= N) { int h = H(i); prev[i] = head[h]; head[h] = i; }
    }
    lit(256); w.flush();
    u32 a = 1, b = 0; for (u8 c : in) { a = (a + c) % 65521; b = (b + a) % 65521; }
    out.push_back(b >> 8); out.push_back(b); out.push_back(a >> 8); out.push_back(a);
}
// ch: 1 gray, 3 RGB, 4 RGBA. bits: 8 or 16 (big-endian samples already in data)
static std::vector<u8> pngOf(int w, int h, int ch, int bits, const u8* data) {
    int bpp = ch * bits / 8; size_t row = (size_t)w * bpp; std::vector<u8> raw; raw.reserve((row + 1) * h); std::vector<u8> cand[3], zero(row, 0); for (auto& c : cand) c.resize(row);
    for (int y = 0; y < h; y++) {
        const u8* s = data + row * y; const u8* up = y ? s - row : zero.data(); u64 sum[3] = {};
        for (size_t x = 0; x < row; x++) {
            int a = x >= (size_t)bpp ? s[x - bpp] : 0, b = up[x], c = x >= (size_t)bpp ? up[x - bpp] : 0, p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
            int pr = pa <= pb && pa <= pc ? a : pb <= pc ? b : c; cand[0][x] = (u8)(s[x] - a); cand[1][x] = (u8)(s[x] - b); cand[2][x] = (u8)(s[x] - pr);
            for (int k = 0; k < 3; k++) sum[k] += abs((int)(signed char)cand[k][x]);
        }
        int best = sum[0] <= sum[1] && sum[0] <= sum[2] ? 0 : sum[1] <= sum[2] ? 1 : 2; static const u8 FT[3] = { 1, 2, 4 };
        raw.push_back(FT[best]); raw.insert(raw.end(), cand[best].begin(), cand[best].end());
    }
    std::vector<u8> z; z.reserve(raw.size() / 2); deflateFixed(raw, z);
    static u32 crcT[256]; if (!crcT[1]) for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crcT[i] = c; }
    std::vector<u8> o = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    auto be = [&](u32 v) { for (int i = 3; i >= 0; i--) o.push_back((u8)(v >> (8 * i))); };
    auto chunk = [&](const char* t, const u8* d, size_t n) { be((u32)n); size_t s = o.size(); o.insert(o.end(), t, t + 4); o.insert(o.end(), d, d + n); u32 c = ~0u; for (size_t i = s; i < o.size(); i++) c = crcT[(c ^ o[i]) & 255] ^ (c >> 8); be(~c); };
    u8 hd[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, (u8)bits, (u8)(ch == 1 ? 0 : ch == 3 ? 2 : 6), 0, 0, 0 };
    chunk("IHDR", hd, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", hd, 0);
    return o;
}
static bool writePng(const std::string& path, int w, int h, int ch, int bits, const u8* data) { const std::vector<u8> o = pngOf(w, h, ch, bits, data); return writeFile(path, o.data(), o.size()); }
static inline u32 packRGBA(float r, float g, float b, float a) { return (u32)(sat(r) * 255 + .5f) | (u32)(sat(g) * 255 + .5f) << 8 | (u32)(sat(b) * 255 + .5f) << 16 | (u32)(sat(a) * 255 + .5f) << 24; }
