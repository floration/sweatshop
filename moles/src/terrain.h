#pragma once
// The ground. Every property of it is a 1-bit-per-pixel mask, 64 pixels to a machine word, and everything that touches
// it (digging, explosions, collision, drawing) works on whole words: a crater is a handful of AND-NOTs per row and
// popcount says how much earth came out.
typedef uint8_t u8; typedef uint32_t u32; typedef uint64_t u64;
#ifdef _MSC_VER
#include <intrin.h>
static inline int popc(u64 v) { return (int)__popcnt64(v); }
static inline int ctz(u64 v) { unsigned long i; _BitScanForward64(&i, v); return (int)i; }
#else
static inline int popc(u64 v) { return __builtin_popcountll(v); }
static inline int ctz(u64 v) { return __builtin_ctzll(v); }
#endif

static const int WW = 1920, WH = 720;
static const int RW = WW / 64 + 2;   // one always-empty word on either side, so unaligned reads never need a check

struct Mask {
    u64 r[WH][RW];
    void clear() { memset(r, 0, sizeof r); }
    bool get(int x, int y) const { return (unsigned)x < (unsigned)WW && (unsigned)y < (unsigned)WH && (r[y][(x >> 6) + 1] >> (x & 63) & 1); }
    void set(int x, int y) { if ((unsigned)x < (unsigned)WW && (unsigned)y < (unsigned)WH) r[y][(x >> 6) + 1] |= 1ull << (x & 63); }
    // the 64 pixels starting at any x
    u64 get64(int x, int y) const {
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
static Mask g_occ;     // scratch: where the moles stand, so packed dirt never buries one
static u32 g_col[WH][WW], g_colBack[WH][WW];
static uint32_t g_mapSeed = 1;

// Calls f(word index, mask) for the words covering pixels x0..x1 of a row.
template <class F> static inline void spanWords(int x0, int x1, F f) {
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
static void burnDisc(float x, float y, float r) { discRows(x, y, r, [&](int j, int a, int b) { u64* p = g_burn.r[j]; spanWords(a, b, [&](int w, u64 m) { p[w] |= m; }); }); }

static u32 packedDirt(int x, int y) { u32 h = hash2(x, y) & 15; return h < 3 ? C(120, 74, 48) : h < 5 ? C(178, 122, 78) : C(150, 97, 62); }
// Adds packed earth wherever there is room, never spending more than budget pixels. Returns how many were used.
static int fillCapsule(float ax, float ay, float bx, float by, float r, int budget) {
    int n = 0;
    capsuleRows(ax, ay, bx, by, r, [&](int y, int a, int b) {
        spanWords(a, b, [&](int w, u64 m) {
            u64 add = m & ~g_solid.r[y][w] & ~g_occ.r[y][w]; int c = popc(add);
            if (!c || n + c > budget) return;
            n += c; g_solid.r[y][w] |= add; g_burn.r[y][w] &= ~add;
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

static int g_surf[WW];
static void putGround(int x, int y, u32 c) { if ((unsigned)x < (unsigned)WW && (unsigned)y < (unsigned)WH) { g_solid.set(x, y); g_col[y][x] = c; } }

static void giantCarrot(int x, int y, int len, int w, uint32_t& s) {
    for (int k = 0; k < 5; k++) {   // the leaves
        float a = -PI / 2 + (k - 2) * 0.27f, l = 20 + frand(s) * 12, px = (float)x, py = (float)y;
        for (float t = 0; t < l; t += 0.5f) {
            px += cosf(a) * 0.5f; py += sinf(a) * 0.5f; a += (k - 2) * 0.006f; int th = t < l * 0.35f ? 1 : 2;
            for (int o = -th; o <= th; o++) if (th == 1 || ((int)t + abs(o)) % 3) putGround((int)px + o, (int)py, o < 0 ? C(126, 178, 74) : C(74, 130, 62));
        }
    }
    for (int j = 0; j < len; j++) {
        float t = j / (float)len, h = w * sqrtf(tmin(1.f, j / 5.f + 0.3f)) * (1 - t * t * 0.95f), sway = sinf(t * 2.4f) * 5;
        for (int i = (int)-h; i <= (int)h; i++) {
            float u = i / tmax(h, 1.f); u32 c = u < -0.45f ? C(255, 176, 86) : u > 0.5f ? C(196, 84, 40) : C(238, 126, 48);
            if ((j * 7 + (int)(hash2(x, j / 6) & 7)) % 13 == 0 && fabsf(u) > 0.2f) c = C(178, 74, 38);
            int px = x + i + (int)sway, py = y + j; putGround(px, py, c);
            if ((unsigned)px < (unsigned)WW && (unsigned)py < (unsigned)WH) g_hard.r[py][(px >> 6) + 1] &= ~(1ull << (px & 63));
        }
    }
}
static void giantMushroom(int x, int y, int h, int cap) {
    for (int j = -6; j < h; j++) { int hw = 4 + (j < 3 ? 2 : 0); for (int i = -hw; i <= hw; i++) putGround(x + i, y - j, i < -1 ? C(246, 232, 204) : i > 2 ? C(178, 154, 132) : C(222, 202, 172)); }
    int cy = y - h;
    for (int j = 0; j <= cap * 3 / 4; j++) {
        float t = j / (cap * 0.75f); int hw = (int)(cap * sqrtf(1 - t * t));
        for (int i = -hw; i <= hw; i++) {
            u32 c = j < 3 ? C(150, 60, 62) : i + j * 0.6f < -cap * 0.3f ? C(236, 106, 84) : C(206, 74, 70);
            int sx = (i + 200) % 13 - 6, sy = (j + (((i + 200) / 13) & 1) * 5) % 11 - 5; if (sx * sx + sy * sy < 7 && j > 3 && j < cap * 0.68f) c = C(250, 230, 206);
            putGround(x + i, cy - j, c);
        }
    }
}

static void genMap(uint32_t seed) {
    g_mapSeed = seed; uint32_t s = seed * 2654435761u | 1; for (int i = 0; i < 8; i++) xrand(s);
    g_solid.clear(); g_hard.clear(); g_back.clear(); g_burn.clear(); g_occ.clear();
    static const int PAL[4][3][3] = {
        { { 74, 46, 38 }, { 92, 58, 44 }, { 58, 37, 35 } },        // topsoil
        { { 122, 74, 47 }, { 142, 90, 56 }, { 102, 60, 42 } },     // loam
        { { 158, 88, 52 }, { 180, 108, 62 }, { 134, 72, 48 } },    // red clay
        { { 98, 66, 72 }, { 116, 80, 82 }, { 80, 54, 64 } },       // cold marl
    };
    for (int x = 0; x < WW; x++) {
        float e = tmin(x, WW - 1 - x) / 210.0f, rim = e >= 1 ? 0 : (1 - e) * (1 - e);
        float h = 280 + (fbm(x / 230.0f, 3.3f, seed) - 0.5f) * 330 + (vnoise(x / 34.0f, 9.1f, seed) - 0.5f) * 16 + rim * 470;
        g_surf[x] = (int)tmax(h, 90.f);
    }
    for (int x = 0; x < WW; x++) {
        int top = g_surf[x], green = 4 + (hash2(x / 2, 77) & 3), blade = (hash2(x, 5) & 7) < 3 ? 1 + (hash2(x, 6) & 1) : 0;
        for (int y = tmax(0, top - blade); y < WH; y++) {
            int d = y - top; g_solid.set(x, y);
            if (d >= 0) g_back.set(x, y);
            float strata = d + (fbm(x / 120.0f, y / 60.0f, seed + 40) - 0.5f) * 90;
            int layer = strata < 30 ? 0 : strata < 135 ? 1 : strata < 250 ? 2 : 3;
            float g = vnoise(x / 5.0f, y / 2.6f, seed + 50); uint32_t hh = hash2(x, y);
            int k = g > 0.68f ? 1 : g < 0.3f ? 2 : 0; if ((hh & 31) == 0) k = 1; else if ((hh & 31) == 1) k = 2;
            const int* p = PAL[layer][k]; u32 c = C(p[0], p[1], p[2]);
            // pebbles
            int cx = x / 14, cy = y / 14; uint32_t ph = hash2(cx + 900, cy + (int)seed);
            if ((ph & 7) == 0 && d > 14) { float qx = x - (cx * 14 + 4 + (ph >> 4 & 5)), qy = (y - (cy * 14 + 4 + (ph >> 8 & 5))) * 1.35f, rr = 2.f + (ph >> 12 & 3) * 0.8f, q = qx * qx + qy * qy; if (q < rr * rr) c = qx + qy < -rr * 0.4f ? C(214, 186, 150) : C(168, 138, 112); }
            g_colBack[y][x] = mixc(shade(C(PAL[layer][k == 1 ? 0 : k][0], PAL[layer][k == 1 ? 0 : k][1], PAL[layer][k == 1 ? 0 : k][2]), 0.46f), C(30, 20, 44), 0.35f);
            if (d < green) c = d < 1 ? C(164, 198, 88) : d < green - 2 ? C(112, 164, 72) : C(66, 116, 62);
            if (d > 36) {
                float rk = fbm(x / 62.0f, y / 44.0f, seed + 20);
                if (rk > 0.695f) { g_hard.set(x, y); float v = vnoise(x / 9.0f, y / 6.0f, seed + 60); c = v > 0.6f ? C(120, 126, 146) : v < 0.35f ? C(80, 84, 108) : C(98, 104, 128); }
            }
            g_col[y][x] = c;
        }
    }
    // a light edge on top of every rock and a dark one below
    for (int y = 2; y < WH - 2; y++) for (int x = 0; x < WW; x++) if (g_hard.get(x, y)) {
        if (!g_hard.get(x, y - 2) || !g_hard.get(x - 1, y - 1)) g_col[y][x] = C(158, 164, 180);
        else if (!g_hard.get(x, y + 2) || !g_hard.get(x + 1, y + 1)) g_col[y][x] = C(56, 56, 80);
    }
    // caves: whole words are assembled from the noise and taken out at once
    for (int y = 0; y < WH; y++) for (int w = 0; w < WW / 64; w++) {
        u64 m = 0;
        for (int b = 0; b < 64; b++) { int x = w * 64 + b, d = y - g_surf[x]; if (d < 30 || y > WH - 60) continue; if (fbm(x / 105.0f, y / 52.0f, seed + 10) > 0.665f) m |= 1ull << b; }
        g_solid.r[y][w + 1] &= ~(m & ~g_hard.r[y][w + 1]);
    }
    // old tunnels wandering between them, two of them open to the sky
    for (int t = 0; t < 7; t++) {
        float x = frange(s, 260, WW - 260.f), a = frand(s) < 0.5f ? 0.2f : PI - 0.2f, y = g_surf[(int)x] + (t < 2 ? -4.f : frange(s, 60, 260.f)); if (t < 2) a = PI / 2 + (frand(s) - 0.5f);
        int n = 16 + xrand(s) % 14;
        for (int i = 0; i < n; i++) {
            a += (frand(s) - 0.5f) * 0.8f; a += sinf(a) * (t < 2 && i < 4 ? 0 : -0.25f) * (cosf(a) > 0 ? 1 : -1);
            float nx = x + cosf(a) * 16, ny = y + sinf(a) * 16; if (nx < 200 || nx > WW - 200 || ny > WH - 80) break;
            carveCapsule(x, y, nx, ny, frange(s, 10, 14)); x = nx; y = ny;
        }
    }
    for (int i = 0; i < 6; i++) { int x = 230 + i * 270 + xrand(s) % 130; if (g_solid.get(x, g_surf[x] + 8)) giantCarrot(x, g_surf[x] - 3, 44 + xrand(s) % 46, 8 + xrand(s) % 6, s); }
    for (int i = 0; i < 4; i++) { int x = 300 + i * 370 + xrand(s) % 200; if (g_solid.get(x, g_surf[x] + 8)) giantMushroom(x, g_surf[x], 22 + xrand(s) % 22, 17 + xrand(s) % 10); }
}
