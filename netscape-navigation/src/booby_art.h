// booby_art.h - what Boobies looks like: a console game of 1992. Few colors, checkerboard shades, a hard line where the water begins.
// The bird is made of ellipses and triangles (BirdPen), so it can be turned to any angle and drawn at any size. The sea is painted once
// for each level, the surface and everything alive is drawn new for every picture.
#pragma once
#include "booby_play.h"

namespace bb {
static float dith(int x, int y) { static const u8 B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return (B[(y & 3) * 4 + (x & 3)] + .5f) / 16; }
template <size_t N> static u32 stepOf(const u32 (&c)[N], float v, int x, int y) { const float q = sat(v) * (N - 1); return c[std::min<int>(N - 1, (int)(q + dith(x, y)))]; }
struct Ramp { u32 c[3]; };                                  // dark, normal, light

// ------------------------------------------------------------------ the bird: a blue-footed booby, Sula nebouxii
static const Ramp WHITE_ = { { 0x9098C0, 0xE8E8F0, 0xFFFFFF } }, BROWN = { { 0x3C2420, 0x684838, 0x987058 } }, DARKB = { { 0x281818, 0x4C3028, 0x745040 } }, HEAD = { { 0x806450, 0xC8AC8C, 0xF0DCC0 } }, BILL = { { 0x405878, 0x7890B0, 0xB0C8E0 } }, FEET = { { 0x0858A8, 0x18A0E8, 0x78E0FF } };
struct BirdPen {
    int n; std::vector<u32> c; float s, ca, sa; bool mirror;
    BirdPen(float scale, float angle, bool m = false) : n(2 * (int)(27 * scale) + 6), c((size_t)n * n, 0), s(scale), ca(cosf(angle)), sa(sinf(angle)), mirror(m) {}
    template <class F> void each(F f) {                     // f(u, v): the place in the units of the bird, v goes down
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const float X = (x + .5f - n / 2.f) / s, Y = (y + .5f - n / 2.f) / s; float u = X * ca + Y * sa, v = -X * sa + Y * ca; if (mirror) v = -v; f(u, v, c[(size_t)y * n + x], x, y); }
    }
    void put(u32& d, const Ramp& r, float nu, float nv, int x, int y) const { if (mirror) nv = -nv; const float nx = nu * ca - nv * sa, ny = nu * sa + nv * ca, l = -.45f * nx - .80f * ny, k = l + (dith(x, y) - .5f) * .5f; d = 0xFF000000 | r.c[k > .42f ? 2 : k > -.30f ? 1 : 0]; }
    void el(float cu, float cv, float a, float b, const Ramp& r, float turn = 0) {
        const float ct = cosf(turn), st = sinf(turn); each([&](float u, float v, u32& d, int x, int y) { const float p = ((u - cu) * ct + (v - cv) * st) / a, q = (-(u - cu) * st + (v - cv) * ct) / b; if (p * p + q * q <= 1) put(d, r, p * ct - q * st, p * st + q * ct, x, y); });
    }
    void tri(Pt a, Pt b, Pt c_, const Ramp& r) {
        const float lo = std::min({ a.y, b.y, c_.y }), hi = std::max({ a.y, b.y, c_.y }); auto side = [](Pt p, Pt q, float u, float v) { return (q.x - p.x) * (v - p.y) - (q.y - p.y) * (u - p.x); };
        each([&](float u, float v, u32& d, int x, int y) { const float i = side(a, b, u, v), j = side(b, c_, u, v), k = side(c_, a, u, v); if ((i >= 0 && j >= 0 && k >= 0) || (i <= 0 && j <= 0 && k <= 0)) put(d, r, 0, (v - lo) / std::max(.1f, hi - lo) * 2 - 1, x, y); });
    }
    void eye(float u, float v, bool shut) {
        if (s >= 1.6f && !shut) { static const Ramp Y = { { 0xC89810, 0xF8D838, 0xFFF090 } }, K = { { 0x080808, 0x080808, 0x080808 } }, L = { { 0xFFFFFF, 0xFFFFFF, 0xFFFFFF } }; el(u, v, 1.6f, 1.6f, Y); el(u + .3f, v, .85f, .85f, K); el(u - .1f, v - .4f, .3f, .3f, L); return; }
        dot(u, v, shut ? 0x281818 : 0xFFF070); dot(u + 1.05f / s, v, shut ? 0x281818 : 0x080808);
    }
    void dot(float u, float v, u32 col) { if (mirror) v = -v; const int x = (int)(n / 2.f + (u * ca - v * sa) * s), y = (int)(n / 2.f + (u * sa + v * ca) * s); if (x >= 0 && y >= 0 && x < n && y < n) c[(size_t)y * n + x] = 0xFF000000 | col; }
    void onto(float X, float Y, float wet = 0, int below = 1 << 20) const {   // with a dark line around it. below: nothing under this row
        const int x0 = (int)floorf(X + .5f) - n / 2, y0 = (int)floorf(Y + .5f) - n / 2; auto on = [&](int x, int y) { return x >= 0 && y >= 0 && x < n && y < n && c[(size_t)y * n + x] >> 24; };
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { if (y0 + y >= below) return; if (on(x, y)) dot1(x0 + x, y0 + y, mixu(c[(size_t)y * n + x] & 0xFFFFFF, 0x2838B0, wet)); else if (on(x - 1, y) || on(x + 1, y) || on(x, y - 1) || on(x, y + 1)) dot1(x0 + x, y0 + y, 0x10102C); }
    }
};
// sitting, looking to the right. X, Y: where it stands. fat: fish it has had
static void sitting(float X, float Y, float scale, int ate, bool shut = false, float nod = 0, bool feet = true, int below = 1 << 20) {
    BirdPen p(scale, 0); const float f = std::min(6, ate) * .75f, o = 11;   // o: the middle of the pen is higher than the feet
    p.tri({ -4 - f, -6 + o }, { -13 - f, -1.5f + o }, { -3, -1.8f + o }, DARKB); if (feet) { p.el(-2.4f, -.9f + o, 3.4f, 1.5f, FEET); p.el(3.4f, -.7f + o, 3.6f, 1.6f, FEET); }
    p.el(.4f, -8.4f + o, 6 + f, 6.9f + f * .35f, WHITE_); p.el(1.6f, -14.6f + o, 3.5f, 4.6f, HEAD, -.15f); p.el(-2.6f - f * .6f, -8.4f + o, 4.2f + f * .4f, 6 + f * .2f, BROWN, .35f); p.el(-4 - f * .7f, -6.4f + o, 2.6f + f * .2f, 5, DARKB, .55f);
    p.tri({ 5, -21.2f + o + nod }, { 14.5f, -16.9f + o + nod }, { 5, -16.6f + o + nod }, BILL); p.el(2.6f, -18.8f + o + nod, 4.1f, 3.9f, HEAD); p.eye(4.2f, -19.4f + o + nod, shut); p.onto(X, Y - (o - 0) * scale, 0, below);
}
// in the air and under water: like a dart. It looks where it goes
static void diving(float X, float Y, float angle, float scale, int ate, float flap, float wet, bool stung = false) {
    const bool left = cosf(angle) < 0; BirdPen p(scale, angle, left); const float f = std::min(6, ate) * .7f;
    if (flap > 0) p.tri({ 3, -1 }, { -5 - 3 * flap, -4 - 11 * flap }, { -8, -1 }, DARKB);
    p.tri({ -8, -1.8f }, { -18, .2f }, { -8, 2.2f }, DARKB); p.el(-10.5f, 3 + f * .3f, 3.8f, 1.5f, FEET, .2f); p.el(-1, .6f, 9.6f, 4.3f + f, WHITE_); p.el(-2.4f, -1.7f - f * .5f, 8.8f, 2.7f, BROWN); if (flap <= 0) p.el(-5, -1.2f - f * .5f, 7.6f, 2, DARKB, -.06f);
    p.tri({ 10.6f, -2.8f }, { 20.5f, .7f }, { 10.4f, 2.2f }, BILL); p.el(8.4f, -.5f, 4, 3.7f, HEAD); p.eye(9.4f, -1.2f, stung); if (flap > 0) p.tri({ 2, 0 }, { -3 - 4 * flap, -3 - 9 * flap }, { -7, 1 }, BROWN);
    p.onto(X, Y, wet);
}

// ------------------------------------------------------------------ fish, jellyfish. Rows of dots, looking to the right
static u32 fishDye(char c) { switch (c) { case 'K': return 0x101028; case 'W': return 0xFFFFFF; case 'R': return 0xE83838; case 'r': return 0x981838; case 'Y': return 0xFFE040; case 'O': return 0xF09020; case 'C': return 0x90E8F8; case 'c': return 0x3890C8; case 'G': return 0x58D868; case 'g': return 0x188858; case 'P': return 0xF878C8; case 'p': return 0xA83898; } return 0; }
static const char* const FISH[5][9] = {
    { "....rRRRr....", "r..RWRRWRRr..", "RrRRWRRWRRRR.", "RRRRWRRWRWKRR", "RrRRWRRWRRRR.", "r..rWrrWrrr..", "....rrrrr....", nullptr },
    { "......YY......", "O...YYYYYY....", "OO.YYYKYYYYY..", "OYYYYYKYYYWKY.", "OO.OYYKYYYYYY.", "O...OYKYYYO...", "......OO......", nullptr },
    { "......cc.....", "c...CCCCCC...", "cc.CWWWWWWCC.", "ccCCCCCCCCWKC", "cc.cccccccCC.", "c...cccccc...", nullptr },
    { ".....gGg.....", "g..GGGGGGG...", "Gg.GPPGPPGGG.", "GGGPPGPPGGWKG", "Gg.GPPGPPGGG.", "g..gggggggg..", ".....ggg.....", nullptr },
    { "....p..p.....", "p..PPPPPPp...", "PpPPWPPWPPPP.", "PPPPPPPPPWKPP", "PpPPWPPWPPPP.", "p..pppppppp..", "....p..p.....", nullptr } };
static void swim(int kind, float X, float Y, bool right, float t) {
    const char* const* a = FISH[kind]; int rows = 0; while (a[rows]) rows++; const int w = (int)strlen(a[0]), x0 = (int)floorf(X - w / 2.f + .5f), y0 = (int)floorf(Y - rows / 2.f + .5f);
    auto at_ = [&](int x, int y) { if (x < 0 || y < 0 || y >= rows || x >= (int)strlen(a[y])) return '.'; return a[y][x]; };
    for (int y = -1; y <= rows; y++) for (int x = -1; x <= w; x++) { const int wag = x < 3 ? (int)roundf(sinf(t * 9 + X * .1f) * .8f) : 0; char c = at_(x, y - wag); if (c == '.') { if (at_(x - 1, y - wag) == '.' && at_(x + 1, y - wag) == '.' && at_(x, y - 1 - wag) == '.' && at_(x, y + 1 - wag) == '.') continue; c = 'K'; } dot1(x0 + (right ? x : w - 1 - x), y0 + y, fishDye(c)); }
}
static void jellyfish(float X, float Y, float t) {
    static const u32 C[] = { 0x782878, 0xC050B0, 0xF898E0, 0xFFE0FF }; const float open = 1 + .10f * sinf(t * 2.2f); const int x0 = (int)X, y0 = (int)Y;
    for (int i = -2; i <= 2; i++) for (int j = 0; j < 11; j++) dot1(x0 + i * 2 + (int)roundf(1.4f * sinf(j * .7f + t * 3 + i)), y0 + 1 + j, j & 1 ? C[1] : C[2]);
    for (int y = -7; y <= 1; y++) for (int x = -9; x <= 9; x++) { const float u = x / (7.6f * open), v = y / 7.f, d = u * u + v * v; if (d <= 1) dot1(x0 + x, y0 + y, y == 1 ? C[0] : stepOf(C, .75f - .5f * u - .6f * (v + .6f), x0 + x, y0 + y)); }
}

// ------------------------------------------------------------------ the sea, painted once for each level
static float hills(float x, float s, int seed) { return bNoise(x / s, 7.3f + seed, 71 + seed); }
static void branch(float x, float y, float a, float len, float w, const u32* c, int deep, Rng& g, bool ghost) {
    const int n = std::max(2, (int)len); for (int i = 0; i < n; i++) { const float px = x + cosf(a) * i, py = y - sinf(a) * i; for (int k = 0; k <= (int)w; k++) { const int X = (int)(px - w / 2 + k), Y = (int)py; if (ghost && (X + Y) & 1) continue; dot1(X, Y, ghost ? c[0] : k == 0 ? c[2] : k == (int)w && w >= 1 ? c[0] : c[1]); } }
    if (deep <= 0) return; const int kids = 2 + g.ch(.35f); for (int i = 0; i < kids; i++) branch(x + cosf(a) * n * g.r(.6f, 1), y - sinf(a) * n * g.r(.6f, 1), a + (i - (kids - 1) / 2.f) * g.r(.5f, .9f), len * g.r(.6f, .85f), std::max(0.f, w - 1), c, deep - 1, g, ghost);
}
static void tube(float x, float y, int h, int r, const u32* c) {
    for (int j = 0; j < h; j++) for (int i = -r; i <= r; i++) dot1((int)x + i, (int)y - j, stepOf(*(const u32(*)[3])c, .85f - (i + r) / (2.f * r + .01f) * .9f, (int)x + i, (int)y - j));
    for (int j = -1; j <= 1; j++) for (int i = -r; i <= r; i++) if (i * i / (float)(r * r + .1f) + j * j / 2.f <= 1.1f) dot1((int)x + i, (int)y - h + j, j < 0 || i == -r ? c[2] : 0x180828);
}
static void brain(float x, float y, float r, const u32* c, int seed) { for (int j = (int)-r; j <= 1; j++) for (int i = (int)-r; i <= r; i++) { const float d = (i * i + j * j * 1.3f) / (r * r); if (d > 1) continue; const float worm = bNoise((x + i) * .33f, (y + j) * .33f, 300 + seed); const int X = (int)x + i, Y = (int)y + j; dot1(X, Y, fabsf(worm - .5f) < .05f ? c[0] : stepOf(*(const u32(*)[3])c, .75f - .45f * i / r + .5f * -j / r - .35f, X, Y)); } }
static void anemone(float x, float y, const u32* c, Rng& g) { for (int i = 0; i < 9; i++) { const float a = PI_ / 2 + (i - 4) * .27f; const int n = 7 + g.i(4); for (int k = 0; k < n; k++) dot1((int)(x + cosf(a) * k + sinf(k * .7f + i) * .8f), (int)(y - sinf(a) * k), k > n - 3 ? c[2] : k > 3 ? c[1] : c[0]); } }
static const u32 REEF[][3] = { { 0xA02818, 0xE86028, 0xFFB058 }, { 0x982068, 0xE050A0, 0xFFA8D8 }, { 0x98701C, 0xE8C038, 0xFFF098 }, { 0x187048, 0x40C070, 0xA8F8A0 }, { 0x582898, 0x9060E0, 0xD0B0FF }, { 0x881838, 0xD83050, 0xFF8890 } };
static float cliffAt(int y) { return CLIFF - 1.5f + 3.5f * bNoise(y * .13f, 2, 55) + (y > SEA ? (y - SEA) * .12f : 0); }

static void rock(int x, int y, float in) {                  // in: how far from the edge
    static const u32 DRY[] = { 0x2C2430, 0x584850, 0x887470, 0xB8A490 }, WET[] = { 0x080840, 0x182070, 0x303C98, 0x5868B8 }; const float n = .6f * bNoise(x * .11f, y * .21f, 56) + .4f * bNoise(x * .31f, y * .42f, 57), up = bNoise(x * .11f, (y + 2) * .21f, 56); const float v = .2f + n * .7f + (up - bNoise(x * .11f, y * .21f, 56)) * 1.8f - sat(1 - in / 3) * .35f;
    dot1(x, y, y >= SEA ? stepOf(WET, v - (y - SEA) / 260.f, x, y) : stepOf(DRY, v, x, y));
}
struct Sea {
    int seed = -1; Dots c;
    void paint(int level) {
        if (seed == level) return; seed = level; c.assign((size_t)W * H, 0); Surf s = { c.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &s; Rng g(level * 31 + 5); const int k = level % 97;
        static const u32 SKY[] = { 0x3058B8, 0x4470CC, 0x5C88DC, 0x80A8EC }, CLOUD[] = { 0x7888D0, 0xA8B0E8, 0xD8DCF8, 0xFFFFFF }, DEEP[] = { 0x04042C, 0x080848, 0x0C0C68, 0x141490, 0x2028B0 };
        for (int y = 0; y < SEA; y++) for (int x = 0; x < W; x++) dot1(x, y, stepOf(SKY, y / 62.f, x, y));
        for (int x = 0; x < W; x++) {                        // the bank of clouds, and a few alone
            const float top = 54 - 13 * hills((float)x, 34, k) - 7 * hills((float)x, 11, k + 9) - 3 * hills((float)x, 4, k + 3); for (int y = (int)top; y < 66; y++) { const float d = (y - top) / (66 - top), n = bNoise(x * .10f, y * .22f, 80 + k); dot1(x, y, stepOf(CLOUD, 1.05f - d * .75f + (n - .5f) * 1.1f, x, y)); }
            for (int y = 10; y < 36; y++) { const float n = bNoise(x * .035f, y * .16f, 90 + k) - .62f; if (n * 6 > dith(x, y)) dot1(x, y, n > .10f ? CLOUD[3] : CLOUD[2]); }
        }
        for (int y = SEA; y < H; y++) for (int x = 0; x < W; x++) dot1(x, y, stepOf(DEEP, .92f - (y - SEA) / 92.f + .12f * (bNoise(x * .02f, y * .05f, 60) - .5f), x, y));
        // far away: a reef that is only a shadow, and rocks
        const u32 ghost1[3] = { 0x2434A8, 0x2434A8, 0x2434A8 }, ghost2[3] = { 0x3448C8, 0x3448C8, 0x3448C8 };
        for (int x = 0; x < W; x++) for (int y = (int)(FLOOR - 4 - 46 * std::max(0.f, hills((float)x, 46, k + 20) - .42f) * 2); y < H; y++) if ((x + y) & 1) dot1(x, y, 0x141C80);
        for (int i = 0; i < 9; i++) branch(g.r(66, W), FLOOR - g.r(2, 22), PI_ / 2 + g.r(-.2f, .2f), g.r(8, 17), 1, i & 1 ? ghost1 : ghost2, 4, g, true);
        // the ground, and what grows in the corners
        static const u32 SAND[] = { 0x100C48, 0x282468, 0x504890, 0x8878B0 }; for (int x = 0; x < W; x++) { const int y0 = FLOOR + 4 - (int)(5 * hills((float)x, 24, k + 40)); for (int y = y0; y < H; y++) dot1(x, y, stepOf(SAND, y == y0 ? 1.f : .62f - (y - y0) / 22.f + .5f * (bNoise(x * .3f, y * .5f, 61) - .5f), x, y)); }
        auto bush = [&](float x) { const u32* q = REEF[g.i(6)]; const float y = FLOOR + 3 + g.r(0, 6); switch (g.i(5)) { case 0: branch(x, y, PI_ / 2, g.r(6, 10), 2, q, 3, g, false); break; case 1: for (int i = 0; i < 3 + g.i(3); i++) tube(x + i * 5 - 7, y + g.i(3), 7 + g.i(13), 2, q); break; case 2: brain(x, y + 1, g.r(6, 10), q, g.i(90)); break; case 3: anemone(x, y, q, g); break; default: branch(x, y, PI_ / 2 + .2f, g.r(4, 7), 1, q, 4, g, false); } };
        for (int i = 0; i < 7; i++) bush(W - 4 - i * 9.f - g.r(0, 5)); for (int i = 0; i < 5; i++) bush(66 + i * 9.f + g.r(0, 5)); for (int i = 0; i < 4; i++) bush(g.r(118, 236));
        // the cliff they live on
        for (int y = 0; y < H; y++) { const float e = cliffAt(y); for (int x = 0; x <= (int)e && x < W; x++) { const bool ledge = y >= 33 && x < 17 + (y - 33) * .3f; if (y >= CLIFF_TOP || ledge) rock(x, y, e - x); } }
        for (int x = 0; x < CLIFF; x++) { const int top = x < 17 ? 33 : CLIFF_TOP; const int n = (int)(1 + 9 * std::max(0.f, bNoise(x * .45f, 1, 58) - .38f)); for (int j = 0; j < n; j++) dot1(x, top + j, j == n - 1 && n > 2 ? 0xC0C0D0 : 0xF4F4F8); }   // it is a place where many birds live
        SF = was;
    }
};
// the surface: seen from the side above, and a hard line where it is cut
static void surface(float t) {
    static const u32 C[] = { 0x3030A0, 0x4848C0, 0x6868D8, 0x9090EC, 0xC8C8FF }; for (int y = 64; y < SEA; y++) { const float near_ = (y - 64) / 14.f, len = 5 + 20 * near_; for (int x = (int)(y >= CLIFF_TOP ? CLIFF : 0); x < W; x++) { const float n = bNoise(x / len + t * .35f * (y & 1 ? 1 : -.6f), y * 1.7f, 62); dot1(x, y, C[clampv((int)(n * 5.4f - .2f), 0, 4)]); } }
    for (int x = CLIFF + 1; x < W; x++) { dot1(x, SEA - 1, 0xE0E8FF); dot1(x, SEA, bNoise(x * .09f + t * .5f, 3, 63) > .5f ? 0x6878E0 : 0x3040C0); }
}
static void lightBelow(float t) { for (int y = SEA + 1; y < SEA + 34; y++) for (int x = CLIFF + 2; x < W; x++) { const float n = bNoise((x - (y - SEA) * .5f) * .045f + t * .10f, 9, 64), k = (n - .60f) * 3 * (1 - (y - SEA) / 34.f); if (k > dith(x, y) && !((x ^ y) & 1)) { u32& d = SF->p[(size_t)y * SF->w + x]; d = mixu(d, 0x5070F0, .55f); } } }

// ------------------------------------------------------------------ the name, as large as it can be
static void bigName(const str& s, int y, int px) {
    Face& F = face(TF_IMPACT, px); const int w = textW(F, s), x = (W - w) / 2; std::vector<u32> m((size_t)W * H); Surf q = { m.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &q; text(F, x, y, s, 1); SF = was;
    auto on = [&](int a, int b) { return a >= 0 && b >= 0 && a < W && b < H && m[(size_t)b * W + a]; }; int y0 = H, y1 = 0; for (int b = 0; b < H; b++) for (int a = 0; a < W; a++) if (on(a, b)) { y0 = std::min(y0, b); y1 = std::max(y1, b); }
    static const u32 C[] = { 0xFFFFFF, 0xB8F0FF, 0x50C0F8, 0x1870D8, 0x2038A0, 0x50C0F8, 0xE0FFFF };
    for (int b = 0; b < H; b++) for (int a = 0; a < W; a++) {
        if (on(a, b)) { const float v = (b - y0) / (float)std::max(1, y1 - y0) + .035f * sinf(a * .11f); dot1(a, b, !on(a - 1, b) || !on(a, b - 1) ? 0xFFFFFF : stepOf(C, v, a, b)); continue; }
        bool edge = false, shade = false; for (int j = -2; j <= 2 && !edge; j++) for (int i = -2; i <= 2; i++) edge |= on(a + i, b + j); for (int i = 1; i <= 5 && !edge; i++) shade |= on(a - i, b - i); if (edge) dot1(a, b, 0x080830); else if (shade) dot1(a, b, 0x101058);
    }
}
}
