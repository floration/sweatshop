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

static const int WW0 = 1920, WHMAX = 8192, WWMAX = 4096; static int WW = WW0, WH = 1536;   // the size depends on the theme and the mode
static int RW = WW0 / 64 + 2;   // one always-empty word on either side, so unaligned reads never need a check
static const size_t AREA = (size_t)WW0 * WHMAX;   // room for this many pixels, however wide the rows are
static bool g_isles = false;    // the archipelago mode: isles.h and isleplay.h
// server.h: nobody looks at this process. The big grids with the colors of every pixel stay untouched then, and what was never
// touched takes no memory. Only the shape of the ground counts, and that has to come out exactly as with pictures
static bool g_headless = false;
// The archipelago has no left and right end. Positions of things are never wrapped, they just go on and on; only a look at the
// ground wraps, here. That way nothing that moves, the camera and the background included, ever jumps
static inline int wrapX(int x) { if (!g_isles || (unsigned)x < (unsigned)WW) return x; x %= WW; return x < 0 ? x + WW : x; }
static inline int onMap(int x) { return g_isles ? wrapX(x) : x < 0 ? 0 : x >= WW ? WW - 1 : x; }
static inline int gapX(int a, int b) { int d = a > b ? a - b : b - a; if (!g_isles) return d; d %= WW; return d > WW / 2 ? WW - d : d; }

// rows of pixels, or of words of 64, as long as the map is wide right now
template <class T, size_t N> struct Grid { T p[N]; T* operator[](int y) { return p + (size_t)y * WW; } const T* operator[](int y) const { return p + (size_t)y * WW; } };
struct Mask {
    struct Rows { u64 p[(size_t)WHMAX * (WW0 / 64 + 2)]; u64* operator[](int y) { return p + (size_t)y * RW; } const u64* operator[](int y) const { return p + (size_t)y * RW; } } r;
    void clear() { memset(r.p, 0, sizeof r.p); }
    bool get(int x, int y) const { x = wrapX(x); return (unsigned)x < (unsigned)WW && (unsigned)y < (unsigned)WH && (r[y][(x >> 6) + 1] >> (x & 63) & 1); }
    void set(int x, int y) { x = wrapX(x); if ((unsigned)x < (unsigned)WW && (unsigned)y < (unsigned)WH) r[y][(x >> 6) + 1] |= 1ull << (x & 63); }
    // the 64 pixels starting at any x
    u64 get64(int x, int y) const {
        if (g_isles) { if ((unsigned)y >= (unsigned)WH) return 0; x = wrapX(x); int w = (x >> 6) + 1, s = x & 63; return s ? (r[y][w] >> s) | (r[y][w * 64 >= WW ? 1 : w + 1] << (64 - s)) : r[y][w]; }
        if ((unsigned)y >= (unsigned)WH || x <= -64 || x >= WW) return 0;
        int w = (x >> 6) + 1, s = x & 63;
        return s ? (r[y][w] >> s) | (r[y][w + 1] << (64 - s)) : r[y][w];
    }
    int countBox(int x, int y, int w, int h) const {   // w up to 64
        u64 m = w >= 64 ? ~0ull : (1ull << w) - 1; int n = 0;
        for (int j = 0; j < h; j++) n += popc(get64(x, y + j) & m);
        return n;
    }
};

static Mask g_solid;   // there is something here
static Mask g_hard;    // ...and it is rock, which nothing removes
static Mask g_back;    // was ground when the map was made: tunnels show an earth wall behind them, not sky
static Mask g_burn;    // scorched
static Mask g_fog;     // cave nobody has broken into yet
static Mask g_dark;    // soil the mole has not been near yet
static Mask g_hide;    // fogged cave the mole hasn't felt yet: looks just like the dark soil around it
static bool g_seeAll;  // the title screen shows the hill without the soil fog
static Mask g_occ;    // scratch: where everybody stands, so packed dirt never buries anyone
static Grid<u32, AREA> g_col, g_colBack;
static uint32_t g_mapSeed = 1;

// Calls f(word index, mask) for the words covering pixels x0..x1 of a row.
template <class F> static inline void spanWords(int x0, int x1, F f) {
    if (g_isles) {   // around the back: two pieces
        if (x0 > x1) return; int n = x1 - x0; if (n >= WW) n = WW - 1;
        x0 = wrapX(x0); x1 = x0 + n; if (x1 >= WW) { spanWords(0, x1 - WW, f); x1 = WW - 1; }
    }
    if (x0 < 0) x0 = 0;
    if (x1 >= WW) x1 = WW - 1;
    if (x0 > x1) return;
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
    int n = 0; u64* s = g_solid.r[y]; const u64* h = g_hard.r[y];
    spanWords(x0, x1, [&](int w, u64 m) { u64 out = s[w] & m & ~h[w]; s[w] ^= out; n += popc(out); });
    return n;
}
static int carveDisc(float x, float y, float r) { int n = 0; discRows(x, y, r, [&](int j, int a, int b) { n += carveSpan(j, a, b); }); return n; }
static int carveCapsule(float ax, float ay, float bx, float by, float r) { int n = 0; capsuleRows(ax, ay, bx, by, r, [&](int j, int a, int b) { n += carveSpan(j, a, b); }); return n; }
static void burnDisc(float x, float y, float r) { if (g_headless) return; discRows(x, y, r, [&](int j, int a, int b) { u64* p = g_burn.r[j]; const u64* h = g_hard.r[j]; spanWords(a, b, [&](int w, u64 m) { p[w] |= m & ~h[w]; }); }); }   // rock shows no damage

// The soil fog is a line screen, not dots: this orders pixels (0..63) so that slanted lines fill in one after another.
static inline int grain(int x, int y) { static const int REV[8] = { 0, 4, 2, 6, 1, 5, 3, 7 }; return REV[(x + 2 * y) & 7] * 8 + (bayer8(x, y) >> 3); }
static const float SIGHT = 46, SOFT = 16;   // how far the mole feels through the soil, and how much of that is frayed edge

// ---- what the ground looks like: every layer is three flat colors and three dither patterns ----
// A pattern answers 0 (the layer's base color), 1 (its dark one) or 2 (its light one). They hang on world coordinates,
// so nothing swims when the picture scrolls.
enum { P_DASH, P_CRUMB, P_DIAG, P_CROSS, P_WAVE, P_HALF, P_BRICK, P_BAYER, P_SCALE, P_CHECK, P_CHEVRON, P_ZIGZAG, P_MAZE, P_SIERP, P_WEAVE, P_DIAMOND, P_DIFFUSE, P_SCAN, P_COLUMN, P_XOR, P_RINGS, P_PLUS, P_BRAID, P_STAR, PATTERNS };
struct Tile { int w, h; const char* s; };   // # dark, o light
static const Tile T_DASH = { 8, 6, "##......" "o......." "........" "....###." "....o..." "........" };
static const Tile T_CROSS = { 8, 8, "#...o..." ".#.....#" "..#...#." "...#.#.." "o...#..." "...#.#.." "..#...#." ".#.....#" };
static const Tile T_WAVE = { 16, 6, ".....######....." "...##oooooo##..." "###ooo....ooo###" "ooo..........ooo" "................" "................" };
static const Tile T_HALF = { 8, 8, ".##....." "###o...." "##oo...." ".oo....." ".....##." "....###o" "....##oo" ".....oo." };
static const Tile T_BRICK = { 16, 8, "################" "#oooooooooooooo." "#..............." "#..............." "################" "ooooooo.#ooooooo" "........#......." "........#......." };
static const Tile T_SCALE = { 8, 8, "#..oo..#" "#......#" ".#....#." "..####.." "o..##..o" "...##..." "..#..#.." "##....##" };
static const Tile T_PLUS = { 8, 8, "........" "..#....." ".###...." "..#....." "........" "......o." ".....ooo" "......o." };
static const Tile T_STAR = { 16, 16, "................" "...o............" "................" "...........#...." "...........#...." ".........##o##.." "...........#...." "...........#...." "................" "................" "...#............" "..#o#..........." "...#............" "................" ".............o.." "................" };
static u64 g_diffuse[WHMAX][WW0 / 64 + 2];   // smooth noise turned into dots by Floyd-Steinberg error diffusion
static inline int tileAt(const Tile& t, int x, int y) { char c = t.s[y % t.h * t.w + x % t.w]; return c == '#' ? 1 : c == 'o' ? 2 : 0; }
static int pattern(int p, int x, int y, float tone) {   // tone 0..1: for the patterns that show a gradient
    switch (p) {
    case P_DASH: return tileAt(T_DASH, x + (y / 6 & 1) * 2, y);
    case P_CRUMB: { u32 h = hash2(x >> 1, y >> 1) & 15; return h < 4 ? 1 : h == 4 ? 2 : 0; }
    case P_DIAG: { int v = (x + y) & 3; return v == 0 ? 1 : v == 1 && !(y & 4) ? 2 : 0; }
    case P_CROSS: return tileAt(T_CROSS, x, y);
    case P_WAVE: return tileAt(T_WAVE, x, y);
    case P_HALF: return tileAt(T_HALF, x, y);
    case P_BRICK: return tileAt(T_BRICK, x, y);
    case P_BAYER: { int b = bayer8(x, y); return b < (0.55f - tone) * 150 ? 1 : b < (tone - 0.45f) * 150 ? 2 : 0; }
    case P_SCALE: return tileAt(T_SCALE, x, y);
    case P_CHECK: return ((x >> 2) + (y >> 2)) & 1 ? ((x + y) & 1) : (x & 3) == 1 && (y & 3) == 1 ? 2 : 0;
    case P_CHEVRON: { int v = (x & 8 ? x + y : y - x + 4096) & 7; return v < 2 ? 1 : v == 2 ? 2 : 0; }
    case P_ZIGZAG: { int t = x & 7; if (t > 3) t = 7 - t; int v = (y + t) % 6; return v == 0 ? 1 : v == 1 ? 2 : 0; }
    case P_MAZE: { int u = x & 7, v = y & 7; if (hash2(x >> 3, y >> 3) & 1) u = 7 - u; return u == v || u == v + 1 ? 1 : u == v + 2 ? 2 : 0; }   // 10 PRINT
    case P_SIERP: return !(x & y & 31) ? 1 : !((x + 1) & y & 31) ? 2 : 0;
    case P_WEAVE: { int v = (((x >> 3) ^ (y >> 3)) & 1 ? x : y) & 3; return v == 0 ? 1 : v == 1 ? 2 : 0; }
    case P_DIAMOND: { int v = (abs((x & 15) - 8) + abs((y & 15) - 8)) & 7; return v < 2 ? 1 : v == 4 ? 2 : 0; }
    case P_DIFFUSE: return (int)(g_diffuse[y][(x >> 6) + 1] >> (x & 63) & 1);
    case P_SCAN: return (y & 3) == 0 ? 1 : (y & 3) == 2 && (x & 1) ? 2 : 0;
    case P_COLUMN: return (x & 3) == 0 ? 1 : (x & 3) == 1 && (y & 3) == 0 ? 2 : 0;
    case P_XOR: { int v = (x ^ y) & 15; return v < 4 ? 1 : v == 9 ? 2 : 0; }
    case P_RINGS: { int dx = (x & 31) - 16, dy = (y & 31) - 16, v = (dx * dx + dy * dy) >> 5 & 3; return v == 0 ? 1 : v == 2 && ((x + y) & 1) ? 2 : 0; }
    case P_PLUS: return tileAt(T_PLUS, x, y);
    case P_BRAID: { int t = x & 15; if (t > 7) t = 15 - t; int a = abs((y & 15) - t - 4), b = abs((y & 15) - 11 + t); return a < 2 ? 1 : b < 2 ? 2 : 0; }
    case P_STAR: return tileAt(T_STAR, x, y);
    }
    return 0;
}
struct Layer { int below; u32 col[3], back; u8 pat[3]; };   // below: how deep it reaches; pat: the main pattern, then the two kinds of pocket in it
static const int LAYERS = 8, L_PACKED = 8, L_ROCK = 9, L_DEEP = 10, L_PACKED_B = 20, L_ROCK_B = 21, L_PLANT = 22, L_GRASS = 23;
static const Layer LAYER[22] = {
    { 28,   { GRAPE, PLUM, PURPLE },  PLUM,  { P_DASH, P_CRUMB, P_BAYER } },
    { 120,  { PURPLE, GRAPE, ORCHID }, PLUM, { P_DIAG, P_CROSS, P_PLUS } },
    { 240,  { ORCHID, PURPLE, ROSE }, PLUM,  { P_WAVE, P_HALF, P_SCAN } },
    { 390,  { PEACH, ROSE, CREAM },   PLUM,  { P_BRICK, P_BAYER, P_COLUMN } },
    { 570,  { GREEN, SEA, MINT },     SLATE, { P_SCALE, P_CHECK, P_BRAID } },
    { 770,  { SEA, NAVY, TEAL },      SLATE, { P_CHEVRON, P_ZIGZAG, P_XOR } },
    { 1000, { NAVY, SLATE, INDIGO },  SLATE, { P_MAZE, P_SIERP, P_RINGS } },
    { 9999, { GRAPE, INK, ORCHID },   PLUM, { P_WEAVE, P_DIAMOND, P_STAR } },
    { 0,    { CREAM, PEACH, WHITE },  PLUM,  { P_BRICK, P_BRICK, P_BRICK } },      // packed by the mole
    { 0,    { BLUE, INDIGO, SKY },    SLATE, { P_DIFFUSE, P_DIFFUSE, P_DIFFUSE } },   // rock
#define FILTH { 0, { TK(2), TK(1), TK(4) }, TK(1), {} }
    // theme 1, its ten layers: only the shades of their edges and on the small map. What they look like is in dirt.h
    FILTH, FILTH, FILTH, FILTH, FILTH, FILTH, FILTH, FILTH, FILTH, FILTH,
    { 0, { TK(3), TK(1), TK(5) }, TK(1), {} },   // packed
    { 0, { TK(10), TK(9), TK(11) }, TK(1), {} },   // rock, in the accent colors
};
static Grid<u8, AREA> g_lay;  // which of these a pixel belongs to
static u32 packedB(int x, int y);
static u32 packedDirt(int x, int y) { int l = g_theme ? L_PACKED_B : L_PACKED; g_lay[y][x] = (u8)l; return g_theme ? packedB(x, y) : LAYER[l].col[pattern(P_BRICK, x, y, 0)]; }

// ---- theme 1: which of the ten layers a pixel is in. The seams wander a little and are dithered ----
static const int ZONE_TOP = 240, ZONE_H = 795; static short g_wob[WWMAX];
// (in the archipelago the whole map is made of one of them, and has one of the skies)
static int g_isleSoil = 0, g_isleSky = 0; static Mask g_art;   // g_art: what is drawn into the soil there, and stays when the soil is exchanged
static inline int zoneAt(int x, int y) { if (g_isles) return g_isleSoil; int v = y - ZONE_TOP + g_wob[x] + (bayer8(x, y) - 32) * 3 / 4; return v < 0 ? 0 : tmin(v / ZONE_H, ZONES - 1); }
static int zoneHere(float x, float y) { if (g_isles) return g_isleSoil; return tclamp(((int)y - ZONE_TOP + g_wob[tclamp((int)x, 0, WW - 1)]) / ZONE_H, 0, ZONES - 1); }
// Turns the shades of the finished world picture into colors, each pixel with the palette of the layer it lies in.
static void paintWorld(int camx, int camy) {
    for (int y = 0; y < H; y++) {
        int wy = y + camy, a = tclamp((wy - ZONE_TOP - 130) / ZONE_H, 0, ZONES - 1), b = tclamp((wy - ZONE_TOP + 130) / ZONE_H, 0, ZONES - 1); u32* p = &FB[y * W];
        if (g_isles) { for (int x = 0; x < W; x++) p[x] = toPal(p[x], g_isleSoil); }
        else if (a == b) for (int x = 0; x < W; x++) p[x] = toPal(p[x], a); else for (int x = 0; x < W; x++) p[x] = toPal(p[x], zoneAt(x + camx, wy));
    }
}
// ...and whatever was drawn on top of it since: the HUD, menus and the cursor
static void paintRest(int zone) { if (g_theme) for (u32& c : FB) c = toPal(c, zone); }
// Adds packed earth wherever there is room, never spending more than budget pixels. Returns how many were used.
static int fillCapsule(float ax, float ay, float bx, float by, float r, int budget) {
    int n = 0;
    capsuleRows(ax, ay, bx, by, r, [&](int y, int a, int b) {
        spanWords(a, b, [&](int w, u64 m) {
            u64 add = m & ~g_solid.r[y][w] & ~g_occ.r[y][w] & ~g_fog.r[y][w]; int c = popc(add);
            if (!c || n + c > budget) return;
            n += c; g_solid.r[y][w] |= add; g_burn.r[y][w] &= ~add; g_dark.r[y][w] &= ~add;
            for (u64 v = add; v; v &= v - 1) { int x = (w - 1) * 64 + ctz(v); g_col[y][x] = packedDirt(x, y); }
        });
    });
    return n;
}

// ---- the mole's body as a 13x13 bitmap: collision is 13 shifted ANDs ----
static const int BODY_R = 6;
static const u8 BODY_HALF[13] = { 2, 4, 5, 5, 6, 6, 6, 6, 6, 5, 5, 4, 3 };
static inline u64 bodyRow(int j) { int h = BODY_HALF[j]; return ((1ull << (2 * h + 1)) - 1) << (BODY_R - h); }
static bool bodyHit(int x, int y, const Mask& m = g_solid) { for (int j = 12; j >= 0; j--) if (m.get64(x - BODY_R, y - BODY_R + j) & bodyRow(j)) return true; return false; }
static void bodyStamp(Mask& m, int x, int y, bool on) {
    for (int j = 0; j < 13; j++) {
        int yy = y - BODY_R + j; if ((unsigned)yy >= (unsigned)WH) continue; int h = BODY_HALF[j];
        spanWords(x - h, x + h, [&](int w, u64 b) { if (on) m.r[yy][w] |= b; else m.r[yy][w] &= ~b; });
    }
}
static bool boxHit(int x, int y, int hw, int hh) { u64 m = (1ull << (2 * hw + 1)) - 1; for (int j = -hh; j <= hh; j++) if (g_solid.get64(x - hw, y + j) & m) return true; return false; }

struct Disc { float x, y, r; };
struct Cave { std::vector<Disc> d; bool found = false; int left = 0, lift = 0, felt = 0, x0 = WW, y0 = WH, x1 = 0, y1 = 0; };   // left: enemies still alive in it; lift, felt: ticks since it was opened, since it was noticed; the box around its pixels
static std::vector<Cave> g_caves;
static Grid<u8, AREA> g_caveId;  // which cave a fogged pixel belongs to
static const int LIFT_TICKS = 18;

// Uncovers the soil in a disc. If it touches a hidden cave anywhere, that whole cave starts to show.
static void lightDisc(float x, float y, float r) {
    discRows(x, y, r, [&](int j, int a, int b) { u64 *p = g_dark.r[j], *q = g_hide.r[j]; spanWords(a, b, [&](int w, u64 m) {
        for (u64 v = (p[w] | q[w]) & m; v; v &= v - 1) {
            int k = ctz(v), i = (w - 1) * 64 + k; float dx = i - x, dy = j - y, e = r - grain(i, j) * (SOFT / 64); if (e <= 0 || dx * dx + dy * dy >= e * e) continue;
            p[w] &= ~(1ull << k); if (q[w] >> k & 1) { Cave& c = g_caves[g_caveId[j][i]]; if (!c.felt) c.felt = 1; }
        }
    }); });
}

// Looks for caves that were just broken into: a fogged pixel beside an open, already seen one. Caves are sealed, so there
// is none until a wall goes. Starts those caves dissolving and returns how many.
static int openCaves() {
    int n = 0; static u64 above[WWMAX / 64 + 2], here[WWMAX / 64 + 2]; memset(above, 0, sizeof above);
    for (int y = 1; y < WH - 1; y++) {
        const u64 *s = g_solid.r[y], *s1 = g_solid.r[y + 1], *f1 = g_fog.r[y + 1], *f = g_fog.r[y];
        for (int w = 0; w < RW; w++) here[w] = ~s[w] & ~f[w];
        for (int w = 1; w < RW - 1; w++) {
            if (!f[w]) continue;
            u64 seen = above[w] | (~s1[w] & ~f1[w]) | here[w] << 1 | here[w - 1] >> 63 | here[w] >> 1 | here[w + 1] << 63, out = f[w] & seen;
            if (out) { Cave& c = g_caves[g_caveId[y][(w - 1) * 64 + ctz(out)]]; if (!c.lift) { c.lift = 1; n++; } }
        }
        memcpy(above, here, sizeof above);
    }
    return n;
}
// However small the hole into a cave was, this turns it into a way through for a 13x13 box, which the mole and everything
// in the caves fits in. It finds the route over open pixels from the middle of the cave to the mole that is too tight in
// the fewest places and widens those, through rock if there is no other way. When the mole is walled off from the hole,
// the route goes to the nearest place outside with enough room. Returns the pixels taken out.
static const int PASS = 6, WIN = 800;
static int openPassage(int cave, float mx, float my, float* atX, float* atY) {
    static int cost[WIN * WIN], from[WIN * WIN]; static u8 done[WIN * WIN]; memset(done, 0, sizeof done); for (int& v : cost) v = 1 << 30;
    const Cave& c = g_caves[cave]; const Disc* d = &c.d[0]; auto far2 = [&](const Disc& e) { return (e.x - mx) * (e.x - mx) + (e.y - my) * (e.y - my); }; for (auto& e : c.d) if (far2(e) < far2(*d)) d = &e;
    int ox = (int)d->x - WIN / 2, oy = (int)d->y - WIN / 2, goal = -1, spare = -1, start = WIN / 2 * WIN + WIN / 2, tx = (int)floorf(mx) - ox, ty = (int)floorf(my) - oy;
    std::vector<std::vector<int>> q(1); q[0].push_back(start); cost[start] = 0; from[start] = -1;
    for (size_t k = 0; k < q.size() && goal < 0; k++) for (size_t i = 0; i < q[k].size() && goal < 0; i++) {
        int p = q[k][i], px = p % WIN, py = p / WIN; if (done[p]) continue; done[p] = 1;
        if (px == tx && py == ty) { goal = p; break; }
        if (spare < 0 && !g_fog.get(px + ox, py + oy) && !boxHit(px + ox, py + oy, PASS, PASS)) spare = p;
        static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
        for (int s = 0; s < 4; s++) {
            int u = px + DX[s], v = py + DY[s], x = u + ox, y = v + oy, n = v * WIN + u; if (u < 0 || v < 0 || u >= WIN || v >= WIN || x < 12 || x > WW - 12 || y < 0 || y >= WH - 8 || done[n]) continue;
            if (g_solid.get(x, y) || (g_fog.get(x, y) && g_caveId[y][x] != cave)) continue;
            int w = !boxHit(x, y, PASS, PASS) ? 0 : g_hard.countBox(x - PASS, y - PASS, 13, 13) ? 4 : 1; if ((int)k + w >= cost[n]) continue;
            cost[n] = (int)k + w; from[n] = p; if (q.size() <= k + w) q.resize(k + w + 1); q[k + w].push_back(n);
        }
    }
    int out = 0; std::vector<int> tight; for (int p = goal >= 0 ? goal : spare; p >= 0; p = from[p]) if (boxHit(p % WIN + ox, p / WIN + oy, PASS, PASS)) tight.push_back(p);
    for (int p : tight) {
        float x = (float)(p % WIN + ox), y = (float)(p / WIN + oy); *atX = x; *atY = y;
        discRows(x, y, 9, [&](int j, int a, int b) { spanWords(a, b, [&](int w, u64 m) { u64 t = g_solid.r[j][w] & m; g_solid.r[j][w] ^= t; g_hard.r[j][w] &= ~m; out += popc(t); }); });
    }
    return out;
}
// The fog of an opened cave goes all at once, dot by dot in the order of the 8x8 dither matrix. A cave that was only
// noticed comes out of the soil the same way, but keeps its fog.
static void dissolveFog() {
    for (size_t i = 0; i < g_caves.size(); i++) {
        Cave& c = g_caves[i];
        if (c.lift == 1 && c.felt <= LIFT_TICKS) c.felt = LIFT_TICKS;   // opened before it was all there
        if (c.felt && c.felt <= LIFT_TICKS) { int shown = c.felt++ * 64 / LIFT_TICKS; for (int y = c.y0; y <= c.y1; y++) spanWords(c.x0, c.x1, [&](int w, u64 m) { for (u64 v = g_hide.r[y][w] & m; v; v &= v - 1) { int b = ctz(v), x = (w - 1) * 64 + b; if (g_caveId[y][x] == i && bayer8(x, y) < shown) g_hide.r[y][w] ^= 1ull << b; } }); }
        if (!c.lift || c.lift > LIFT_TICKS) continue; int gone = c.lift++ * 64 / LIFT_TICKS;
        for (auto& d : c.d) lightDisc(d.x, d.y, d.r + 24.f * gone / 64);   // and the walls around it come into view
        for (int y = c.y0; y <= c.y1; y++) spanWords(c.x0, c.x1, [&](int w, u64 m) { for (u64 v = g_fog.r[y][w] & m; v; v &= v - 1) { int b = ctz(v), x = (w - 1) * 64 + b; if (g_caveId[y][x] == i && bayer8(x, y) < gone) g_fog.r[y][w] ^= 1ull << b; } });
    }
}
// hidden from view: in the fog of a cave that isn't dissolving yet
static bool fogged(float x, float y) { int ix = (int)floorf(x), iy = (int)floorf(y); return g_fog.get(ix, iy) && !g_caves[g_caveId[iy][ix]].lift; }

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
#include "plants.h"
#include "relics.h"
#include "bones.h"
#include "dirt.h"

static void rockEdges(int rock) {   // a light edge on top of every rock and a dark one below
    for (int y = 2; y < WH - 2; y++) for (int x = 0; x < WW; x++) if (g_hard.get(x, y)) {
        if (!g_hard.get(x, y - 2) || !g_hard.get(x - 1, y - 1)) g_col[y][x] = !g_theme ? LAYER[rock].col[2] : TK(g_cloud[(y * 2) & DM][(x * 2) & DM] > 95 && (hash2(x, y) & 7) ? 11 : 10);
        else if (!g_hard.get(x, y + 2) || !g_hard.get(x + 1, y + 1)) g_col[y][x] = INK;
    }
}
#include "level.h"
#include "isles.h"

static void genMap(uint32_t seed) {
    if (g_isles) { genIsles(seed); return; }
    WW = WW0; RW = WW / 64 + 2; g_lith = 480;
    WH = g_theme ? WHMAX : 1536; const int rock = g_theme ? L_ROCK_B : L_ROCK;
    g_mapSeed = seed; uint32_t s = seed * 2654435761u | 1; for (int i = 0; i < 8; i++) xrand(s);
    g_solid.clear(); g_hard.clear(); g_back.clear(); g_burn.clear(); g_occ.clear(); g_fog.clear(); g_dark.clear(); g_caves.clear(); g_plants.clear(); memset(g_nrm.p, 0, (size_t)g_lith * WW * 4);
    // Floyd-Steinberg over the whole map in bands of 1536 rows, one row of carried error at a time
    memset(g_diffuse, 0, sizeof g_diffuse);
    if (g_theme) { makeDirt(); makeRelics(); } else par((WH + 1535) / 1536, [&](int band) { float err[2][WW0 + 2]; memset(err, 0, sizeof err);
      for (int y = band * 1536; y < tmin(WH, band * 1536 + 1536); y++) {
          float *e = err[y & 1] + 1, *n = err[~y & 1] + 1; memset(err[~y & 1], 0, sizeof err[0]);
          for (int x = 0; x < WW; x++) {
              float v = vnoise(x / 19.0f, y / 13.0f, seed + 60) * 1.3f - 0.25f + e[x]; bool on = v > 0.5f; if (on) { g_diffuse[y][(x >> 6) + 1] |= 1ull << (x & 63); v -= 1; } v = tclamp(v, -0.8f, 0.8f);
              e[x + 1] += v * 0.4375f; n[x - 1] += v * 0.1875f; n[x] += v * 0.3125f; n[x + 1] += v * 0.0625f;
          }
      } });
    for (int x = 0; x < WW; x++) {
        float e = tmin(x, WW - 1 - x) / 210.0f, rim = e >= 1 ? 0 : (1 - e) * (1 - e);   // the map ends in cliffs
        float h = 270 + (fbm(x / 230.0f, 3.3f, seed) - 0.5f) * 270 + (vnoise(x / 34.0f, 9.1f, seed) - 0.5f) * 16 - rim * 190;
        g_surf[x] = (int)tmax(h, 90.f); g_wob[x] = (short)((fbm(x / 150.0f, 6.7f, seed + 90) - 0.5f) * 130 + (vnoise(x / 13.0f, 2.2f, seed + 91) - 0.5f) * 12);
    }
    // every thread gets columns 64 pixels wide, so no two of them write to the same word of a mask
    par(WW / 64, [&](int part) { for (int x = part * 64; x < part * 64 + 64; x++) {
        int top = g_surf[x], green = 4 + (hash2(x / 2, 77) & 3), blade = (hash2(x, 5) & 7) < 3 ? 1 + (hash2(x, 6) & 1) : 0;
        for (int y = tmax(0, top - blade); y < WH; y++) {
            int d = y - top; g_solid.set(x, y);
            if (d >= 0) g_back.set(x, y);
            if (d > 8 + grain(x, y) / 6) g_dark.set(x, y);   // only the skin of the hill is in plain sight
            // layers and the pockets inside them run into each other through the 8x8 matrix
            float mix = bayer8(x, y) / 64.f - 0.5f; int layer = 0; if (g_theme) layer = L_DEEP + zoneAt(x, y); else { float strata = d + (fbm(x / 120.0f, y / 60.0f, seed + 40) - 0.5f) * 90 + mix * 12; while (strata >= LAYER[layer].below) layer++; }
            if (g_theme) {
                int z = layer - L_DEEP; u32 c = TK(dirtShade(z, x, y)); g_lay[y][x] = (u8)layer; g_colBack[y][x] = TK(dirtShade(z, x, y, true));
                if (d < green) { g_lay[y][x] = L_GRASS; u32 h = hash2(x, y + 60); c = TK(d < 1 ? 3 + ((h & 3) == 0) : d < 2 ? 2 + (h & 1) : 1 + ((h & 3) == 0)); }   // dead, matted grass
                if (d > 36) {
                    float rk = fbm(x / 62.0f, y / 44.0f, seed + 20); int edge = tmin(tmin(x, WW - 1 - x), WH - 1 - y); if (edge < 12 + (int)(vnoise(x / 17.0f, y / 17.0f, seed + 70) * 16)) rk = 1;
                    if (rk > 0.695f) { g_hard.set(x, y); g_lay[y][x] = (u8)rock; c = TK(rockShade(x, y)); }
                }
                g_col[y][x] = c; continue;
            }
            const Layer& L = LAYER[layer]; float g = vnoise(x / 58.0f, y / 27.0f, seed + 50), tone = vnoise(x / 24.0f, y / 15.0f, seed + 51), z = g + mix * 0.05f;
            int k = pattern(L.pat[z > 0.66f ? 1 : z < 0.3f ? 2 : 0], x, y, tone); u32 c = L.col[k]; g_lay[y][x] = (u8)layer;
            // pebbles
            int cx = x / 14, cy = y / 14; uint32_t ph = hash2(cx + 900, cy + (int)seed);
            if ((ph & 15) == 0 && d > 14) { float qx = x - (cx * 14 + 5 + (ph >> 4 & 5)), qy = (y - (cy * 14 + 5 + (ph >> 8 & 5))) * 1.35f, rr = 2.4f + (ph >> 12 & 3) * 0.7f, q = qx * qx + qy * qy; if (q < rr * rr) c = qx + qy < -rr * 0.2f ? WHITE : L.col[2]; else if (q < (rr + 1.4f) * (rr + 1.4f)) c = L.col[1]; }
            g_colBack[y][x] = pattern(L.pat[0], x, y, tone) == 1 ? L.back : INK;
            if (d < green) g_lay[y][x] = L_GRASS;
            if (d < green) c = d < 1 ? YELLOW : d < green - 2 || ((x + y) & 1) ? MINT : GREEN; else if (d < green + 2 && ((x + d) & 1)) c = SEA;
            if (d > 36) {
                float rk = fbm(x / 62.0f, y / 44.0f, seed + 20); int edge = tmin(tmin(x, WW - 1 - x), WH - 1 - y); if (edge < 12 + (int)(vnoise(x / 17.0f, y / 17.0f, seed + 70) * 16)) rk = 1;
                if (rk > 0.695f) { g_hard.set(x, y); g_lay[y][x] = (u8)rock; c = LAYER[rock].col[pattern(P_DIFFUSE, x, y, 0)]; }
            }
            g_col[y][x] = c;
        }
    } });
    rockEdges(rock);
    uint32_t caveSeed = s; s ^= 0x5bd1e995; if (!s) s = 1;   // the plants roll their own dice, so changing them leaves the caves alone
    if (g_theme) { buryHorrors(s); buryBones(s); graveyard(s); }
    else for (int i = 0; i < 6; i++) { int x = 230 + i * 270 + xrand(s) % 130; if (g_solid.get(x, g_surf[x] + 8)) giantCarrot(x, g_surf[x] - 9, 58 + xrand(s) % 46, 11 + xrand(s) % 6, s); }
    if (!g_theme) for (int i = 0; i < 4; i++) { int x = 300 + i * 370 + xrand(s) % 200; for (int k = 0; k < 40 && g_solid.countBox(x - 32, g_surf[x] - 22, 64, 8) > 0; k++) x += 6; if (g_solid.get(x, g_surf[x] + 8)) {
        int kind = i % 3, h = 26 + xrand(s) % 20, cap = kind == 1 ? 15 + xrand(s) % 5 : 21 + xrand(s) % 8, side = xrand(s) & 1 ? 1 : -1; g_plants.push_back(x);
        for (int n = 0; n < 2; n++) { int q = tclamp(x + (n ? -side * 20 : side * 17), 0, WW - 1), k = n ? 11 : 15; if (abs(g_surf[q] - g_surf[x]) < 16) giantMushroom(q, g_surf[q] + 1, k - 2 + xrand(s) % 4, k / 2 + 1, kind, frange(s, 0, 4) * (n ? -side : side), s); }   // small ones at its foot
        giantMushroom(x, g_surf[x] + 1, h, cap, kind, frange(s, -5, 5), s);
    } }
    s = caveSeed;
    // sealed caves: chains of discs that keep their distance from each other and from the surface, all of it fogged
    // (theme 1 has far fewer, but each is a hall wider than half the screen, with flat floors and ledges)
    const int want = g_theme ? 80 : 34, tries = g_theme ? 60000 : 3000; const float gap = g_theme ? 50.f : 30.f, reach = g_theme ? 1000.f : 320.f;
    for (int t = 0; t < tries && (int)g_caves.size() < want; t++) {
        Cave c; bool low = g_caves.size() >= (g_theme ? 2 : 6); float x = frange(s, 90, WW - 90.f), y = g_surf[(int)x] + (g_theme ? low ? frange(s, 190, WH - 400.f) : frange(s, 150, 260) : low ? frange(s, 130, WH - 300.f) : frange(s, 95, 190)), a = frand(s) < 0.5f ? 0 : PI; int n = (g_theme ? 4 : 3) + xrand(s) % (g_theme ? 5 : 6); bool ok = true;
        for (int i = 0; i < n && ok; i++) {
            float r = g_theme ? (i == 0 ? frange(s, 60, 96) : frange(s, 44, 88)) : i == 0 ? frange(s, 26, 40) : frange(s, 17, 34); c.d.push_back({ x, y, r });
            if (x - r < 50 || x + r > WW - 50 || y + r > WH - 50) ok = false;
            for (int q = (int)(x - r - 20); ok && q < x + r + 20; q += 8) if (y - r - g_surf[tclamp(q, 0, WW - 1)] < 48) ok = false;
            if (ok) for (auto& o : g_caves) if (fabsf(o.d[0].y - y) < reach) for (auto& e : o.d) if (sqrtf((e.x - x) * (e.x - x) + (e.y - y) * (e.y - y)) < e.r + r + gap) ok = false;
            a += frange(s, -0.6f, 0.6f); x += cosf(a) * r * 1.15f; y += sinf(a) * r * 0.7f;
        }
        if (!ok) continue;
        auto dig = [&](float x, float y, float r) { discRows(x, y, r, [&](int j, int p, int q) { spanWords(p, q, [&](int w, u64 m) { g_hard.r[j][w] &= ~m; g_solid.r[j][w] &= ~m; g_fog.r[j][w] |= m; }); p = tmax(p, 0); q = tmin(q, WW - 1); if (p > q) return; memset(&g_caveId[j][p], (int)g_caves.size(), q - p + 1); c.x0 = tmin(c.x0, p); c.x1 = tmax(c.x1, q); c.y0 = tmin(c.y0, j); c.y1 = tmax(c.y1, j); }); };
        if (g_theme) {
            int id = (int)g_caves.size(); auto open = [&](int x, int j) { if (j < 0 || j >= WH || x < 0 || x >= WW) return; u64 b = 1ull << (x & 63); int w = (x >> 6) + 1; g_hard.r[j][w] &= ~b; g_solid.r[j][w] &= ~b; g_fog.r[j][w] |= b; g_caveId[j][x] = (u8)id; c.x0 = tmin(c.x0, x); c.x1 = tmax(c.x1, x); c.y0 = tmin(c.y0, j); c.y1 = tmax(c.y1, j); };
            auto hall = [&](float x, float y, float r, float floor) { discRows(x, y, r, [&](int j, int p, int q) { for (int i = p; i <= q; i++) if (j <= floor + (vnoise(i / 21.f, floor / 40, seed + 80) - .5f) * 13) open(i, j); }); };
            for (size_t i = 0; i < c.d.size(); i++) {
                Disc& e = c.d[i]; hall(e.x, e.y, e.r, e.y + e.r * 0.55f); for (int k = 0; k < 12; k++) { float b = frange(s, 0, TAU), v = sinf(b); if (v < .25f) hall(e.x + cosf(b) * e.r * .93f, e.y + v * e.r * .93f, frange(s, 7, 19), 1e6f); }
                if (i) { Disc& p = c.d[i - 1]; for (float u = 0; u <= 1; u += 0.0625f) hall(lerpf(p.x, e.x, u), lerpf(p.y, e.y, u), 24, 1e6f); }
            }
            // ledges: earth put back, but never where it would cover the middle of a hall. It counts as part of the cave until the fog lifts
            for (auto& e : c.d) for (int k = 0; k < (e.r > 70 ? 3 : 2); k++) {
                float lx = e.x + frange(s, -.75f, .75f) * e.r, ly = e.y + frange(s, -.5f, .25f) * e.r, w = frange(s, 15, 36), th = frange(s, 5, 11); bool free = true; for (auto& o : c.d) if (fabsf(o.x - lx) < w + 10 && o.y > ly - 12 && o.y < ly + th + 14) free = false; if (!free) continue;
                for (int i = (int)-w; i <= (int)w; i++) { int x = (int)lx + i, top = (int)(ly + (vnoise(x / 9.f, ly, seed + 81) - .5f) * 5), deep = (int)(th * sqrtf(1 - i * i / (w * w + 1)) * (.7f + .6f * vnoise(x / 5.f, ly, seed + 82))); for (int j = top; j <= top + deep; j++) if (g_fog.get(x, j) && g_caveId[j][x] == id) { g_solid.set(x, j); if (g_lay[j][x] == rock) g_hard.set(x, j); } }
            }
            g_caves.push_back(c); continue;
        }
        for (size_t i = 0; i < c.d.size(); i++) {
            Disc& e = c.d[i]; dig(e.x, e.y, e.r);
            for (int k = 0; k < 9; k++) { float b = frange(s, 0, TAU); dig(e.x + cosf(b) * e.r * 0.93f, e.y + sinf(b) * e.r * 0.93f, frange(s, 4, 9)); }
            if (i) { Disc& p = c.d[i - 1]; for (float u = 0; u <= 1; u += 0.125f) dig(lerpf(p.x, e.x, u), lerpf(p.y, e.y, u), 13); }
        }
        g_caves.push_back(c);
    }
    if (g_theme) hauntCaves();
    g_hide = g_fog;
}
