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
#include <atomic>
#include <thread>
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

// Lengths on the surface are kept in units of 0.2 mm everywhere in the program. Only the graphics card sees cells: g_Z to a unit.
// 2 is the normal grid (0.1 mm cells), 0.4 the coarsest (0.5 mm), 20 the finest (0.01 mm).
// The painting is laid out in square blocks, 24 x 18 for the canvas and 8 x 10 for the palette. A block of the normal sheet is 64
// units (12.8 mm) wide; larger sheets have larger blocks. g_B is its size in cells. Blocks of the palette have a size of their own.
static float g_Z = 2; static int g_B = 128;
// Where things are in the image, in cells: P is the size of a palette block, px and py the palette's corner, w and h the whole image
struct Lay { float z; int B, P, px, py, w, h; }; static Lay g_L = {};
static int g_stride() { return 1 << tmax(0, (int)floorf(log2f(g_Z) + .5f)); } // cells that flow pairs up over about one unit

struct HalfTable { std::vector<float> f; HalfTable() : f(65536) { for (u32 h = 0; h < 65536; h++) { u32 e = h >> 10 & 31, m = h & 1023; float v = e == 0 ? ldexpf((float)m, -24) : e == 31 ? 65504.0f : ldexpf((float)(m | 1024), (int)e - 25); f[h] = h & 0x8000 ? -v : v; } } };
static float halfToFloat(u16 h) { static const HalfTable t; return t.f[h]; }
static u16 floatToHalf(float v) { // for amounts: never negative
    if (!(v > 0)) return 0; if (v >= 65504) return 0x7bff; u32 b; memcpy(&b, &v, 4); int e = (int)(b >> 23) - 112; if (e <= 0) return (u16)(v * 16777216.0f + .5f); u32 r = ((u32)e << 23 | (b & 0x7fffff)) + 0x1000; return (u16)tmin(r >> 13, 0x7bffu);
}
// Runs f(0) .. f(n - 1) on several processor cores
template <class F> static void parFor(int n, F f) {
    // An error inside a helper thread would end the program on the spot, so running out of memory there is passed on to the caller.
    std::atomic<int> next(0); std::atomic<bool> full(false); auto work = [&]() { try { for (int i; !full && (i = next++) < n;) f(i); } catch (const std::exception&) { full = true; } }; int k = clampv((int)std::thread::hardware_concurrency() - 1, 1, tmin(8, tmax(1, n))); std::vector<std::thread> t; try { for (int i = 1; i < k; i++) t.emplace_back(work); } catch (const std::exception&) {} work(); for (auto& x : t) x.join(); if (full) throw std::bad_alloc();
}

// Deflate, as PNG wants it: matches in a 32 KB window, then Huffman codes made to measure for each block.
struct Deflate {
    std::vector<u8> o; u64 acc = 0; int nb = 0;
    void bits(u32 v, int n) { acc |= (u64)v << nb; nb += n; while (nb >= 8) { o.push_back((u8)acc); acc >>= 8; nb -= 8; } }
    // Code lengths no longer than lim; if a rare symbol would get a longer one, the counts are flattened and tried again
    static std::vector<u8> lengths(std::vector<u32> f, int lim) {
        const int n = (int)f.size(); std::vector<u8> L(n, 0); int used = 0; for (u32 x : f) used += x > 0; for (int i = 0; used < 2 && i < n; i++) if (!f[i]) { f[i] = 1; used++; }
        for (;;) {
            struct Node { u64 w; int i; }; auto more = [](const Node& a, const Node& b) { return a.w > b.w || (a.w == b.w && a.i > b.i); }; std::vector<Node> q; std::vector<int> up(n * 2, -1); for (int i = 0; i < n; i++) if (f[i]) q.push_back({ f[i], i }); std::make_heap(q.begin(), q.end(), more); int id = n;
            while (q.size() > 1) { std::pop_heap(q.begin(), q.end(), more); Node a = q.back(); q.pop_back(); std::pop_heap(q.begin(), q.end(), more); Node b = q.back(); q.pop_back(); up[a.i] = up[b.i] = id; q.push_back({ a.w + b.w, id++ }); std::push_heap(q.begin(), q.end(), more); }
            int top = 0; for (int i = 0; i < n; i++) if (f[i]) { int d = 0; for (int k = i; up[k] >= 0; k = up[k]) d++; L[i] = (u8)tmin(d, 255); top = tmax(top, d); } if (top <= lim) return L; for (auto& x : f) if (x) x = (x + 3) / 4;
        }
    }
    static std::vector<u16> codes(const std::vector<u8>& L) { int c[17] = {}; for (u8 l : L) c[l]++; c[0] = 0; u32 nx[17] = {}, k = 0; for (int i = 1; i < 17; i++) nx[i] = k = (k + c[i - 1]) << 1; std::vector<u16> r(L.size(), 0); for (size_t i = 0; i < L.size(); i++) if (L[i]) { u32 v = nx[L[i]]++, w = 0; for (int b = 0; b < L[i]; b++) w |= (v >> b & 1) << (L[i] - 1 - b); r[i] = (u16)w; } return r; }
    static int lenSym(int l, int& eb, int& ev) { if (l == 258) { eb = ev = 0; return 285; } l -= 3; if (l < 8) { eb = ev = 0; return 257 + l; } eb = 0; while ((l >> eb) >= 8) eb++; ev = l & ((1 << eb) - 1); return 257 + eb * 4 + (l >> eb); }
    static int distSym(int d, int& eb, int& ev) { d--; if (d < 4) { eb = ev = 0; return d; } eb = 0; while ((d >> eb) >= 4) eb++; ev = d & ((1 << eb) - 1); return eb * 2 + (d >> eb); }
    void block(const std::vector<u32>& T, bool last) {
        std::vector<u32> fl(286, 0), fd(30, 0); int eb, ev; fl[256] = 1; for (u32 t : T) if (t & 0x80000000u) { fl[lenSym(t >> 16 & 511, eb, ev)]++; fd[distSym((t & 0xffff) + 1, eb, ev)]++; } else fl[t]++;
        std::vector<u8> L = lengths(fl, 15), D = lengths(fd, 15), all = L; all.insert(all.end(), D.begin(), D.end()); std::vector<u16> cl = codes(L), cd = codes(D); std::vector<u32> fc(19, 0); for (u8 l : all) fc[l]++; std::vector<u8> C = lengths(fc, 7); std::vector<u16> cc = codes(C);
        static const u8 ord[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 }; bits(last, 1); bits(2, 2); bits(286 - 257, 5); bits(30 - 1, 5); bits(15, 4); for (u8 k : ord) bits(C[k], 3); for (u8 l : all) bits(cc[l], C[l]);
        for (u32 t : T) if (t & 0x80000000u) { int s = lenSym(t >> 16 & 511, eb, ev); bits(cl[s], L[s]); bits(ev, eb); s = distSym((t & 0xffff) + 1, eb, ev); bits(cd[s], D[s]); bits(ev, eb); } else bits(cl[t], L[t]); bits(cl[256], L[256]);
    }
    // One stretch of the data. All but the last end in an empty stored block, which fills up the byte, so stretches can be packed
    // on several cores and simply put one after the other.
    std::vector<u8>& run(const u8* d, size_t n, bool last) {
        std::vector<int> head(1 << 15, -40000); std::vector<u32> T; size_t i = 0;
        while (i < n) {
            size_t m = 0; int c = 0; if (i + 4 <= n) { u32 k; memcpy(&k, &d[i], 4); u32 h = (k * 2654435761u) >> 17; c = head[h]; head[h] = (int)i; if ((long long)i - c <= 32768) while (m < 258 && i + m < n && d[c + m] == d[i + m]) m++; }
            if (m >= 4) { T.push_back(0x80000000u | (u32)m << 16 | (u32)(i - c - 1)); i += m; } else T.push_back(d[i++]); if (T.size() >= 120000 && i < n) { block(T, false); T.clear(); }
        }
        block(T, last); if (!last) bits(0, 3); if (nb) bits(0, 8 - nb); if (!last) for (u8 b : { 0, 0, 255, 255 }) o.push_back(b); return o;
    }
};

static bool writePng(const char* path, const u8* rgb, int w, int h) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    auto crc = [&](const u8* d, size_t n, u32 c) { c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; };
    // every row is stored as differences from its neighbours, in whichever of three ways leaves the smallest numbers
    const int S = w * 3; std::vector<u8> raw((size_t)h * (S + 1)); parFor(h, [&](int y) {
        const u8* q = rgb + (size_t)y * S, *up = y ? q - S : 0; std::vector<u8> t(S); long long best = -1; u8* out = &raw[(size_t)y * (S + 1)];
        for (int f : { 1, 2, 4 }) {
            long long sum = 0; for (int x = 0; x < S; x++) { int l = x >= 3 ? q[x - 3] : 0, u = up ? up[x] : 0, c = up && x >= 3 ? up[x - 3] : 0, g = f == 1 ? l : u; if (f == 4) { int pl = abs(u - c), pu = abs(l - c), pc = abs(l + u - 2 * c); g = pl <= pu && pl <= pc ? l : pu <= pc ? u : c; } t[x] = (u8)(q[x] - g); sum += abs((int8_t)t[x]); }
            if (best < 0 || sum < best) { best = sum; out[0] = (u8)f; memcpy(out + 1, t.data(), S); } } });
    u32 a = 1, b = 0; for (size_t i = 0; i < raw.size();) { size_t e = tmin(raw.size(), i + 5000); for (; i < e; i++) { a += raw[i]; b += a; } a %= 65521; b %= 65521; }
    const size_t CH = 1 << 20; std::vector<std::vector<u8>> zs((raw.size() + CH - 1) / CH); parFor((int)zs.size(), [&](int k) { Deflate df; size_t o = k * CH; zs[k] = df.run(&raw[o], tmin(CH, raw.size() - o), k + 1 == (int)zs.size()); });
    std::vector<u8> z = { 0x78, 0x01 }; for (auto& q : zs) z.insert(z.end(), q.begin(), q.end());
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
        if (!var(m)) return false; if (!m) return i == n; if (!var(q) || m > n - i || !q || q > i) return false; if (q == 1) { memset(d + i, d[i - 1], m); i += m; } else if (q >= m) { memcpy(d + i, d + i - q, m); i += m; } else for (u32 k = 0; k < m; k++, i++) d[i] = d[i - q];
    }
}
