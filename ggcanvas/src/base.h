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

// Pictures are written strip by strip, top to bottom, so that even the largest canvas needs memory for one strip only.
struct PngOut {
    FILE* f; int w, h, y = 0; u32 a = 1, b = 0; std::vector<u8> above; // above: the last row of the strip before
    static u32 crc(const u8* d, size_t n, u32 c) { struct Table { u32 t[256]; Table() { for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; } } }; static const Table T; c = ~c; for (size_t i = 0; i < n; i++) c = T.t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; }
    void be(u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); }
    void chunk(const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc((const u8*)ty, 4, 0); c = crc(d, n, c); be(c); }
    PngOut(FILE* f_, int w_, int h_) : f(f_), w(w_), h(h_) {
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", ih, 13); }
    void rows(const u8* rgb, int n) {
    // every row is stored as differences from its neighbours, in whichever of three ways leaves the smallest numbers
    const int S = w * 3; std::vector<u8> raw((size_t)n * (S + 1)); parFor(n, [&](int r) {
        const u8* q = rgb + (size_t)r * S, *up = r ? q - S : y ? above.data() : 0; std::vector<u8> t(S); long long best = -1; u8* out = &raw[(size_t)r * (S + 1)];
        for (int f : { 1, 2, 4 }) {
            long long sum = 0; for (int x = 0; x < S; x++) { int l = x >= 3 ? q[x - 3] : 0, u = up ? up[x] : 0, c = up && x >= 3 ? up[x - 3] : 0, g = f == 1 ? l : u; if (f == 4) { int pl = abs(u - c), pu = abs(l - c), pc = abs(l + u - 2 * c); g = pl <= pu && pl <= pc ? l : pu <= pc ? u : c; } t[x] = (u8)(q[x] - g); sum += abs((int8_t)t[x]); }
            if (best < 0 || sum < best) { best = sum; out[0] = (u8)f; memcpy(out + 1, t.data(), S); } } });
    for (size_t i = 0; i < raw.size();) { size_t e = tmin(raw.size(), i + 5000); for (; i < e; i++) { a += raw[i]; b += a; } a %= 65521; b %= 65521; }
    const bool first = y == 0, last = y + n >= h; const size_t CH = 1 << 20; std::vector<std::vector<u8>> zs((raw.size() + CH - 1) / CH); parFor((int)zs.size(), [&](int k) { Deflate df; size_t o = k * CH; zs[k] = df.run(&raw[o], tmin(CH, raw.size() - o), last && k + 1 == (int)zs.size()); });
    std::vector<u8> z; if (first) z = { 0x78, 0x01 }; for (auto& q : zs) z.insert(z.end(), q.begin(), q.end());
    if (last) { u32 ad = (b << 16) | a; for (int i = 3; i >= 0; i--) z.push_back((u8)(ad >> (i * 8))); }
    chunk("IDAT", z.data(), z.size()); if (last) chunk("IEND", 0, 0); above.assign(rgb + (size_t)(n - 1) * S, rgb + (size_t)n * S); y += n;
    }
};

// Baseline JPEG with full color resolution: thin strokes of strong color would smear otherwise. Every row of blocks starts afresh
// after a restart marker, so rows can be packed on several cores.
// Every strip but the last has to be a multiple of 8 rows high.
struct JpgOut {
    FILE* f; int w, h, y = 0, Q[2][64]; u16 code[4][256] = {}; u8 clen[4][256] = {}; float cs[8][8];
    static const u8* zigzag() { static const u8 ZZ[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 }; return ZZ; }
    JpgOut(FILE* f_, int w_, int h_, int quality = 95) : f(f_), w(w_), h(h_) {
    const u8* ZZ = zigzag();
    // how coarsely each frequency is stored, for brightness and for color, in rows
    static const u8 QT[2][64] = { { 16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99 },
        { 17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99 } };
    const int sc = quality < 50 ? 5000 / tmax(quality, 1) : 200 - 2 * tmin(quality, 100); for (int c = 0; c < 2; c++) for (int i = 0; i < 64; i++) Q[c][i] = clampv((QT[c][i] * sc + 50) / 100, 1, 255);
    // the Huffman tables of the standard: how many codes of each length, and the symbols in order. Symbols missing from the long
    // lists follow in rising order.
    static const u8 NUM[4][16] = { { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 }, { 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d }, { 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77 } };
    std::vector<u8> sym[4]; for (int i = 0; i < 12; i++) { sym[0].push_back((u8)i); sym[1].push_back((u8)i); }
    sym[2] = { 0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82 };
    sym[3] = { 0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15, 0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1 };
    for (int t = 2; t < 4; t++) for (int r = 0; r < 16; r++) for (int s = 1; s <= 10; s++) { const u8 v = (u8)(r << 4 | s); if (std::find(sym[t].begin(), sym[t].end(), v) == sym[t].end()) sym[t].push_back(v); }
    for (int t = 0; t < 4; t++) { u32 c = 0; size_t k = 0; for (int l = 0; l < 16; l++, c <<= 1) for (int i = 0; i < NUM[t][l]; i++) { code[t][sym[t][k]] = (u16)c++; clen[t][sym[t][k++]] = (u8)(l + 1); } }
    for (int u = 0; u < 8; u++) for (int x = 0; x < 8; x++) cs[u][x] = (u ? .5f : .35355339f) * cosf((2 * x + 1) * u * 3.14159265f / 16);
    const int bw = (w + 7) / 8; std::vector<u8> H = { 0xff, 0xd8, 0xff, 0xe0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0 }; auto add = [&](std::initializer_list<int> v) { for (int x : v) H.push_back((u8)x); };
    for (int t = 0; t < 2; t++) { add({ 0xff, 0xdb, 0, 67, t }); for (int i = 0; i < 64; i++) H.push_back((u8)Q[t][ZZ[i]]); } add({ 0xff, 0xc0, 0, 17, 8, h >> 8, h, w >> 8, w, 3, 1, 0x11, 0, 2, 0x11, 1, 3, 0x11, 1 });
    for (int t = 0; t < 4; t++) { const int n = 19 + (int)sym[t].size(); add({ 0xff, 0xc4, n >> 8, n, (t >> 1) << 4 | (t & 1) }); H.insert(H.end(), NUM[t], NUM[t] + 16); H.insert(H.end(), sym[t].begin(), sym[t].end()); } add({ 0xff, 0xdd, 0, 4, bw >> 8, bw, 0xff, 0xda, 0, 12, 3, 1, 0, 2, 0x11, 3, 0x11, 0, 63, 0 });
    fwrite(H.data(), 1, H.size(), f);
    }
    void rows(const u8* rgb, int n) {
    const u8* ZZ = zigzag(); const int bw = (w + 7) / 8, bh = (n + 7) / 8; std::vector<std::vector<u8>> out(bh); parFor(bh, [&](int by) {
        std::vector<u8>& o = out[by]; u64 acc = 0; int nb = 0, dc[3] = {}; auto put = [&](u32 v, int n) { acc = acc << n | v; nb += n; while (nb >= 8) { const u8 b = (u8)(acc >> (nb - 8)); o.push_back(b); if (b == 255) o.push_back(0); nb -= 8; } };
        auto number = [&](int t, int run, int v) { int a = abs(v), n = 0; while (a >> n) n++; const int s = run << 4 | n; put(code[t][s], clen[t][s]); if (n) put((u32)(v < 0 ? v + (1 << n) - 1 : v), n); };
        for (int bx = 0; bx < bw; bx++) {
            float px[3][64]; for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { const u8* p = rgb + ((size_t)tmin(by * 8 + y, n - 1) * w + tmin(bx * 8 + x, w - 1)) * 3; const float r = p[0], g = p[1], b = p[2]; const int i = y * 8 + x; px[0][i] = .299f * r + .587f * g + .114f * b - 128; px[1][i] = -.168736f * r - .331264f * g + .5f * b; px[2][i] = .5f * r - .418688f * g - .081312f * b; }
            for (int c = 0; c < 3; c++) {
                const int q = c > 0; float t[64]; int z[64]; for (int y = 0; y < 8; y++) for (int u = 0; u < 8; u++) { float s = 0; for (int x = 0; x < 8; x++) s += cs[u][x] * px[c][y * 8 + x]; t[y * 8 + u] = s; }
                for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) { float s = 0; for (int y = 0; y < 8; y++) s += cs[v][y] * t[y * 8 + u]; z[v * 8 + u] = clampv((int)lroundf(s / Q[q][v * 8 + u]), -1023, 1023); }
                number(q, 0, z[0] - dc[c]); dc[c] = z[0]; int run = 0; for (int i = 1; i < 64; i++) { const int v = z[ZZ[i]]; if (!v) { run++; continue; } for (; run > 15; run -= 16) put(code[2 + q][0xf0], clen[2 + q][0xf0]); number(2 + q, run, v); run = 0; } if (run) put(code[2 + q][0], clen[2 + q][0]);
            }
        }
        if (nb) put((1u << (8 - nb)) - 1, 8 - nb); });
    for (int i = 0; i < bh; i++) { fwrite(out[i].data(), 1, out[i].size(), f); const u8 m[2] = { 0xff, (u8)(y + n >= h && i + 1 == bh ? 0xd9 : 0xd0 + ((y / 8 + i) & 7)) }; fwrite(m, 1, 2, f); } y += n;
    }
};
static bool hasExt(const char* path, const char* e) { const size_t n = strlen(path), m = strlen(e); return n > m && !_stricmp(path + n - m, e); }
static bool isJpg(const char* path) { return hasExt(path, ".jpg") || hasExt(path, ".jpeg"); }
// JPEG or PNG, whichever the name asks for. Until it is complete it has another name, so a picture that was there before survives if
// something goes wrong halfway.
struct PicOut {
    std::string path, tmp; FILE* f = 0; PngOut* png = 0; JpgOut* jpg = 0;
    PicOut(const char* p, int w, int h) : path(p), tmp(path + ".tmp") { if (w < 1 || h < 1 || (isJpg(p) && (w > 65535 || h > 65535)) || !(f = fopen(tmp.c_str(), "wb"))) return; if (isJpg(p)) jpg = new JpgOut(f, w, h); else png = new PngOut(f, w, h); }
    ~PicOut() { if (f) { fclose(f); DeleteFileA(tmp.c_str()); } delete png; delete jpg; } PicOut(const PicOut&) = delete; PicOut& operator=(const PicOut&) = delete;
    bool rows(const u8* rgb, int n) { if (!f) return false; if (png) png->rows(rgb, n); else jpg->rows(rgb, n); return !ferror(f); }
    bool done() { if (!f) return false; const bool all = png ? png->y == png->h : jpg->y == jpg->h; bool ok = all && !ferror(f); ok = fclose(f) == 0 && ok; f = 0; if (ok) ok = MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileA(tmp.c_str()); return ok; }
};
static bool writePic(const char* path, const u8* rgb, int w, int h) { PicOut o(path, w, h); for (int y = 0; y < h; y += 512) if (!o.rows(rgb + (size_t)y * w * 3, tmin(512, h - y))) return false; return o.done(); }
static bool writePng(const char* path, const u8* rgb, int w, int h) { return writePic(path, rgb, w, h); }

// Byte-oriented LZ:[literal count][literals][match length][distance], counts as 7-bit varints. A match length of 0 ends it.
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
