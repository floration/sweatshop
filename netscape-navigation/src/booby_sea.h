// booby_sea.h - the background of Boobies, built like one of a Mega Drive: 9-bit colors, palettes of 15 colors, 8 x 8 tiles that use one
// palette each, a plane at the back (sky, water, far reef), a plane in front (cliff, corals, sand) and sprites over both. At the water line the
// palettes are changed, as games did it with the horizontal interrupt. Shades are flat steps with a checkerboard between them, never noise.
// The self test looks at every tile (seaFaults).
#pragma once
#include "booby_play.h"

namespace bb {
// ------------------------------------------------------------------ colors: 0xRGB, 0 to 7 each, as the video chip puts them out
constexpr int DAC[8] = { 0, 52, 87, 116, 144, 172, 206, 255 };
constexpr u32 md(int c) { return (u32)(DAC[c >> 8 & 7] << 16 | DAC[c >> 4 & 7] << 8 | DAC[c & 7]); }
static const u32 NONE_ = 0x1000000;                         // nothing here: the plane behind is seen
static const u32 AIR0[] = { md(0x136), md(0x247), md(0x357), md(0x567), md(0x346), md(0x457), md(0x667), md(0x777), md(0x114), md(0x225), md(0x336), md(0x557) };
static const u32 AIR1[] = { md(0x101), md(0x212), md(0x223), md(0x333), md(0x444), md(0x665), md(0x556), md(0x777), md(0x131), md(0x352), md(0x562) };
static const u32 SEA0[] = { md(0x001), md(0x002), md(0x003), md(0x014), md(0x025), md(0x126), md(0x236), md(0x013), md(0x024), md(0x035), md(0x777), md(0x557) };
static const u32 SEA1[] = { md(0x001), md(0x012), md(0x113), md(0x224), md(0x335), md(0x446), md(0x023), md(0x035) };
static const u32 SEA2[] = { md(0x101), md(0x213), md(0x324), md(0x546), md(0x412), md(0x623), md(0x746), md(0x731), md(0x763), md(0x031), md(0x153), md(0x474), md(0x304), md(0x526), md(0x777) };
static const u32 SPR3[] = { md(0x001), md(0x211), md(0x321), md(0x432), md(0x654), md(0x445), md(0x777), md(0x024), md(0x036), md(0x157), md(0x761), md(0x711), md(0x735), md(0x264), md(0x413) };
static u32 spriteDye(u32 c) {                               // the nearest color that sprites have
    static std::map<u32, u32> known; auto it = known.find(c); if (it != known.end()) return it->second; int best = 1 << 30; u32 r = 0;
    for (u32 q : SPR3) { const int a = (int)(c >> 16 & 255) - (int)(q >> 16 & 255), b = (int)(c >> 8 & 255) - (int)(q >> 8 & 255), d = (int)(c & 255) - (int)(q & 255), e = 3 * a * a + 4 * b * b + 2 * d * d; if (e < best) best = e, r = q; } return known[c] = r;
}
static int tone(float v, int n, int x, int y, float soft = .34f) { const float q = sat(v) * (n - 1); const int i = (int)q; const float f = q - i; return std::min(n - 1, i + (f > .5f + soft / 2 || (f > .5f - soft / 2 && ((x + y) & 1)))); }
static int bands(float q, int x, int y) { static const float B[] = { .125f, .625f, .875f, .375f }; const int i = (int)q; return i + (q - i > B[(y & 1) * 2 + (x & 1)]); }   // for big soft areas: 2 x 2

// ------------------------------------------------------------------ the modeller: round shapes with a depth, lit from the upper left
struct Clay {
    std::vector<float> z; Dots c; std::vector<u8> thin; float ky = 0, y0 = 0, bias = 0;     // ky: how much brighter it gets with every row above y0
    Clay() : z((size_t)W * H, -1e9f), c((size_t)W * H, NONE_), thin((size_t)W * H, 0) {}
    void put(int x, int y, float d, u32 col, bool net = false) { if (x < 0 || y < 0 || x >= W || y >= H) return; const size_t i = (size_t)y * W + x; if (d <= z[i]) return; z[i] = d; c[i] = col; thin[i] = net; }
    static float light(float nx, float ny, float nz) { return .40f + .66f * (-.52f * nx - .66f * ny + .54f * nz); }
    void ball(float cx, float cy, float cz, float rx, float ry, float rz, const u32* r, int n, float p = 2) {      // p over 2: a stone with flat sides
        for (int y = (int)floorf(cy - ry); y <= cy + ry; y++) for (int x = (int)floorf(cx - rx); x <= cx + rx; x++) {
            const float u = (x + .5f - cx) / rx, v = (y + .5f - cy) / ry, au = powf(fabsf(u), p), av = powf(fabsf(v), p); if (au + av > 1) continue; const float h = powf(1 - au - av, 1 / p);
            float nx = (u < 0 ? -1 : 1) * powf(fabsf(u), p - 1), ny = (v < 0 ? -1 : 1) * powf(fabsf(v), p - 1), nz = powf(h, p - 1); const float l = 1 / std::max(.001f, sqrtf(nx * nx + ny * ny + nz * nz)); put(x, y, cz + rz * h, r[tone(light(nx * l, ny * l, nz * l) + bias + ky * (y0 - y), n, x, y)]);
        }
    }
    void limb(float ax, float ay, float bx, float by, float ra, float rb, float cz, const u32* r, int n) { const int k = std::max(1, (int)(hypotf(bx - ax, by - ay) * 2)); for (int i = 0; i <= k; i++) { const float q = i / (float)k, s = ra + (rb - ra) * q; ball(ax + (bx - ax) * q, ay + (by - ay) * q, cz, s, s, s, r, n); } }
    void ink(u32 dark, float jump) {                        // a dark line around everything, and where one thing is in front of another
        const Dots was = c; auto far_ = [&](int x, int y, float d) { if (x < 0 || y < 0 || x >= W || y >= H) return false; const size_t i = (size_t)y * W + x; return was[i] != NONE_ && !thin[i] && z[i] > d + jump; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const size_t i = (size_t)y * W + x; if (thin[i]) continue; if (far_(x - 1, y, z[i]) || far_(x + 1, y, z[i]) || far_(x, y - 1, z[i]) || far_(x, y + 1, z[i])) c[i] = dark; }
    }
    void onto(Dots& d) const { for (size_t i = 0; i < c.size(); i++) if (c[i] != NONE_) d[i] = c[i]; }
};

// ------------------------------------------------------------------ what grows on a reef. x, y: where it is fixed; z: what is in front
struct Hue { u32 c[4], hole = md(0x101); };                 // dark, normal, light, the tips; what is seen in an opening
static const Hue PINK = { { md(0x412), md(0x623), md(0x746), md(0x777) } }, ORANGE = { { md(0x412), md(0x731), md(0x763), md(0x777) } }, GREEN = { { md(0x031), md(0x153), md(0x474), md(0x777) } }, VIOLET = { { md(0x304), md(0x526), md(0x746), md(0x777) } };
static const u32 STONE[] = { md(0x101), md(0x213), md(0x324), md(0x546) }, FARR[] = { md(0x013), md(0x013), md(0x024), md(0x035) };

static void stagArm(Clay& k, float x, float y, float a, float len, float r, float z, const u32* c, const u32* tip, int deep, int side) {     // staghorn: every arm bends up to the light
    const int n = (int)len; for (int i = 0; i <= n; i++) {
        const float q = i / len, s = r * (1 - .3f * q); k.ball(x, y, z, s, s, s, i > n - 3 && !deep ? tip : c, 3); if (deep && (i == (int)(n * .38f) || i == (int)(n * .70f))) { stagArm(k, x, y, a + side * .95f, len * .52f, r * .82f, z + side * 1.5f, c, tip, deep - 1, -side); side = -side; }
        a += (PI_ / 2 - a) * .045f; x += cosf(a); y -= sinf(a);
    }
    if (deep) k.ball(x, y, z, r * .75f, r * .75f, 1, tip, 3);
}
static void staghorn(Clay& k, float x, float y, float z, float size, const Hue& h) { static const float A[] = { 2.55f, 1.95f, 1.35f, .72f }, L[] = { .72f, 1, .92f, .66f }; for (int i = 0; i < 4; i++) stagArm(k, x + (1.5f - i) * -1.6f, y, A[i], size * L[i], 2.1f, z + (i & 1) * 5.f, h.c, h.c + 1, 1, i & 1 ? 1 : -1); }
static void fingers(Clay& k, float x, float y, float z, float size, const Hue& h) {      // finger coral: thick, round ends, from one foot
    static const float X[] = { -10, -7.5f, -5, -2.5f, 0, 2.5f, 5, 7.5f, 10 }, L[] = { .42f, .80f, .58f, 1, .66f, .92f, .52f, .74f, .38f }; for (int i = 0; i < 9; i++) { const float n = size * L[i], d = z + (i % 2 ? 0 : 6) + (i == 4) * 5, tx = x + X[i] * (.55f + .035f * size), mx = x + X[i] * .8f; k.limb(x + X[i] * .4f, y, mx, y - n * .45f, 1.7f, 1.6f, d, h.c, 3); k.limb(mx, y - n * .45f, tx, y - n, 1.6f, 1.9f, d, h.c, 3); k.ball(tx, y - n - .6f, d + .4f, 1.9f, 1.7f, 1.6f, h.c + 1, 2); }
}
static void buttons(Clay& k, float x, float y, float z, float size, const Hue& h) {      // young ones: a crust of round knobs
    static const float X[] = { -7, -3.2f, .8f, 4.6f, -5, -1, 3 }, Y[] = { 0, -1.4f, -1.2f, .6f, 2.8f, 1.9f, 3 }; for (int i = 0; i < 7; i++) { k.ball(x + X[i], y + Y[i], z + (i > 3 ? 4 : 0), size * .28f, size * .26f, 2, h.c, 3); k.put((int)(x + X[i]), (int)(y + Y[i]), z + 9, h.c[0], true); }
}
static void tubes(Clay& k, float x, float y, float z, float size, const Hue& h) {        // tube sponges: hollow, open at the top
    static const float X[] = { -8, -2.5f, 3.5f, 9, .5f }, L[] = { .62f, 1, .80f, .5f, .42f }; static const int R[] = { 2, 3, 3, 2, 3 };
    for (int i = 0; i < 5; i++) { const float d = z + (i == 4 ? 12 : i & 1 ? 0 : 5), lean = X[i] * .035f; const int hgt = (int)(size * L[i]), r = R[i];
        for (int j = 0; j <= hgt; j++) { const int cx = (int)roundf(x + X[i] * .75f + lean * j); for (int u = -r; u <= r; u++) k.put(cx + u, (int)y - j, d + 1, h.c[tone(.95f - (u + r) / (2.f * r) * .95f, 3, 0, 0, 0)]); }
        const int cx = (int)roundf(x + X[i] * .75f + lean * hgt), ty = (int)y - hgt; for (int v = -2; v <= 1; v++) for (int u = -r - 1; u <= r + 1; u++) { const float e = u * u / ((r + 1.3f) * (r + 1.3f)) + (v + .5f) * (v + .5f) / 3.6f; if (e <= 1) k.put(cx + u, ty + v, d + 2, abs(u) < r && (v == -1 || v == 0) ? h.hole : v > 0 ? h.c[1] : h.c[2]); } }
}
static void seaFan(Clay& k, float x, float y, float z, float size, const Hue& h) {       // gorgonian: a flat net on a short stem
    for (int j = 0; j < 5; j++) for (int u = -1; u <= 1; u++) k.put((int)x + u, (int)y - j, z, h.c[u < 0 ? 1 : 0], true); const float cy = y - 4;
    for (int Y = (int)(cy - size - 1); Y <= cy; Y++) for (int X = (int)(x - size); X <= x + size; X++) {
        const float dx = X - x, dy = cy - Y, r = hypotf(dx, dy), a = atan2f(dx, dy + .001f); const float lobe = size * (.90f + .10f * cosf(a * 6.5f)) * (fabsf(a) > 1.25f ? 0 : 1); if (r > lobe) continue;
        const float ribs = r < size * .34f ? 5.f : r < size * .68f ? 10.f : 20.f, g = a / 2.5f * ribs + ribs * 2 + .5f, off = fabsf(g - floorf(g) - .5f) * 2.5f / ribs * r; const int cell = (int)floorf(g); const bool rib = off < .62f, bar = !rib && ((int)r + (cell & 1) * 2) % 4 == 0;
        if (rib) k.put(X, Y, z, r > lobe - 2.5f ? h.c[2] : h.c[1], true); else if (bar) k.put(X, Y, z, h.c[0], true);
    }
}
static void table(Clay& k, float x, float y, float z, float size, const Hue& h) {        // table coral: two flat plates on one foot
    k.limb(x, y, x + 1, y - size * .5f, 3.2f, 2.2f, z, h.c, 2); auto plate = [&](float px, float py, float w, float d) { k.ball(px, py + 1.4f, d - 3, w * .86f, 2.4f, 2, h.c, 1); k.ball(px, py, d, w, 2.2f, 2, h.c, 3); for (float u = -w + 1.5f; u <= w - 1; u += 4) { const float top = py - 1.9f * sqrtf(std::max(0.f, 1 - u * u / (w * w))); k.put((int)(px + u), (int)top - 1, d + 1, h.c[2]); k.put((int)(px + u) + 1, (int)top - 1, d + 1, h.c[1]); } for (float u = -w + 3; u <= w - 3; u += 4) k.put((int)(px + u), (int)py, d + 3, h.c[u > 0 ? 0 : 1]); };
    plate(x - 1, y - size * .48f, size * .86f, z + 6); plate(x + 4, y - size * .88f, size * .56f, z + 3);
}
static void brain(Clay& k, float x, float y, float z, float size, const Hue& h) {        // brain coral: a dome with winding furrows
    const float r = size; for (int Y = (int)(y - r * .85f); Y <= y + 2; Y++) for (int X = (int)(x - r); X <= x + r; X++) {
        const float u = (X + .5f - x) / r, v = (Y + .5f - y) / (r * .85f), s = u * u + v * v; if (s > 1) continue; const float nz = sqrtf(1 - s), ga = asinf(clampv(u, -1.f, 1.f)), gb = asinf(clampv(v, -1.f, 1.f)); const float w = sinf(ga * r * 1.35f + 1.9f * sinf(gb * r * .62f + 1.2f * sinf(ga * 3.1f)));
        const int i = std::max(1, tone(Clay::light(u, v, nz) + .10f, 3, X, Y, 0)); k.put(X, Y, z + nz * r * .5f, w < -.35f ? h.c[i - 1] : h.c[i]);
    }
}
static void anemone(Clay& k, float x, float y, float z, float size, const Hue& h) {      // a foot, and arms that hang over
    k.ball(x, y - 1, z, size * .42f, size * .42f, 3, h.c, 2); const int N = 11; for (int i = 0; i < N; i++) {
        const float a = PI_ * (.04f + .92f * i / (N - 1.f)), mid = 1 - fabsf(i - (N - 1) / 2.f) / (N / 2.f), n = size * (.80f + .18f * mid + (i & 1) * .12f), d = z + 3 + (i % 3) * 3.2f; float px = x - cosf(a) * size * .28f, py = y - size * .22f, b = PI_ - (a * .55f + PI_ * .225f); const float turn = (i - (N - 1) / 2.f) / N * .10f;
        for (int j = 0; j < (int)n; j++) { k.ball(px, py, d, 1.15f, 1.15f, 1, h.c + (j > n * .4f), 2); px += cosf(b); py -= sinf(b); b -= turn; } k.put((int)px, (int)py, d + 4, h.c[3]);
    }
}
typedef void (*Grow)(Clay&, float, float, float, float, const Hue&);

// ------------------------------------------------------------------ small things, drawn by hand
static const char* const STAR_FISH[] = { "....o....", "...oOo...", "...oWo...", "ooooOoooo", ".oWOOOWo.", "..oOOOo..", "..oOoOo..", ".oWo.oWo.", ".oo...oo.", nullptr };
static const char* const SCALLOP[] = { "..pwp..", ".wPwPw.", "pPwPwPp", "wPwPwPw", ".pPwPp.", "..ppp..", nullptr };
static const char* const PEBBLE[] = { ".ss.", "sSsd", ".dd.", nullptr };
static u32 smallDye(char c) { switch (c) { case 'o': return md(0x731); case 'O': return md(0x763); case 'W': case 'w': return md(0x777); case 'P': return md(0x746); case 'p': return md(0x623); case 's': return md(0x546); case 'S': return md(0x777); case 'd': return md(0x213); } return NONE_; }
static void stamp(Dots& d, const char* const* a, int x0, int y0) { for (int y = 0; a[y]; y++) for (int x = 0; a[y][x]; x++) if (a[y][x] != '.' && x0 + x >= 0 && x0 + x < W && y0 + y < H) { d[(size_t)(y0 + y) * W + x0 + x] = smallDye(a[y][x]); } }

// ------------------------------------------------------------------ the sky
// one row of a bank of clouds: a line of round heads, white where the light comes from, with a shadow below. high(x): how high it stands there
template <class F> static void heads(Dots& d, F high, const u32 (&c)[4], float low, Rng& g) {
    struct Head { float x, y, r; }; std::vector<Head> a; for (float x = -6; x < W + 8;) { const float h = high(x) * g.r(.74f, 1.04f), r = clampv(h * g.r(.26f, .46f), 3.6f, 9.5f); a.push_back({ x, 64 - h + r, r }); x += r * g.r(1.0f, 1.65f); }
    for (int y = 20; y < 64; y++) for (int x = 0; x < W; x++) { float e = 0, v = 0; for (auto& q : a) { const float dx = x + .5f - q.x, dy = y + .5f - q.y, up = std::min(0.f, dy), in = q.r - sqrtf(dx * dx + up * up); if (in > e) e = in, v = low - .26f * dx / q.r - .40f * std::min(1.25f, dy / q.r); } if (e > 0) d[(size_t)y * W + x] = c[tone(v, 4, x, y, .30f)]; }
}
static void wisp(Dots& d, int x, int y, int w) { for (int j = -1; j <= 1; j++) { const int a = j ? w / 3 : w, sh = j * 5; for (int i = -a; i <= a; i++) { const int X = x + i + sh; if (X < 0 || X >= W) continue; const bool end = abs(i) > a * 2 / 3; if (end && ((i + j) & 1)) continue; d[(size_t)(y + j) * W + X] = end ? md(0x357) : j ? md(0x567) : md(0x667); } } }

// ------------------------------------------------------------------ the two planes
struct Sea {
    int seed = -1; Dots back, front; struct Weed { int x, y, h; }; std::vector<Weed> weeds;
    void sky(int level) {
        static const u32 S[] = { md(0x136), md(0x247), md(0x357), md(0x567), md(0x567) }, C[] = { md(0x346), md(0x457), md(0x667), md(0x777) }, F[] = { md(0x457), md(0x457), md(0x567), md(0x667) }; Rng g(level * 13 + 7);
        for (int y = 0; y < 64; y++) for (int x = 0; x < W; x++) { const float q = y / 64.f * 3.5f, i = floorf(q); back[(size_t)y * W + x] = S[bands(std::min(3.f, i + sat((q - i - .6f) / .4f)), x, y)]; }
        wisp(back, 96 + g.i(60), 17 + g.i(4), 19); wisp(back, 118 + g.i(60), 23 + g.i(3), 10); wisp(back, 232 + g.i(50), 19 + g.i(6), 24);
        const float x1 = g.r(86, 150), x2 = x1 + g.r(90, 130), w1 = g.r(24, 36), w2 = g.r(26, 40); auto hump = [](float x, float m, float w) { const float u = (x - m) / w; return expf(-u * u); };
        heads(back, [&](float x) { return 15 + 5 * hump(x, (x1 + x2) / 2, 40); }, F, .66f, g); heads(back, [&](float x) { return 11 + 18 * hump(x, x1, w1) + 14 * hump(x, x2, w2); }, C, .70f, g); heads(back, [&](float x) { return 8 + 10 * hump(x, x1 + 6, w1 * 1.2f) + 8 * hump(x, x2 - 8, w2 * 1.1f); }, C, .72f, g); heads(back, [&](float x) { return 5 + 3 * hump(x, x1 - 10, w1) + 3 * hump(x, x2 + 12, w2); }, C, .84f, g);
        for (int x = 0; x < W; x++) { back[(size_t)63 * W + x] = md(0x667); if (x & 1) back[(size_t)62 * W + x] = md(0x667); }
    }
    static u32 water(int x, int y, float up) {              // flat, then a short change to the next color. up: light, in steps
        static const u32 D[] = { md(0x236), md(0x126), md(0x025), md(0x014), md(0x003), md(0x002), md(0x001), md(0x001) }; const float q = (y - SEA) / 122.f * 5.6f, i = floorf(q), f = q - i; return D[bands(1 + std::min(5.f, i + sat((f - .45f) / .55f)) - up, x, y)];
    }
    void deep(int level) {
        Rng g(level * 17 + 3); for (int y = SEA; y < H; y++) for (int x = 0; x < W; x++) back[(size_t)y * W + x] = water(x, y, 0);
        Clay k; const float m = 172 + g.r(-18, 18); const int s = level & 1 ? 1 : -1; k.bias = -.12f;      // the far reef: worn rock with a hole in it, corals on top
        static const float R[][5] = { { -50, 193, 24, 17, 0 }, { -38, 178, 17, 15, 3 }, { -31, 162, 15, 14, 1 }, { -24, 148, 14, 11, 4 }, { -10, 141, 15, 9, 2 }, { 4, 143, 13, 8, 5 }, { 16, 150, 11, 10, 3 }, { 24, 163, 10, 14, 5 }, { 27, 180, 12, 14, 2 }, { 38, 192, 20, 12, 6 }, { -18, 191, 13, 10, 6 }, { 66, 197, 24, 12, 1 }, { 92, 194, 22, 19, 3 }, { -78, 198, 20, 11, 2 } };
        { Clay a; for (auto& q : R) a.ball(m + s * q[0], q[1], q[4], q[2], q[3], 9, FARR, 4, 2.1f); auto in = [&](int x, int y) { return x < 0 || x >= W || y >= H || a.c[(size_t)y * W + x] != NONE_; };      // so far away only the edge that faces the light can be told from the rest
          for (int y = SEA + 9; y < H; y++) for (int x = 0; x < W; x++) if (in(x, y)) { const bool knob = a.c[(size_t)y * W + x] == FARR[3] && y % 4 != 1; k.put(x, y, 0, !in(x - 1, y - 1) ? FARR[3] : !in(x - 2, y - 4) || (((x + y) & 1) && (!in(x - 4, y - 8) || knob)) ? FARR[2] : FARR[1]); } } k.bias = 0;
        const Hue f = { { FARR[1], FARR[2], FARR[3], FARR[3] }, md(0x002) }; staghorn(k, m - s * 24, 140, 12, 19, f); staghorn(k, m + s * 12, 141, 12, 13, f); seaFan(k, m - s * 52, 178, 14, 17, f); fingers(k, m - s * 5, 134, 9, 9, f); staghorn(k, m + s * 44, 181, 14, 15, f); tubes(k, m + s * 84, 178, 14, 15, f); fingers(k, m - s * 78, 189, 14, 11, f); k.ink(md(0x002), 9);
        for (int y = SEA; y < H; y++) for (int x = 0; x < W; x++) { const size_t i = (size_t)y * W + x; if (k.c[i] != NONE_ && !bands(sat((y - 170) / 24.f), x, y)) back[i] = k.c[i]; }      // it is lost in the dark further down
    }
    void reef(int level) {
        Rng g(level * 31 + 5); Clay k; static const Grow TALL[] = { staghorn, tubes, seaFan }, MID[] = { fingers, table, staghorn }, LOW[] = { brain, anemone }; const Hue* HUE[] = { &PINK, &ORANGE, &GREEN, &VIOLET }; for (int i = 3; i > 0; i--) std::swap(HUE[i], HUE[g.i(i + 1)]); const int a = level % 3, b = level / 2 % 3, c = level & 1;
        for (int y = 186; y < H; y++) for (int x = 72; x < W; x++) {      // sand, with ripples that lie closer together far away
            const int top = 187 + (int)roundf(1.3f * sinf(x * .045f + level)); if (y < top) continue; const int d = y - top; const float wave = sinf(d * d * .10f + d * 1.1f + 1.4f * sinf(x * .06f + d * .5f) + x * .012f); u32 q = STONE[2]; if (d == 0 || (d == 1 && ((x + y) & 1))) q = STONE[3]; else if (wave > .82f) q = STONE[3]; else if (wave < -.72f || (wave < -.45f && ((x + y) & 1))) q = STONE[1]; front[(size_t)y * W + x] = q;
        }
        // right: high outside, low inside
        auto stone = [&](float x, float y, float z, float w, float h) { k.bias = -.20f; k.ball(x, y, z, w, h, 7, STONE, 4, 2.4f); k.bias = 0; }; const float j = g.r(-3, 3);
        stone(308, 180, 0, 21, 22); stone(287, 187, 12, 19, 18); stone(264, 195, 44, 17, 13); stone(243, 201, 66, 13, 8); stone(303, 203, 88, 21, 13); stone(279, 205, 96, 13, 9);
        TALL[a](k, 302, 163, 12, a == 0 ? 25.f : 28.f, *HUE[0]); TALL[(a + 2) % 3](k, 279 + j, 173, 24, (a + 2) % 3 == 1 ? 21.f : 20.f, *HUE[1]); MID[b](k, 262 + j, 186, 58, b == 0 ? 16.f : b == 1 ? 15.f : 15.f, *HUE[2]); LOW[c](k, 244, 196, 78, c ? 11.f : 9.f, *HUE[3]); LOW[!c](k, 299 + j, 192, 104, c ? 11.f : 12.f, *HUE[2]); MID[(b + 1) % 3](k, 282, 188, 66, 12, *HUE[3]); buttons(k, 272, 194, 114, 9, *HUE[0]);
        // left: at the foot of the cliff, smaller
        stone(84, 188, 0, 13, 15); stone(100, 196, 24, 16, 12); stone(121, 202, 44, 12, 8); stone(85, 204, 66, 14, 10);
        TALL[(a + 1) % 3](k, 86, 176, 12, (a + 1) % 3 == 1 ? 23.f : 19.f, *HUE[2]); MID[(b + 2) % 3](k, 105 + j, 187, 38, 14, *HUE[3]); LOW[c](k, 121, 197, 60, c ? 10.f : 8.f, *HUE[0]); LOW[!c](k, 85, 197, 82, 9, *HUE[1]); buttons(k, 104, 194, 84, 8, *HUE[1]);
        k.ink(md(0x101), 2.6f); for (int y = SEA; y < H; y++) for (int x = 73; x < W; x++) if (k.c[(size_t)y * W + x] != NONE_) front[(size_t)y * W + x] = k.c[(size_t)y * W + x];
        const int x0 = 134 + g.i(20); stamp(front, STAR_FISH, x0 + 30 + g.i(24), 189); stamp(front, SCALLOP, x0 + 68, 192); stamp(front, PEBBLE, x0 + 4, 194); stamp(front, PEBBLE, x0 + 9, 192); stamp(front, PEBBLE, x0 + 82, 190);
        weeds.clear(); for (int q = 0; q < 2; q++) { const int x = q ? 214 + g.i(10) : 130 + g.i(8); static const int DX[] = { -6, -3, 0, 3, 5 }, HH[] = { 11, 19, 26, 16, 9 }; for (int i = 0; i < 5; i++) weeds.push_back({ x + DX[i], 190 + (i & 1), HH[q ? 4 - i : i] + g.i(3) }); }
    }
    void cliff() {
        // basalt: columns with six sides, of which three are seen. The ones in front have broken off, lower and lower to the right
        static const u32 DRY[] = { md(0x101), md(0x212), md(0x223), md(0x333), md(0x444), md(0x665) }; Clay k; static const int COL[][4] = {      // x, top, width, how much darker
            { -3, 33, 8, 0 }, { 5, 33, 6, 1 }, { 11, 33, 7, 0 }, { 17, 50, 8, 0 }, { 25, 50, 7, 1 }, { 32, 50, 9, 0 }, { 41, 50, 8, 0 },
            { -2, 66, 7, 0 }, { 12, 72, 8, 0 }, { 5, 61, 7, 0 }, { 28, 84, 8, 0 }, { 20, 91, 8, 0 }, { 44, 97, 8, 0 }, { 36, 106, 9, 0 }, { 0, 103, 8, 0 }, { 8, 112, 8, 0 }, { 50, 124, 8, 0 }, { 27, 128, 8, 0 }, { 16, 136, 9, 0 }, { 43, 141, 9, 0 }, { 57, 151, 8, 0 }, { 34, 156, 9, 0 }, { -3, 149, 9, 0 }, { 5, 163, 8, 0 }, { 51, 167, 9, 0 }, { 64, 175, 8, 0 }, { 23, 172, 9, 0 }, { 13, 180, 9, 0 }, { 42, 181, 9, 0 }, { 59, 188, 9, 0 }, { 32, 190, 9, 0 }, { 0, 187, 8, 0 }, { 50, 194, 8, 0 } };
        static const int GAP[] = { 23, 41, 29, 52, 19, 37, 46, 33 }; int n = 0; for (auto& q : COL) {
            const int a = q[2] * 3 / 10, b = q[2] - 1 - q[2] / 4; int s = n * 3, crack = q[1] + GAP[s & 7]; for (int y = q[1]; y < H; y++) {
                if (y > crack + 1) crack += GAP[++s & 7]; const int d = y - q[1];
                for (int i = 0; i < q[2]; i++) {            // the top is a six-sided face, the cracks go around the edges
                    const bool side = i < a || i >= b, chip = y > crack - 5 && y < crack && i == a - 1 + (s & 1); int c = i < a ? 4 : i < b ? 3 : 2; if (n >= 7 && d < 4) { if (d == 0 && side) { if (i < q[2] - 1) k.put(q[0] + i, y, (float)n, DRY[0]); continue; } if (d < 3 || !side) c = d == 3 ? 4 : 5; } else if (y == crack + (side ? 0 : 1)) c = 1; else if (chip) c = 2;
                    k.put(q[0] + i, y, (float)n, DRY[i == q[2] - 1 ? 0 : std::max(1, c - q[3])]);
                }
            }
            if (n >= 7) { for (int i = a; i < b; i++) k.put(q[0] + i, q[1] - 1, n - .5f, DRY[0]); for (int y = q[1]; y < H; y++) k.put(q[0] - 1, y, n - .5f, DRY[0]); } n++;
        }
        auto wet = [](u32 c, int x, int y) { static const u32 D[] = { md(0x101), md(0x212), md(0x223), md(0x333), md(0x444), md(0x665) }, E[] = { md(0x001), md(0x012), md(0x113), md(0x224), md(0x335), md(0x446) }; int i = 0; while (i < 5 && D[i] != c) i++; const int less = y < 110 ? 0 : y < 118 ? (x + y) & 1 : y < 158 ? 1 : y < 166 ? 1 + ((x + y) & 1) : 2; return E[std::max(i ? 1 : 0, i - less)]; };
        for (int y = 33; y < H; y++) for (int x = 0; x < 72; x++) { const u32 c = k.c[(size_t)y * W + x]; if (c == NONE_ || (y < CLIFF_TOP && x > 18)) continue; front[(size_t)y * W + x] = y < SEA ? c : wet(c, x, y); }
        // the edges they stand on: flat, white from many years of birds, and some grass
        static const u8 DRIP[] = { 2, 2, 3, 7, 3, 2, 2, 1, 2, 2, 5, 2, 2, 1, 1, 2, 3, 9, 4, 2, 2, 2, 1, 2, 2, 2, 6, 3, 2, 1, 2, 2, 2, 4, 8, 2, 2, 1, 1, 2, 2, 5, 3, 2, 2, 1, 2, 2, 1, 1 };
        auto cap = [&](int x0, int x1, int y, int from) { for (int x = x0; x < x1; x++) for (int j = 0; j < DRIP[(x + from) % 50]; j++) front[(size_t)(y + j) * W + x] = j == DRIP[(x + from) % 50] - 1 && j ? md(0x556) : md(0x777); }; cap(0, 17, 33, 21); cap(17, 49, CLIFF_TOP, 0); front[(size_t)34 * W + 17] = md(0x556);
        auto tuft = [&](int x, int y) { static const char* const T[] = { "..a..", "a.b.a", "ab.bc", ".bcb.", nullptr }; for (int j = 0; T[j]; j++) for (int i = 0; T[j][i]; i++) if (T[j][i] != '.' && x + i < 72) front[(size_t)(y + j) * W + x + i] = T[j][i] == 'a' ? md(0x562) : T[j][i] == 'b' ? md(0x352) : md(0x131); }; tuft(27, 47); tuft(6, 58); tuft(13, 69);
        for (auto& q : COL) if (q[1] > SEA) for (int i = 0; i < q[2] - 1; i++) { const int x = q[0] + i, m = 1 + DRIP[(i * 3 + q[1]) % 50] / 2; for (int j = 0; j < m; j++) if (x >= 0 && q[1] + j < H && k.z[(size_t)(q[1] + j) * W + x] == (float)(&q - COL)) front[(size_t)(q[1] + j) * W + x] = j && (j == m - 1 || (i & 1)) ? md(0x023) : md(0x035); }      // weed on what has broken off
    }
    void paint(int level) { if (seed == level) return; seed = level; back.assign((size_t)W * H, 0); front.assign((size_t)W * H, NONE_); sky(level); deep(level); reef(level); cliff(); }

    // what moves: rows of waves that scroll with their own speed, light from above, sea grass
    static void surface(Dots& d, float t) {
        for (int y = 64; y < SEA; y++) { const int r = y - 64, P = 10 + r * 3; const float go = t * (3 + r * 1.3f) * (r & 1 ? 1 : -.7f); const int off = (int)floorf(go) + 4096 + r * 37;
            for (int x = 0; x < W; x++) { const int X = x + off, cell = X / P, in = X % P, h = ((cell & 7) * 5 + r * 3) % 8, L = P * (3 + h % 5) / 9; u32 c = r < 4 ? md(0x336) : r & 1 ? md(0x225) : md(0x336); if (in < L) { const bool end = in < 1 + r / 5 || in >= L - 1 - r / 5; c = end ? md(0x336) : h & 1 ? md(0x557) : r & 1 ? md(0x336) : md(0x557); if (!end && h == 3) c = md(0x667); } else if (r > 5 && in > P - 1 - P / 5 && !(r & 1)) c = md(0x114); d[(size_t)y * W + x] = c; } }
        for (int x = 0; x < W; x++) { const int a = (x + (int)(t * 11) + 64) % 48, b = (x - (int)(t * 7) + 4800) % 31; d[(size_t)(SEA - 1) * W + x] = md(0x777); d[(size_t)SEA * W + x] = a < 26 ? md(0x557) : md(0x236); d[(size_t)(SEA + 1) * W + x] = b < 9 ? md(0x236) : md(0x126); }
    }
    static void rays(Dots& d, float t) {                    // half a step brighter, a quarter where they end
        static const int X[] = { 96, 137, 158, 214, 262, 281 }, B[] = { 13, 7, 17, 11, 6, 15 }, DEEP[] = { 70, 46, 86, 62, 44, 76 };
        for (int i = 0; i < 6; i++) { const float x0 = X[i] + 7 * sinf(t * .23f + i * 1.9f); for (int y = SEA + 2; y < SEA + DEEP[i]; y++) { const int a = (int)floorf(x0 - (y - SEA) * .42f), w = B[i] + (y - SEA) / 9; const bool rare = y > SEA + DEEP[i] * 2 / 3; for (int x = std::max(0, a); x < std::min((int)W, a + w); x++) { u32& q = d[(size_t)y * W + x]; if (q == water(x, y, 0)) q = water(x, y, rare ? .25f : .5f); } } }
    }
    void grass(Dots& d, float t) const {
        for (auto& w : weeds) { for (int j = 0; j < w.h; j++) { const float q = j / (float)w.h; const int x = w.x + (int)roundf((sinf(t * 1.1f - q * 2.2f + w.x * .13f) * 3.2f + (w.x & 1 ? 1.5f : -1.5f)) * q * q), y = w.y - j, wide = q < .7f ? 2 : 1; for (int i = 0; i < wide; i++) d[(size_t)y * W + x + i] = q > .85f ? md(0x474) : i ? md(0x031) : md(0x153); } }
    }
    void frame(Dots& d, float t) const { d = back; rays(d, t); surface(d, t); for (size_t i = 0; i < d.size(); i++) if (front[i] != NONE_) d[i] = front[i]; grass(d, t); }
};

// for the test: tiles that no Mega Drive could show. Each one may use a single palette; it is cut in two where the palettes change
static str seaFaults(const Sea& s, float t) {
    Dots b = s.back; Sea::rays(b, t); Sea::surface(b, t); auto fits = [](const std::set<u32>& u, const u32* p, size_t n) { for (u32 c : u) if (std::find(p, p + n, c) == p + n) return false; return true; }; str r;
    for (int ty = 0; ty < H; ty += 8) for (int half = 0; half < 2; half++) for (int tx = 0; tx < W; tx += 8) { std::set<u32> A, B; for (int y = ty; y < ty + 8; y++) if ((y >= SEA) == (half == 1)) for (int x = tx; x < tx + 8; x++) { B.insert(b[(size_t)y * W + x]); if (s.front[(size_t)y * W + x] != NONE_) A.insert(s.front[(size_t)y * W + x]); }
        const bool okB = half ? fits(B, SEA0, std::size(SEA0)) : fits(B, AIR0, std::size(AIR0)), okA = half ? fits(A, SEA1, std::size(SEA1)) || fits(A, SEA2, std::size(SEA2)) : fits(A, AIR1, std::size(AIR1)); if (!okA) r += " A" + std::to_string(tx) + "," + std::to_string(ty); if (!okB) r += " B" + std::to_string(tx) + "," + std::to_string(ty); }
    return r;
}
}
