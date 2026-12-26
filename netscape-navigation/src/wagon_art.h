// wagon_art.h - the pictures of The Wagon Queen, painted with the inks of wagon_hires.h and the brushes of cardbacks.h (area, disc,
// path, bend). A stop fills the upper WG_PIC lines; under it are two lines with its name and the date, and one that waits for a key.
#pragma once

static const int WG_PIC = 160, WG_HORIZON = 60;              // WG_HORIZON: where the wheels stand on the road

// what things are made of
static const u32 WG_SHADE = hi(HW, HK, HI_SLASH), WG_GRAY = hi(HW, HK, HI_HALF), WG_DARK = hi(HK, HW, HI_DOTS), WG_STEEP = hi(HW, HK, HI_STEEP);
static const u32 WG_LAWN = hi(HG, HK, HI_FEW), WG_LEAF = hi(HG, HK, HI_HALF), WG_SAND = hi(HO, HW, HI_GRASS), WG_ROCK = hi(HO, HK, HI_SLASH), WG_BOARDS = hi(HW, HK, HI_WIDE);

static bool wgFlip = false;                                  // the car on its way back
static bool wgNoDad = false;                                 // The Hole, without Dad in front of it
static void wgRect(int x, int y, int w, int h, u32 fill, u32 edge) { fillB(x, y, w, h, edge); fillB(x + 2, y + 1, w - 4, h - 2, fill); }

// Letters of 3 x 5 dots, for signs. big: the size of one dot
static int wgLetters(int x, int y, const char* s, u32 c, int big = 1) {
    static const struct { char c; const char* r[5]; } L[] = {
        { 'A', { ".#.", "#.#", "###", "#.#", "#.#" } }, { 'B', { "##.", "#.#", "##.", "#.#", "##." } }, { 'C', { ".##", "#..", "#..", "#..", ".##" } }, { 'D', { "##.", "#.#", "#.#", "#.#", "##." } },
        { 'E', { "###", "#..", "##.", "#..", "###" } }, { 'F', { "###", "#..", "##.", "#..", "#.." } }, { 'G', { ".##", "#..", "#.#", "#.#", ".##" } }, { 'H', { "#.#", "#.#", "###", "#.#", "#.#" } }, { 'I', { "#", "#", "#", "#", "#" } },
        { 'K', { "#.#", "#.#", "##.", "#.#", "#.#" } }, { 'L', { "#..", "#..", "#..", "#..", "###" } }, { 'M', { "#...#", "##.##", "#.#.#", "#...#", "#...#" } }, { 'N', { "#..#", "##.#", "#.##", "#..#", "#..#" } }, { 'O', { ".#.", "#.#", "#.#", "#.#", ".#." } },
        { 'P', { "##.", "#.#", "##.", "#..", "#.." } }, { 'Q', { ".##.", "#..#", "#..#", "#.#.", ".#.#" } }, { 'R', { "##.", "#.#", "##.", "#.#", "#.#" } }, { 'S', { ".##", "#..", ".#.", "..#", "##." } }, { 'T', { "###", ".#.", ".#.", ".#.", ".#." } },
        { 'U', { "#.#", "#.#", "#.#", "#.#", "###" } }, { 'V', { "#.#", "#.#", "#.#", "#.#", ".#." } }, { 'W', { "#...#", "#...#", "#.#.#", "##.##", "#...#" } }, { 'X', { "#.#", "#.#", ".#.", "#.#", "#.#" } }, { 'Y', { "#.#", "#.#", ".#.", ".#.", ".#." } },
        { '1', { ".#", "##", ".#", ".#", ".#" } }, { '2', { "##.", "..#", ".#.", "#..", "###" } }, { '4', { "#.#", "#.#", "###", "..#", "..#" } }, { '$', { ".##", "##.", ".#.", ".##", "##." } }, { '\'', { "#", "#", ".", ".", "." } }, { '!', { "#", "#", "#", ".", "#" } } };
    for (; *s; s++) {
        if (*s == ' ') { x += 3 * big; continue; }
        for (auto& l : L) if (l.c == *s) {
            const int w = (int)strlen(l.r[0]);
            for (int j = 0; j < 5; j++) for (int i = 0; i < w; i++) if (l.r[j][i] == '#') fillB(x + i * big, y + j * big, big, big, c);
            x += (w + 1) * big;
        }
    }
    return x;
}
static int wgWide(const char* s, int big = 1) { const Box o = SF->c; SF->c = { 0, 0, 0, 0 }; const int w = wgLetters(0, 0, s, 0, big); SF->c = o; return w - big; }
// A board on two posts that are so long. Its letters are text, so they stay readable
static void wgSign(int cx, int y, const char* s, int post, int big = 1) {
    const int w = wgWide(s, big) + 10, h = 5 * big + 6;
    if (post) for (int px : { cx - w / 3, cx + w / 3 - 2 }) fillB(px, y + h, 3, post, HK);
    fillB(cx - w / 2 - 1, y - 1, w + 2, h + 2, HK); fillB(cx - w / 2 + 1, y, w - 2, h, HTW); wgLetters(cx - w / 2 + 5, y + 3, s, HTK, big);
}

// ------------------------------------------------------------------ the title and its lines
// Letters for a wanted poster: thick stems with a thorn in the middle
static void wgTitle(int y) {
    const u32 W = HTW, K = HTK; const int base = y + 24, mid = base - 8;
    auto stem = [&](int x, int top) { fillB(x, top, 4, base - top, W); fillB(x - 2, top, 8, 2, W); fillB(x - 2, base - 2, 8, 2, W); fillB(x - 1, (top + base) / 2 - 1, 6, 3, W); };
    auto ring = [&](int x) { disc(x + 7.f, mid - .5f, 7.5f, 7.8f, W); disc(x + 7.f, mid - .5f, 3.4f, 5.8f, K); };
    auto arch = [&](int x) { stem(x, base - 16); disc(x + 8.f, base - 11.f, 7, 4.6f, W); disc(x + 7.f, base - 8.f, 3.4f, 5, K); fillB(x + 4, base - 8, 6, 8, K); stem(x + 10, base - 11); fillB(x + 8, base - 11, 8, 2, W); };
    auto e = [&](int x) { ring(x); fillB(x + 2, mid - 1, 11, 2, W); fillB(x + 9, mid + 1, 7, 3, K); };
    auto a = [&](int x) { ring(x); fillB(x + 11, mid - 8, 4, 16, W); fillB(x + 11, base - 2, 6, 2, W); };
    auto g = [&](int x) {
        ring(x); disc(x + 7.f, base + 2.f, 7.5f, 5, W); disc(x + 7.f, base + 1.f, 3.8f, 3, K); fillB(x - 1, base - 1, 5, 2, K);
        fillB(x + 11, mid - 8, 4, 19, W); fillB(x + 11, mid - 8, 6, 2, W);
    };
    auto u = [&](int x) {
        disc(x + 7.f, base - 5.f, 7, 5, W); fillB(x + 4, base - 16, 6, 12, K); disc(x + 7.f, base - 6.f, 3, 3.4f, K);
        for (int s : { x, x + 10 }) { fillB(s, base - 16, 4, 12, W); fillB(s - 1, base - 16, 6, 2, W); fillB(s - 1, base - 10, 6, 2, W); } fillB(x + 10, base - 5, 4, 5, W); fillB(x + 10, base - 2, 6, 2, W);
    };
    auto slant = [&](int x0, int x1, bool up, int wide) { path({ { (float)x0, up ? base - 3.f : (float)y }, { (float)x1, up ? (float)y : base - 3.f } }, W, wide); };
    // The
    fillB(6, y, 21, 4, W); fillB(6, y, 3, 8, W); fillB(24, y, 3, 8, W); stem(14, y); stem(32, y); arch(32); fillB(30, y, 6, 2, W); fillB(32, y, 4, 24, W); e(50);
    // Wagon
    slant(74, 81, false, 4); slant(83, 88, true, 2); slant(87, 94, false, 4); slant(96, 101, true, 2); for (int x : { 71, 84, 97 }) fillB(x, y, 10, 2, W);
    a(105); g(122); ring(139); arch(158);
    // Queen
    disc(191, y + 11.5f, 10.5f, 12.4f, W); disc(191, y + 11.5f, 5.4f, 10, K); path({ { 189, base - 7.f }, { 201, base + 2.f } }, W, 3); fillB(179, y + 10, 3, 3, W); fillB(200, y + 10, 3, 3, W);
    u(206); e(224); e(241); arch(259);
}
static void wgRule(int y) {                                  // a line with a hubcap in the middle
    fillB(20, y, 240, 1, HB); fillB(44, y - 2, 60, 1, HB); fillB(176, y - 2, 60, 1, HB);
    for (int s : { -1, 1 }) {
        bend({ 140.f + s * 12, y + 4.f }, { 140.f + s * 24, y - 7.f }, { 140.f + s * 40, y - 1.f }, HB, 2); bend({ 140.f + s * 12, y - 5.f }, { 140.f + s * 24, y + 7.f }, { 140.f + s * 40, y + 1.f }, HB, 2);
        area({ { 140.f + s * 120, y - 4.f }, { 140.f + s * 128, y + .5f }, { 140.f + s * 120, y + 5.f }, { 140.f + s * 112, y + .5f } }, HB); fillB(140 + s * 120 - 2, y, 4, 1, HW);
    }
    disc(140, (float)y, 10, 7, HB); disc(140, (float)y, 7, 5, HK); disc(140, (float)y, 3, 2, HW); fillB(133, y, 14, 1, HW); fillB(139, y - 5, 2, 11, HW);
}

// ------------------------------------------------------------------ the Wagon Queen
// She drives to the left, where the west is. x: her front end, ground: under the wheels, k: how large (1 is 100 dots long).
// roll: how far the wheels have turned. edge: a black line around her, for bright places
struct WgCar { float k = 1, roll = 0; int bounce = 0; bool edge = false; const WgTrip* t = nullptr; };
static void wgWagonOnce(int x, int ground, const WgCar& q, bool shadow) {
    const float k = q.k; auto X = [&](float u) { return wgFlip ? x + (100 - u) * k : x + u * k; }; auto Y = [&](float v) { return ground - q.bounce + v * k; };
    auto ink = [&](u32 c) { return shadow ? (u32)HK : c; };
    auto shape = [&](std::initializer_list<PV> p, u32 c) { std::vector<PV> v; for (auto& a : p) v.push_back({ X(a.x), Y(a.y) }); area(v, ink(c)); };
    auto rect = [&](float u, float v, float w, float h, u32 c) {
        const float a = X(u), b = X(u + w); const int x0 = (int)roundf(std::min(a, b)), x1 = (int)roundf(std::max(a, b)), y0 = (int)roundf(Y(v)); fillB(x0, y0, std::max(1, x1 - x0), std::max(1, (int)roundf(Y(v + h)) - y0), ink(c));
    };
    auto line = [&](float u0, float v0, float u1, float v1, u32 c, int wide) { path({ { X(u0), Y(v0) }, { X(u1), Y(v1) } }, ink(c), wide); };
    // on the roof everything is under one large canvas, as it has always been done on the way west
    shape({ { 33, -37 }, { 30, -56 }, { 37, -61 }, { 49, -58 }, { 63, -57 }, { 78, -58 }, { 91, -62 }, { 99, -57 }, { 95, -37 } }, HW);
    for (float u : { 45.f, 63.f, 81.f }) line(u, -57, u + (u - 63) * -.08f, -39, HB, 2);
    line(33, -52, 38, -39, HK, 1); line(95, -53, 91, -39, HK, 1);
    // the roof, the windows, and who is still in there
    shape({ { 26, -21 }, { 37, -36 }, { 95, -36 }, { 99, -21 } }, HW); rect(34, -37, 63, 1.4f, HK);
    const u32 GLASS = HK; shape({ { 31, -23 }, { 39, -33 }, { 49, -33 }, { 49, -23 } }, GLASS); shape({ { 53, -23 }, { 53, -33 }, { 70, -33 }, { 70, -23 } }, GLASS); shape({ { 74, -23 }, { 74, -33 }, { 92, -33 }, { 95, -23 } }, GLASS);
    static const float AT[] = { 43, 46.5f, 58, 66, 84 };
    for (int i = WG_FAMILY - 1; i >= 0; i--) if (!q.t || q.t->who[i].alive) {
        const bool kid = i == 2 || i == 3; const float u = AT[i], v = kid ? -26.f : -27.5f, r = kid ? 2.6f : 3.4f;
        disc(X(u), Y(v), r * k, r * 1.15f * k, ink(q.t && q.t->who[i].ill ? HB : HO)); if (i == 0) rect(u - 5, v - 4, 8, 2.4f, HW);   // the cap
    }
    // the body, and the wood that is not wood
    shape({ { 1, -8 }, { 0, -15 }, { 3, -20 }, { 27, -23 }, { 99, -23 }, { 100, -8 } }, HW); rect(25, -19, 74, 9, HO); rect(25, -20, 74, 1, HK); rect(25, -10, 74, 1, HK);
    for (int i = 0; i < 6; i++) rect(29.f + i * 12, -17.f + i % 3 * 2.6f, 8, .9f, HK);
    rect(51, -23, 1.4f, 13, HK); rect(72, -23, 1.4f, 13, HK); rect(0, -17, 3, 3, HO); rect(-2, -10, 8, 2, HW); rect(96, -10, 6, 2, HW); rect(6, -14, 14, 1, HK);
    // wheels like the ones that went there first
    for (float u : { 17.f, 82.f }) {
        const float cx = X(u), cy = ground - 8 * k; disc(cx, cy, 11 * k, 10.4f * k, HK); disc(cx, cy, 9 * k, 8.4f * k, ink(HW)); disc(cx, cy, 6.4f * k, 5.9f * k, HK);
        for (int i = 0; i < 3; i++) { const float a = q.roll + i * TAU / 6, c = cosf(a) * 6.4f * k, s = sinf(a) * 5.9f * k; path({ { cx - c, cy - s }, { cx + c, cy + s } }, ink(HW), k > 1.1f ? 2 : 1); }
        disc(cx, cy, 2 * k, 2 * k, ink(HW));
    }
}
static void wgWagon(int x, int ground, const WgCar& q) {
    if (q.edge) for (int s : { -2, 2 }) { wgWagonOnce(x + s, ground, q, true); wgWagonOnce(x, ground + s / 2, q, true); }
    wgWagonOnce(x, ground, q, false);
}

// ------------------------------------------------------------------ people, about 44 dots tall. who as in WgTrip; k: how large
// wave: one arm is up, and this high
static void wgFigure(int x, int ground, int who, float k = 1, bool edge = false, float wave = 0) {
    static const float TALL[] = { 1, .94f, .72f, .66f, .84f }; const float s = TALL[who] * k;
    for (int pass = edge ? 0 : 1; pass < 2; pass++) for (int o = 0; o < (pass ? 1 : 4); o++) {
        const int ox = pass ? 0 : o == 0 ? -2 : o == 1 ? 2 : 0, oy = pass ? 0 : o == 2 ? -1 : o == 3 ? 1 : 0;
        auto ink = [&](u32 c) { return pass ? c : (u32)HK; };
        auto box = [&](float u, float v, float w, float h, u32 c) { fillB((int)roundf(x + ox + u * s), (int)roundf(ground + oy + v * s), std::max(1, (int)roundf(w * s)), std::max(1, (int)roundf(h * s)), ink(c)); };
        auto ball = [&](float u, float v, float a, float b, u32 c) { disc(x + ox + u * s, ground + oy + v * s, a * s, b * s, ink(c)); };
        auto form = [&](std::initializer_list<PV> p, u32 c) { std::vector<PV> v; for (auto& a : p) v.push_back({ x + ox + a.x * s, ground + oy + a.y * s }); area(v, ink(c)); };
        const u32 SKIRT = who == 1 ? HV : hi(HV, HW, HI_HALF);
        if (who == 1 || who == 3 || who == 4) {              // a dress that reaches down
            if (who == 3) { box(-4, -7, 3, 6, HW); box(2, -7, 3, 6, HW); } form({ { -5, -30 }, { 5, -30 }, { who == 3 ? 9.f : 11.f, who == 3 ? -7.f : -3.f }, { who == 3 ? -9.f : -11.f, who == 3 ? -7.f : -3.f } }, SKIRT);
            box(-5, -2, 4, 2, HW); box(2, -2, 4, 2, HW);
        } else { box(-6, -18, 5, 16, who ? HG : HW); box(1, -18, 5, 16, who ? HG : HW); box(-8, -3, 7, 3, HW); box(1, -3, 7, 3, HW); if (!who) box(-7, -20, 14, 9, HG); box(-7, -32, 14, 14, who ? HW : hi(HW, HV, HI_HALF)); }
        const u32 SLEEVE = who == 0 || who == 2 ? (u32)HW : SKIRT;
        form({ { -6, -32 }, { -11, -24 }, { -9, -16 }, { -6, -17 }, { -8, -24 }, { -5, -28 } }, SLEEVE); ball(-8, -15, 2, 2, HW);
        if (wave > 0) { form({ { 4, -32 }, { 17, -36 - wave }, { 19, -32 - wave }, { 6, -26 } }, SLEEVE); ball(18, -35 - wave, 2.6f, 2.6f, HW); }
        else { form({ { 6, -32 }, { 11, -24 }, { 9, -16 }, { 6, -17 }, { 8, -24 }, { 5, -28 } }, SLEEVE); ball(8, -15, 2, 2, HW); }
        box(-2, -34, 4, 3, HW); ball(0, -38, 5.4f, 6, HW);
        if (pass) { box(-3, -39, 1.6f, 1.6f, HK); box(2, -39, 1.6f, 1.6f, HK); box(-2, who == 0 ? -36.5f : -35.4f, 5, who == 0 ? 1.8f : 1, HK); }   // Dad has a mustache
        if (who == 0) { box(-6, -44, 12, 4, HG); box(-11, -41, 8, 1.6f, HG); }
        else if (who == 1) { ball(0, -43.4f, 7, 3.2f, HV); box(-7, -42, 3, 9, HV); box(5, -42, 3, 9, HV); } else if (who == 2) { ball(0, -43, 5.6f, 2.6f, HG); box(3, -44, 4, 2, HG); }
        else if (who == 3) { ball(-6, -42, 2.6f, 3, HV); ball(6, -42, 2.6f, 3, HV); ball(0, -43, 5, 2, HV); } else { ball(0, -43, 6, 3, HW); ball(0, -46, 3, 2.4f, HW); if (pass) box(-5, -40, 11, 1, HK); }
    }
}
static void wgBinny(int x, int ground) {                     // the trash can at every stop. It is the same one
    area({ { x - 1.f, ground - 22.f }, { x + 21.f, ground - 22.f }, { x + 18.f, ground + 1.f }, { x + 2.f, ground + 1.f } }, HK); area({ { x + 1.f, ground - 21.f }, { x + 19.f, ground - 21.f }, { x + 16.f, (float)ground }, { x + 4.f, (float)ground } }, HW);
    for (int i = 0; i < 3; i++) fillB(x + 6 + i * 4, ground - 9, 1, 8, HK);
    fillB(x - 3, ground - 26, 26, 5, HK); fillB(x - 1, ground - 25, 22, 3, HW); fillB(x + 6, ground - 29, 8, 3, HK); fillB(x + 8, ground - 28, 4, 2, HW);
    for (int e : { 6, 12 }) { fillB(x + e - 1, ground - 17, 4, 5, HK); fillB(x + e, ground - 16, 2, 2, HTW); }
}

// ------------------------------------------------------------------ the country at the road
enum { WG_HOMES, WG_CORN, WG_WOODS, WG_DESERT, WG_GRAVY };
static int wgLand(float miles) { return miles < 400 ? WG_HOMES : miles < 1000 ? WG_CORN : miles < 1290 ? WG_WOODS : miles < 1890 ? WG_DESERT : WG_GRAVY; }
static u32 wgField(int land, bool night) {
    const u32 c = land == WG_DESERT ? HO : land == WG_GRAVY ? hi(HO, HK, HI_FEW) : (u32)HG; return night ? hi(c & 15, HK, HI_HALF) : c;
}
static void wgFar(int land, float scroll) {                  // what is at the end of the country: a strip from 12 to 30
    for (int x = 0; x < WG_W; x++) {
        const float u = x - scroll; auto n = [&](float size, int seed) { return pnoise(u / size + 900, .5f, 4096, 4096, seed); };
        int top = 28; u32 c = HV, snow = HW; float lit = n(9, 5);
        if (land == WG_HOMES) { const int i = (int)floorf(u / 34), k = imod((int)floorf(u), 34); top = 22 - (int)(hash2(i, 1, 3) % 5) + abs(k - 17) / 3 + (k > 30 ? 9 : 0); lit = k < 17 ? 1.f : 0.f; }
        else if (land == WG_CORN) { top = 25 - (int)(n(50, 7) * 5); c = HG; snow = HG; const int k = imod((int)floorf(u), 190); if (k > 60 && k < 72) { top = 13; c = HW; snow = HW; } if (k > 74 && k < 102) { top = 19 + abs(k - 88) / 4; c = HV; snow = HV; } }
        else if (land == WG_WOODS) { const int k = imod((int)floorf(u), 12); top = 17 + abs(k - 6) + (int)(n(40, 8) * 5); c = HG; snow = hi(HG, HW, HI_HALF); }
        else if (land == WG_DESERT) { const float m = n(46, 9); top = m > .62f ? 13 : m > .5f ? 18 : m > .4f ? 24 : 27; c = HO; snow = HW; lit = n(7, 6); }
        else { top = 27 - (int)(n(34, 10) * 14); c = HO; snow = hi(HO, HK, HI_HALF); }
        const int ridge = top + 2 + (int)(lit * 7); fillB(x, top, 1, 31 - top, c); if (ridge < 31 && lit > .35f) fillB(x, top, 1, ridge - top, snow);
    }
}
static void wgPine(int x, int y, float h, u32 c) { for (int i = 0; i < 3; i++) area({ { x - h * (.3f - i * .06f), y - h * (.12f + i * .25f) }, { x + h * (.3f - i * .06f), y - h * (.12f + i * .25f) }, { (float)x, y - h * (.5f + i * .25f) } }, c); fillB(x - 1, (int)(y - h * .14f), 3, (int)(h * .14f) + 1, HW); }
static void wgCactus(int x, int y, float k, u32 c) {
    auto r = [&](float u, float v, float w, float h) { fillB(x + (int)(u * k), y + (int)(v * k), std::max(2, (int)(w * k)), (int)(h * k) + 1, c); };
    r(-3, -30, 6, 30); r(-11, -22, 4, 10); r(-11, -14, 9, 4); r(8, -27, 4, 11); r(2, -18, 9, 4);
}
static void wgCow(int x, int y) {
    fillB(x, y - 13, 20, 8, HW); for (int i : { 1, 5, 14, 18 }) fillB(x + i, y - 5, 2, 5, HW); fillB(x + 4, y - 12, 6, 4, HK); fillB(x + 13, y - 9, 4, 3, HK); fillB(x - 7, y - 17, 8, 7, HW); fillB(x - 5, y - 15, 2, 2, HK); fillB(x - 7, y - 11, 4, 2, HV); fillB(x + 20, y - 12, 2, 7, HW);
}
static void wgBeside(int i, int x, int land) {               // one thing for every 96 dots
    const int y = WG_HORIZON, r = hash2(i, 7, 3) % 6; static const char* const AD[] = { "GRAVYLAND", "TEETH", "LAST GAS", "THE HOLE", "SHRIMP", "TURN BACK", "EAT", "YARN", "WE ARE NOT LOST", "HELLO KEVIN" };
    if (r == 0) { const char* s = AD[hash2(i, 9, 3) % 10]; const int w = wgWide(s) + 10; for (int p : { x - w / 3, x + w / 3 - 2 }) fillB(p, y - 13, 2, 13, HW); fillB(x - w / 2, y - 24, w, 11, HTW); wgLetters(x - w / 2 + 5, y - 21, s, HTK); return; }
    switch (land) {
    case WG_HOMES: if (r < 4) { fillB(x - 16, y - 15, 32, 15, HW); area({ { x - 20.f, y - 15.f }, { (float)x, y - 25.f }, { x + 20.f, y - 15.f } }, HV); fillB(x - 11, y - 11, 6, 5, HK); fillB(x + 5, y - 11, 6, 5, HK); fillB(x - 3, y - 9, 6, 9, HV); } else { fillB(x - 1, y - 8, 3, 8, HW); disc((float)x, y - 14.f, 10, 7, WG_LEAF); disc(x - 2.f, y - 16.f, 6, 4, HG); } break;
    case WG_CORN: if (r == 1) wgCow(x, y); else for (int c = -30; c < 32; c += 10) {
            const int h = 21 + (hash2(c, i, 5) % 4); fillB(x + c, y - h, 2, h, HG); fillB(x + c + 2, y - h + 6, 3, 6, HW); fillB(x + c, y - h - 2, 2, 2, HW);
            for (int s : { -1, 1 }) bend({ (float)x + c, y - 5.f + s }, { x + c + s * 3.f, y - 15.f }, { x + c + s * 6.f, y - 9.f }, HG, 2);
        } break;
    case WG_WOODS: for (int c = -1; c < 2; c++) wgPine(x + c * 17 + r, y, 24.f + (r + c) % 3 * 3, c ? WG_LEAF : (u32)HG); break;
    case WG_DESERT: if (r < 5) wgCactus(x, y, .7f, HG); else { disc((float)x, y - 4.f, 7, 5, HW); fillB(x - 4, y - 5, 3, 3, HK); fillB(x + 2, y - 5, 3, 3, HK); fillB(x - 3, y, 7, 1, HK); } break;
    default: disc((float)x, y - 1.f, 15, 4, HO); disc(x + 2.f, y - 5.f, 2, 4, HW); disc(x - 6.f, y - 7.f, 2, 4, HW); break;   // it steams
    }
}
// the road, somewhere on the way. Only the strip above the field and the field; what is written under it belongs to the page
static void wgOnRoad(const WgTrip& t, float scroll, float time, bool goes, int fieldEnd = 110) {
    const int land = wgLand(t.miles); const bool night = t.isNight(); const float s = wgFlip ? -scroll : scroll; fillB(0, 0, WG_W, WG_HORIZON, HK);
    if (night) { for (int i = 0; i < 26; i++) fillB(hash2(i, 1, 9) % WG_W, hash2(i, 2, 9) % 13, 2, 1, HW); disc(40, 9, 9, 6, HW); disc(44, 8, 7, 5, HK); }
    wgFar(land, s * .08f); const int first = (int)floorf(-s * .6f / 96) - 1; for (int i = first; i < first + 5; i++) wgBeside(i, (int)(i * 96 + s * .6f) + 30 + hash2(i, 6, 3) % 30, land);
    fillB(0, WG_HORIZON - 1, WG_W, fieldEnd - WG_HORIZON + 1, wgField(land, night)); for (int i = 0; i < 14; i++) { const int x = imod((int)(hash2(i, 4, 5) % 300) + (int)s, 300) - 10, y = WG_HORIZON + 4 + i * 7 % 46; if (y < fieldEnd - 1) { fillB(x, y, 6, 1, HK); fillB(x + 2, y - 1, 2, 1, HK); } }
    WgCar c; c.k = .78f; c.t = &t; c.roll = (wgFlip ? 1 : -1) * scroll / 6; c.bounce = goes && fmodf(time, .5f) < .12f; const int x = wgFlip ? 24 : 182; wgWagon(x, WG_HORIZON + 1, c);
    if (goes) for (int i = 0; i < 3; i++) { const float f = fractf(time * 1.5f + i / 3.f); disc(wgFlip ? 20 - f * 16 : 264 + f * 16, WG_HORIZON - 7 - f * 7, 2 + f * 4, 1 + f * 3, f < .5f ? (u32)HW : WG_GRAY); }
}
static void wgTurned(const WgTrip& t, float time) { wgFlip = true; wgOnRoad(t, time * 90, time, true); wgFlip = false; }

// ------------------------------------------------------------------ the pictures of the stops
static void wgCloud(float x, float y, float s) {
    disc(x, y, 17 * s, 4 * s, HW); disc(x - 7 * s, y - 3 * s, 8 * s, 5 * s, HW); disc(x + 5 * s, y - 5 * s, 9 * s, 6 * s, HW); disc(x + 14 * s, y - 1 * s, 8 * s, 3 * s, HW); disc(x + 2 * s, y + 3 * s, 14 * s, 2 * s, hi(HB, HW, HI_HALF));
}
static void wgSky(int down, int seed) {
    fillB(0, 0, WG_W, down, HB); for (int i = 0; i < 5; i++) wgCloud(hashf(i, seed, 1) * 300 - 10, 8 + hashf(i, seed, 2) * (down - 26), .7f + hashf(i, seed, 3) * .8f);
    fillB(0, down - 6, WG_W, 3, hi(HB, HW, HI_HALF)); fillB(0, down - 3, WG_W, 3, HW);
}
static void wgRidge(int base, int tall, int seed, u32 c, u32 shade) {   // hills with the light from the left
    for (int x = 0; x < WG_W; x++) {
        auto at = [&](int u) { return pnoise(u / 44.f, .5f, 4096, 4096, seed) * .75f + pnoise(u / 13.f, 1.5f, 4096, 4096, seed) * .25f; };
        const int y = base - (int)(at(x) * tall); const bool dark = at(x + 5) < at(x); fillB(x, y, 1, base - y, dark ? shade : c); fillB(x, y, 1, 1, HK);
    }
}
static void wgTufts(int y0, int y1, int n, int seed, u32 c, bool dark = true) {   // grass. The nearer, the longer
    for (int i = 0; i < n; i++) {
        const float v = hashf(i, 1, seed); const int x = hash2(i, 2, seed) % WG_W, y = y0 + (int)(v * (y1 - y0)), h = 2 + (int)(v * 6);
        for (int b = -1; b < 2; b++) path({ { (float)x + b * 2, (float)y }, { x + b * (3.f + v * 3), (float)y - h + abs(b) } }, b || !dark ? c : (u32)HK);
    }
}
static void wgTree(int x, int y, float s) {
    area({ { x - 3 * s, (float)y }, { x - 2 * s, y - 26 * s }, { x + 3 * s, y - 26 * s }, { x + 5 * s, (float)y } }, HK); path({ { x - 1.f, (float)y }, { x - 1.f, y - 20 * s } }, HW, 2);
    for (int i = 0; i < 22; i++) { const float a = hashf(i, x, 4) * TAU, r = sqrtf(hashf(i, x, 5)); const float cx = x + cosf(a) * r * 17 * s, cy = y - 37 * s + sinf(a) * r * 13 * s; disc(cx + 2, cy + 2, 7 * s, 5 * s, HK); disc(cx, cy, 6.4f * s, 4.4f * s, i % 3 ? WG_LEAF : (u32)HG); if (i % 4 == 0) disc(cx - 2, cy - 2, 2.4f * s, 1.6f * s, HW); }
}
// A box with a front, a side to the right that is in the shade, and a roof
static void wgBlock(int x, int y, int w, int h, int d, u32 front, u32 side) {
    fillB(x - 1, y - h - 1, w + 2, h + 2, HK); fillB(x + 1, y - h, w - 1, h, front);
    area({ { x + w + 0.f, (float)y - h }, { x + w + (float)d, y - h - d * .35f }, { x + w + (float)d, y - d * .35f }, { x + w + 0.f, (float)y } }, side); path({ { x + w + 0.f, (float)y - h }, { x + w + (float)d, y - h - d * .35f }, { x + w + (float)d, y - d * .35f }, { x + w + 0.f, (float)y } }, HK, 2);
}
// Both roofs lie on a wgBlock whose top is at y, and are seen from the same place: a little above, a little to the right.
// This one has a ridge along the front. The end of it is a wall like the side of the house
static void wgRoof(int x, int y, int w, int d, int rise, u32 c) {
    const float L = x - 4.f, R = x + w + 3.f, deep = d * .35f, mid = d * .5f, top = y - (float)rise, F = y + 2.f;
    area({ { x + w + 0.f, (float)y }, { x + w + (float)d, y - deep }, { x + w + mid, top + 1 } }, WG_SHADE);
    const std::vector<PV> front = { { L, F }, { L + mid, top }, { R + mid, top }, { R, F } }; area(front, c); path({ front[0], front[1], front[2], front[3], front[0] }, HK, 2);
    path({ { R + mid, top }, { R + d, y - deep + 1 } }, HK, 3);   // the edge of the other half
}
// And this one is flat: a board all around it, and its top
static void wgFlat(int x, int y, int w, int d, u32 board, u32 top) {
    const float L = x - 4.f, R = x + w + 4.f, deep = d * .35f, T = y - 6.f;
    const std::vector<PV> lid = { { L, T }, { L + d, T - deep }, { R + d, T - deep }, { R, T } }; area(lid, top);
    area({ { R, T }, { R + d, T - deep }, { R + d, T - deep + 7 }, { R, T + 7 } }, hi(board, HK, HI_HALF)); fillB((int)L, (int)T, (int)(R - L), 7, board);
    path({ lid[0], lid[1], lid[2], lid[3], lid[0] }, HK, 2); path({ { L, T }, { L, T + 7 }, { R, T + 7 }, { R + d, T - deep + 7 }, { R + d, T - deep } }, HK, 2); path({ { R, T }, { R, T + 7 } }, HK, 2);
}
static void wgWindow(int x, int y, int w, int h) { fillB(x - 2, y - 1, w + 4, h + 2, HK); fillB(x, y, w, h, HW); fillB(x + 2, y + 1, w - 4, h - 2, HK); path({ { x + 3.f, y + h - 3.f }, { x + w * .6f, y + 2.f } }, HW, 2); }
static void wgPump(int x, int y) {
    fillB(x - 2, y - 41, 22, 42, HK); fillB(x, y - 40, 18, 40, HO); fillB(x + 2, y - 37, 14, 10, HW); for (int i = 0; i < 3; i++) fillB(x + 4, y - 35 + i * 3, 10, 1, HK); fillB(x + 2, y - 23, 14, 2, HW); fillB(x - 3, y - 2, 24, 4, HK); fillB(x - 1, y - 1, 20, 2, HW); disc(x + 9.f, y - 44.f, 7, 6, HK); disc(x + 9.f, y - 44.f, 5, 4.4f, HW);
    bend({ x + 19.f, y - 26.f }, { x + 32.f, y - 2.f }, { x + 22.f, y - 30.f }, HK, 2);
}
static void wgStation(const char* name, bool poor) {
    wgBlock(150, 116, 84, 46, 36, poor ? WG_BOARDS : (u32)HW, WG_SHADE); wgFlat(150, 70, 84, 36, HO, poor ? WG_STEEP : (u32)HW);
    if (poor) { area({ { 196, 62 }, { 206, 57 }, { 226, 58 }, { 218, 63 } }, HK); path({ { 192, 63 }, { 214, 55 } }, HO, 2); }   // a hole, and somebody has seen it
    else { wgBlock(206, 61, 16, 9, 8, HW, WG_GRAY); fillB(210, 55, 9, 1, HK); fillB(210, 57, 9, 1, HK); }
    fillB(156, 79, 30, 22, HK); fillB(158, 80, 26, 20, HW); fillB(160, 81, 22, 18, HK); wgWindow(190, 80, 14, 18); fillB(211, 78, 18, 38, HK); fillB(213, 80, 14, 36, poor ? WG_GRAY : WG_BOARDS); fillB(223, 97, 2, 3, HK);
    disc(171, 90, 7, 6, HW); fillB(163, 96, 17, 3, HW); fillB(166, 88, 3, 3, HK); fillB(173, 88, 3, 3, HK); fillB(168, 93, 7, 1, HK);   // he does not blink
    if (poor) { path({ { 160, 97 }, { 183, 81 } }, HW, 3); path({ { 150, 84 }, { 156, 90 }, { 152, 100 }, { 158, 114 } }, HK, 2); }
    fillB(34, 34, 4, 90, HK); fillB(34, 34, 2, 90, HW); wgSign(66, 24, name, 0, 2); wgPump(84, 126); wgPump(116, 122);
}
static void wgYarn(float cx, float cy, float r) {
    disc(cx, cy, r + 2, r + 1, HK);
    oval(cx, cy, r, r, [&](float u, float v, int, int) -> u32 {
        const float turn = floorf((u * .7f + v * .4f + 2) * 2.2f); const int kind = imod((int)turn, 3); const float a = kind == 0 ? u + v * v * .5f : kind == 1 ? v - u * u * .4f : (u - v) * .8f;
        const int strand = imod((int)floorf(a * r * .5f), 4); const float light = -u * .6f - v * .6f; if (strand == 0) return HK; if (light < -.45f) return hi(HV, HK, HI_HALF); return strand == 2 && light > .1f ? HW : HV;
    });
}
static void wgFountain(float t) {                            // the only one
    disc(176, 128, 86, 18, HK); disc(176, 126, 83, 16, HW); disc(176, 127, 76, 12, HK); disc(176, 127, 74, 11, HO); for (int i = 0; i < 9; i++) fillB(112 + i * 14, 122 + (i * 5 + (int)(t * 3)) % 10, 10, 1, HK);
    fillB(166, 74, 21, 52, HK); fillB(168, 74, 17, 52, HW); fillB(178, 74, 7, 52, WG_SHADE); disc(176, 78, 40, 8, HK); disc(176, 76, 38, 7, HW); disc(176, 76, 32, 4, HO);
    area({ { 148, 34 }, { 196, 34 }, { 212, 24 }, { 206, 44 }, { 192, 58 }, { 160, 58 }, { 146, 46 } }, HK); area({ { 151, 36 }, { 196, 36 }, { 208, 28 }, { 203, 43 }, { 190, 56 }, { 162, 56 }, { 149, 45 } }, HW); area({ { 182, 36 }, { 196, 36 }, { 208, 28 }, { 203, 43 }, { 190, 56 }, { 178, 56 } }, WG_SHADE); bend({ 148, 38 }, { 126, 42 }, { 152, 52 }, HK, 3); fillB(170, 57, 12, 14, HK); fillB(172, 57, 8, 14, HW);   // a gravy boat on top
    for (int s : { -1, 1 }) for (int i = 0; i < 40; i++) { const float f = fractf(i / 40.f + t * .5f), x = 176 + s * (18 + f * 46), y = 34 - 26 * f + 116 * f * f; disc(x, y, 3.4f, 3, HK); disc(x, y, 2.4f, 2.2f, i % 5 ? HO : HW); }
}
// The bridge, from the middle of its road. Everything is placed in front of one eye: `side` and `up` in dots at distance 1,
// and `z` is how far away. All of it runs to the same point on the horizon
struct WgEye {
    float x = 150, y = 62;
    PV at(float side, float up, float z) const { return { x + side / z, y - up / z }; }
};
static void wgBridge() {
    const WgEye eye; const float ROAD = 105, LEG = 122, FLOOR = -98, TOP = 95, FIRST = 1.6f, SPAN = 2.2f, END = 9.4f;   // END: the far shore
    const int TOWERS = 4, BOLD = 2;   // only the first BOLD towers have room for outlines
    auto strip = [&](float a, float b, float z0, float z1, u32 ink) { area({ eye.at(a, FLOOR, z0), eye.at(a, FLOOR, z1), eye.at(b, FLOOR, z1), eye.at(b, FLOOR, z0) }, ink); };
    // the far shore, from the water to the horizon. The road lands on it and goes on
    const int shore = (int)eye.at(0, FLOOR, END).y; fillB(0, (int)eye.y, WG_W, shore - (int)eye.y + 1, HG); fillB(0, (int)eye.y, WG_W, 1, HK);
    for (int x = 0; x < WG_W; x += 2) { const int y = shore + (int)(pnoise(x / 30.f, 4.5f, 4096, 4096, 12) * 5); fillB(x, shore, 2, y - shore + 1, HG); fillB(x, y, 2, 2, HK); fillB(x, y + 3, 2, 1, HW); }
    strip(-ROAD - 22, ROAD + 22, END - .1f, 60, HK); strip(-ROAD, ROAD, END - .1f, 60, WG_GRAY);
    // the deck: its edge, a walkway on both sides and the road
    strip(-LEG - 9, LEG + 9, .9f, END, HK); strip(-LEG - 3, LEG + 3, .9f, END, HW); strip(-ROAD - 4, ROAD + 4, .9f, END, HK); strip(-ROAD, ROAD, .9f, END, WG_GRAY);
    for (int i = 0; i < 12; i++) { const float z = .95f + i * .7f; strip(-4, 4, z, z + .35f, HW); }
    // the cable hangs lowest between two towers
    auto cable = [&](float z) { const float q = fractf((z - FIRST) / SPAN + 1) * 2 - 1; return mixf(-52, TOP, q * q); };
    // Wires are painted in columns of two dots, the width of one color, so that they come out as even steps
    auto wires = [&](float s, float z0, float z1, int thick, bool hangers) {
        const float side = s * LEG; const int a = (int)eye.at(side, 0, z0).x & ~1, b = (int)eye.at(side, 0, z1).x & ~1, lo = std::max(0, std::min(a, b)), hi2 = std::min(WG_W, std::max(a, b));
        auto level = [&](int x) { const float z = std::min(std::max(side / (x + 1 - eye.x), z0 + .001f), z1 - .001f); return (int)eye.at(side, cable(z), z).y; };
        for (int x = lo; x < hi2; x += 2) { const int y = level(x), n = x + 2 < hi2 ? level(x + 2) : y; fillB(x, std::min(y, n), 2, std::max(abs(n - y), thick), HK); }
        if (hangers) for (int x = lo + 6; x < hi2 - 4; x += 6) { const float z = side / (x + 1 - eye.x); fillB(x, level(x), 2, (int)eye.at(0, FLOOR, z).y - level(x), HK); }
    };
    for (int i = TOWERS - 1; i >= 0; i--) {
        const float z = FIRST + i * SPAN, back = z - SPAN;       // a tower, and the cables from it toward the eye
        for (float s : { -1.f, 1.f }) {
            const PV top = eye.at(s * LEG, TOP + 6, z), foot = eye.at(s * LEG, FLOOR - 26, z);
            const int w = std::max(2, (int)(13 / z)), x = (int)top.x - w / 2, y = (int)top.y, h = (int)(foot.y - top.y);
            if (i < BOLD) fillB(x- 2, y - 1, w + 4, h + 2, HK);
            fillB(x, y, w, h, HO); if (w > 5) fillB(x + w - 3, y, 3, h, WG_ROCK);
        }
        for (float up : { TOP - 8, 30.f }) {                     // the beams between the legs
            const PV a = eye.at(-LEG, up, z), b = eye.at(LEG, up, z); const int h = std::max(2, (int)(14 / z)), half = std::max(2, (int)(13 / z)) / 2 + 1;
            if (i < BOLD) fillB((int)a.x + half, (int)a.y - 1, (int)(b.x - a.x) - half * 2, h + 2, HK);
            fillB((int)a.x + half, (int)a.y, (int)(b.x - a.x) - half * 2, h, HO);
        }
        if (i < BOLD) for (float s : { -1.f, 1.f }) wires(s, std::max(back, .7f), z, i ? 2 : 3, i > 0);
    }
}
static void wgStopPicture(int stop, const WgTrip& t, float time) {
    WgCar c; c.t = &t; c.edge = true; ClipTo k({ 0, 0, WG_W, WG_PIC });
    switch (stop) {
    case 0:                                                  // the driveway
        wgSky(76, 3); wgRidge(80, 20, 5, HG, WG_LEAF); fillB(0, 78, WG_W, 82, HG); wgBlock(22, 104, 40, 30, 14, WG_BOARDS, WG_SHADE); wgRoof(22, 74, 40, 14, 14, WG_STEEP); wgWindow(30, 82, 12, 10);
        wgBlock(112, 112, 74, 40, 22, WG_BOARDS, WG_SHADE); wgRoof(112, 72, 74, 22, 22, WG_SHADE); wgBlock(186, 112, 60, 36, 22, HW, WG_SHADE); wgRoof(186, 76, 60, 22, 16, WG_GRAY); fillB(160, 42, 12, 16, HK); fillB(162, 43, 8, 14, WG_GRAY);
        wgWindow(120, 82, 18, 14); fillB(150, 82, 18, 30, HK); fillB(152, 84, 14, 28, WG_SHADE); wgWindow(172, 84, 9, 10); fillB(192, 84, 48, 28, HK); for (int i = 0; i < 4; i++) fillB(194, 85 + i * 7, 44, 5, HW);
        area({ { 190, 113 }, { 242, 113 }, { 268, 160 }, { 120, 160 } }, WG_GRAY); wgTree(268, 120, 1.1f); wgTufts(116, 160, 60, 4, HK); c.k = 1.02f; wgWagon(128, 150, c);
        wgFigure(80, 122, 2, 1.1f, true, 6 + sinf(time * 5) * 4); fillB(56, 128, 4, 20, HK); fillB(48, 118, 22, 12, HK); fillB(50, 119, 18, 10, HW); fillB(66, 114, 3, 8, HK); wgBinny(14, 152); break;
    case 1:                                                  // gas
        wgSky(84, 7); wgRidge(90, 16, 6, HG, WG_LEAF); fillB(0, 90, WG_W, 20, HG); fillB(0, 108, WG_W, 52, WG_GRAY); fillB(0, 107, WG_W, 1, HK); wgStation("GAS 'N' REGRET", false);
        fillB(20, 146, 216, 3, HW); disc(108, 138, 13, 3, HK); disc(104, 137, 5, 1, HW); wgBinny(244, 138); break;
    case 2: {                                                // the bridge goes on and on, and the river does not
        wgSky(62, 11); wgRidge(64, 24, 8, HW, WG_SHADE); fillB(0, 64, WG_W, 96, HB); for (int i = 0; i < 90; i++) { const int y = 66 + hash2(i, 1, 6) % 92, w = 4 + (y - 60) / 6; fillB(hash2(i, 2, 6) % WG_W, y, w, 1, i % 4 ? HW : HK); }
        area({ { 0, 134 }, { 90, 128 }, { 210, 128 }, { 280, 134 }, { 280, 160 }, { 0, 160 } }, HK); area({ { 0, 136 }, { 90, 130 }, { 210, 130 }, { 280, 136 }, { 280, 160 }, { 0, 160 } }, WG_LEAF);
        wgBridge();
        wgBlock(8, 146, 34, 50, 16, HW, WG_SHADE); wgFlat(8, 96, 34, 16, HO, HW); wgWindow(14, 116, 22, 16); disc(25, 126, 4, 5, HW); fillB(20, 119, 11, 2, HW); wgSign(25, 101, "TOLL", 0, 1);
        fillB(58, 134, 92, 6, HK); for (int i = 0; i < 9; i++) fillB(60 + i * 10, 135, 8 + (i < 8) * 2, 4, i & 1 ? HO : HW); fillB(54, 130, 8, 20, HK); fillB(56, 131, 4, 18, HW);   // the barrier
        wgBinny(238, 156); break; }
    case 3:                                                  // yarn
        wgSky(80, 13); wgRidge(86, 14, 9, HG, WG_LEAF); fillB(0, 84, WG_W, 76, WG_LAWN); fillB(82, 26, 6, 104, HK); fillB(84, 26, 2, 104, HW); fillB(236, 26, 6, 104, HK); fillB(238, 26, 2, 104, HW); area({ { 72, 28 }, { 162, 2 }, { 252, 28 } }, HK); area({ { 80, 26 }, { 162, 4 }, { 244, 26 } }, WG_STEEP);
        wgYarn(162, 84, 50); bend({ 200, 116 }, { 236, 142 }, { 272, 128 }, HK, 4); bend({ 200, 116 }, { 236, 142 }, { 272, 128 }, HV, 2); fillB(90, 128, 146, 6, HK); fillB(92, 129, 142, 3, HW); for (int i = 0; i < 12; i++) fillB(66 + i * 17, 124, 3, 16, HK); fillB(66, 130, 190, 2, HK);
        wgSign(40, 62, "NO. 2", 60, 2); wgFigure(60, 150, 2, .8f, true); wgFigure(92, 152, 4, .8f, true); wgTufts(138, 160, 40, 3, HK); wgBinny(14, 154); break;
    case 4:                                                  // Aunt Carol
        wgSky(78, 17); wgRidge(84, 12, 4, HG, WG_LEAF); fillB(0, 82, WG_W, 78, HG); wgBlock(84, 118, 110, 48, 34, WG_BOARDS, WG_SHADE); wgRoof(84, 70, 110, 34, 32, WG_STEEP); fillB(190, 26, 14, 24, HK); fillB(192, 27, 10, 22, WG_GRAY); for (int i = 0; i < 3; i++) disc(198.f + i * 7, 20.f - i * 6, 4.f + i * 2, 3.f + i, HW);
        for (int x : { 94, 160 }) { wgWindow(x, 82, 24, 20); area({ { x + 1.f, 82 }, { x + 11.f, 82 }, { x + 1.f, 100 } }, HV); area({ { x + 23.f, 82 }, { x + 13.f, 82 }, { x + 23.f, 100 } }, HV); } fillB(130, 80, 20, 38, HK); fillB(132, 82, 16, 36, HV); disc(144, 101, 2, 2, HW);
        area({ { 132, 119 }, { 150, 119 }, { 172, 160 }, { 118, 160 } }, WG_GRAY); for (int i = 0; i < 28; i++) { const int x = i * 10 + 2; if (x > 112 && x < 170) continue; fillB(x, 131, 7, 20, HK); fillB(x + 2, 132, 4, 18, HW); fillB(x + 3, 130, 2, 2, HW); } fillB(0, 138, 114, 2, HW); fillB(172, 138, 108, 2, HW);
        for (int i = 0; i < 26; i++) { const int x = 4 + i * 11; if (x > 108 && x < 174) continue; const int y = 125 + i * 7 % 5; fillB(x, y, 1, 7, HK); disc((float)x, (float)y - 1, 4, 3, HK); disc((float)x, (float)y - 1, 3, 2, i % 3 ? HV : HW); } wgFigure(196, 130, 4, 1.05f, true); wgTufts(152, 160, 30, 8, HK, false); wgBinny(82, 158); break;
    case 5: {                                                // the road goes under a bridge, and so does the water
        wgSky(44, 19); area({ { 0, 160 }, { 0, 60 }, { 48, 44 }, { 70, 160 } }, WG_LEAF); area({ { 280, 160 }, { 280, 52 }, { 236, 44 }, { 218, 160 } }, WG_LEAF); fillB(0, 26, WG_W, 32, HK); fillB(0, 28, WG_W, 27, HW); fillB(0, 44, WG_W, 11, WG_GRAY); fillB(0, 34, WG_W, 1, HK); for (int i = 0; i < 15; i++) { fillB(4 + i * 20, 12, 4, 15, HK); fillB(5 + i * 20, 13, 2, 14, HW); } fillB(0, 12, WG_W, 3, HK); fillB(0, 13, WG_W, 1, HW);
        fillB(36, 56, 26, 104, HK); fillB(38, 57, 21, 103, HW); fillB(50, 57, 9, 103, WG_SHADE); fillB(218, 56, 26, 104, HK); fillB(220, 57, 21, 103, HW); fillB(220, 57, 12, 103, WG_SHADE); fillB(61, 58, 158, 102, HK);
        const int top = 118 - (int)(t.feet * 6); for (int y = top; y < WG_PIC; y++) fillB(0, y, WG_W, 1, HB); for (int i = 0; i < 80; i++) { const int y = top + 1 + hash2(i, 1, 8) % (WG_PIC - top - 1), w = 5 + (y - top) / 5; fillB(imod((int)(hash2(i, 2, 8) % 300) + (int)(time * (3 + i % 4)), 300) - 10, y, w, 1, i % 3 ? HW : HK); }
        wgSign(140, 32, "MAX 12 FT", 0, 2); path({ { 150, top - 16.f }, { 158, top - 16.f }, { 164, top + 3.f } }, HW, 2); area({ { 160, top - 12.f }, { 196, top - 14.f }, { 190, top + 3.f }, { 165, top + 3.f } }, HW); for (int i = 0; i < 5; i++) path({ { 167.f + i * 6, top - 12.f }, { 169.f + i * 5, top + 2.f } }, HK, 2); fillB(162, top - 6, 32, 1, HK);
        area({ { 0, 136 }, { 62, 128 }, { 104, 160 }, { 0, 160 } }, HK); area({ { 0, 139 }, { 60, 131 }, { 98, 160 }, { 0, 160 } }, WG_GRAY); path({ { 6, 156 }, { 34, 148 } }, HW, 3); wgBinny(12, 146); break; }
    case 6:                                                  // the buffet at the crossing
        wgSky(80, 23); wgRidge(86, 14, 12, HG, WG_LEAF); fillB(0, 84, WG_W, 76, WG_LAWN); wgBlock(70, 116, 138, 38, 34, HW, WG_SHADE); wgRoof(70, 78, 138, 34, 26, WG_ROCK);
        for (int i = 0; i < 4; i++) { wgWindow(78 + i * 25, 88, 18, 15); disc(87.f + i * 25, 99, 4, 5, HW); fillB(82 + i * 25, 102, 10, 1, HW); } fillB(182, 86, 20, 30, HK); fillB(184, 88, 16, 28, WG_BOARDS); wgSign(136, 63, "ALL YOU CAN", 0, 2);
        fillB(24, 20, 5, 100, HK); fillB(26, 20, 2, 100, HW); wgSign(50, 14, "BUFFET", 0, 2);        area({ { 0, 132 }, { 280, 122 }, { 280, 136 }, { 0, 150 } }, HK); area({ { 0, 134 }, { 280, 124 }, { 280, 134 }, { 0, 148 } }, WG_GRAY); area({ { 150, 118 }, { 170, 118 }, { 250, 160 }, { 196, 160 } }, WG_GRAY); path({ { 0, 141 }, { 150, 135 } }, HW, 2); path({ { 164, 122 }, { 222, 160 } }, HW, 2); wgFigure(114, 128, 0, .7f, true); wgFigure(130, 128, 4, .7f, true); wgFigure(148, 127, 0, .7f, true); wgBinny(20, 128); break;
    case 7:                                                  // a hole
        wgSky(70, 29); wgRidge(78, 26, 14, HO, WG_ROCK); fillB(0, 76, WG_W, 84, WG_SAND); disc(150, 122, 112, 30, HK); disc(150, 121, 109, 28, HO); disc(150, 123, 104, 26, WG_ROCK); disc(150, 126, 98, 23, HK);
        for (int i = 0; i < 26; i++) { const float a = .35f + i * .1f; path({ { 150 - cosf(a) * 97, 126 + sinf(-a) * 22 }, { 150 - cosf(a) * 90, 134 + sinf(-a) * 18 } }, HW, 2); }
        for (int i = 0; i < 17; i++) { const float a = PI_ + .3f + i * .16f, x = 150 + cosf(a) * 116, y = 120 + sinf(a) * 33; fillB((int)x - 1, (int)y - 15, 5, 17, HK); fillB((int)x, (int)y - 14, 2, 15, HW); if (i < 16) { const float b = a + .16f; path({ { x, y - 11 }, { 150 + cosf(b) * 116, 109 + sinf(b) * 33 } }, HK, 3); path({ { x, y - 10 }, { 150 + cosf(b) * 116, 110 + sinf(b) * 33 } }, HW, 1); } }
        if (!wgNoDad) wgFigure(108, 92, 0, .8f, true);
        wgFigure(126, 91, 1, .8f, true); wgFigure(142, 90, 3, .8f, true); wgSign(62, 34, "THE HOLE", 36, 2); wgBlock(214, 92, 36, 42, 22, HW, WG_SHADE); wgFlat(214, 50, 36, 22, HO, HW); wgWindow(221, 57, 22, 13); fillB(217, 71, 30, 3, HK); fillB(218, 71, 28, 1, HW); wgSign(232, 78, "$4", 0, 1); wgBinny(4, 104); break;
    case 8:                                                  // the car wash
        wgSky(76, 31); wgRidge(82, 18, 15, HO, WG_ROCK); fillB(0, 80, WG_W, 80, WG_SAND); wgBlock(96, 132, 122, 74, 40, HW, WG_SHADE); wgFlat(96, 58, 122, 40, HB, HW); for (int x : { 128, 176 }) { disc((float)x + 6, 45, 11, 4, HK); disc((float)x + 6, 45, 9, 3, hi(HW, HK, HI_LINES)); }
        wgSign(142, 62, "CAR WASH", 0, 1);
        fillB(106, 80, 74, 52, HK); for (int i = 0; i < 9; i++) { const float x = 110 + i * 8 + 2 * sinf(time * 5 + i); fillB((int)x, 81, 5, 48, i & 1 ? HB : HW); } fillB(106, 80, 74, 3, HK); wgSign(201, 74, "$4", 0, 1); fillB(188, 92, 24, 26, HK); fillB(190, 93, 20, 24, WG_BOARDS);
        area({ { 0, 140 }, { 104, 132 }, { 184, 132 }, { 150, 160 }, { 0, 160 } }, WG_GRAY); c.k = .8f; c.roll = time; wgWagon(66, 146, c); for (int i = 0; i < 26; i++) { const float f = fractf(time * .22f + hashf(i, 3, 3)), r = 2.f + i % 4, x = 96 + hashf(i, 1, 3) * 100, y = 136 - f * 74; disc(x, y, r + 1, r, HB); disc(x, y, r - 1, r - 1, HW); } wgCactus(258, 134, 1.2f, HK); wgBinny(14, 134); break;
    case 9:                                                  // last gas
        wgSky(84, 37); wgRidge(92, 34, 16, HO, WG_ROCK); fillB(0, 90, WG_W, 70, WG_SAND); wgStation("LAST GAS", true); area({ { 0, 128 }, { 280, 124 }, { 280, 146 }, { 0, 154 } }, WG_GRAY); path({ { 0, 141 }, { 280, 135 } }, HW, 2); wgCactus(20, 124, 1.3f, HK); wgCactus(262, 158, 1.1f, HK); wgBinny(222, 142);
        disc(180, 152, 9, 4, HW); fillB(176, 149, 3, 2, HK); fillB(182, 149, 3, 2, HK); path({ { 188, 150 }, { 200, 146 } }, HW, 2); break;
    case 10:                                                 // the roundabout
        wgSky(58, 41); wgRidge(66, 14, 17, HG, WG_LEAF); fillB(0, 64, WG_W, 96, WG_LAWN); area({ { 0, 96 }, { 280, 96 }, { 280, 112 }, { 0, 112 } }, WG_GRAY); area({ { 120, 64 }, { 156, 64 }, { 176, 160 }, { 96, 160 } }, WG_GRAY); disc(140, 108, 112, 38, HK); disc(140, 108, 109, 36, WG_GRAY); for (int i = 0; i < 22; i++) { const float a = i * TAU / 22; fillB((int)(140 + 82 * cosf(a)) - 4, (int)(108 + 26 * sinf(a)), 9, 2, HW); }
        disc(140, 106, 56, 18, HK); disc(140, 105, 53, 16, HG); wgTufts(98, 116, 22, 5, HK, false); fillB(120, 82, 41, 26, HK); fillB(122, 83, 37, 24, HW); fillB(144, 83, 15, 24, WG_SHADE); fillB(116, 104, 49, 5, HK); fillB(118, 105, 45, 3, HW);
        wgFigure(140, 82, 0, 1.25f, true, 4); if (fmodf(time, 3) < .2f) fillB(135, 32, 12, 3, HW); for (int i = 0; i < 4; i++) { const int x = i < 2 ? 30 : 250, y = i & 1 ? 122 : 58; wgSign(x, y, "EXIT", 14, 2); }
        c.k = .55f; wgWagon(196, 138, c); wgBinny(66, 158); break;
    case 11:                                                 // Gravyland
        wgSky(92, 43); wgRidge(96, 30, 18, HO, WG_ROCK); fillB(0, 94, WG_W, 66, WG_GRAY); wgFountain(time); fillB(10, 40, 9, 100, HK); fillB(12, 41, 5, 98, HW); fillB(104, 40, 9, 100, HK); fillB(106, 41, 5, 98, HW); disc(14, 38, 6, 5, HK); disc(14, 38, 4, 3.6f, HO); disc(108, 38, 6, 5, HK); disc(108, 38, 4, 3.6f, HO);
        wgSign(61, 48, "GRAVYLAND", 0, 2); for (int i = 0; i < 6; i++) wgFigure(120 + i * 27, 156 + i % 2 * 3, (i * 2 + 1) % 5, .62f, true); for (int i = 1; i < WG_FAMILY; i++) if (t.who[i].alive) wgFigure(8 + i * 20, 157, i, .95f, true); wgFigure(108, 157, 0, .95f, true); break;
    }
}
// a picture with its name, as it is shown when one arrives
static void wgCaption(const str& a, const str& b) { fillB(0, WG_PIC, WG_W, 20, HTW); hiMid(WG_PIC + 2, a, true); hiMid(WG_PIC + 10, b, true); }

// ------------------------------------------------------------------ a stone, as large as the screen
static void wgStone(const WgGrave& g, const str& typed, bool typing, float time) {
    fillB(0, 0, WG_W, WG_H, HK); const int foot = 158;
    auto slab = [&](float in, u32 c) { area({ { 44 + in, (float)foot }, { 40 + in, 74 }, { 48 + in, 40 + in * .5f }, { 72 + in * .6f, 18 + in * .7f }, { 118, 7 + in * .7f }, { 168, 5 + in * .7f }, { 206 - in * .6f, 14 + in * .7f }, { 234 - in, 38 + in * .5f }, { 242 - in, 76 }, { 236 - in, (float)foot } }, c); };
    slab(0, HW); { ClipTo k({ 0, 0, WG_W, foot }); for (int y = 4; y < foot; y++) for (int x = 40; x < 244; x++) { const float n = pnoise(x / 17.f, y / 11.f, 4096, 4096, 3), edge = std::max(fabsf(x - 141.f) / 100, fabsf(y - 84.f) / 78); if (n + edge > 1.42f && SF->p[(size_t)y * WG_W + x] == HW) dot1(x, y, n > .62f ? hi(HW, HK, HI_THICK) : WG_SHADE); } }
    for (int i = 0; i < 9; i++) { const float x = 52.f + hash2(i, 1, 12) % 176, y = 14.f + hash2(i, 2, 12) % 24; path({ { x, y }, { x + 6, y + 3 }, { x + 9, y + 9 } }, HK, 2); }
    // a smooth place for the words
    for (int y = 34; y < 140; y++) { const int l = 62 + (int)(pnoise(y / 9.f, .5f, 4096, 4096, 7) * 10), r = 222 - (int)(pnoise(y / 8.f, 2.5f, 4096, 4096, 7) * 10); fillB(l - 2, y, 2, 1, HK); fillB(l, y, r - l, 1, HTW); fillB(r, y, 2, 1, HK); }
    hiMid(42, "Here lies", true, 142); hiMid(52, g.name.substr(0, 21), true, 142); hiMid(66, "died of", true, 142); hiMid(74, g.cause, true, 142);
    int y = 92; for (auto& l : hiWrap(typed + (typing && fmodf(time, .8f) < .5f ? "\x7F" : ""), 20)) { hiMid(y, l, true, 142); y += 9; }
    path({ { 0, (float)foot }, { 279, (float)foot } }, HG); for (int i = 0; i < 90; i++) { const float x = (float)(hash2(i, 1, 13) % WG_W), h = 4.f + hash2(i, 2, 13) % (x < 52 || x > 230 ? 34 : 10), lean = hash2(i, 3, 13) % 17 - 8.f; bend({ x, (float)foot }, { x, foot - h * .6f }, { x + lean, foot - h }, i % 4 ? HG : HW, 1); }
}

// ------------------------------------------------------------------ what one has, for the list of it
static void wgThing(int ware, int x, int y) {                // about 40 x 28, y: where it stands
    switch (ware) {
    case WS_GAS: fillB(x + 4, y - 24, 26, 24, HO); fillB(x + 8, y - 30, 12, 3, HO); fillB(x + 8, y - 30, 2, 7, HO); fillB(x + 18, y - 30, 2, 7, HO); area({ { x + 26.f, y - 24.f }, { x + 36.f, y - 33.f }, { x + 38.f, y - 30.f }, { x + 30.f, y - 20.f } }, HW); path({ { x + 7.f, y - 20.f }, { x + 26.f, y - 4.f } }, HK, 2); path({ { x + 26.f, y - 20.f }, { x + 7.f, y - 4.f } }, HK, 2); break;
    case WS_SNACKS: area({ { x + 2.f, (float)y }, { x + 4.f, y - 26.f }, { x + 24.f, y - 26.f }, { x + 26.f, (float)y } }, HW); for (int i = 0; i < 4; i++) fillB(x + 4 + i * 6, y - 27, 3, 3, HK); area({ { x + 6.f, y - 6.f }, { x + 14.f, y - 20.f }, { x + 22.f, y - 6.f } }, HO); fillB(x + 13, y - 14, 2, 2, HK); fillB(x + 11, y - 9, 2, 2, HK); disc(x + 34.f, y - 5.f, 7, 5, HO); disc(x + 34.f, y - 5.f, 3, 2, HK); break;
    case WS_PATIENCE: fillB(x + 6, y - 30, 24, 3, HO); fillB(x + 6, y - 3, 24, 3, HO); area({ { x + 9.f, y - 27.f }, { x + 27.f, y - 27.f }, { x + 19.f, y - 15.f }, { x + 27.f, y - 3.f }, { x + 9.f, y - 3.f }, { x + 17.f, y - 15.f } }, HW); area({ { x + 11.f, y - 26.f }, { x + 25.f, y - 26.f }, { x + 21.f, y - 20.f }, { x + 15.f, y - 20.f } }, HK); break;
    case WS_UNDERWEAR: for (int i = 0; i < 2; i++) { const float u = x + i * 12.f, v = y - i * 10.f; area({ { u, v - 14 }, { u + 26, v - 14 }, { u + 27, v - 7 }, { u + 17, v }, { u + 9, v }, { u - 1, v - 7 } }, HK); area({ { u + 2, v - 13 }, { u + 24, v - 13 }, { u + 24, v - 8 }, { u + 15, v - 1 }, { u + 11, v - 1 }, { u + 2, v - 8 } }, HW); fillB((int)u + 2, (int)v - 11, 23, 1, HB); } break;
    default: disc(x + 18.f, y - 14.f, 17, 14, HW); disc(x + 18.f, y - 14.f, 15, 12, hi(HK, HW, HI_DOTS)); disc(x + 18.f, y - 14.f, 9, 7, HW); disc(x + 18.f, y - 14.f, 5, 4, HK); disc(x + 18.f, y - 14.f, 2, 2, HO); break;
    }
}
// The way, from the right to the left. Dad has added a loop to it
static PV wgWay(float miles) {
    static const PV P[] = { { 256, 54 }, { 236, 66 }, { 214, 56 }, { 190, 74 }, { 176, 98 }, { 192, 112 }, { 204, 96 }, { 176, 84 }, { 146, 92 }, { 126, 72 }, { 100, 78 }, { 80, 100 }, { 56, 96 }, { 40, 116 }, { 24, 110 } };
    const int n = (int)(sizeof P / sizeof *P) - 1; const float f = clampv(miles / WG_ALL, 0.f, 1.f) * n; const int i = std::min(n - 1, (int)f); return { mixf(P[i].x, P[i + 1].x, f - i), mixf(P[i].y, P[i + 1].y, f - i) };
}
static void wgMap(float miles, float time) {
    fillB(8, 22, 264, 122, HW); fillB(10, 23, 260, 120, HK); { ClipTo k({ 12, 24, 256, 118 }); fillB(12, 24, 256, 118, HB);
        area({ { 10, 60 }, { 30, 36 }, { 90, 30 }, { 150, 38 }, { 214, 28 }, { 270, 36 }, { 262, 92 }, { 244, 128 }, { 196, 138 }, { 150, 130 }, { 96, 142 }, { 40, 136 }, { 16, 116 } }, HW); area({ { 14, 61 }, { 32, 38 }, { 90, 32 }, { 150, 40 }, { 214, 30 }, { 266, 38 }, { 259, 91 }, { 242, 126 }, { 196, 136 }, { 150, 128 }, { 96, 140 }, { 42, 134 }, { 19, 115 } }, HK);
        for (int i = 0; i < 9; i++) { const int x = 88 + i * 9 % 50, y = 46 + i * 5 % 22; area({ { x - 5.f, y + 4.f }, { (float)x, y - 4.f }, { x + 5.f, y + 4.f } }, HW); fillB(x, y, 3, 4, HK); } bend({ 222, 30 }, { 204, 74 }, { 226, 134 }, HB, 2); }
    for (float m = 0; m < WG_ALL; m += 6) { const PV p = wgWay(m); if (m <= miles) fillB((int)p.x, (int)p.y, 3, 2, HO); else if ((int)(m / 6) % 4 < 2) fillB((int)p.x, (int)p.y, 2, 1, HW); }
    for (auto& s : WG_STOPS) { const PV p = wgWay((float)s.mile); fillB((int)p.x - 3, (int)p.y - 2, 8, 6, HK); fillB((int)p.x - 2, (int)p.y - 1, 6, 4, s.mile <= miles ? HO : HW); }
    const PV p = wgWay(miles); if (fmodf(time, .8f) < .5f) { path({ { p.x - 6, p.y - 5 }, { p.x + 6, p.y + 5 } }, HTW, 2); path({ { p.x + 6, p.y - 5 }, { p.x - 6, p.y + 5 } }, HTW, 2); }
}

// ------------------------------------------------------------------ the buffet
static void wgFood(int f, int x, int y) {                    // y: where it stands. What is green should not be
    const float X = (float)x, Y = (float)y;
    switch (f) {
    case WF_HOTDOG: disc(X, Y - 4, 12, 4, HW); disc(X, Y - 6, 13, 3, HK); disc(X, Y - 6, 12, 2.4f, HO); break;
    case WF_EGG: disc(X, Y - 4, 10, 4, HW); disc(X, Y - 5, 4, 2.4f, HO); break;
    case WF_PIE: area({ { X - 12, Y - 7 }, { X + 12, Y - 7 }, { X + 8, Y }, { X - 8, Y } }, HW); disc(X, Y - 8, 13, 4, HO); for (int i = -8; i <= 6; i += 6) path({ { X + i, Y - 6 }, { X + i + 4, Y - 10 } }, HK, 2); break;
    case WF_JELLO: area({ { X - 9, Y - 2 }, { X - 5, Y - 13 }, { X + 5, Y - 13 }, { X + 9, Y - 2 } }, HV); path({ { X - 5, Y - 4 }, { X - 3, Y - 11 } }, HW, 2); fillB(x - 11, y - 2, 22, 2, HW); break;
    case WF_CHICKEN: disc(X - 2, Y - 7, 11, 7, HO); disc(X - 5, Y - 9, 4, 2, HW); path({ { X + 7, Y - 7 }, { X + 14, Y - 12 } }, HW, 3); disc(X + 15, Y - 12, 2.4f, 2.4f, HW); break;
    case WF_SALAD: disc(X, Y - 9, 10, 4, HW); area({ { X - 12, Y - 8 }, { X + 12, Y - 8 }, { X + 7, Y }, { X - 7, Y } }, HB); fillB(x - 4, y - 11, 2, 2, HK); fillB(x + 3, y - 10, 2, 2, HK); break;
    case WF_SHRIMP: bend({ X + 8, Y - 11 }, { X - 17, Y - 13 }, { X + 2, Y - 2 }, HG, 4); path({ { X + 10, Y - 10 }, { X + 15, Y - 14 } }, HG, 2); fillB(x + 7, y - 10, 2, 2, HK); break;
    case WF_OLDEGG: disc(X, Y - 4, 10, 4, HG); disc(X, Y - 5, 4, 2.4f, HW); break;
    default: disc(X, Y - 6, 11, 6, hi(HG, HK, HI_HALF)); disc(X - 3, Y - 8, 6, 3, HG); fillB(x + 2, y - 9, 4, 4, HW); fillB(x + 3, y - 8, 2, 2, HK); break;
    }
}
static void wgBuffetPicture(const WgBuffet& b, float time) {
    fillB(0, 0, WG_W, WG_H, HK);
    // the man, and what he reads
    const bool looks = b.man == WgBuffet::LOOKS; disc(140, 22, 13, 13, HW); fillB(126, 4, 29, 9, HW); fillB(124, 12, 33, 1, HK); const int e = looks ? (b.hx < 115 ? -2 : b.hx > 165 ? 2 : 0) : 0;
    for (int s : { 131, 143 }) { fillB(s, 19, 7, 5, HK); fillB(s + 2, 20, 4, 3, HTW); fillB(s + 3 + e / 2, 20, 2, 3, HTK); fillB(s - 1, 16, 9, 2, HK); } fillB(135, 29, 11, 2, HK);
    const int shake = b.man == WgBuffet::RUSTLES ? ((int)(time * 30) & 1 ? 2 : -2) : 0, py = looks ? 34 : 12 + (shake ? 4 : 0); fillB(102 + shake, py, 76, 34, HK); fillB(104 + shake, py + 1, 72, 32, HTW); fillB(139 + shake, py + 1, 2, 32, HTK); wgLetters(110 + shake, py + 4, "NEWS", HTK, 1);
    for (int i = 0; i < 6; i++) { fillB(110 + shake, py + 12 + i * 3, 24, 1, HTK); fillB(146 + shake, py + 5 + i * 4, 24 - i % 3 * 4, 1, HTK); } fillB(0, 46, WG_W, WG_H - 46, HK); fillB(0, 46, WG_W, 2, HO);
    for (int r = 0; r < 3; r++) { const int y = b.rowY(r); fillB(0, y, WG_W, 5, HW); const int s = imod((int)(b.t * b.speed(r)), 14); for (int x = s - 14; x < WG_W; x += 14) fillB(x, y + 1, 6, 3, HK); }
    for (auto& i : b.v) wgFood(i.food, (int)i.x, b.rowY(i.row));
    // the tongs
    const float x = b.hx, y = b.hy, open = b.snap > 0 ? 2.f : 7.f; for (int s : { -1, 1 }) for (int o : { 1, 0 }) path({ { x, y - 34 }, { x + s * (open + 4), y - 12 }, { x + s * open, y } }, o ? HK : b.busy > .4f ? HO : HW, o ? 5 : 3);
    if (b.held >= 0) wgFood(b.held, (int)x, (int)y + 6);
}
