// jugo_sarma.h - the record sarma of Jugo's third game: cabbage leaves, what is inside, the skin of the roll as one flat picture that goes
// around it, the judge who is still on it, and the pot at the bottom of the hill. Painted with the brushes of jugo_art.h.
#pragma once
#include <functional>

namespace jugo {
static const Dye CABBAGE[3] = { { rgb(0x4C5414), rgb(0x98A03C), rgb(0xCCD070), rgb(0xFFFFE8), .8f }, { rgb(0x5C5818), rgb(0xACA848), rgb(0xDCD484), rgb(0xFFFFF0), .8f }, { rgb(0x3C4C14), rgb(0x7C9034), rgb(0xB4C460), rgb(0xF8FFD8), .8f } };
static const Dye SUIT_ = { rgb(0x181828), rgb(0x3C3C58), rgb(0x686890), rgb(0xA0A0C8), .1f }, GRAY_HAIR = { rgb(0x606068), rgb(0xA8A8B0), rgb(0xE8E8E8), rgb(0xFFFFFF), 0 }, BOARD = { rgb(0x683C14), rgb(0xA86C30), rgb(0xD8A058), rgb(0xD8A058), 0 };

// ------------------------------------------------------------------ one leaf, wet, with its thick pale veins. r: half of its height. The stalk is below
static void cabbage(Canvas& c, float x, float y, float r, float turn, int seed) {
    const float co = cosf(turn), si = sinf(turn); auto P = [&](float u, float v) { u *= r * .86f; v *= r; return Pt{ x + u * co - v * si, y + u * si + v * co }; }; Rng g(seed); Path edge; for (int i = 0; i < 13; i++) { const float a = i * TAU / 13 + PI_ / 2, k = (i & 1 ? .88f : 1.02f) + g.r(-.06f, .06f); edge.push_back(P(cosf(a) * k, sinf(a) * k)); }
    const Blob leaf(edge, r * .34f); c.put(leaf, CABBAGE[seed % 3], 1.5f); const C3 pale = rgb(0xF8F4C8), low = rgb(0x707828); const float w = r / 26;
    c.hair({ P(.07f, .96f), P(.06f, .1f), P(.08f, -.72f) }, 2.4f * w, .8f, low); for (int k = -1; k <= 1; k += 2) for (int i = 0; i < 3; i++) { const float v = .55f - i * .42f; c.hair({ P(0, v), P(k * .34f, v - .16f), P(k * .68f, v - .44f) }, 1.3f * w, .5f, pale); c.hair({ P(k * .36f, v - .17f), P(k * .60f, v - .16f), P(k * .76f, v - .06f) }, .8f * w, .4f, pale); } c.hair({ P(0, .96f), P(0, .1f), P(.02f, -.74f) }, 2.3f * w, .9f, pale);
}

// ------------------------------------------------------------------ the skin of the roll. x: along it, y: once around it
static const int RW = 130, RH = 300;
static void around(Canvas& c, float y, float r, const std::function<void(float)>& draw) { draw(y); if (y - r < 0) draw(y + RH); if (y + r > RH) draw(y - RH); (void)c; }
static Canvas rollSkin(int gone) {                          // gone: 0 all the leaves are there, 1 some fell off, 2 it is nearly naked
    Canvas c(RW, RH, 1); c.dos = true; Rng g(17); static const u32 MINCE[] = { 0x4C2014, 0x74341C, 0x985030, 0xBC7448, 0xD89868 }; for (int y = 0; y < RH; y++) for (int x = 0; x < RW; x++) dotAt(c, x, y, ramp(MINCE, .45f + (fog(x * .22f, y * .22f, 911, 3) - .5f) * 1.7f, x, y));
    for (int i = 0; i < 420; i++) { const float x = g.r(2, RW - 2.f), y = g.r(3, RH - 3.f), a = g.r(0, PI_); c.hair({ { x - cosf(a) * 2.2f, y - sinf(a) * 2.2f }, { x, y }, { x + cosf(a) * 2.2f, y + sinf(a) * 2.2f } }, 1, .8f, rgb(i % 4 ? 0xF8F0DC : 0xC8B898)); }
    int n = 0; for (int row = 0; row < 6; row++) for (int k = 0; k < 5; k++, n++) { const float x = 5 + k * 30.f + g.r(-4, 4), y = 25 + row * 50.f + (k & 1) * 25 + g.r(-6, 6), r = g.r(29, 35), turn = g.r(-.5f, .5f); if ((n * 7) % 30 < gone * 7) continue; around(c, y, r + 4, [&](float Y) { cabbage(c, x, Y, r, turn, n + 3); }); }
    for (int i = 0; i < 9; i++) { const float x = g.r(12, RW - 12.f), y = g.r(0, RH), r = g.r(3.5f, 7); around(c, y, r * 3, [&](float Y) { const Oval a(x, Y, r, r * .8f), b(x + r, Y + r * .6f, r * .5f, r * .5f), d(x - r * .3f, Y + r * 1.2f, r * .34f, r * .9f); c.group({ &a, &b, &d }, AJVAR, 1); }); }      // the sauce
    for (int k = 0; k < 2; k++) for (int y = 0; y < RH; y++) for (int x = 0; x < 9; x++) { const int q = (x + y) % 6; dotAt(c, (k ? 94 : 28) + x, y, rgb(x == 0 || x == 8 ? 0x20140C : q == 0 ? 0x5C4020 : x < 3 ? 0xF0D8A0 : x < 6 ? 0xC8A060 : 0x98703C)); }
    // the measuring tape. Nobody has had the time to take it off
    for (int x = 3; x < RW - 14; x++) { const int y0 = 22 + x / 16; for (int j = -1; j <= 9; j++) dotAt(c, x, y0 + j, rgb(j < 0 || j > 8 ? 0x181008 : j < (x % 20 == 0 ? 8 : x % 10 == 0 ? 6 : x % 4 == 0 ? 3 : 0) ? (x % 20 == 0 ? 0xD01818 : 0x181008) : j > 6 ? 0xE0A810 : 0xFFE038)); } c.put(Blob({ { RW - 20.f, 18 }, { RW - 3.f, 18 }, { RW - 3.f, 40 }, { RW - 20.f, 40 } }, 7, false), RUBBER, 1.6f); c.put(Oval(RW - 11.5f, 29, 5, 6), WHITE, 1);
    return c;
}

// ------------------------------------------------------------------ the judge, 140 x 212. He has a suit, a list, and no opinion
static void clipboard(Canvas& c, float x, float y, float turn, bool written) {
    const float co = cosf(turn), si = sinf(turn); auto P = [&](float u, float v) { return Pt{ x + u * co - v * si, y + u * si + v * co }; }; c.put(Blob({ P(-21, -27), P(21, -27), P(21, 27), P(-21, 27) }, 6, false), BOARD, 2.2f); c.put(Blob({ P(-17, -20), P(17, -20), P(17, 23), P(-17, 23) }, 4, false), WHITE, 1); c.put(Limb({ P(-7, -25), P(7, -25) }, { 4, 4 }), GOLD, 1.4f); if (written) for (int i = 0; i < 5; i++) c.hair({ P(-12, -12.f + i * 7), P(0, -13.f + i * 7), P(i == 4 ? 0.f : 12.f, -12.f + i * 7) }, 1.2f, 1, rgb(0x283878));
}
static void judge(Canvas& c, int how) {                     // 0 and 1: flat on his back, he writes. 2: he stands, and one arm is up with the sign
    const bool up = how == 2; const float out = up ? 0.f : 12.f; for (int k = 0; k < 2; k++) { const float m = k ? 1.f : -1.f; c.put(Limb({ { 70 + m * 13, 134 }, { 70 + m * (15 + out * .6f), 166 }, { 70 + m * (15 + out), 194 } }, { 14, 12, 9.5f }), SUIT_, 2.8f); c.put(Limb({ { 70 + m * (15 + out), 201 }, { 70 + m * (25 + out), 204 } }, { 7.5f, 7 }), TIRE, 2.2f); }
    if (up) { c.put(Limb({ { 95, 80 }, { 112, 106 }, { 110, 128 } }, { 13, 11, 9 }), SUIT_, 2.6f); clipboard(c, 116, 152, .12f, true); ball(c, 110, 134, 8.5f, 8, SKIN); for (int i = 0; i < 4; i++) c.put(Limb({ { 105.f + i * 5, 135 }, { 106.f + i * 5, 143 } }, { 3.2f, 2.8f }), SKIN, 1.2f); }
    c.put(Blob({ { 70, 62 }, { 98, 70 }, { 104, 100 }, { 98, 144 }, { 70, 150 }, { 42, 144 }, { 36, 100 }, { 42, 70 } }, 30), SUIT_, 3); c.put(Blob({ { 58, 62 }, { 82, 62 }, { 70, 106 } }, 8, false), WHITE, 1.4f); c.put(Blob({ { 66, 66 }, { 74, 66 }, { 76, 94 }, { 70, 102 }, { 64, 94 } }, 5, false), RUBBER, 1.4f); c.hair({ { 58, 64 }, { 62, 88 }, { 70, 108 }, { 70, 146 } }, 1.4f, 1.2f, rgb(0x101018)); c.hair({ { 82, 64 }, { 78, 88 }, { 70, 108 } }, 1.4f, 1.2f, rgb(0x101018)); ball(c, 92, 84, 6, 6, GOLD, 1.4f);
    // his head: neat, gray at the sides, glasses
    const Oval skull(70, 38, 22, 26); for (int k = 0; k < 2; k++) { c.put(Oval(k ? 92.f : 48.f, 40, 5, 7), SKIN, 2); c.put(Oval(k ? 89.f : 51.f, 28, 6, 9), GRAY_HAIR, 1.8f); } c.put(skull, SKIN, 2.8f); for (int i = 0; i < 4; i++) c.hair({ { 50.f + i, 24.f - i * 3 }, { 68, 13.f + i * 2 }, { 90.f - i, 22.f - i } }, 1.4f, .8f, rgb(0x808088));
    for (int k = 0; k < 2; k++) { const float x = k ? 80.f : 60.f; ball(c, x, 38, 8.5f, 8, WHITE, 2); c.fill(Oval(x + (up ? 0 : -1), up ? 38.f : 42.f, 3, 3.4f), BLACK); c.hair({ { x - 7, 26 }, { x, 24.5f }, { x + 7, 26 } }, 1.8f, 1.2f, rgb(0x606068)); } c.hair({ { 67, 38 }, { 73, 38 } }, 1.4f, 1.4f); ball(c, 70, 47, 5, 5.5f, NOSE, 1.6f); c.hair({ { 63, 56 }, { 70, 56.5f }, { 77, 56 } }, 1.6f, 1.3f);
    if (up) { c.put(Limb({ { 34, 74 }, { 34, -44 } }, { 3.4f, 3.4f }), WOODS, 2); c.put(Limb({ { 45, 80 }, { 20, 66 }, { 30, 38 } }, { 13, 11, 8.5f }), SUIT_, 2.6f); c.put(Limb({ { 24, 34 }, { 31, 24 } }, { 5, 4 }), SKIN, 1.6f); for (int i = 0; i < 4; i++) c.put(Limb({ { 26, 33.f - i * 5 }, { 39, 32.f - i * 5 } }, { 4, 3.6f }), SKIN, 1.4f); c.put(Blob({ { -44, -106 }, { 142, -106 }, { 142, -38 }, { -44, -38 } }, 8, false), RUBBER, 3); c.fill(Blob({ { -36, -99 }, { 134, -99 }, { 134, -45 }, { -36, -45 } }, 4, false), WHITE); return; }
    clipboard(c, 76, 114, .10f, true); c.put(Limb({ { 95, 80 }, { 118, 102 }, { 104, 120 } }, { 13, 11, 8.5f }), SUIT_, 2.6f); ball(c, 102, 120, 8, 9, SKIN); for (int i = 0; i < 4; i++) c.put(Limb({ { 102, 113.f + i * 5 }, { 92, 113.f + i * 5 } }, { 3.4f, 3 }), SKIN, 1.2f);      // fingers over the edge of the board
    const float x = how ? 74.f : 62.f, y = how ? 112.f : 106.f; c.put(Limb({ { 45, 80 }, { 22, 106 }, { x - 14, y + 13 } }, { 13, 11, 8.5f }), SUIT_, 2.6f); c.put(Limb({ { x + 4, y - 4 }, { x - 12, y - 18 } }, { 2.6f, 2.6f }), LAMPY, 1.4f); ball(c, x - 8, y + 6, 8, 7.5f, SKIN); for (int i = 0; i < 3; i++) c.put(Limb({ { x - 6, y + 7.f - i * 4 }, { x + 1, y + 3.f - i * 4 } }, { 3.2f, 2.8f }), SKIN, 1.2f);
}

// ------------------------------------------------------------------ the pot at the bottom. PX, PY: the middle of its mouth
static const int PX = 176, PY = 178, PRX = 102, PRY = 20;
static const Dye ENAMEL = { rgb(0x580C10), rgb(0xB82020), rgb(0xE85040), rgb(0xFFE0D0), .9f }, SAUCE_ = { rgb(0x801408), rgb(0xC83014), rgb(0xE85828), rgb(0xFFB880), .3f }; static const u32 SAUCY[] = { 0x801408, 0xA82010, 0xC83014, 0xE04C20, 0xF07840 };
static void potBehind(Canvas& p) {                          // the meadow, the road with the red stripe, and the far side of the pot
    static const u32 DIRT[] = { 0x6C4828, 0x90683C, 0xB08C54, 0xCCAC74, 0xE4CC98 }, GRASS[] = { 0x284818, 0x406C24, 0x609030, 0x88B044 }; for (int y = 49; y < p.h; y++) for (int x = 0; x < p.w; x++) { const float k = (y - 49) / 129.f, u = fabsf(x - PX - 14 * sinf(y * .05f) * (1 - k)) / (5 + 99 * k), n = fog(x * .10f, y * .22f, 931, 3), e = 1 + (n - .5f) * .3f, wet = fog(x * .07f, y * .16f, 935, 3); dotAt(p, x, y, u < e * (.30f + .55f * wet) || (u < 1.7f && wet > .70f) ? ramp(SAUCY, .3f + (n - .5f) * 1.6f, x, y) : u < e ? ramp(DIRT, .45f + (n - .5f) * 1.5f, x, y) : ramp(GRASS, .5f + (n - .5f) * 1.7f, x, y)); }
    p.put(Oval(PX, PY, PRX, PRY), ENAMEL, 3); p.fill(Oval(PX, PY + 1, PRX - 7, PRY - 5), { rgb(0x180808), rgb(0x301010), rgb(0x481818), rgb(0x481818), 0 }); const Oval s(PX, PY + 5, PRX - 11, PRY - 8); for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) if (s.at(x + .5f, y + .5f).d < 0) dotAt(p, x, y, ramp(SAUCY, .5f + (fog(x * .12f, y * .4f, 933, 3) - .5f) * 1.6f, x, y));
}
static void potFront(Canvas& p) {                           // what hides the sarma when it lies in there
    for (int k = 0; k < 2; k++) { const float m = k ? 1.f : -1.f; p.put(Limb({ { PX + m * 96, 194 }, { PX + m * 122, 194 }, { PX + m * 122, 212 }, { PX + m * 92, 214 } }, { 5, 5, 5, 5 }), TIRE, 2); } const float X = PX, Y = PY; const Blob body({ { X - PRX, Y }, { X + PRX, Y }, { X + PRX - 3, Y + 34 }, { X + PRX - 16, Y + 54 }, { X + 40, Y + 60 }, { X - 40, Y + 60 }, { X - PRX + 16, Y + 54 }, { X - PRX + 3, Y + 34 } }, 40); p.put(body, ENAMEL, 3);
    for (int i = 0; i < 11; i++) { const float u = (i - 5) / 5.6f; for (int j = 0; j < 2; j++) p.fill(Oval(X + (PRX - 4) * sinf((u + j * .09f) * PI_ / 2), Y + 34 + j * 13 - 12 * u * u, 5 * cosf(u * 1.3f) + .8f, 4.6f), WHITE, &body); } p.air(X, Y + 62, 110, 16, rgb(0x100808), .9f, body);
    const Oval mouth(X, Y, PRX, PRY), sauce(X, Y + 5, PRX - 11, PRY - 8); for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) { const float d = mouth.at(x + .5f, y + .5f).d; const size_t i = (size_t)y * p.w + x; const float front = y - Y; if (d < -5 || (front < 0 && fabsf(x - X) < PRX + 1)) { p.a[i] = 0; if (d < -5 && front > 6 && sauce.at(x + .5f, y + .5f).d < 0) dotAt(p, x, y, ramp(SAUCY, .55f + (fog(x * .12f, y * .4f, 933, 3) - .5f) * 1.6f, x, y)); } else if (d < 0 && front >= 0) dotAt(p, x, y, rgb(d < -4 ? 0x200808 : d < -2.4f ? 0xF87860 : 0xD83830)); }
}
}
