// simp_city.h - the city of SimpCity 2027 as a picture: tiles of 32 x 16 dots, seen from a corner. Every building is painted by hand
// into a small picture of its own (scBuilding), and those are put onto the ground from the back to the front. The city remembers which
// lot every dot belongs to, so a car can drive behind a house, and a click finds the house and not the ground behind it.
#pragma once

static const int SB_W = 100, SB_H = 236, SB_OX = 50, SB_OY = 196;   // the picture of a lot, and where its rear corner is in it
struct ScSprite { std::vector<u32> p; ScSprite() : p((size_t)SB_W * SB_H, INO) {} };
struct ScPaint { Surf s, *was; ScPaint(std::vector<u32>& p, int w, int h) : s{ p.data(), w, h, { 0, 0, w, h } }, was(SF) { SF = &s; } ~ScPaint() { SF = was; } };

// ------------------------------------------------------------------ walls and roofs. x goes down to the right, y down to the left, z up; one tile is 1
static PV scAt(float x, float y, float z) { return { SB_OX + (x - y) * 16, SB_OY + (x + y) * 8 - z }; }
template <class F> static void scWallX(float x0, float x1, float y, float z, int h, F f) {   // the wall that looks to the lower left. f(from its left end, from its foot)
    const int a = (int)roundf(SB_OX + (x0 - y) * 16), b = (int)roundf(SB_OX + (x1 - y) * 16);
    for (int i = a; i < b; i++) { const int foot = (int)floorf(SB_OY + ((i + .5f - SB_OX) / 16 + 2 * y) * 8 - z); for (int v = 0; v < h; v++) dot1(i, foot - v, f(i - a, v)); }
}
template <class F> static void scWallY(float x, float y0, float y1, float z, int h, F f) {   // the one that looks to the lower right
    const int a = (int)roundf(SB_OX + (x - y1) * 16), b = (int)roundf(SB_OX + (x - y0) * 16);
    for (int i = a; i < b; i++) { const int foot = (int)floorf(SB_OY + (2 * x - (i + .5f - SB_OX) / 16) * 8 - z); for (int v = 0; v < h; v++) dot1(i, foot - v, f(i - a, v)); }
}
template <class F> static void scTop(float x0, float y0, float x1, float y1, float z, F f) {
    const int l = (int)scAt(x0, y1, 0).x - 1, r = (int)scAt(x1, y0, 0).x + 1, t = (int)(scAt(x0, y0, z).y) - 1, b = (int)(scAt(x1, y1, z).y) + 1;
    for (int j = t; j <= b; j++) for (int i = l; i <= r; i++) { const float u = (i + .5f - SB_OX) / 16, v = (j + .5f - SB_OY + z) / 8, x = (u + v) / 2, y = (v - u) / 2; if (x >= x0 && x < x1 && y >= y0 && y < y1) dot1(i, j, f(x, y, i, j)); }
}
struct ScWall { u32 wall, glass; int du = 6, dv = 9, wu = 3, wv = 5, first = 3; };             // windows, every du dots and every dv dots
static u32 scPane(const ScWall& w, int u, int v, float light) {
    const u32 base = mixu(0x080818, w.wall, light); const int a = (u + w.du - 1) % w.du, b = (v - w.first) % w.dv;
    if (v < w.first || a >= w.wu || b >= w.wv || !w.glass) return base;
    const u32 h = hash2(u / w.du, (v - w.first) / w.dv, w.wall & 1023); return h % 7 == 0 ? 0xF8E070 : mixu(0x080818, mixu(w.glass, 0xFFFFFF, b == w.wv - 1 ? .45f : 0), light);
}
static void scBox(float x0, float y0, float x1, float y1, float z, int h, const ScWall& w, u32 roof) {
    const int wl = (int)roundf((x1 - x0) * 16), wr = (int)roundf((y1 - y0) * 16);
    scWallX(x0, x1, y1, z, h, [&](int u, int v) { return u == 0 || v == h - 1 ? mixu(w.wall, 0xFFFFFF, .30f) : u >= wl - 1 ? mixu(w.wall, 0xFFFFFF, .45f) : scPane(w, u, v, 1); });
    scWallY(x1, y0, y1, z, h, [&](int u, int v) { return v == h - 1 ? mixu(w.wall, 0, .15f) : u >= wr - 1 ? mixu(w.wall, 0, .6f) : scPane(w, u, v, .62f); });
    scTop(x0, y0, x1, y1, z + h, [&](float x, float y, int i, int j) { const float e = std::min(std::min(x - x0, x1 - x), std::min(y - y0, y1 - y)); return e < .07f ? mixu(roof, 0xFFFFFF, .35f) : e < .13f ? mixu(roof, 0, .35f) : ((i + j) & 1) && hash2(i, j, 4) % 5 == 0 ? mixu(roof, 0, .15f) : roof; });
}
static void scGable(float x0, float y0, float x1, float y1, float z, float r, u32 roof, u32 wall) {   // a pointed roof, its ridge runs along x
    const float m = (y0 + y1) / 2, o = .06f; area({ scAt(x0 - o, y0 - o, z), scAt(x1 + o, y0 - o, z), scAt(x1 + o, m, z + r), scAt(x0 - o, m, z + r) }, mixu(roof, 0, .45f));
    area({ scAt(x1, y0, z), scAt(x1, y1, z), scAt(x1, m, z + r) }, mixu(wall, 0, .38f));
    const PV a = scAt(x0 - o, y1 + o, z - 1), b = scAt(x1 + o, y1 + o, z - 1), c = scAt(x1 + o, m, z + r), d = scAt(x0 - o, m, z + r); area({ a, b, c, d }, roof);
    for (int k = 1; k < 4; k++) path({ { mixf(a.x, d.x, k / 4.f), mixf(a.y, d.y, k / 4.f) }, { mixf(b.x, c.x, k / 4.f), mixf(b.y, c.y, k / 4.f) } }, mixu(roof, 0, .22f)); path({ d, c }, mixu(roof, 0xFFFFFF, .5f)); path({ c, b }, mixu(roof, 0, .5f));
}
static void scTree(float x, float y, float s = 1, int kind = 0) {
    const PV p = scAt(x, y, 0); for (int i = -5; i <= 5; i++) for (int j = -2; j <= 2; j++) if (i * i / 25.f + j * j / 4.f < s) { const int a = (int)p.x + i + 2, b = (int)p.y + j; if (SF->c.in(a, b)) { u32& q = SF->p[(size_t)b * SF->w + a]; if (q != INO && ((a + b) & 1)) q = mixu(q, 0, .4f); } }
    fillB((int)p.x, (int)p.y - 4, 2, 5, 0x603818); const u32 A = kind == 1 ? 0x583008 : 0x083008, B = kind == 1 ? 0xC07818 : 0x207020, C = kind == 1 ? 0xF0C040 : 0x78B038;
    if (kind == 2) { for (int k = 0; k < 13 * s; k++) { const int w = (int)(1 + k * .36f + (k % 4) * .5f); for (int i = -w; i <= w; i++) dot1((int)p.x + i, (int)(p.y - 16 * s) + k, shadeOf(.5f - i / (w + 1.f) * .5f, { A, B, C }, (int)p.x + i, k)); } return; }
    oval(p.x + .5f, p.y - 4 - 5 * s, 5.5f * s, 5.5f * s, [&](float u, float v, int i, int j) { return shadeOf(ballLight(u, v) * .9f + .25f * hashf(i, j, 9) - .12f, { A, B, C }, i, j); });
}
static void scCylinder(float x, float y, float r, float z, int h, u32 c, u32 top) {            // chimneys, tanks
    const PV p = scAt(x, y, z); for (int i = (int)-r; i <= (int)r; i++) { const float u = i / (r + .5f); const int e = (int)(sqrtf(1 - u * u) * r * .5f); for (int v = -e; v < h; v++) dot1((int)p.x + i, (int)p.y - v, shadeOf(.25f + .55f * sqrtf(1 - u * u) - u * .35f, { mixu(c, 0, .7f), c, mixu(c, 0xFFFFFF, .6f) }, i + 99, v + 99)); }
    disc(p.x, p.y - h, r, r * .5f, top);
}
static void scPool(float x0, float y0, float x1, float y1) { scTop(x0 - .08f, y0 - .08f, x1 + .08f, y1 + .08f, 0, [](float, float, int, int) { return 0xE8E0D0u; }); scTop(x0, y0, x1, y1, 0, [](float, float, int i, int j) { return (i + j * 3) % 7 == 0 ? 0xB0F0FFu : 0x30A8E0u; }); }
static void scLawn(u32 a, u32 b, bool paved = false) { scTop(0, 0, 2, 2, 0, [&](float x, float y, int i, int j) { if (paved) return fmodf(x * 4 + .02f, 1) < .1f || fmodf(y * 4 + .02f, 1) < .1f ? b : a; return hash2(i, j, 3) % 4 == 0 ? b : a; }); }

// ------------------------------------------------------------------ the buildings. what: a letter of the map. n: which of its kind
static void scHouse(float x, float y, int n) {               // a small one, on one tile
    static const u32 W[] = { 0xA84830, 0xD8C8A0, 0xC07048, 0x98A0A8, 0xE0D8C8 }, R[] = { 0x603020, 0x485060, 0x803830, 0x305848, 0x584038 }; const u32 w = W[n % 5], r = R[(n / 5 + n) % 5];
    scTop(x, y, x + 1, y + 1, 0, [&](float, float, int i, int j) { return hash2(i, j, 3) % 4 == 0 ? 0x587830u : 0x689038u; }); const ScWall q = { w, 0x304868, 6, 9, 3, 4, 3 };
    if (n & 1) { scBox(x + .12f, y + .15f, x + .80f, y + .72f, 0, 10, q, r); scGable(x + .12f, y + .15f, x + .80f, y + .72f, 10, 9, r, w); } else { scBox(x + .15f, y + .12f, x + .75f, y + .75f, 0, 15, q, r); scGable(x + .15f, y + .12f, x + .75f, y + .75f, 15, 8, r, w); }
    const PV c = scAt(x + .3f, y + .3f, n & 1 ? 20 : 25); fillB((int)c.x, (int)c.y - 3, 3, 6, 0x803828); fillB((int)c.x, (int)c.y - 3, 3, 1, 0xD0A080); if (n % 3 == 0) scTree(x + .86f, y + .82f, .6f); if (n % 4 == 1) { const PV d = scAt(x + .9f, y + .5f, 0); fillB((int)d.x - 3, (int)d.y - 3, 6, 3, 0xC03030); fillB((int)d.x - 2, (int)d.y - 5, 4, 2, 0x90C0E0); }
}
static void scSign(int x, int y, u32 a, u32 b) { fillB(x, y, 2, 10, 0x404040); fillB(x - 9, y - 9, 20, 10, a); lineB(x - 9, y - 9, 20, 10, b); for (int i = 0; i < 3; i++) fillB(x - 6, y - 7 + i * 2, 8 + (i * 5) % 7, 1, b); }

static void scHome(int stage, int who) {                     // where a streamer lives
    static const u32 TINT[] = { 0xE83878, 0x9848D0, 0xF08020, 0x38A0D8, 0x30B080, 0xD04040 }; const u32 t = TINT[who % 6];
    switch (stage) {
    case 0: {                                                // the trailer
        scLawn(0xA08850, 0x8A7040); scBox(.25f, .55f, 1.75f, 1.15f, 4, 15, { 0xE8E0D0, 0x385878, 8, 20, 5, 6, 5 }, 0xC8C8C0); scWallX(.25f, 1.75f, 1.15f, 6, 2, [&](int, int) { return t; }); scWallY(1.75f, .55f, 1.15f, 6, 2, [&](int, int) { return mixu(t, 0, .4f); });
        for (float x : { .5f, 1.45f }) { const PV p = scAt(x, 1.16f, 2); disc(p.x, p.y, 2.6f, 2.6f, 0x181818); disc(p.x, p.y, 1, 1, 0xA0A0A0); } const PV a = scAt(.5f, .8f, 19); path({ a, { a.x, a.y - 14 } }, 0x303030); path({ { a.x - 4, a.y - 12 }, { a.x + 4, a.y - 12 } }, 0x303030); const PV f = scAt(1.2f, 1.7f, 0); disc(f.x, f.y - 2, 2, 3, 0xF050A0); path({ { f.x, f.y }, { f.x, f.y + 3 } }, 0x303030); disc(f.x + 12, f.y - 9, 3, 1.5f, 0x202020); break; }
    case 1:
        scLawn(0x689038, 0x587830); scTree(.2f, .3f); scBox(.35f, .3f, 1.65f, 1.35f, 0, 18, { mixu(t, 0xFFFFFF, .72f), 0x304868, 7, 18, 4, 7, 5 }, 0x703020); scGable(.35f, .3f, 1.65f, 1.35f, 18, 15, mixu(t, 0x301008, .55f), mixu(t, 0xFFFFFF, .72f)); scBox(1.1f, 1.35f, 1.6f, 1.75f, 0, 9, { 0xE0D8C8, 0 }, 0xA08070); scTree(.4f, 1.7f, .7f); scTree(1.86f, .5f, .7f); break;
    case 2:
        scLawn(0x70A040, 0x608830); scTree(.15f, .3f, 1, 2); scBox(.2f, .2f, 1.35f, 1.0f, 0, 26, { 0xF4F0E8, 0x3878B0, 8, 13, 6, 8, 3 }, 0xD8D0C0); scBox(1.0f, .5f, 1.8f, 1.15f, 0, 14, { 0xF8F4F0, 0x3878B0, 8, 14, 6, 8, 3 }, t); scBox(.35f, .35f, .8f, .8f, 26, 7, { 0xF0ECE4, 0x3878B0, 5, 9, 4, 4, 2 }, t);
        scPool(.55f, 1.3f, 1.5f, 1.75f); scTree(.2f, 1.7f, .8f); scTree(1.85f, 1.8f, .7f, 2); break;
    case 3: {
        scLawn(0x78A848, 0x689038); for (float k : { .1f, .5f, .9f }) scTree(k, .08f, .8f, 2); const ScWall w = { 0xF8E8C8, 0x305078, 6, 14, 3, 9, 4 }; scBox(.15f, .3f, .75f, 1.2f, 0, 32, w, 0xB08828); scBox(.75f, .35f, 1.45f, 1.05f, 0, 44, w, 0xB08828); scBox(1.45f, .3f, 1.9f, 1.2f, 0, 32, w, 0xB08828);
        scGable(.72f, .32f, 1.48f, 1.08f, 44, 12, 0xD0A030, 0xF8E8C8); for (int i = 0; i < 5; i++) scCylinder(.82f + i * .14f, 1.16f, 1.5f, 0, 24, 0xF8F4E8, 0xFFFFFF); scBox(.74f, 1.05f, 1.46f, 1.22f, 24, 5, { 0xF8F4E8, 0 }, 0xE8D8B0); scPool(.7f, 1.45f, 1.35f, 1.75f); const PV p = scAt(1.02f, 1.6f, 0); fillB((int)p.x, (int)p.y - 7, 1, 7, 0xE0F8FF); disc(p.x, p.y - 7, 2, 1.5f, 0xE0F8FF);
        scTree(.25f, 1.7f, .8f, 2); scTree(1.75f, 1.7f, .8f, 2); const PV f = scAt(1.1f, .7f, 56); path({ f, { f.x, f.y - 14 } }, 0x404040); area({ { f.x + 1, f.y - 14 }, { f.x + 11, f.y - 11 }, { f.x + 1, f.y - 7 } }, t); break; }
    default: {                                               // forty floors, and on top of them the ring light
        scLawn(0x9890A0, 0x807888, true); const ScWall g = { 0x7848A0, 0xF0A0D8, 4, 6, 3, 3, 3 }; scBox(.08f, .08f, 1.92f, 1.92f, 0, 14, { 0xC8B8D0, 0x4878B0, 6, 14, 4, 8, 3 }, 0xA898B8); scBox(.3f, .3f, 1.7f, 1.7f, 14, 30, g, 0x9070B0); scBox(.5f, .5f, 1.5f, 1.5f, 44, 40, { 0x5870B8, 0xA0E0F8, 4, 6, 3, 3, 3 }, 0x7080C0); scBox(.7f, .7f, 1.3f, 1.3f, 84, 22, { mixu(t, 0x402040, .3f), 0xFFE8B0, 4, 6, 3, 3, 3 }, 0xE0C8E0);
        for (float a : { .3f, 1.7f }) { scCylinder(a, 1.7f, 4, 14, 38, 0xD8D0E0, 0xF0F0F0); } const PV p = scAt(1, 1, 106); scCylinder(1, 1, 2, 106, 10, 0x505060, 0x808090);
        for (int j = -28; j <= 28; j++) for (int i = -28; i <= 28; i++) { const float r = hypotf((float)i, (float)j); if (r > 26 || r < 15) continue; const float k = 1 - fabsf(r - 20.5f) / 5.5f; dot1((int)p.x + i, (int)p.y - 36 + j, k > .55f ? 0xFFFFFFu : k > .25f ? (((i + j) & 1) ? 0xFFF8E0u : 0xFFE8B0u) : mixu(t, 0x604060, .5f)); } fillB((int)p.x - 3, (int)p.y - 40, 7, 11, 0x181820); fillB((int)p.x - 2, (int)p.y - 39, 5, 8, 0x60C0F0); fillB((int)p.x, (int)p.y - 29, 1, 20, 0x303038); break; }
    }
}
static void scBuilding(char what, int n, int rot) {          // rot: how shabby the player's home is
    const u32 grass = 0x689038, grass2 = 0x587830, stone = 0xA8A498, stone2 = 0x8C887C;
    switch (what) {
    case 'h': for (int k : { 0, 1, 2, 3 }) scHouse((float)(k & 1), (float)(k >> 1), (int)(hash2(n, k, 8) % 25)); break;
    case 'A': { static const u32 W[] = { 0xA04830, 0xB89868, 0x885040, 0xA8A098 }; const u32 w = W[n % 4]; const int h = 40 + n % 3 * 9; scLawn(stone, stone2, true); scBox(.15f, .2f, 1.8f, 1.7f, 0, h, { w, 0x283C58, 6, 9, 3, 5, 4 }, 0x686460); scBox(.4f, .5f, .8f, .9f, (float)h, 7, { 0x909090, 0 }, 0x707070); scCylinder(1.3f, .8f, 4, (float)h + 3, 9, 0x805030, 0x503020); scTree(.3f, 1.88f, .6f); scTree(1.0f, 1.9f, .6f); break; }
    case 'o': { static const u32 W[] = { 0x4878A8, 0xC0B8A8, 0x608890, 0xB07850 }; const int h = 48 + n % 4 * 10; scLawn(stone, stone2, true); if (n & 1) { scBox(.2f, .2f, 1.8f, 1.8f, 0, 18, { 0xB0A898, 0x304050, 6, 9, 4, 5, 3 }, 0x888078); scBox(.4f, .4f, 1.6f, 1.6f, 18, h - 18, { W[n % 4], 0xA0D0E8, 4, 6, 3, 3, 3 }, 0x788088); } else scBox(.25f, .25f, 1.75f, 1.7f, 0, h, { W[n % 4], 0x90C8E8, 5, 7, 4, 4, 3 }, 0x808488); scBox(.8f, .7f, 1.2f, 1.1f, (float)h, 5, { 0x989898, 0 }, 0xB0B0B0); break; }
    case 'O': { const int h = 100 + n % 3 * 14; scLawn(stone, stone2, true); scBox(.15f, .15f, 1.85f, 1.85f, 0, 12, { 0x707880, 0x182028, 6, 12, 5, 7, 2 }, 0x606870); scBox(.35f, .35f, 1.65f, 1.65f, 12, h - 12, { n & 1 ? 0x2C4870u : 0x405878u, 0x70B8E8, 3, 4, 2, 2, 2 }, 0x506070); scBox(.6f, .6f, 1.4f, 1.4f, (float)h, 8, { 0x405060, 0x70B8E8, 4, 8, 3, 4, 2 }, 0x607080); const PV p = scAt(1, 1, h + 8.f); path({ p, { p.x, p.y - 22 } }, 0xC0C0C8); fillB((int)p.x - 1, (int)p.y - 23, 3, 2, 0xF02020);
        const PV q = scAt(1.0f, 1.65f, h - 16.f); area({ { q.x - 5, q.y - 6 }, { q.x + 5, q.y - 1 }, { q.x - 5, q.y + 7 } }, 0xF04060); break; }   // the sign of the platform: play
    case 's': { scLawn(stone, stone2, true); static const u32 T[] = { 0xD04030, 0x3878C0, 0x38A050, 0xE0A020 }; for (int k = 0; k < 2; k++) { const float y = .1f + k * .95f; const u32 t = T[(n + k) % 4]; scBox(.15f, y, 1.85f, y + .72f, 0, 13 + (n + k) % 3 * 4, { 0xD0C0A0, 0x305070, 7, 18, 5, 7, 2 }, 0x908878); scWallX(.15f, 1.85f, y + .74f, 9, 4, [&](int u, int) { return u / 3 & 1 ? t : 0xF0F0F0u; }); } break; }
    case 'p': scLawn(grass, grass2); scPool(.7f, .7f, 1.3f, 1.2f); for (int k = 0; k < 9; k++) { const float x = .15f + (k * 5 % 9) * .2f, y = .12f + k * .21f; if (x > .5f && x < 1.45f && y > .5f && y < 1.4f) continue; scTree(x, y, .8f + .2f * (k % 2), (n + k) % 5 == 0 ? 1 : (n + k) % 3 == 0 ? 2 : 0); } break;
    case 'P': scLawn(0x908468, 0x786C54); scBox(.1f, .5f, 1.4f, 1.8f, 0, 26, { 0x985038, 0x202830, 7, 13, 4, 7, 5 }, 0x605850); for (int k = 0; k < 3; k++) { scCylinder(.35f + k * .42f, .3f, 5, 0, 74, 0xB8B0A8, 0x302828); const PV p = scAt(.35f + k * .42f, .3f, 66); fillB((int)p.x - 5, (int)p.y, 11, 4, 0xC03028); } scCylinder(1.68f, 1.05f, 6, 0, 14, 0x90A0B0, 0xC0D0D8); scCylinder(1.68f, 1.62f, 6, 0, 14, 0x90A0B0, 0xC0D0D8); break;
    case 'i': scLawn(0x908468, 0x786C54); scBox(.1f, .2f, 1.35f, 1.7f, 0, 20, { n & 1 ? 0x988878u : 0x886050u, 0x384858, 8, 20, 5, 6, 8 }, 0x787068); for (int k = 0; k < 3; k++) scGable(.1f, .2f + k * .5f, 1.35f, .7f + k * .5f, 20, 7, 0x807868, 0x988878); scCylinder(1.65f, .5f, 4, 0, 44, 0xA09888, 0x282020); scCylinder(1.65f, 1.4f, 7, 0, 18, 0x4880B8, 0x80B8E0); break;
    case 't': scLawn(grass, grass2); for (float a : { .75f, 1.25f }) for (float b : { .75f, 1.25f }) path({ scAt(a, b, 0), scAt(1 + (a - 1) * .5f, 1 + (b - 1) * .5f, 46) }, 0x586878, 2); scCylinder(1, 1, 13, 44, 18, 0x4890D0, 0x80C0F0); { const PV p = scAt(1, 1, 62); oval(p.x, p.y, 13, 8, [](float u, float v, int i, int j) { return shadeOf(ballLight(u, v), { 0x183868, 0x4890D0, 0xD0F0FF }, i, j); }); } break;
    case 'S': { scLawn(stone, stone2, true); const PV p = scAt(1, 1, 0); for (int z = 0; z < 24; z++) oval(p.x, p.y - z, 29, 14.5f, [&](float u, float v, int, int) { return v < 0 ? 0x605850u : z % 8 < 2 ? 0xF0E8D8u : ((int)((u + 1) * 26) % 3) ? shadeOf(.75f - u * .4f, { 0x603828, 0xA86848, 0xE0A880 }, (int)(u * 40) + 60, z) : 0x402820u; }); disc(p.x, p.y - 24, 28, 14, 0xE8E0D0); disc(p.x, p.y - 23, 22, 10.5f, 0x504858); disc(p.x, p.y - 21, 14, 6.5f, 0x30A050); fillB((int)p.x - 6, (int)p.y - 29, 12, 7, 0x101018); fillB((int)p.x - 5, (int)p.y - 28, 10, 5, 0x60C0F0); for (int s : { -1, 1 }) { path({ { p.x + s * 24, p.y - 26 }, { p.x + s * 24, p.y - 44 } }, 0x505050); fillB((int)p.x + s * 24 - 3, (int)p.y - 47, 7, 4, 0xFFFFC0); } break; }
    case 'C': { scLawn(0xB8B0A0, 0x989080, true); const ScWall w = { 0xE8E0D0, 0x384858, 6, 12, 3, 8, 5 }; scBox(.1f, .25f, 1.9f, 1.4f, 0, 28, w, 0xB0A890); scBox(.65f, .4f, 1.35f, 1.1f, 28, 12, w, 0xC8C0A8); { const PV p = scAt(1, .75f, 40); oval(p.x, p.y - 2, 11, 12, [](float u, float v, int i, int j) { return shadeOf(ballLight(u, v), { 0x205040, 0x50A088, 0xC0F0D8 }, i, j); }); path({ { p.x, p.y - 13 }, { p.x, p.y - 27 } }, 0x404040); fillB((int)p.x + 1, (int)p.y - 27, 9, 5, 0xE8D8A0); } for (int k = 0; k < 6; k++) scCylinder(.5f + k * .2f, 1.52f, 1.5f, 0, 22, 0xF8F4E8, 0xFFFFFF); scBox(.4f, 1.4f, 1.6f, 1.6f, 22, 5, { 0xF8F0E0, 0 }, 0xD8D0B8); break; }
    case 'c': { scLawn(grass, grass2); const ScWall w = { 0xE8E4DC, 0x7850A0, 8, 20, 3, 11, 4 }; scBox(.25f, .4f, 1.7f, 1.2f, 0, 20, w, 0x584048); scGable(.25f, .4f, 1.7f, 1.2f, 20, 16, 0x584048, 0xE8E4DC); scBox(.2f, 1.0f, .65f, 1.45f, 0, 44, w, 0x584048); const PV a = scAt(.2f, 1.45f, 44), b = scAt(.65f, 1.45f, 44), c = scAt(.65f, 1.0f, 44), t = scAt(.42f, 1.22f, 74); area({ a, b, t }, 0x786068); area({ b, c, t }, 0x483038); for (int k = 0; k < 24; k++) { const float q = .8f + k * TAU * .8f / 24; dot1((int)(t.x + 4 * cosf(q)), (int)(t.y - 5 + 4 * sinf(q)), 0xF8D040); } fillB((int)t.x + 2, (int)t.y - 10, 3, 3, 0xF8D040); scTree(1.5f, 1.65f, .9f); break; }   // on its tip is the sign for "load again"
    case 'G': scLawn(0x586838, 0x485830); scBox(.35f, .3f, 1.7f, 1.5f, 0, 34, { 0x5C5868, 0xF8E070, 7, 13, 4, 8, 4 }, 0x302830); scGable(.35f, .3f, 1.7f, 1.5f, 34, 20, 0x382838, 0x5C5868); scBox(1.2f, 1.5f, 1.45f, 1.65f, 0, 12, { 0x302020, 0 }, 0x302020); { const PV p = scAt(.8f, .6f, 52); fillB((int)p.x, (int)p.y - 8, 5, 12, 0x403040); const PV w = scAt(.9f, 1.5f, 18); disc(w.x, w.y - 4, 2.4f, 2.4f, 0x181018); fillB((int)w.x - 3, (int)w.y - 2, 6, 3, 0x181018); } for (float x : { .2f, .7f, 1.3f }) scTree(x, 1.82f, .6f, 1); break;   // he sits in the window
    case '@': {                                              // the house of the player
        scLawn(0x988C68, 0x807450); const u32 w = mixu(0xB08060, 0x685848, rot / 14.f); scBox(.2f, .25f, 1.75f, 1.65f, 0, 46, { w, 0x283440, 7, 11, 4, 6, 4 }, 0x585048); const PV p = scAt(1.05f, 1.66f, 27); fillB((int)p.x - 4, (int)p.y - 7, 7, 8, 0x60D0F8); fillB((int)p.x - 2, (int)p.y - 5, 3, 6, 0x102030);   // the window that is always lit
        for (int k = 0; k < rot; k++) { const float x = .3f + (k * 7 % 13) * .1f, z = 6 + (k * 5 % 9) * 4.f; const PV a = scAt(x, 1.66f, z); if (k % 3 == 0) { path({ { a.x - 3, a.y - 3 }, { a.x + 3, a.y + 2 } }, 0xC09860, 2); path({ { a.x - 3, a.y + 2 }, { a.x + 3, a.y - 3 } }, 0xA88050, 2); } else path({ a, { a.x + 2, a.y + 3 }, { a.x, a.y + 6 }, { a.x + 3, a.y + 9 } }, 0x302820); } const PV a = scAt(.5f, .6f, 46); path({ a, { a.x, a.y - 12 } }, 0x303030); path({ { a.x - 5, a.y - 9 }, { a.x + 5, a.y - 12 } }, 0x303030); for (int k = 0; k < 1 + rot / 3; k++) { const PV b = scAt(.4f + k * .35f, 1.85f, 0); disc(b.x, b.y - 2, 3, 3, 0x282830); dot1((int)b.x - 1, (int)b.y - 4, 0x707080); } break; }
    case 'M': scLawn(0xB8B0A0, 0x989080, true); scBox(.6f, .6f, 1.4f, 1.4f, 0, 16, { 0xA8A8A8, 0 }, 0xC8C8C8); { const PV p = scAt(1, 1, 16); for (int s : { -1, 1 }) fillB((int)p.x + s * 3 - 1, (int)p.y - 14, 3, 14, 0x608070); fillB((int)p.x - 5, (int)p.y - 27, 11, 14, 0x709080); fillB((int)p.x - 5, (int)p.y - 27, 3, 14, 0xA0C8B0); disc(p.x, p.y - 31, 4, 4.5f, 0x789888); path({ { p.x + 4, p.y - 25 }, { p.x + 11, p.y - 22 }, { p.x + 13, p.y - 27 } }, 0x90B0A0, 3); } for (float x : { .25f, 1.75f }) scTree(x, 1.75f, .8f, 2); break;
    default: scLawn(0x786858, 0x504438); break;              // where a tower has taken off
    }
}

// ------------------------------------------------------------------ the whole map
struct ScCity {
    static constexpr int W = SC_MAP * 32 + 16, H = SC_MAP * 16 + 200, OX = SC_MAP * 16 + 8, OY = 176;
    std::vector<u32> px = std::vector<u32>((size_t)W * H, 0); std::vector<u8> near_ = std::vector<u8>((size_t)W * H, 0); std::vector<short> lot = std::vector<short>((size_t)W * H, -1);   // near_: how far in front it is. lot: 100 * row + column
    static PV spot(float x, float y, float z = 0) { return { OX + (x - y) * 16, OY + (x + y) * 8 - z }; }
    static bool tileAt(float sx, float sy, float& x, float& y) { const float u = (sx + .5f - OX) / 16, v = (sy + .5f - OY) / 8; x = (u + v) / 2; y = (v - u) / 2; return x >= 0 && y >= 0 && x < SC_MAP && y < SC_MAP; }

    static u32 ground(float x, float y, int i, int j) {
        const int a = (int)x, b = (int)y; const float u = x - a, v = y - b; const char t = scTile(a, b); const float e = std::min(std::min(u, v), std::min(1 - u, 1 - v));
        if (t == '#') {
            const bool alongY = (a - SC_EDGE) % 5 == 0, alongX = (b - SC_EDGE) % 5 == 0, both = alongX && alongY; const float side = both ? .5f : alongY ? std::min(u, 1 - u) : std::min(v, 1 - v), way = alongY ? v : u;
            if (side < .10f) return 0xB0A898; if (side < .15f) return 0x807868; if (both) return e < .16f && ((int)((u + v) * 12) & 1) ? 0xD0D0C8 : 0x606468;   // stripes for walkers
            return fabsf(side - .5f) < .045f && fmodf(way * 2, 1.f) < .55f ? 0xF0E0A0 : hash2(i, j, 1) % 9 == 0 ? 0x585C60 : 0x606468;
        }
        const float n = pfbm(x * .8f + 5, y * .8f + 5, 256, 256, 21, 3);
        if (t == '~') { const float sea = x - SC_EDGE - 31.3f - n; if (sea < .25f) return 0xD8C080; return shadeOf(.55f + .4f * sinf(x * 5 + y * 2.2f + n * 6) - sea * .10f, { 0x103870, 0x2060A0, 0x4890C8, 0xA8D8F0 }, i, j); }
        const bool line = u < .06f || v < .06f; return line ? 0x807040 : shadeOf(n * 1.1f, { 0x887440, 0xA89058, 0xC0A870 }, i, j);
    }
    void put(const ScSprite& s, int row, int col) {          // a lot, over what was there. Only its own dots of before are cleared away
        const int x = scLotAt(col), y = scLotAt(row); const PV p = spot((float)x, (float)y); const int X = (int)p.x - SB_OX, Y = (int)p.y - SB_OY; const u8 z = (u8)(x + y + 2); const short id = (short)(row * 100 + col);
        for (int j = 0; j < SB_H; j++) for (int i = 0; i < SB_W; i++) { const u32 c = s.p[(size_t)j * SB_W + i]; const int a = X + i, b = Y + j; if (c == INO || a < 0 || b < 0 || a >= W || b >= H) continue; const size_t k = (size_t)b * W + a; if (near_[k] > z) continue; px[k] = c; near_[k] = z; lot[k] = id; }
    }
    static ScSprite draw(int row, int col, const ScTown& t) {
        ScSprite s; ScPaint b(s.p, SB_W, SB_H); const char c = SC_PLAN[row][col]; const int who = scGirl(c); if (who < 0) scBuilding(c, (int)(hash2(row, col, 6) % 60), t.homeless()); else if (t.left) scBuilding('_', 0, 0); else scHome(t.stage(who), who); return s;
    }
    void make(const ScTown& t) {
        std::fill(px.begin(), px.end(), 0x181028); std::fill(near_.begin(), near_.end(), 0); std::fill(lot.begin(), lot.end(), (short)-1);
        const PV L = spot(0, SC_MAP), B = spot(SC_MAP, SC_MAP);
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            float x, y; if (tileAt((float)i, (float)j, x, y)) { px[(size_t)j * W + i] = ground(x, y, i, j); continue; }
            const float edge = i < B.x ? L.y + (i - L.x) * .5f : B.y - (i - B.x) * .5f; if (i < L.x || i > spot(SC_MAP, 0).x || j < edge || j > edge + 18) continue;   // the city was cut out of the ground
            const float d = j - edge; px[(size_t)j * W + i] = mixu(shadeOf(d / 18 + .2f * hashf(i / 3, j / 2, 8), { 0x906838, 0x684820, 0x482C10 }, i, j), 0, i < B.x ? 0 : .35f);
        }
        for (int k = 0; k <= 2 * (SC_LOTS - 1); k++) for (int r = 0; r < SC_LOTS; r++) { const int c = k - r; if (c >= 0 && c < SC_LOTS) put(draw(r, c, t), r, c); }
        for (int k = 0; k < 150; k++) { const int x = (int)(hash2(k, 1, 40) % SC_MAP), y = (int)(hash2(k, 2, 40) % SC_MAP); if (scTile(x, y) != '.') continue; ScSprite s; { ScPaint b(s.p, SB_W, SB_H); scTree(.5f, .5f, .7f + .4f * hashf(k, 3, 40), k % 4 == 0 ? 0 : 2); } const PV p = spot((float)x, (float)y); for (int j = 0; j < SB_H; j++) for (int i = 0; i < SB_W; i++) { const u32 c = s.p[(size_t)j * SB_W + i]; const int a = (int)p.x - SB_OX + i, b = (int)p.y - SB_OY + j; if (c == INO || a < 0 || b < 0 || a >= W || b >= H) continue; const size_t q = (size_t)b * W + a; if (near_[q] <= x + y + 1) { px[q] = c; near_[q] = (u8)(x + y + 1); } } }
    }
};
