#pragma once
// The ground. Every property of it is a 1-bit-per-pixel mask, 64 pixels to a machine word, and everything that touches
// it (digging, explosions, collision, drawing) works on whole words: a crater is a handful of AND-NOTs per row and
// popcount says how much earth came out.
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
#ifdef _MSC_VER
#include <intrin.h>
static inline int popc(u64 v) { return (int)__popcnt64(v); }
static inline int ctz(u64 v) { unsigned long i; _BitScanForward64(&i, v); return (int)i; }
#else
static inline int popc(u64 v) { return __builtin_popcountll(v); }
static inline int ctz(u64 v) { return __builtin_ctzll(v); }
#endif

static const int WWMAX = 4096, WHMAX = 3840; static int WW = WWMAX, WH = 2560;   // the size depends on the map
static int RW = WWMAX / 64 + 2;   // a word more on either side of a row
static const size_t AREA = (size_t)WWMAX * WHMAX;
// server.h: nobody looks at this process. The big grids with the colors of every pixel stay untouched then, and what was never
// touched takes no memory. Only the shape of the ground counts, and that has to come out exactly as with pictures
static bool g_headless = false;
// The map has no left and right end. Positions of things are never wrapped, they just go on and on; only a look at the
// ground wraps, here. That way nothing that moves, the camera and the background included, ever jumps
static inline int wrapX(int x) { if ((unsigned)x < (unsigned)WW) return x; x %= WW; return x < 0 ? x + WW : x; }
static inline int gapX(int a, int b) { int d = a > b ? a - b : b - a; d %= WW; return d > WW / 2 ? WW - d : d; }

// rows of pixels, or of words of 64, as long as the map is wide right now
template <class T, size_t N> struct Grid { T p[N]; T* operator[](int y) { return p + (size_t)y * WW; } const T* operator[](int y) const { return p + (size_t)y * WW; } };
struct Mask {
    struct Rows { u64 p[(size_t)WHMAX * (WWMAX / 64 + 2)]; u64* operator[](int y) { return p + (size_t)y * RW; } const u64* operator[](int y) const { return p + (size_t)y * RW; } } r;
    void clear() { memset(r.p, 0, sizeof r.p); }
    bool get(int x, int y) const { x = wrapX(x); return (unsigned)y < (unsigned)WH && (r[y][(x >> 6) + 1] >> (x & 63) & 1); }
    void set(int x, int y) { x = wrapX(x); if ((unsigned)y < (unsigned)WH) r[y][(x >> 6) + 1] |= 1ull << (x & 63); }
    // the 64 pixels starting at any x
    u64 get64(int x, int y) const { if ((unsigned)y >= (unsigned)WH) return 0; x = wrapX(x); int w = (x >> 6) + 1, s = x & 63; return s ? (r[y][w] >> s) | (r[y][w * 64 >= WW ? 1 : w + 1] << (64 - s)) : r[y][w]; }
    int countBox(int x, int y, int w, int h) const {   // w up to 64
        u64 m = w >= 64 ? ~0ull : (1ull << w) - 1; int n = 0;
        for (int j = 0; j < h; j++) n += popc(get64(x, y + j) & m);
        return n;
    }
};

static Mask g_solid;   // there is something here
static Mask g_back;    // was ground when the map was made: tunnels show an earth wall behind them, not sky
static Mask g_burn;    // scorched
static Mask g_art;     // what is drawn into the soil, and stays when the soil is exchanged for another
static Grid<u32, AREA> g_col, g_colBack;

// Calls f(word index, mask) for the words covering pixels x0..x1 of a row. Around the back of the map: two pieces
template <class F> static inline void spanWords(int x0, int x1, F f) {
    if (x0 > x1) return; int n = x1 - x0; if (n >= WW) n = WW - 1;
    x0 = wrapX(x0); x1 = x0 + n; if (x1 >= WW) { spanWords(0, x1 - WW, f); x1 = WW - 1; }
    int a = (x0 >> 6) + 1, b = (x1 >> 6) + 1; u64 ma = ~0ull << (x0 & 63), mb = ~0ull >> (63 - (x1 & 63));
    if (a == b) { f(a, ma & mb); return; }
    f(a, ma);
    for (int w = a + 1; w < b; w++) f(w, ~0ull);
    f(b, mb);
}

// Convex shapes become one span per row: f(y, x0, x1)
template <class F> static void discRows(float cx, float cy, float r, F f) {
    int y0 = tmax(0, (int)ceilf(cy - r)), y1 = tmin(WH - 1, (int)floorf(cy + r));
    for (int y = y0; y <= y1; y++) { float d = y - cy, h = sqrtf(tmax(0.f, r * r - d * d)); f(y, (int)ceilf(cx - h), (int)floorf(cx + h)); }
}
// a disc dragged from a to b
template <class F> static void capsuleRows(float ax, float ay, float bx, float by, float r, F f) {
    float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.01f) { discRows(ax, ay, r, f); return; }
    float nx = -dy / l * r, ny = dx / l * r;
    float qx[5] = { ax + nx, bx + nx, bx - nx, ax - nx, ax + nx }, qy[5] = { ay + ny, by + ny, by - ny, ay - ny, ay + ny };
    int y0 = tmax(0, (int)ceilf(tmin(ay, by) - r)), y1 = tmin(WH - 1, (int)floorf(tmax(ay, by) + r));
    for (int y = y0; y <= y1; y++) {
        float lo = 1e9f, hi = -1e9f;
        for (int e = 0; e < 2; e++) { float d = y - (e ? by : ay), h2 = r * r - d * d; if (h2 < 0) continue; float h = sqrtf(h2), c = e ? bx : ax; lo = tmin(lo, c - h); hi = tmax(hi, c + h); }
        for (int e = 0; e < 4; e++) {
            float ya = qy[e], yb = qy[e + 1]; if ((ya > y) == (yb > y)) continue;
            float x = qx[e] + (qx[e + 1] - qx[e]) * (y - ya) / (yb - ya); lo = tmin(lo, x); hi = tmax(hi, x);
        }
        if (lo <= hi) f(y, (int)ceilf(lo), (int)floorf(hi));
    }
}

// Takes earth away, returns how many pixels came out.
static inline int carveSpan(int y, int x0, int x1) {
    int n = 0; u64* s = g_solid.r[y];
    spanWords(x0, x1, [&](int w, u64 m) { u64 out = s[w] & m; s[w] ^= out; n += popc(out); });
    return n;
}
static int carveDisc(float x, float y, float r) { int n = 0; discRows(x, y, r, [&](int j, int a, int b) { n += carveSpan(j, a, b); }); return n; }
static int carveCapsule(float ax, float ay, float bx, float by, float r) { int n = 0; capsuleRows(ax, ay, bx, by, r, [&](int j, int a, int b) { n += carveSpan(j, a, b); }); return n; }
static void burnDisc(float x, float y, float r) { if (g_headless) return; discRows(x, y, r, [&](int j, int a, int b) { u64* p = g_burn.r[j]; spanWords(a, b, [&](int w, u64 m) { p[w] |= m; }); }); }

// ---- what a pixel belongs to: one of the ten soils (L_DEEP + its number), something that stands on the ground or lies in it, or grass ----
static const int L_DEEP = 10, L_PLANT = 22, L_GRASS = 23;
static Grid<u8, AREA> g_lay;
static int g_isleSoil = 0, g_isleSky = 0;   // the whole map is made of one soil, and has one of the skies
// Turns the shades of the finished world picture into colors, each with the palette of the soil
static void paintWorld() { for (u32& c : FB) c = toPal(c, g_isleSoil); }
// ...and whatever was drawn on top of it since: the HUD, menus and the cursor
static void paintRest(int zone = 0) { for (u32& c : FB) c = toPal(c, zone); }

// ---- the body as a 13x13 bitmap: collision is 13 shifted ANDs ----
static const int BODY_R = 6;
static const u8 BODY_HALF[13] = { 2, 4, 5, 5, 6, 6, 6, 6, 6, 5, 5, 4, 3 };
static inline u64 bodyRow(int j) { int h = BODY_HALF[j]; return ((1ull << (2 * h + 1)) - 1) << (BODY_R - h); }
static bool bodyHit(int x, int y) { for (int j = 12; j >= 0; j--) if (g_solid.get64(x - BODY_R, y - BODY_R + j) & bodyRow(j)) return true; return false; }
static bool boxHit(int x, int y, int hw, int hh) { u64 m = (1ull << (2 * hw + 1)) - 1; for (int j = -hh; j <= hh; j++) if (g_solid.get64(x - hw, y + j) & m) return true; return false; }

// which way is out of the ground here: compares how full the four sides are
static void groundNormal(int x, int y, float& nx, float& ny) {
    nx = (float)(g_solid.countBox(x - 5, y - 5, 5, 11) - g_solid.countBox(x + 1, y - 5, 5, 11));
    ny = (float)(g_solid.countBox(x - 5, y - 5, 11, 5) - g_solid.countBox(x - 5, y + 1, 11, 5));
    float l = sqrtf(nx * nx + ny * ny); if (l < 0.5f) { nx = 0; ny = -1; return; }
    nx /= l; ny /= l;
}
// first solid pixel along a line; returns the distance, or -1
static float rayGround(float x, float y, float dx, float dy, float len) {
    for (float t = 0; t <= len; t += 0.5f) if (g_solid.get((int)floorf(x + dx * t), (int)floorf(y + dy * t))) return t;
    return -1;
}

// ---- making a map ----
static float vnoise(float x, float y, uint32_t seed) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    int s = (int)(seed * 7919u & 0xFFFFF);
    auto h = [&](int a, int b) { return (hash2(a + s, b - s) & 0xFFFF) / 65535.0f; };
    return lerpf(lerpf(h(ix, iy), h(ix + 1, iy), fx), lerpf(h(ix, iy + 1), h(ix + 1, iy + 1), fx), fy);
}
static float fbm(float x, float y, uint32_t s) { return vnoise(x, y, s) * 0.57f + vnoise(x * 2.03f, y * 2.03f, s + 1) * 0.29f + vnoise(x * 4.1f, y * 4.1f, s + 2) * 0.14f; }

static int g_surf[WWMAX];
#include "canvas.h"
#include "relics.h"
#include "bones.h"
#include "dirt.h"
#include "level.h"
#include "isles.h"
