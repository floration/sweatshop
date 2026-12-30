// booby_art.h - what lives in Boobies: the birds, the fish, the jellyfish. They are the sprites; the planes behind them are in booby_sea.h.
// The bird is made of ellipses and triangles (BirdPen), so it can be turned to any angle and drawn at any size. All sprites are drawn into a
// layer of their own, and spriteDye gives every dot of it the nearest of the 15 colors that sprites have.
#pragma once
#include "booby_sea.h"

namespace bb {
static float dith(int x, int y) { static const u8 B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return (B[(y & 3) * 4 + (x & 3)] + .5f) / 16; }      // for the title
struct Ramp { u32 c[3]; };                                  // dark, normal, light

// ------------------------------------------------------------------ the bird: a blue-footed booby, Sula nebouxii
static const Ramp WHITE_ = { { md(0x445), md(0x777), md(0x777) } }, BROWN = { { md(0x211), md(0x321), md(0x432) } }, DARKB = { { md(0x211), md(0x211), md(0x321) } }, HEAD = { { md(0x432), md(0x654), md(0x777) } }, BILL = { { md(0x024), md(0x445), md(0x777) } }, FEET = { { md(0x024), md(0x036), md(0x157) } };
struct BirdPen {
    int n; std::vector<u32> c; float s, ca, sa; bool mirror;
    BirdPen(float scale, float angle, bool m = false) : n(2 * (int)(27 * scale) + 6), c((size_t)n * n, 0), s(scale), ca(cosf(angle)), sa(sinf(angle)), mirror(m) {}
    template <class F> void each(F f) {                     // f(u, v): the place in the units of the bird, v goes down
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const float X = (x + .5f - n / 2.f) / s, Y = (y + .5f - n / 2.f) / s; float u = X * ca + Y * sa, v = -X * sa + Y * ca; if (mirror) v = -v; f(u, v, c[(size_t)y * n + x], x, y); }
    }
    void put(u32& d, const Ramp& r, float nu, float nv, int x, int y) const { if (mirror) nv = -nv; const float nx = nu * ca - nv * sa, ny = nu * sa + nv * ca, l = -.45f * nx - .80f * ny, k = l + ((x + y) & 1 ? .08f : -.08f); d = 0xFF000000 | r.c[k > .42f ? 2 : k > -.30f ? 1 : 0]; }
    void el(float cu, float cv, float a, float b, const Ramp& r, float turn = 0) {
        const float ct = cosf(turn), st = sinf(turn); each([&](float u, float v, u32& d, int x, int y) { const float p = ((u - cu) * ct + (v - cv) * st) / a, q = (-(u - cu) * st + (v - cv) * ct) / b; if (p * p + q * q <= 1) put(d, r, p * ct - q * st, p * st + q * ct, x, y); });
    }
    void tri(Pt a, Pt b, Pt c_, const Ramp& r) {
        const float lo = std::min({ a.y, b.y, c_.y }), hi = std::max({ a.y, b.y, c_.y }); auto side = [](Pt p, Pt q, float u, float v) { return (q.x - p.x) * (v - p.y) - (q.y - p.y) * (u - p.x); };
        each([&](float u, float v, u32& d, int x, int y) { const float i = side(a, b, u, v), j = side(b, c_, u, v), k = side(c_, a, u, v); if ((i >= 0 && j >= 0 && k >= 0) || (i <= 0 && j <= 0 && k <= 0)) put(d, r, 0, (v - lo) / std::max(.1f, hi - lo) * 2 - 1, x, y); });
    }
    void eye(float u, float v, bool shut) { dot(u, v, shut ? md(0x211) : md(0x761)); dot(u + 1.05f / s, v, shut ? md(0x211) : md(0x001)); }
    void dot(float u, float v, u32 col) { if (mirror) v = -v; const int x = (int)(n / 2.f + (u * ca - v * sa) * s), y = (int)(n / 2.f + (u * sa + v * ca) * s); if (x >= 0 && y >= 0 && x < n && y < n) c[(size_t)y * n + x] = 0xFF000000 | col; }
    void onto(float X, float Y, int below = 1 << 20) const {   // with a dark line around it. below: nothing under this row
        const int x0 = (int)floorf(X + .5f) - n / 2, y0 = (int)floorf(Y + .5f) - n / 2; auto on = [&](int x, int y) { return x >= 0 && y >= 0 && x < n && y < n && c[(size_t)y * n + x] >> 24; };
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { if (y0 + y >= below) return; if (on(x, y)) dot1(x0 + x, y0 + y, c[(size_t)y * n + x] & 0xFFFFFF); else if (on(x - 1, y) || on(x + 1, y) || on(x, y - 1) || on(x, y + 1)) dot1(x0 + x, y0 + y, md(0x001)); }
    }
};
// sitting, looking to the right. X, Y: where it stands. fat: fish it has had
static void sitting(float X, float Y, float scale, int ate, bool shut = false, float nod = 0, bool feet = true, int below = 1 << 20) {
    BirdPen p(scale, 0); const float f = std::min(6, ate) * .75f, o = 11;   // o: the middle of the pen is higher than the feet
    p.tri({ -4 - f, -6 + o }, { -13 - f, -1.5f + o }, { -3, -1.8f + o }, DARKB); if (feet) { p.el(-2.4f, -.9f + o, 3.4f, 1.5f, FEET); p.el(3.4f, -.7f + o, 3.6f, 1.6f, FEET); }
    p.el(.4f, -8.4f + o, 6 + f, 6.9f + f * .35f, WHITE_); p.el(1.6f, -14.6f + o, 3.5f, 4.6f, HEAD, -.15f); p.el(-2.6f - f * .6f, -8.4f + o, 4.2f + f * .4f, 6 + f * .2f, BROWN, .35f); p.el(-4 - f * .7f, -6.4f + o, 2.6f + f * .2f, 5, DARKB, .55f);
    p.tri({ 5, -21.2f + o + nod }, { 14.5f, -16.9f + o + nod }, { 5, -16.6f + o + nod }, BILL); p.el(2.6f, -18.8f + o + nod, 4.1f, 3.9f, HEAD); p.eye(4.2f, -19.4f + o + nod, shut); p.onto(X, Y - o * scale, below);
}
// in the air and under water: like a dart. It looks where it goes
static void diving(float X, float Y, float angle, float scale, int ate, float flap, bool stung = false) {
    const bool left = cosf(angle) < 0; BirdPen p(scale, angle, left); const float f = std::min(6, ate) * .7f;
    if (flap > 0) p.tri({ 3, -1 }, { -5 - 3 * flap, -4 - 11 * flap }, { -8, -1 }, DARKB);
    p.tri({ -8, -1.8f }, { -18, .2f }, { -8, 2.2f }, DARKB); p.el(-10.5f, 3 + f * .3f, 3.8f, 1.5f, FEET, .2f); p.el(-1, .6f, 9.6f, 4.3f + f, WHITE_); p.el(-2.4f, -1.7f - f * .5f, 8.8f, 2.7f, BROWN); if (flap <= 0) p.el(-5, -1.2f - f * .5f, 7.6f, 2, DARKB, -.06f);
    p.tri({ 10.6f, -2.8f }, { 20.5f, .7f }, { 10.4f, 2.2f }, BILL); p.el(8.4f, -.5f, 4, 3.7f, HEAD); p.eye(9.4f, -1.2f, stung); if (flap > 0) p.tri({ 2, 0 }, { -3 - 4 * flap, -3 - 9 * flap }, { -7, 1 }, BROWN);
    p.onto(X, Y);
}

// ------------------------------------------------------------------ fish, jellyfish. Rows of dots, looking to the right
static u32 fishDye(char c) { switch (c) { case 'K': return md(0x001); case 'W': return md(0x777); case 'R': return md(0x711); case 'r': return md(0x413); case 'Y': return md(0x761); case 'O': return md(0x711); case 'C': return md(0x157); case 'c': return md(0x036); case 'G': return md(0x264); case 'g': return md(0x024); case 'P': return md(0x735); case 'p': return md(0x413); } return 0; }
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
// two pictures of the bell, wide and narrow; the arms hang from it and follow a little later
static const char* const BELL[2][11] = {
    { ".....KKKKKKK.....", "...KKPPPPPPPKK...", "..KPPWWPPPPPPPK..", ".KPPWWPPPPPPPPpK.", ".KPWWPPPpPPpPPpK.", "KPPWPPpPPPPPpPPpK", "KPPPPPpPPPPPpPPpK", "KPPPPPPPPPPPPPppK", "KWPpPWPpPWPpPWPpK", ".KpKpKpKpKpKpKpK.", nullptr },
    { "......KKKKK......", "....KKPPPPPKK....", "...KPPWWPPPPPK...", "...KPWWPPPPPpK...", "..KPPWPPpPpPPpK..", "..KPWPPpPPPpPpK..", "..KPPPPpPPPpPpK..", "..KPPPPPPPPPPpK..", "..KWPpPWPpPWPpK..", "...KpKpKpKpKpK...", nullptr } };
static void jellyfish(float X, float Y, float t) {
    const int x0 = (int)floorf(X), y0 = (int)floorf(Y); const float beat = sinf(t * 2.2f);
    for (int i = -2; i <= 2; i++) { const bool arm = i == 1 || i == -1; const int n = arm ? 11 : 15 - abs(i) * 2; for (int j = 0; j < n; j++) { const int x = x0 + i * 3 + (int)roundf(sinf(j * .55f - t * 3 + i) * (.4f + j * .09f)), y = y0 + 2 + j; if (arm) { dot1(x, y, md(0x735)); dot1(x + 1, y, j & 1 ? md(0x777) : md(0x413)); } else dot1(x, y, j % 3 == 2 ? md(0x735) : md(0x413)); } }
    const char* const* a = BELL[beat < -.1f]; for (int y = 0; a[y]; y++) for (int x = 0; a[y][x]; x++) if (a[y][x] != '.') dot1(x0 - 8 + x, y0 - 7 + y, fishDye(a[y][x]));
}
}
