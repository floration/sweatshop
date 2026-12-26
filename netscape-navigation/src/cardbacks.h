// cardbacks.h - the backs of the cards in Spider Solitaire. One function paints one back, and CARD_BACKS at the end lists them.
// To add one: write a function, add a line to the list, and raise SPI_BACKS in state.h.
// A back is painted once, dot by dot, in a few flat colors with ordered dithering. The white rim and the round corners are added later.
#pragma once

static const int KW = 71, KH = 96;                           // a card
static const int KMID = 35;                                  // the column in the middle
static const Box KART = { 4, 4, KW - 8, KH - 8 };            // the picture inside the rim

// ------------------------------------------------------------------ the brushes
struct PV { float x, y; };

// v from 0 to 1 picks one of the colors, and between two of them it dithers
static u32 shadeOf(float v, std::initializer_list<u32> colors, int x, int y) {
    static const int BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    const float k = sat(v) * (colors.size() - 1);
    const int i = (int)k, last = (int)colors.size() - 1;
    const bool next = (k - i) * 16 > BAYER[(y & 3) * 4 + (x & 3)] + .5f;
    return colors.begin()[std::min(last, i + next)];
}
template <class F> static void cover(F colorAt) {            // the whole picture
    for (int y = KART.y; y < KART.y + KART.h; y++) for (int x = KART.x; x < KART.x + KART.w; x++) dot1(x, y, colorAt(x, y));
}
template <class F> static void oval(float cx, float cy, float rx, float ry, F colorAt) {   // colorAt(u, v, x, y), u and v from -1 to 1
    for (int y = (int)(cy - ry) - 1; y <= cy + ry + 1; y++) for (int x = (int)(cx - rx) - 1; x <= cx + rx + 1; x++) {
        const float u = (x - cx) / rx, v = (y - cy) / ry;
        if (u * u + v * v <= 1) dot1(x, y, colorAt(u, v, x, y));
    }
}
static void disc(float cx, float cy, float rx, float ry, u32 c) { oval(cx, cy, rx, ry, [c](float, float, int, int) { return c; }); }
static float ballLight(float u, float v) {                   // how bright a ball is there, with the light at the top left
    return sat(.25f + (-.5f * u - .6f * v) * .62f + .5f * sqrtf(std::max(0.f, 1 - u * u - v * v)));
}
static void area(std::vector<PV> p, u32 c) {                 // a filled shape with corners
    float top = 1e9f, foot = -1e9f; for (auto& q : p) { top = std::min(top, q.y); foot = std::max(foot, q.y); }
    const int y0 = std::max(SF->c.y, (int)floorf(std::max(top, -1e6f))), y1 = std::min(SF->c.y + SF->c.h, (int)ceilf(std::min(foot, 1e6f)) + 1);
    std::vector<float> cut;
    for (int y = y0; y < y1; y++) {
        cut.clear();
        for (size_t i = 0; i < p.size(); i++) {
            const PV a = p[i], b = p[(i + 1) % p.size()];
            if ((a.y <= y) != (b.y <= y)) cut.push_back(a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x));
        }
        std::sort(cut.begin(), cut.end());
        for (size_t i = 0; i + 1 < cut.size(); i += 2) { const int x0 = (int)ceilf(cut[i]), x1 = (int)floorf(cut[i + 1]); if (x1 >= x0) fillB(x0, y, x1 - x0 + 1, 1, c); }
    }
}
// A line through the points, one or two dots wide, without the double dots at its steps. mirror: paint it again on the other side of that column
static void path(const std::vector<PV>& p, u32 c, int wide = 1, int mirror = -1) {
    std::vector<std::pair<int, int>> d;
    for (size_t i = 0; i + 1 < p.size(); i++) {
        const int n = std::max(1, (int)ceilf(std::max(fabsf(p[i + 1].x - p[i].x), fabsf(p[i + 1].y - p[i].y))));
        for (int k = 0; k <= n; k++) {
            const std::pair<int, int> q = { (int)floorf(mixf(p[i].x, p[i + 1].x, (float)k / n) + .5f), (int)floorf(mixf(p[i].y, p[i + 1].y, (float)k / n) + .5f) };
            if (!d.empty() && d.back() == q) continue;
            if (d.size() > 1) { const auto& o = d[d.size() - 2]; if (abs(o.first - q.first) == 1 && abs(o.second - q.second) == 1) d.pop_back(); }
            d.push_back(q);
        }
    }
    for (auto& q : d) { fillB(q.first, q.second, wide, wide, c); if (mirror >= 0) fillB(2 * mirror - q.first - wide + 1, q.second, wide, wide, c); }
}
static void bend(PV a, PV b, PV c, u32 color, int wide = 1, int mirror = -1) {   // a curve from a to c that is pulled toward b
    std::vector<PV> p;
    for (int i = 0; i <= 14; i++) { const float t = i / 14.f, s = 1 - t; p.push_back({ s * s * a.x + 2 * s * t * b.x + t * t * c.x, s * s * a.y + 2 * s * t * b.y + t * t * c.y }); }
    path(p, color, wide, mirror);
}
// A small picture made of letters. colors: "k" and its color, and so on; other letters are holes. turn: quarter turns
struct Ink { char letter; u32 c; };
static void stamp(int x, int y, const std::vector<const char*>& rows, std::initializer_list<Ink> inks, int turn = 0) {
    const int h = (int)rows.size(), w = (int)strlen(rows[0]);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) for (auto& k : inks) if (rows[j][i] == k.letter) {
        const int a = turn == 0 ? i : turn == 1 ? h - 1 - j : turn == 2 ? w - 1 - i : j, b = turn == 0 ? j : turn == 1 ? i : turn == 2 ? h - 1 - j : w - 1 - i;
        dot1(x + a, y + b, k.c);
    }
}
static const std::vector<const char*> SMALL_SPIDER = {
    ".#.......#.",
    "#..#...#..#",
    "#.#.#.#.#.#",
    ".#.#####.#.",
    "..#######..",
    ".#.#####.#.",
    "#.#.###.#.#",
    "#..#...#..#",
    "...#...#..." };

// A spider seen from above. size: half of its body; down: 1 when the head is at the bottom, -1 when it is at the top
struct SpiderInk { u32 body, light, mark; };
static void spiderAt(int cx, int cy, float size, int down, SpiderInk ink, int legWide = 1) {
    static const PV KNEE[] = { { 1.0f, 1.7f }, { 1.6f, .95f }, { 1.6f, -.35f }, { 1.1f, -1.2f } }, FOOT[] = { { .75f, 2.9f }, { 2.5f, 1.8f }, { 2.5f, -1.35f }, { 1.35f, -2.7f } };
    for (int i = 0; i < 4; i++) path({ { cx + .3f * size, cy + down * (.65f - .22f * i) * size }, { cx + KNEE[i].x * size, cy + down * KNEE[i].y * size }, { cx + FOOT[i].x * size, cy + down * FOOT[i].y * size } }, ink.body, legWide, cx);
    auto skin = [&](float u, float v, int, int) { return ballLight(u, v) > .86f ? ink.light : ink.body; };
    oval((float)cx, cy - down * .55f * size, .85f * size, size, skin);
    oval((float)cx, cy + down * .75f * size, .52f * size, .5f * size, skin);
    if (ink.mark) for (int j = -(int)(size * .5f); j <= size * .5f; j++) { const int w = (abs(j) * 2 + 1) / 2; fillB(cx - w, cy - (int)(down * .55f * size) + j, 2 * w + 1, 1, ink.mark); }
}
// A web around a point: straight threads, and rings that sag between them
static void webAt(float cx, float cy, int threads, float step, float size, u32 c, float turn = 0) {
    auto at = [&](float i, float r) { const float a = (i / threads + turn) * TAU; return PV{ cx + cosf(a) * r, cy + sinf(a) * r }; };
    for (int i = 0; i < threads; i++) path({ { cx, cy }, at((float)i, size) }, c);
    for (float r = step; r < size; r += step) for (int i = 0; i < threads; i++) bend(at((float)i, r), at(i + .5f, r * .74f), at(i + 1.f, r), c);
}

// ------------------------------------------------------------------ the backs
static void backNight() {                                    // a widow lets itself down in front of the moon
    cover([](int x, int y) { return shadeOf((y - 4) / 80.f, { 0x070716, 0x10103A, 0x1E2466, 0x3C3C98, 0x7058B0 }, x, y); });
    for (int i = 0; i < 26; i++) { const int x = 5 + (int)(hash2(i, 1, 40) % 61), y = 5 + (int)(hash2(i, 2, 40) % 60); dot1(x, y, i % 4 ? 0x9098D8 : 0xFFFFFF); }
    oval(35, 36, 24, 24, [](float u, float v, int x, int y) { return shadeOf(ballLight(u, v) * 1.25f, { 0xC08838, 0xE8C060, 0xF8E898, 0xFFFFE0 }, x, y); });
    static const float CRATER[][3] = { { 20, 30, 4 }, { 47, 24, 5 }, { 26, 50, 5 }, { 49, 45, 3.5f }, { 30, 18, 2.5f } };
    for (auto& q : CRATER) { disc(q[0], q[1], q[2], q[2] * .85f, 0xD8A848); disc(q[0] + .8f, q[1] + .8f, q[2] - 1, q[2] * .85f - 1, 0xF0D078); }
    // the roofs
    area({ { 4, 76 }, { 12, 66 }, { 20, 76 }, { 20, 92 }, { 4, 92 } }, 0x0C0A20); fillB(14, 64, 4, 8, 0x0C0A20);
    fillB(21, 73, 17, 19, 0x120E2A); fillB(20, 71, 19, 2, 0x0A0818);
    area({ { 38, 80 }, { 52, 62 }, { 66, 80 }, { 66, 92 }, { 38, 92 } }, 0x0C0A20); fillB(57, 62, 4, 10, 0x0C0A20);
    path({ { 29, 71 }, { 29, 61 } }, 0x0A0818); path({ { 25, 63 }, { 33, 63 } }, 0x0A0818); path({ { 26, 66 }, { 32, 66 } }, 0x0A0818);
    static const int LIT[][2] = { { 9, 80 }, { 24, 76 }, { 31, 76 }, { 31, 83 }, { 50, 77 }, { 45, 84 }, { 56, 84 } };
    for (auto& q : LIT) { fillB(q[0], q[1], 4, 5, 0xF8C840); fillB(q[0] + 2, q[1], 1, 5, 0x5A3A18); }
    path({ { 35, 4 }, { 35, 30 } }, 0x282430);
    spiderAt(35, 38, 6.5f, 1, { 0x08080C, 0x808098, 0xE01820 });
}
static void backHourglass() {                                // the belly of a widow, very near
    cover([](int x, int y) { return shadeOf(hypotf(x - 35.f, y - 50.f) / 66, { 0xE89050, 0xD05838, 0x981C28, 0x480818 }, x, y); });
    static const PV LEG[][3] = { { { 40, 22 }, { 56, 22 }, { 62, 2 } }, { { 42, 26 }, { 62, 34 }, { 74, 18 } }, { { 42, 30 }, { 66, 56 }, { 72, 96 } }, { { 40, 32 }, { 58, 66 }, { 55, 98 } } };
    for (auto& l : LEG) { path({ l[0], l[1], l[2] }, 0x08070C, 3, KMID); path({ { l[0].x, l[0].y }, { l[1].x, l[1].y }, l[2] }, 0x4A4860, 1, KMID); }
    auto shell = [](float u, float v, int x, int y) {
        const float gloss = hypotf((u + .42f) * 1.3f, (v + .52f) * 1.1f), edge = u * u + v * v;
        if (gloss < .16f) return (u32)0xF4F8FF;
        return shadeOf(std::max(sat(.62f - gloss) * 1.1f, sat((edge - .8f) * 2.2f) * (u > 0 && v > 0)), { 0x07070B, 0x1A1A26, 0x50506C, 0x9098B8 }, x, y);
    };
    oval(35, 24, 9, 9, shell); oval(35, 56, 22, 28, shell);
    for (int j = -13; j <= 13; j++) {
        const int w = 2 + (int)(9 * powf(abs(j) / 13.f, 1.15f)) - (abs(j) > 11 ? 2 : 0);
        for (int i = -w; i <= w; i++) dot1(35 + i, 58 + j, i == -w || i == w ? 0x90101C : shadeOf(.75f - (i + j) / 34.f, { 0xB81420, 0xF02820, 0xFF7848 }, i + 35, j));
    }
    for (int e : { -1, 1 }) { disc(35.f + e * 4, 19, 1.6f, 1.6f, 0xE02020); dot1(35 + e * 4 - 1, 18, 0xFFC0B0); path({ { 35.f + e * 3, 14 }, { 35.f + e * 4, 9 } }, 0x08070C, 2); }
}
static void backFace() {                                     // a jumping spider looks at the player. What it sees is in its eyes
    cover([](int x, int y) {                                 // the fur grows away from the middle
        const float dx = x - 35.f, dy = y - 50.f, a = atan2f(dy, dx), l = hypotf(dx, dy * .8f);
        const float hair = hashf((int)floorf(a * 26), (int)floorf(l / 6 + hashf((int)floorf(a * 26), 3, 9) * 4), 21);
        return shadeOf(.15f + hair * .6f + sat((40 - y) / 60.f) * .35f, { 0x2A1408, 0x5A3014, 0x9A5C24, 0xD89C4C, 0xF8DC98 }, x, y);
    });
    auto eye = [](float cx, float cy, float r, bool seen) {
        disc(cx, cy, r + 2, r + 2, 0xF0C880); disc(cx, cy, r + 1, r + 1, 0x140A06);
        oval(cx, cy, r, r, [](float u, float v, int x, int y) { return shadeOf(sat(v * .55f + .28f + u * .1f), { 0x05060A, 0x0A1C30, 0x105868, 0x38B098 }, x, y); });
        if (seen) {
            static const std::vector<const char*> ARROW = { "#.....", "##....", "###...", "####..", "#####.", "######", "###...", "#.##..", "..##.." };
            stamp((int)cx - 5, (int)cy - 7, ARROW, { { '#', 0xFFFFFF } });
            disc(cx + r * .45f, cy + r * .5f, 1.4f, 1.4f, 0xA0F0D8);
        } else { disc(cx - r * .3f, cy - r * .35f, std::max(1.f, r * .28f), std::max(1.f, r * .28f), 0xFFFFFF); }
    };
    eye(13, 16, 4, false); eye(57, 16, 4, false); eye(24, 22, 2, false); eye(46, 22, 2, false);
    eye(9, 38, 5, false); eye(61, 38, 5, false); eye(23, 43, 10, true); eye(47, 43, 10, true);
    for (int e : { -1, 1 }) oval(35.f + e * 7, 77, 7, 14, [](float u, float v, int x, int y) { return shadeOf(ballLight(u, v), { 0x06281C, 0x0C6048, 0x18B078, 0xB0FFD0 }, x, y); });
    for (int i = 0; i < 25; i++) { const float x = 11.f + i * 2, d = fabsf(x - 35); bend({ x, 60 + d * .16f }, { x + (x - 35) * .1f, 66 }, { x + (x - 35) * .22f, 69 + d * .2f + (i % 3) * 2 }, i & 1 ? 0xFFF4DC : 0xD8C4A0); }
}
static void backRug() {                                      // four times the same quarter, as on a loom
    static const u32 RED = 0x8C1420, NAVY = 0x141C48, GOLD = 0xD8A840, CREAM = 0xF4E4BC, TEAL = 0x1F6C64;
    cover([](int x, int y) {
        const int dx = abs(x - 35), dy = y < 48 ? 47 - y : y - 48, ex = 31 - dx, ey = 43 - dy, e = std::min(ex, ey);
        if (e < 1) return GOLD; if (e == 1) return NAVY;
        if (e < 10) {                                        // the border: diamonds on a string
            if (e == 2 || e == 9) return GOLD;
            const int along = ex < ey ? dy : dx, a = abs((along + 4) % 8 - 4), b = abs(e * 2 - 11) / 2;
            return a + b < 2 ? RED : a + b < 3 ? CREAM : a == 4 && b < 2 ? GOLD : NAVY;
        }
        if (e == 10) return CREAM;
        const int s = dx / 2 * 2 + dy / 3 * 2;               // the medallion goes in steps
        if (s < 14) return CREAM; if (s < 16) return NAVY; if (s < 20) return TEAL; if (s < 22) return GOLD; if (s < 26) return NAVY; if (s < 28) return GOLD;
        const int cx = 20 - dx, cy = 32 - dy, k = cx / 2 * 2 + cy / 2 * 2;   // and in every corner is a part of another one
        if (k < 6) return GOLD; if (k < 10) return TEAL; if (k < 12) return CREAM;
        return (dx + dy) % 6 == 0 && (dx - dy + 60) % 6 == 0 ? GOLD : RED;
    });
    stamp(30, 43, SMALL_SPIDER, { { '#', 0x781018 } });
    for (int i = 0; i < 4; i++) stamp(30, i == 0 ? 21 : 66, SMALL_SPIDER, { { '#', GOLD } }, i == 0 ? 0 : 2);
}
static void backCasino() {                                   // the kind of back that every real deck has
    static const u32 BLUE = 0x1C3CA4, DARK = 0x122870, PALE = 0xE8F0FF;
    cover([](int x, int y) {
        const int dx = abs(x - 35), dy = y < 48 ? 47 - y : y - 48, e = std::min(31 - dx, 43 - dy);
        if (e == 1 || e == 5) return PALE; if (e < 5) return e == 3 && (31 - dx < 43 - dy ? dy : dx) % 4 < 2 ? PALE : BLUE;
        const int a = (dx + dy) % 10, b = (dx - dy + 100) % 10;
        if (a == 0 || b == 0) return PALE;
        const int p = abs(a - 5) + abs(b - 5); return p < 2 ? PALE : p < 4 ? DARK : BLUE;
    });
    auto ring = [](float rx, float ry, u32 c) { oval(35, 47.5f, rx, ry, [c](float, float, int, int) { return c; }); };
    ring(22, 29, PALE); ring(21, 28, BLUE); ring(19.5f, 26.5f, PALE); ring(18.5f, 25.5f, DARK);
    for (int i = 0; i < 12; i++) { const float a = (i + .5f) / 12 * TAU; path({ { 35 + cosf(a) * 5, 47.5f + sinf(a) * 6 }, { 35 + cosf(a) * 17.5f, 47.5f + sinf(a) * 24.5f } }, 0x4464C8); }
    for (int r = 1; r < 4; r++) for (int i = 0; i < 12; i++) {
        auto at = [&](float q, float s) { const float a = (q + .5f) / 12 * TAU; return PV{ 35 + cosf(a) * r * 5.4f * s, 47.5f + sinf(a) * r * 7.6f * s }; };
        bend(at((float)i, 1), at(i + .5f, .8f), at(i + 1.f, 1), 0x4464C8);
    }
    spiderAt(35, 48, 6, -1, { PALE, 0xFFFFFF, BLUE }, 1);
}
static void backFlypaper() {                                 // it hangs in the kitchen since 1981
    cover([](int x, int y) {
        const float shine = .5f + .3f * sinf(x * .16f + y * .05f) + .2f * sinf(y * .11f - x * .07f + 2);
        return shadeOf(shine, { 0xB86C10, 0xD89420, 0xF0B838, 0xFCDC78 }, x, y);
    });
    for (int i = 0; i < 9; i++) { const float x = 8.f + hash2(i, 5, 6) % 54, y = 8.f + hash2(i, 6, 6) % 78, r = 1.5f + i % 3; disc(x, y, r, r, 0xC07818); disc(x - .5f, y - .5f, r - .8f, r - .8f, 0xFCE8A0); }
    static const std::vector<const char*> FLY = {
        ".k.......k.",
        "..k.rkr.k..",
        "...rrkrr...",
        ".k.kkgkk.k.",
        "..kkgkgkk..",
        ".wwkkgkkww.",
        "wvwwkkkwwvw",
        "wwv.kgk.vww",
        "ww.kkkkk.ww",
        "..k.kkk.k..",
        ".k...k...k." };
    static const int AT[][3] = { { 8, 8, 0 }, { 27, 13, 1 }, { 49, 7, 3 }, { 7, 30, 2 }, { 52, 27, 0 }, { 6, 56, 1 }, { 53, 50, 2 }, { 12, 77, 3 }, { 31, 79, 0 }, { 51, 74, 1 } };
    for (auto& q : AT) {
        for (int j = 0; j < 11; j++) for (int i = 0; i < 11; i++) if (FLY[j][i] == 'k' && (i + j) & 1) dot1(q[0] + i + 2, q[1] + j + 2, 0x9C5C10);
        stamp(q[0], q[1], FLY, { { 'k', 0x181410 }, { 'g', 0x307850 }, { 'r', 0xC01818 }, { 'w', 0xF4F0E0 }, { 'v', 0xB8A888 } }, q[2]);
    }
    // the one who came to collect them
    spiderAt(34, 48, 6, 1, { 0x2A140A, 0xA87040, 0 }, 2);
    for (int e : { -1, 1 }) dot1(34 + e * 2, 54, 0xFFFFFF);
    for (int i = 0; i < 5; i++) { const float x = 24.f + i * 5; path({ { x, 63.f + i % 2 * 3 }, { x, 67.f + i % 3 * 2 } }, 0xFCE8A0); }
}
static void backWindow() {                                   // somebody is home
    static const u32 BRICK[] = { 0x7C2C20, 0x8C3828, 0x9C4830, 0x6C241C };
    cover([](int x, int y) {
        const int row = (y - 4) / 6, sx = x + 6 * (row & 1), col = sx / 12, i = sx % 12, j = (y - 4) % 6;
        if (j == 5 || i == 11) return (u32)0x3C2420;
        const u32 c = BRICK[hash2(col, row, 3) & 3]; return j == 0 ? mixu(c, 0xE8A078, .35f) : j == 4 ? mixu(c, 0, .25f) : c;
    });
    fillB(13, 13, 45, 62, 0x20140E); fillB(14, 14, 43, 60, 0xE8DCC0); fillB(14, 14, 43, 1, 0xFFFFF0); fillB(14, 14, 1, 60, 0xFFFFF0); fillB(56, 15, 1, 59, 0xA89878); fillB(18, 18, 35, 52, 0x4A3010);
    for (int y = 19; y < 69; y++) for (int x = 19; x < 52; x++) dot1(x, y, shadeOf(1.1f - hypotf(x - 35.f, y - 36.f) / 46, { 0xC06810, 0xF0A020, 0xFCD048, 0xFFF4A0 }, x, y));
    {
        ClipTo k({ 19, 19, 33, 50 });
        path({ { 35, 19 }, { 35, 40 } }, 0x201008); spiderAt(35, 45, 7.5f, 1, { 0x140A08, 0x140A08, 0 }, 2);
        for (int y = 19; y < 60; y++) { const int w = y < 46 ? 9 - (y - 19) * 5 / 27 : 4 + (y - 46) / 4; for (int i = 0; i < w; i++) { const u32 c = (i + y / 9) % 3 == 0 ? 0x8C1C30 : i % 3 == 1 ? 0xD84858 : 0xB83044; dot1(19 + i, y, c); dot1(51 - i, y, c); } }
    }
    fillB(18, 29, 35, 3, 0xE8DCC0); fillB(18, 31, 35, 1, 0xA89878);
    fillB(9, 74, 53, 5, 0xE8DCC0); fillB(9, 74, 53, 1, 0xFFFFF0); fillB(9, 78, 53, 1, 0x8C7C60); fillB(10, 79, 51, 2, 0x20140E);
    // the flowers of the grandmother
    for (int j = 0; j < 9; j++) fillB(44 + j / 4, 66 + j, 11 - j / 4 * 2, 1, j < 2 ? 0xF08850 : 0xC85828);
    for (int i = 0; i < 5; i++) bend({ 49, 66 }, { 46.f + i * 1.5f, 60 }, { 42.f + i * 3.5f, 56.f + abs(i - 2) * 2 }, 0x1C7030);
    for (int i = 0; i < 5; i++) { const float x = 42.f + i * 3.5f, y = 55.f + abs(i - 2) * 2; disc(x, y, 2.2f, 2.2f, 0xD02058); dot1((int)x, (int)y, 0xFFE050); }
}
static void backCaught() {                                   // whose is it? Look at your hand
    cover([](int x, int y) { return shadeOf(1.05f - hypotf(x - 33.f, y - 46.f) / 52, { 0x04181C, 0x08343C, 0x0C5458, 0x148078 }, x, y); });
    webAt(33, 46, 13, 7.5f, 70, 0x98C8C8, .02f);
    for (int i = 0; i < 22; i++) { const float a = (i % 13) / 13.f + .02f, r = 7.5f * (2 + hash2(i, 3, 8) % 5); const int x = (int)(33 + cosf(a * TAU) * r), y = (int)(46 + sinf(a * TAU) * r); dot1(x, y, 0xFFFFFF); dot1(x, y + 1, 0xC8F0F0); }
    // the pointer, lying in the web, wrapped up
    auto pointer = [](float g, u32 c) { area({ { 21 - g, 22 - g * 2.2f }, { 21 - g, 65 + g * 2.2f }, { 30.5f, 56 + g }, { 37 - g, 71 + g }, { 44.5f + g, 68 + g * .3f }, { 38 + g, 53.5f + g }, { 51 + g * 2.2f, 53 + g } }, c); };
    pointer(1.3f, 0x050808); pointer(0, 0xF8F8F8);
    { static std::vector<u32> keep; keep.assign(SF->p, SF->p + KW * KH);
      for (int i = 0; i < 6; i++) for (int t = 0; t < 2; t++) { bend({ 17, 30.f + i * 7 + t * 2 }, { 34, 36.f + i * 7 + (i & 1 ? 5 : -2) }, { 56, 29.f + i * 7 + (i & 1) * 7 }, t ? 0x4E7C84 : 0x9CBEC4); }
      for (int i = 0; i < KW * KH; i++) if (keep[i] != 0xF8F8F8) SF->p[i] = keep[i]; }
    path({ { 53, 4 }, { 53, 14 } }, 0xD8F0F0); spiderAt(53, 21, 4.5f, 1, { 0x0A0608, 0xA08890, 0xE82820 });
}
static void backSweater() {                                  // knitted by an aunt, with a hole
    static const u32 GREEN = 0x1E4A38, WINE = 0x8C2038, SAND = 0xD8BC80, LINE = 0xF0C040;
    cover([](int x, int y) {
        const int col = (x + 1) / 4, i = (x + 1) % 4, lift = i == 0 || i == 3 ? 0 : 1, row = (y + lift) / 3, j = (y + lift) % 3;   // one stitch is a V of 4 x 3
        const int sx = col - 9, sy = row - 16;               // in stitches: a diamond is 8 wide and 14 high, and thin lines cross in their middles
        const float a = sx / 8.f + sy / 14.f, b = sx / 8.f - sy / 14.f, fa = fabsf(a - floorf(a + .5f)), fb = fabsf(b - floorf(b + .5f));
        const int p = (int)floorf(a + .5f), q = (int)floorf(b + .5f);
        const u32 c = fa < .04f || fb < .04f ? LINE : (p + q) & 1 ? GREEN : (p & 1) ? SAND : WINE;
        return j == 2 || i == 0 ? mixu(c, 0, .42f) : j == 0 && i == 2 ? mixu(c, 0xFFFFFF, .22f) : c;
    });
    // something moved in
    oval(45, 66, 12, 10, [](float u, float v, int x, int) { const float r = hypotf(u, v); return r > .84f + .12f * hashf(x, 1, 4) ? (u32)0x30180C : (u32)0x080406; });
    static const PV EYE[] = { { 41, 64 }, { 49, 64 }, { 44, 61 }, { 46, 61 } };
    for (int i = 0; i < 4; i++) { const float r = i < 2 ? 2.3f : .9f; disc(EYE[i].x, EYE[i].y, r, r, 0xF8E860); if (i < 2) fillB((int)EYE[i].x, (int)EYE[i].y, 2, 2, 0x100404); }
    for (int e : { -1, 1 }) for (int i = 0; i < 2; i++) path({ { 45.f + e * (4 + i * 3), 71.f - i * 2 }, { 45.f + e * (11 + i * 3), 69.f - i * 7 }, { 45.f + e * (14 + i * 3), 78.f - i * 5 } }, 0x140A0C, 2);
    bend({ 36, 74 }, { 26, 76 }, { 30, 84 }, WINE); bend({ 30, 84 }, { 34, 90 }, { 24, 88 }, WINE);
}
static void backDrain() {                                    // the bathroom at three in the morning
    cover([](int x, int y) {
        const int i = (x - 4) % 9, j = (y - 4) % 11, n = hash2((x - 4) / 9, (y - 4) / 11, 5) % 5;
        if (i == 8 || j == 10) return (u32)0x6C98A0;
        if (i == 0 || j == 0) return (u32)0xF8FFFF; if (i == 7 || j == 9) return (u32)0xA0C8CC;
        return n == 0 ? (u32)0xB8DCE0 : (u32)0xD4ECEC;
    });
    // the plug on its chain
    for (int i = 0; i < 17; i++) { const float t = i / 16.f; disc(48 - 38 * t, 21 - 14 * sinf(t * 2.2f), 1, 1, i & 1 ? 0x3C444C : 0x8C98A4); }
    disc(52, 24, 9, 7.5f, 0x7CA4AC); oval(50, 21, 9, 7.5f, [](float u, float v, int x, int y) { return hypotf(u, v) < .55f && hypotf(u, v) > .42f ? (u32)0x585460 : shadeOf(ballLight(u, v) * .8f, { 0x101014, 0x28262E, 0x48444E }, x, y); }); disc(50, 20, 2, 2, 0xD8DCE0);
    // the drain
    disc(37, 60, 22, 20, 0x88B0B8);
    oval(35, 57, 22, 20, [](float u, float v, int x, int y) { const float a = atan2f(v, u); return shadeOf(.5f + .5f * sinf(a * 2 + 2.4f) - .1f, { 0x505860, 0x98A4AC, 0xE0E8EC, 0xFFFFFF }, x, y); });
    disc(35, 57, 18, 16, 0x30383E); oval(35, 58, 17, 15, [](float u, float v, int x, int y) { return shadeOf(sat(v - .35f) * .8f, { 0x040406, 0x10161C, 0x26323A }, x, y); });
    static const PV LEG[][3] = { { { 26, 60 }, { 14, 42 }, { 8, 54 } }, { { 28, 64 }, { 10, 64 }, { 7, 78 } }, { { 31, 54 }, { 25, 34 }, { 17, 32 } }, { { 40, 54 }, { 46, 33 }, { 55, 37 } }, { { 44, 60 }, { 57, 44 }, { 63, 57 } }, { { 42, 64 }, { 60, 66 }, { 62, 80 } }, { { 38, 67 }, { 45, 84 }, { 53, 88 } } };
    for (auto& l : LEG) { path({ { l[1].x + 2, l[1].y + 3 }, { l[2].x + 1, l[2].y + 1 } }, 0x88B0B8, 2); path({ l[0], l[1], l[2] }, 0x100A0C, 2); path({ l[0], l[1] }, 0x5C4A44, 1); }
    for (int e : { -1, 1 }) { disc(35.f + e * 4, 58, 2.4f, 2.4f, 0xE8F8A0); fillB(35 + e * 4, 58, 1, 2, 0x080808); disc(35.f + e * 8, 55, 1, 1, 0xA0B858); }
    static const PV DROP[] = { { 14, 82 }, { 24, 86 }, { 10, 30 }, { 60, 88 }, { 30, 30 } };
    for (auto& d : DROP) { disc(d.x, d.y, 2.3f, 2, 0x78B0C8); disc(d.x - .5f, d.y - .5f, 1, 1, 0xFFFFFF); }
}
static void backTarot() {                                    // number eight. It means what you think
    static const u32 INK = 0x1C1048, GOLD = 0xE0B048, DEEP = 0x9C6C20, PALE = 0xFFF0B0;
    cover([](int x, int y) { return shadeOf(1 - hypotf(x - 35.f, y - 46.f) / 50, { INK, 0x2C1C6C, 0x482C90 }, x, y); });
    lineB(6, 6, 59, 84, GOLD); lineB(8, 8, 55, 80, DEEP);
    for (int e : { 0, 1 }) for (int f : { 0, 1 }) { const int x = e ? 60 : 10, y = f ? 85 : 10; fillB(x - 4, y - 4, 9, 9, INK); for (int i = -4; i <= 4; i++) { dot1(x + i, y, GOLD); dot1(x, y + i, GOLD); } disc((float)x, (float)y, 2, 2, PALE); }
    // the lashes are legs
    static const PV LEG[][3] = { { { 40, 40 }, { 46, 22 }, { 41, 14 } }, { { 45, 42 }, { 56, 28 }, { 58, 17 } }, { { 45, 53 }, { 56, 66 }, { 58, 76 } }, { { 40, 55 }, { 46, 70 }, { 42, 79 } } };
    for (auto& l : LEG) { path({ l[0], l[1], l[2] }, DEEP, 2, KMID); path({ l[0], l[1], l[2] }, GOLD, 1, KMID); }
    for (int y = 34; y < 62; y++) for (int x = 9; x < 62; x++) {
        const float u = (x - 35) / 23.f, h = 12.5f * (1 - u * u), v = fabsf(y - 47.5f);
        if (fabsf(u) < 1 && v <= h) dot1(x, y, v > h - 1.6f || fabsf(u) > .93f ? GOLD : shadeOf(1.1f - v / 13 - fabsf(u) * .3f, { 0xC8A070, 0xF8ECC8, 0xFFFFF4 }, x, y));
    }
    oval(35, 47.5f, 10, 10, [](float u, float v, int x, int y) { const float r = hypotf(u, v); return r > .88f ? (u32)0x400818 : fmodf(atan2f(v, u) / TAU * 16 + 16, 1.f) < .3f && r > .5f ? (u32)0xF08840 : shadeOf(.9f - r * .7f, { 0x700C1C, 0xB81C28, 0xE84828 }, x, y); });
    for (int j = -6; j <= 6; j++) { const int w = abs(j) / 2; fillB(35 - w, 47 + j, 2 * w + 1, 2, 0x0C0408); }
    fillB(30, 42, 2, 2, 0xFFFFFF);
    // the moon above, a star below
    disc(35, 18, 5.5f, 5.5f, PALE); disc(35, 16, 4.6f, 4.6f, 0x241858);
    for (int i = -4; i <= 4; i++) { const int w = i ? (4 - abs(i)) / 2 : 4; fillB(35 - w, 75 + i, 2 * w + 1, 1, PALE); }
    static const int STAR[][2] = { { 17, 34 }, { 53, 34 }, { 17, 61 }, { 53, 61 }, { 24, 24 }, { 46, 24 }, { 25, 82 }, { 45, 82 } };
    for (auto& s : STAR) { dot1(s[0], s[1], PALE); for (int e : { -1, 1 }) { dot1(s[0] + e, s[1], DEEP); dot1(s[0], s[1] + e, DEEP); } }
}
static void backMany() {                                     // all of them go the same way, except the one that noticed
    cover([](int x, int y) { return ((x - 4) / 13 + (y - 4) / 11) & 1 ? 0x94D0A8u : 0xA8DCB8u; });
    for (int r = 0; r < 8; r++) for (int c = 0; c < 5; c++) {
        const bool odd = r == 5 && c == 3; const int x = 4 + c * 13 - (c > 2 ? 1 : 0), y = 5 + r * 11;
        stamp(x + (c > 2), y, SMALL_SPIDER, { { '#', odd ? 0xD81828u : 0x142820u } }, odd ? 2 : 0);
        if (!odd) { dot1(x + (c > 2) + 4, y + 3, 0xF0FFF0); dot1(x + (c > 2) + 6, y + 3, 0xF0FFF0); }
    }
    dot1(4 + 39 + 4, 5 + 55 + 5, 0xFFFF80); dot1(4 + 39 + 6, 5 + 55 + 5, 0xFFFF80);
}
static void backSkull() {                                    // rent is due on Friday
    cover([](int x, int y) { return shadeOf(1.1f - hypotf(x - 35.f, y - 50.f) / 48, { 0x100818, 0x28103C, 0x481C60, 0x703088 }, x, y); });
    webAt(4, 4, 16, 8, 38, 0x9C80B4); webAt(66, 4, 16, 8, 30, 0x9C80B4);
    auto bone = [](float u, float v, int x, int y) { return shadeOf(ballLight(u, v) * 1.1f, { 0x5C3C30, 0xA88058, 0xE0C890, 0xFCF4D0 }, x, y); };
    disc(35, 41, 25, 24, 0x0A0410); disc(35, 65, 17, 19, 0x0A0410);
    oval(35, 66, 15, 16, bone); oval(35, 41, 23.4f, 22.4f, bone); for (int e : { -1, 1 }) oval(35.f + e * 15, 56, 7, 6, bone);
    for (int e : { -1, 1 }) { disc(35.f + e * 10, 47, 7.6f, 7.2f, 0x8C6444); disc(35.f + e * 10, 47.5f, 6.8f, 6.4f, 0x0C0408); }
    area({ { 35, 53 }, { 30.6f, 62 }, { 39.4f, 62 } }, 0x0C0408); fillB(35, 58, 1, 5, 0xC8A470);
    // the teeth
    fillB(24, 68, 23, 9, 0x2C1814); for (int i = 0; i < 6; i++) for (int r = 0; r < 2; r++) { const int x = 25 + i * 4 - (i > 2), y = 68 + r * 5; if (i == 4 && !r) continue; fillB(x, y, 3, 4, 0xF4E8BC); fillB(x + 2, y, 1, 4, 0xB89868); }
    path({ { 45, 22 }, { 42, 27 }, { 46, 30 }, { 43, 35 } }, 0x5C3C30); path({ { 46, 30 }, { 50, 32 } }, 0x5C3C30);
    // the tenant
    static const PV LEG[][3] = { { { 42, 46 }, { 38, 34 }, { 32, 36 } }, { { 44, 44 }, { 46, 30 }, { 42, 24 } }, { { 47, 44 }, { 56, 31 }, { 61, 35 } }, { { 48, 47 }, { 60, 45 }, { 63, 55 } }, { { 47, 50 }, { 55, 60 }, { 52, 67 } }, { { 42, 50 }, { 38, 59 }, { 41, 65 } } };
    for (auto& l : LEG) { path({ { l[1].x + 1, l[1].y + 2 }, { l[2].x + 1, l[2].y + 2 } }, 0x7C5840); path({ l[0], l[1], l[2] }, 0x0C0608, 2); }
    oval(45, 48, 5, 4.5f, [](float u, float v, int, int) { return ballLight(u, v) > .8f ? (u32)0x786878 : (u32)0x140C14; });
    for (int e : { -1, 1 }) { fillB(45 + e * 2 - (e < 0), 48, 2, 2, 0xFF3828); dot1(45 + e * 4, 47, 0xFF9060); }
}
static void backDoor() {                                     // this computer has a guest
    cover([](int x, int y) {
        const float n = .5f + .25f * sinf(x * .19f + y * .08f + 1) + .25f * sinf(x * .1f - y * .17f + 2.4f);
        return shadeOf(sat((n - .5f) * 2.2f + (y - 50) / 60.f), { 0x3C78D0, 0x68A8F0, 0xB0D8FC, 0xFFFFFF }, x, y);
    });
    fillB(23, 10, 40, 72, 0x101020); fillB(24, 11, 38, 71, 0xE8E8F0); fillB(24, 11, 38, 1, 0xFFFFFF); fillB(61, 12, 1, 70, 0x9090A8);
    for (int y = 15; y < 82; y++) for (int x = 28; x < 58; x++) dot1(x, y, shadeOf(hypotf(x - 43.f, y - 42.f) / 48, { 0x3A0C44, 0x1C0628, 0x08020E }, x, y));
    // the open leaf, on hinges at its right side
    area({ { 27, 15 }, { 27, 82 }, { 6, 90 }, { 6, 7 } }, 0x0A1440); area({ { 26, 17 }, { 26, 81 }, { 8, 88 }, { 8, 10 } }, 0x2048C0);
    area({ { 23, 23 }, { 23, 45 }, { 12, 45 }, { 12, 19 } }, 0x102C80); area({ { 22, 25 }, { 22, 45 }, { 13, 45 }, { 13, 22 } }, 0x3C70E8);
    area({ { 23, 51 }, { 23, 74 }, { 12, 78 }, { 12, 51 } }, 0x102C80); area({ { 22, 53 }, { 22, 74 }, { 13, 77 }, { 13, 53 } }, 0x3C70E8);
    disc(10, 49, 1.8f, 1.8f, 0xF8D048); dot1(9, 48, 0xFFFFE0);
    // the guest holds on to the frame
    for (int i = 0; i < 4; i++) { const float y = 24.f + i * 13; path({ { 47, 44 }, { 53.f - i % 2 * 2, y - 7 }, { 64, y } }, 0x0A080C, 2); path({ { 53.f - i % 2 * 2, y - 7 }, { 64, y } }, 0x685C78); }
    for (int i = 0; i < 3; i++) { const float y = 26.f + i * 17; path({ { 39, 44 }, { 33, y - 6 }, { 24, y } }, 0x0A080C, 2); path({ { 33, y - 6 }, { 24, y } }, 0x685C78); }
    oval(43, 44, 8, 7, [](float u, float v, int, int) { return ballLight(u, v) > .8f ? (u32)0x685C78 : (u32)0x0A080C; });
    for (int e : { -1, 1 }) { disc(43.f + e * 3, 45, 1.9f, 1.9f, 0xF83020); dot1(43 + e * 3, 45, 0xFFF0A0); disc(43.f + e * 5, 41, .9f, .9f, 0xF83020); }
    // clouds in front of the step
    static const float PUFF[][3] = { { 8, 91, 8 }, { 20, 88, 7 }, { 31, 86, 8 }, { 43, 88, 7 }, { 53, 86, 8 }, { 64, 90, 9 } };
    for (auto& p : PUFF) disc(p[0], p[1], p[2] + 1, p[2] * .8f + 1, 0x90C0F0); for (auto& p : PUFF) disc(p[0], p[1] + 1, p[2], p[2] * .8f, 0xFFFFFF);
}
static void backVacation() {                                 // do not sit under this tree
    cover([](int x, int y) {
        if (y < 62) return shadeOf((y - 4) / 58.f, { 0x2888D8, 0x58B8F0, 0xA8E4F8, 0xFFF4C8 }, x, y);
        const int wave = (x + (int)(3 * sinf(y * 1.7f)) + y * 5) % 17;
        return wave < 4 && y % 3 == 0 ? 0xD0FFF4u : shadeOf((y - 62) / 30.f, { 0x1470A8, 0x1C98B8, 0x40C8C0 }, x, y);
    });
    disc(14, 16, 7, 7, 0xFFF8B0); disc(14, 16, 5, 5, 0xFFFFFF);
    for (int i = 0; i < 3; i++) { const float x = 48.f + i * 6; disc(x, 14.f + (i & 1) * -2, 5, 3, 0xFFFFFF); }
    oval(35, 86, 29, 10, [](float u, float v, int x, int y) { return v < -.2f || hypotf(u, v) < .9f ? shadeOf(.8f - v * .5f - u * .3f, { 0xC89048, 0xE8C070, 0xFCE8A8 }, x, y) : (u32)0xE0FFF8; });
    disc(29, 82, 13, 2.4f, 0xB88040);
    // the trunk
    for (int i = 0; i <= 42; i++) { const float t = i / 42.f; const int x = (int)(27 + 9 * t * t + 2), y = 81 - i, w = 6 - (int)(t * 2); fillB(x, y, w, 1, i % 5 == 4 ? 0x5A3410 : 0x9A6428); dot1(x, y, 0xD09848); dot1(x + w - 1, y, 0x5A3410); }
    // its leaves have knees
    static const PV LEG[][3] = { { { 40, 34 }, { 48, 19 }, { 62, 27 } }, { { 41, 36 }, { 56, 28 }, { 65, 44 } }, { { 41, 38 }, { 56, 38 }, { 61, 57 } }, { { 39, 40 }, { 47, 45 }, { 48, 62 } }, { { 36, 34 }, { 28, 19 }, { 13, 28 } }, { { 35, 36 }, { 20, 29 }, { 8, 45 } }, { { 35, 38 }, { 20, 39 }, { 13, 57 } }, { { 37, 40 }, { 28, 46 }, { 24, 62 } } };
    for (auto& l : LEG) for (int s = 0; s < 2; s++) {
        const PV a = l[s], b = l[s + 1]; const float len = hypotf(b.x - a.x, b.y - a.y);
        for (float q = 0; q < len; q += 2) { const float t = q / len, x = mixf(a.x, b.x, t), y = mixf(a.y, b.y, t), h = s ? 5 * (1 - t) + 1 : 3 + 2 * t; path({ { x, y }, { x - 1, y + h } }, 0x146030); path({ { x, y }, { x + 1, y + h - 1 } }, 0x2C9038); }
        path({ a, b }, 0x68D048, 1);
    }
    oval(38, 35, 7, 7.5f, [](float u, float v, int x, int y) { return shadeOf(ballLight(u, v), { 0x3A1C08, 0x7A4418, 0xB87838, 0xE8B870 }, x, y); });
    for (int e : { -1, 1 }) { disc(38.f + e * 3, 36, 2, 2, 0xFFFFFF); fillB(38 + e * 3, 36, 1, 2, 0x180808); dot1(38 + e * 5, 32, 0x180808); dot1(38 + e * 2, 32, 0x180808); }
    // and somebody has left a towel
    area({ { 45, 81 }, { 58, 81 }, { 55, 88 }, { 41, 88 } }, 0xF8F8F8); for (int i = 0; i < 3; i++) area({ { 47.f + i * 4, 81 }, { 49.f + i * 4, 81 }, { 46.f + i * 4, 88 }, { 44.f + i * 4, 88 } }, 0xE03050);
}
static void backOld() {                                      // the first one
    fillB(4, 4, KW - 8, KH - 8, 0x7A1420);
    ClipTo k({ 5, 5, KW - 10, KH - 10 });
    for (int j = 5; j < KH - 5; j++) for (int i = 5; i < KW - 5; i++) {
        const float x = i - 35.f, y = j - 47.5f, a = atan2f(y, x) / TAU * 12, l = hypotf(x, y), f = fabsf(a - floorf(a + .5f)), sag = 1 - .16f * (1 - 4 * f * f);
        float ring = l / sag / 9.5f; ring -= floorf(ring);
        dot1(i, j, f * l * .52f < .5f || ring * 9.5f < 1.05f ? 0xE8C8B8 : 0x9A1C2A);
    }
    for (int j = -5; j <= 5; j++) for (int i = -4; i <= 4; i++) if (i * i * 1.4f + j * j < 22) dot1(35 + i, 48 + j, 0x140A0C);
    for (int e : { -1, 1 }) for (int n = 0; n < 4; n++) for (int t = 0; t < 9; t++) dot1(35 + e * (4 + t), 48 - 6 + n * 4 + (n < 2 ? -1 : 1) * (t < 4 ? t : 7 - t) * (n % 3 ? 1 : 2) / 2, 0x140A0C);
}

// ------------------------------------------------------------------ the list
struct CardBack { const char* name; void (*paint)(); };
static const CardBack CARD_BACKS[] = {
    { "Night Shift", backNight }, { "Hourglass", backHourglass }, { "It Sees You", backFace }, { "Good Rug", backRug },
    { "Casino", backCasino }, { "Flypaper", backFlypaper }, { "Grandma Is Up", backWindow }, { "Caught", backCaught },
    { "Aunt's Sweater", backSweater }, { "Drain, 3 AM", backDrain }, { "Number VIII", backTarot }, { "One Noticed", backMany },
    { "The Tenant", backSkull }, { "Doors", backDoor }, { "Vacation", backVacation }, { "The Old One", backOld } };
static_assert(sizeof CARD_BACKS / sizeof *CARD_BACKS == SPI_BACKS, "SPI_BACKS in state.h counts the backs");

static void trimCard(u32* q) {                               // the dark edge and the round corners that every card has
    lineB(0, 0, KW, KH, 0x303030);
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
        const u32 c = i + j == 2 ? q[2 * KW + 2] : i + j ? 0x303030 : 0xFF000000;
        q[j * KW + i] = q[j * KW + KW - 1 - i] = q[(KH - 1 - j) * KW + i] = q[(KH - 1 - j) * KW + KW - 1 - i] = c;
    }
}
static const u32* backPic(int i) {
    static u32 pic[SPI_BACKS][KW * KH]; static bool have[SPI_BACKS];
    u32* q = pic[i]; if (have[i]) return q;
    Surf s = { q, KW, KH, { 0, 0, KW, KH } }, *o = SF; SF = &s;
    fillB(0, 0, KW, KH, 0xFFFFFF); { ClipTo k(KART); CARD_BACKS[i].paint(); } trimCard(q);
    SF = o; have[i] = true; return q;
}
static void putPic(int x, int y, const u32* q) {             // a card on the table
    const Box b = meet({ x, y, KW, KH }, SF->c);
    for (int j = b.y; j < b.y + b.h; j++) for (int i = b.x; i < b.x + b.w; i++) { const u32 c = q[(j - y) * KW + i - x]; if (c != 0xFF000000) SF->p[(size_t)j * SF->w + i] = c; }
}
