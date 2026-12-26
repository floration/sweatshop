// cardbacks.h - the backs of the cards in Spider Solitaire. One function paints one back, and CARD_BACKS at the end lists them.
// To add one: write a function, add a line to the list, and raise SPI_BACKS in state.h.
// They are printed designs, not scenes: a frame or a texture, the same on both sides, and one clear spider (goochie's favorites are
// Casino, It Sees You, Good Rug, Flypaper). A back is painted once, dot by dot, in a few flat colors with ordered dithering.
// The white rim and the round corners are added later.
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
// A line through the points, one or more dots wide, without the double dots at its steps. mirror: paint it again on the other side of that column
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

// Where a dot is in its quarter of the card: the four quarters of most backs are the same
struct Quarter { int dx, dy, e, along; };                    // from the middle; from the edge; and along the nearest edge, from its middle
static Quarter quarter(int x, int y) {
    const int dx = abs(x - KMID), dy = y < 48 ? 47 - y : y - 48, ex = 31 - dx, ey = 43 - dy;
    return { dx, dy, std::min(ex, ey), ex < ey ? dy : dx };
}
// Is there a thread of a web around (cx, cy)? tall: how much higher than wide it is
static bool onWeb(int x, int y, float cx, float cy, float tall, int threads, float step) {
    const float u = x - cx, v = (y - cy) / tall, l = hypotf(u, v), a = atan2f(v, u) / TAU * threads, f = fabsf(a - floorf(a + .5f));
    const float ring = l / (1 - .2f * (1 - 4 * f * f)) / step;
    return f * l * TAU / threads < .5f || (ring - floorf(ring)) * step < .95f;
}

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
// The large one, for the middle of a card: a dark edge around everything, legs that are strong at the body and thin at the foot.
// It is about 5 sizes wide and 6 high. up: 1 when the head is at the top. mark: the hourglass, 0 for none
struct GrandInk { u32 edge, body, light, mark; };
static PV grandBelly(float cy, float s, int up) { return { .95f * s, cy + up * .95f * s }; }   // how wide the back of its body is, and where
static void grandSpider(int cx, float cy, float s, GrandInk k, int up = 1) {
    static const PV LEG[4][4] = {
        { { .30f, -.55f }, { .95f, -1.55f }, { 1.0f, -2.45f }, { .60f, -3.05f } }, { { .42f, -.45f }, { 1.45f, -1.05f }, { 2.05f, -1.65f }, { 2.40f, -2.35f } },
        { { .42f, -.25f }, { 1.45f, -.05f }, { 2.10f, .40f }, { 2.45f, 1.10f } }, { { .32f, -.10f }, { 1.30f, .65f }, { 1.80f, 1.85f }, { 1.40f, 2.95f } } };
    auto at = [&](const PV& p, float off) { return PV{ cx + p.x * s + off, cy + up * p.y * s + off }; };
    for (int pass = 0; pass < 2; pass++) {
        const float o = pass ? 0.f : -1.f; const u32 c = pass ? k.body : k.edge; const int more = pass ? 0 : 2;
        for (auto& l : LEG) { path({ at(l[0], o), at(l[1], o) }, c, (s > 6 ? 2 : 1) + more, cx); path({ at(l[1], o), at(l[2], o), at(l[3], o) }, c, 1 + more, cx); }
    }
    const PV belly = grandBelly(cy, s, up); const float hy = cy - up * .42f * s;
    disc((float)cx, belly.y, belly.x + 1, 1.2f * s + 1, k.edge); disc((float)cx, hy, .58f * s + 1, .62f * s + 1, k.edge);
    auto skin = [&](float u, float v, int, int) { return hypotf(u + .38f, v + .45f) < .24f ? k.light : k.body; };
    oval((float)cx, belly.y, belly.x, 1.2f * s, skin); oval((float)cx, hy, .58f * s, .62f * s, skin);
    for (int e : { -1, 1 }) { dot1(cx + e * (int)(.2f * s + .5f), (int)(hy - up * .34f * s + .5f), k.light); dot1(cx + e * (int)(.42f * s + .5f), (int)(hy - up * .18f * s + .5f), k.light); }
    if (k.mark) { const int h = (int)(.62f * s), y = (int)floorf(belly.y + .5f); for (int j = -h; j <= h; j++) { const int w = abs(j) * 3 / 4; fillB(cx - w, y + j, 2 * w + 1, 1, k.mark); } }
}

// ------------------------------------------------------------------ the backs
static void backNight() {                                    // the widow in the moon; around it the moon as it is on the other nights
    static const u32 SILVER = 0xC8D0E8, SKY = 0x0C1034;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y); if (q.e == 0 || q.e == 10) return SILVER;
        if (q.e < 10) {
            const int n = (q.along + 5) / 10, a = (q.along + 5) % 10 - 5, b = q.e - 5; const int r = a * a + b * b;
            return r > 13 ? SKY : a * 2 > n * 3 - 5 ? 0xFFF4B8u : r > 7 ? 0x5C64A0u : 0x232A60u;
        }
        const float ray = atan2f(q.dy + .5f, (float)q.dx) / TAU * 48; return ((int)(ray + .5f) & 1) ? 0x1A2258u : 0x2C3888u;
    });
    disc(35, 47.5f, 21, 26, SKY); disc(35, 47.5f, 20, 25, SILVER);
    oval(35, 47.5f, 19, 24, [](float u, float v, int x, int y) { return shadeOf(1.15f - hypotf(u, v) * .75f, { 0xD89C40, 0xF0C860, 0xFCEC9C, 0xFFFCE0 }, x, y); });
    for (int e : { -1, 1 }) for (int f : { -1, 1 }) { const int x = 35 + e * 17, y = f < 0 ? 18 : 77; for (int i = -3; i <= 3; i++) { dot1(x + i, y, SILVER); dot1(x, y + i, SILVER); } fillB(x - 1, y - 1, 3, 3, 0xFFFFFF); }
    path({ { 35, 23 }, { 35, 46 } }, 0x3C3420); grandSpider(35, 46, 6, { 0xF0C860, 0x0A0814, 0x7078A8, 0xE01820 });
}
static void backHourglass() {                                // her mark, many times, and in the middle where it comes from
    static const u32 RED = 0xC01824, BLACK = 0x120C12, CREAM = 0xF8E8D0;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y);
        if (q.e == 1 || q.e == 5) return CREAM; if (q.e < 5) return q.e == 3 && q.along % 4 < 2 ? CREAM : RED;
        const int row = (y - 4 + 2) / 12, i = abs((x - 35 + 60 + (row & 1) * 6) % 12 - 6), j = abs((y - 4 + 2) % 12 - 6);
        if (j == 6) return (u32)0x501018;
        return i <= j - (j == 5) ? RED : i == 6 ? 0x501018u : BLACK;
    });
    disc(35, 47.5f, 25, 34, CREAM); disc(35, 47.5f, 24, 33, BLACK); disc(35, 47.5f, 22.5f, 31.5f, CREAM);
    oval(35, 47.5f, 21.5f, 30.5f, [](float, float, int x, int y) { return onWeb(x, y, 35, 47.5f, 1.35f, 12, 5.5f) ? 0xE8A890u : CREAM; });
    grandSpider(35, 45, 8, { CREAM, BLACK, 0x9C90A8, 0xE02028 });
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
static void backDoily() {                                    // she makes them faster than anybody wants them
    static const u32 PLUM = 0x6C2448, LACE = 0xFFF8EC;
    auto lace = [](int x, int y) {
        const float u = (x - 35) / 30.f, v = (y - 47.5f) / 42.f, r = hypotf(u, v), a = atan2f(v, u) / TAU * 16, f = fabsf(a - floorf(a + .5f));   // f: 0 at a thread, .5 between two
        if (r > 1 - .16f * f * f * 4) return false;
        if (r > .90f) return true;
        if (r > .74f) return hypotf((f - .5f) * r * 2.4f, (r - .81f) * 2.1f) > .15f;      // round holes along the edge
        if (r > .70f) return true;
        if (r > .46f) { const float w = (r - .46f) / .24f; return f < .07f || fabsf(f - .5f * w) < .075f; }   // points like leaves
        return r > .42f;                                     // and the middle is open, for her
    };
    cover([&](int x, int y) {
        if (lace(x, y)) return LACE; if (lace(x - 1, y - 1)) return (u32)0x3C1028;
        if (hypotf((x - 35) / 30.f, (y - 47.5f) / 42.f) < .43f) return (u32)0x50183A;
        const int s = (x + 1) % 6, d = (y + (x / 6 & 1) * 5) % 10; return s == 0 ? 0x8C3C60u : s == 3 && d < 3 ? 0xB86888u : PLUM;
    });
    grandSpider(35, 47, 4.6f, { 0x50183A, LACE, 0xFFFFFF, 0xC03068 });
}
static void backCaught() {                                   // whose are they? Look at your hand
    static const u32 SILK = 0xA8DCD8;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y); if (q.e == 0 || q.e == 2) return SILK; if (q.e == 1) return (u32)0x06282C;
        if (onWeb(x, y, 35, 47.5f, 1.25f, 16, 7)) return (u32)0x5CA09C;
        return hypotf((float)q.dx, q.dy * .8f) < 21 ? 0x0C5458u : 0x083C44u;
    });
    // four pointers, wrapped up, each with its point to the middle
    static const std::vector<const char*> POINTER = {
        "kk...........", "kwk..........", "kwwk.........", "ksssk........", "kwwwwk.......", "kwwwwwk......", "ksssssak.....", "kwwwwwwwk....", "kwwwwwwwwk...", "kssssssssak..", "kwwwwwkkkkkk.", "kwwkwwk......", "kwk.kssk.....", "kk..kwwk.....", ".....kwwk....", ".....kkkk...." };
    for (int e : { 0, 1 }) for (int f : { 0, 1 }) for (int j = 0; j < 16; j++) for (int i = 0; i < 13; i++) {
        const char c = POINTER[j][i]; if (c == '.') continue; const int x = 21 - i, y = 26 - j;
        dot1(e ? 70 - x : x, f ? 95 - y : y, c == 'k' ? 0x041014u : c == 'w' ? 0xFFFFFFu : 0x6CA0A4u);
    }
    grandSpider(35, 45, 7, { 0x188884, 0x080608, 0x9CB0B8, 0xF02828 });
}
static void backSweater() {                                  // knitted by an aunt. One letter is one stitch; the left half is the mirror of this one
    static const char* const EDGE[7] = { "GGGGGGGGGGG", "WGWGWGWGWGW", "GGGGGGGGGGG", "RRWRRRWRRRW", "RWRWRWRWRWR", "WRRRWRRRWRR", "GGGGGGGGGGG" };
    static const char* const BODY[15] = {
        "RRWRRRRRWRR", "RRRWRRRRWRR", "WRRWRRRWRRR", "WWWRRRWRRRR", "WWWWWWRRRRR", "WWWRRRRRRRR", "WWWWWWWRRRR", "WWWWRRRWWRR", "WWWWWWRRRWR", "RRWWRRWRRRW", "RWWWRRRWRRR", "RRWWRRRWRRR", "WWWWRRRWRRR", "WWWRRRRWRRR", "WRRRRRWRRRR" };
    cover([](int x, int y) {
        const int col = abs((x - 4) / 3 - 10), i = (x - 4) % 3, lift = i == 1 ? 1 : 0, r = std::min(28, (y - 4 + 1 - lift) / 3), j = (y - 4 + 1 - lift) % 3;
        const char c = r < 7 ? EDGE[r][col] : r > 21 ? EDGE[28 - r][col] : BODY[r - 7][col];
        const u32 k = c == 'W' ? 0xF4E8CC : c == 'G' ? 0x1C5840 : 0xA81C30;
        return j == 0 ? mixu(k, 0, .38f) : j == 1 && i != 1 ? mixu(k, 0xFFFFFF, .18f) : i == 1 ? mixu(k, 0, .12f) : k;
    });
}
static void backMosaic() {                                   // from the floor of a house in Pompeii. They had been warned
    static const u32 STONE = 0xE8DCC0, BLACK = 0x1C1A20, CLAY = 0xB44C28, SEA = 0x2C6078;
    static const char* const PIC[23] = {                     // the inner floor, one letter for a stone
        ".................", ".###..#..#.#.###.", ".#...#.#.#.#.#...", ".#...###.#.#.##..", ".#...#.#.#.#.#...", ".###.#.#..#..###.", ".................",
        "...#.........#...", "..#...#...#...#..", "..#..#.....#..#..", "...#.#.###.#.#...", "....#.#####.#....", ".....#######.....", "..###.#####.###..", ".#...#######...#.",
        "#...###ccc###...#", "...#.##.c.##.#...", "..#..##ccc##..#..", ".#...#######...#.", ".#....#####....#.", ".#.....###.....#.", "..#...........#..", "................." };
    cover([](int x, int y) {
        const int i = (x - 4) / 3, j = std::min(28, (y - 4) / 3), a = (x - 4) % 3, b = (y - 4) % 3, e = std::min({ i, j, 20 - i, 28 - j });
        u32 c = STONE;
        if (e == 0) c = BLACK;
        else if (e == 1) { const int l = (j == 1 || j == 27) ? i : j; c = l % 4 < 2 ? SEA : STONE; if ((i == 1 || i == 19) && (j == 1 || j == 27)) c = CLAY; }
        else if (i >= 2 && i <= 18 && j >= 3 && j <= 25) { const char p = PIC[j - 3][i - 2]; c = p == '#' ? BLACK : p == 'c' ? CLAY : STONE; }
        else c = CLAY;
        const float n = hashf(i, j, 17); c = mixu(c, n > .5f ? 0xFFFFFF : 0x604828, fabsf(n - .5f) * .34f);
        return a == 2 || b == 2 ? mixu(c, 0x8C7C64, .45f) : a == 0 && b == 0 ? mixu(c, 0xFFFFFF, .16f) : c;
    });
}
static void backTarot() {                                    // number eight. It means what you think
    static const u32 INK = 0x1C1048, GOLD = 0xE8B848, PALE = 0xFFF0B0;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y); if (q.e == 1 || q.e == 4) return GOLD; if (q.e < 4) return INK;
        const float a = atan2f(y - 44.f, x - 35.f) / TAU * 32; const bool ray = fabsf(a - floorf(a + .5f)) < .16f && hypotf(x - 35.f, y - 44.f) > 24;
        return ray ? 0x5C3CA8u : shadeOf(1 - hypotf(x - 35.f, y - 44.f) / 52, { INK, 0x2C1C6C, 0x4A2E98 }, x, y);
    });
    for (int e : { 0, 1 }) for (int f : { 0, 1 }) { const int x = e ? 61 : 9, y = f ? 86 : 9; fillB(x - 4, y - 4, 9, 9, INK); for (int i = -4; i <= 4; i++) { dot1(x + i, y, GOLD); dot1(x, y + i, GOLD); } disc((float)x, (float)y, 2, 2, PALE); }
    // the moon hangs over her
    disc(35, 16, 4.5f, 4.5f, PALE); disc(35, 14, 4, 4, 0x2C1C6C);
    grandSpider(35, 45, 9.6f, { 0x100830, GOLD, PALE, 0 });
    for (int e : { -1, 1 }) for (int i = 0; i < 2; i++) dot1(35 + e * (2 + i * 2), 38 + i, INK);
    // one eye, on her back
    for (int y = 46; y < 63; y++) for (int x = 26; x < 45; x++) {
        const float u = (x - 35) / 8.f, h = 5.5f * (1 - u * u), v = fabsf(y - 54.f); if (fabsf(u) > 1 || v > h + 1) continue;
        dot1(x, y, v > h - .4f ? 0x501028u : hypotf(x - 35.f, y - 54.f) < 1.6f ? 0x140408u : hypotf(x - 35.f, y - 54.f) < 3.8f ? 0xD02830u : 0xFFFFF4u);
    }
    // the plate with the number
    fillB(23, 78, 25, 10, GOLD); fillB(24, 79, 23, 8, INK); static const std::vector<const char*> VIII = { "#...#.###.###.###", "#...#..#...#...#.", "#...#..#...#...#.", ".#.#...#...#...#.", "..#...###.###.###" };
    stamp(27, 81, VIII, { { '#', PALE } });
}
static void backMany() {                                     // the wallpaper of a very good hotel. One of them has noticed
    static const u32 GREEN = 0x0E4434, DARK = 0x08281F, GOLD = 0xCCA048;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y); if (q.e == 0 || q.e == 2) return GOLD; if (q.e == 1) return DARK;
        const float f = cosf((x - 35) * TAU / 22) + cosf((y - 47.5f) * TAU / 30), in = fabsf(f);
        if (in < .13f) return GOLD; if (in < .30f) return DARK; if (in < .42f && f > 0) return 0x8C6C2Cu;
        return f > 0 ? GREEN : (q.dx + q.dy) % 2 ? 0x18604Au : 0x145440u;
    });
    for (int r = -2; r <= 2; r++) for (int c = -2; c <= 2; c++) {
        if ((r + c) & 1) continue; const int x = 35 + c * 11 - 5, y = 43 + r * 15 + (r > 0); const bool odd = r == 1 && c == 1;
        stamp(x, y, SMALL_SPIDER, { { '#', odd ? 0xF03030u : (r & 1) ? DARK : GOLD } }, r > 0 && !odd ? 2 : 0);
        if (odd) { dot1(x + 4, y + 4, 0xFFFFFF); dot1(x + 6, y + 4, 0xFFFFFF); }
    }
}
static void backSkull() {                                    // rent is due on Friday
    static const u32 BONE = 0xF4E8C0, SHADE = 0xB09468, NIGHT = 0x160A20, PLUM = 0x4C2064;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y); if (q.e == 1 || q.e == 6) return BONE;
        if (q.e < 6) { const int a = (q.along + 6) % 12 - 6, b = q.e * 2 - 7; if (q.e == 0) return NIGHT; return (abs(a) < 4 && abs(b) <= 1) || (abs(abs(a) - 4) < 1 && abs(b) <= 3) ? BONE : NIGHT; }   // bones, end to end
        const float l = onWeb(x, y, q.dx + 35 == x ? 60.f : 10.f, y < 48 ? 10.f : 85.f, 1, 16, 5) && hypotf(25.f - q.dx, 37.5f - q.dy) < 20 ? 1.f : 0.f;
        return l > 0 ? 0x9870B0u : shadeOf(1 - hypotf((float)q.dx, q.dy * .75f) / 34, { NIGHT, 0x2C1240, PLUM }, x, y);
    });
    grandSpider(35, 41, 8.4f, { 0x0A0410, BONE, 0xFFFFFF, 0 });
    for (int e : { -1, 1 }) { fillB(35 + e * 2 - (e < 0), 34, 2, 2, 0xE02828); }
    // the skull it carries
    disc(35, 52, 11, 11, 0x0A0410); fillB(29, 59, 13, 8, 0x0A0410); disc(35, 51.5f, 10, 10, BONE); fillB(30, 59, 11, 7, BONE);
    for (int e : { -1, 1 }) { disc(35.f + e * 4.4f, 53, 3.4f, 3.6f, SHADE); disc(35.f + e * 4.4f, 53.4f, 2.8f, 3.1f, 0x140814); dot1(35 + e * 4, 54, 0xF03828); }
    fillB(35, 57, 1, 1, 0x140814); fillB(34, 58, 3, 2, 0x140814); for (int i = -2; i <= 2; i++) fillB(35 + i * 2, 62, 1, 4, 0x5C3C30); fillB(30, 61, 11, 1, SHADE);
}
static void backDoor() {                                     // the elevator of the hotel. It is already on its way
    static const u32 BRASS = 0xE0B050, DIM = 0x8C6424, COAL = 0x12161E, JADE = 0x1C5C58;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y);
        const int step = std::max(0, 8 - q.dx / 4);          // the frame gets thicker in steps toward the middle of the top and the foot
        const int e = std::min(31 - q.dx, 43 - q.dy - step); if (e < 0) return (43 - q.dy) % 3 == 0 ? BRASS : COAL;
        if (e == 0 || e == 3) return BRASS; if (e < 3) return COAL;
        if (q.dx == 0) return (u32)0x04060A; if (q.dx == 1) return BRASS;
        const float l = hypotf((float)q.dx, q.dy * .8f), a = atan2f((float)q.dy, (float)q.dx) / TAU * 56; const bool ray = ((int)floorf(a) & 1) != 0;
        if (l > 27.5f && l < 29) return BRASS; if (l > 25 && l < 26) return DIM;
        return l < 25 ? COAL : ray ? shadeOf(1.3f - l / 48, { 0x5C3C14, DIM, BRASS, 0xF8E090 }, x, y) : JADE;
    });
    grandSpider(35, 45, 7.8f, { COAL, BRASS, 0xF4D078, 0 });
    path({ { 35, 24 }, { 35, 71 } }, 0x04060A);              // where the two doors meet
}
static void backVacation() {                                 // the shirt of a dentist
    static const u32 LEAF = 0x146C48, YOUNG = 0x3CB060, VEIN = 0xA0E890;
    cover([](int x, int y) { return shadeOf(.5f + .3f * sinf(x * .2f) * cosf(y * .13f) + (y - 48) / 200.f, { 0x0C4C74, 0x1478A0, 0x28A0B8 }, x, y); });
    // palm leaves: a stem, and feathers on both sides of it
    auto leaf = [](PV a, PV b, float wide) {
        const float len = hypotf(b.x - a.x, b.y - a.y), ux = (b.x - a.x) / len, uy = (b.y - a.y) / len;
        for (float q = 2; q < len; q += 2.4f) { const float t = q / len, w = wide * sinf(t * 2.7f + .35f); for (int e : { -1, 1 }) path({ { a.x + ux * q, a.y + uy * q }, { a.x + ux * (q + w * .7f) - uy * w * e, a.y + uy * (q + w * .7f) + ux * w * e } }, e < 0 ? LEAF : YOUNG, 1, KMID); }
        path({ a, b }, VEIN, 1, KMID);
    };
    static const PV STEM[][2] = { { { 37, 30 }, { 62, 4 } }, { { 38, 38 }, { 66, 32 } }, { { 38, 58 }, { 66, 63 } }, { { 37, 66 }, { 61, 91 } }, { { 36, 26 }, { 40, 4 } }, { { 36, 70 }, { 41, 91 } } };
    for (auto& s : STEM) leaf(s[0], s[1], 8);
    auto flower = [](float cx, float cy, float r, bool pink) {
        for (int y = (int)(cy - r); y <= cy + r; y++) for (int x = (int)(cx - r); x <= cx + r; x++) {
            const float u = x - cx, v = y - cy, l = hypotf(u, v) / r, a = atan2f(u, -v) / TAU * 5, f = fabsf(a - floorf(a + .5f)), edge = .98f - 1.5f * f * f - (f < .05f ? .08f : 0);
            if (l > edge) continue; const float k = l / edge;
            dot1(x, y, k > .86f ? (pink ? 0xFFB8C8u : 0xFFFFFFu) : f > .43f ? (pink ? 0xA81848u : 0xE0A860u) : pink ? shadeOf(k, { 0x8C1040, 0xE02860, 0xF85888 }, x, y) : shadeOf(k, { 0xE04830, 0xFFD070, 0xFFF4D8 }, x, y));
        }
        path({ { cx, cy }, { cx + 3, cy - 4 } }, 0xFFF080); fillB((int)cx + 3, (int)cy - 5, 2, 2, 0xFFC020);
    };
    flower(12, 17, 9, true); flower(58, 17, 9, true); flower(12, 78, 9, true); flower(58, 78, 9, true);
    flower(35, 13, 7, false); flower(35, 83, 7, false); flower(7, 48, 7, false); flower(63, 48, 7, false);
    grandSpider(35, 44, 7, { 0xFFF4D8, 0x181018, 0x9890B0, 0xF85888 });
}
static void backOld() {                                      // two of the same family, who do not look at each other
    static const u32 RED = 0xB01828, DARK = 0x7C0C1C, PALE = 0xFFF4EC;
    cover([](int x, int y) {
        const Quarter q = quarter(x, y);
        if (q.e == 1 || q.e == 6) return PALE; if (q.e == 0) return RED;
        if (q.e < 6) { const int a = abs((q.along + 3) % 6 - 3), b = abs(q.e * 2 - 7) / 2; return a + b == 2 || a + b == 0 ? PALE : RED; }
        const int row = (43 - q.dy) / 5, i = (q.dx + (row & 1) * 5) % 10 - 5, j = (43 - q.dy) % 5; const float l = hypotf((float)i, (float)j);   // scales, one row over the other
        return l > 4.2f && l < 5.4f ? PALE : l < 1.5f ? PALE : l < 3 ? DARK : RED;
    });
    for (int f : { -1, 1 }) {
        const float cy = 47.5f + f * 18.5f;
        disc(35, cy, 20, 20, PALE); disc(35, cy, 19, 19, RED); disc(35, cy, 17.6f, 17.6f, PALE);
    }
    fillB(20, 46, 31, 4, RED); fillB(18, 47, 35, 2, PALE);
    for (int f : { -1, 1 }) {
        const float cy = 47.5f + f * 18.5f;
        disc(35, cy, 16.6f, 16.6f, 0x5C0814);
        grandSpider(35, cy, 5, { 0x5C0814, PALE, 0xFFFFFF, 0 }, f < 0 ? 1 : -1);
    }
}

// ------------------------------------------------------------------ the list
struct CardBack { const char* name; void (*paint)(); };
static const CardBack CARD_BACKS[] = {
    { "Night Shift", backNight }, { "Hourglass", backHourglass }, { "It Sees You", backFace }, { "Good Rug", backRug },
    { "Casino", backCasino }, { "Flypaper", backFlypaper }, { "Grandma's Doily", backDoily }, { "Caught", backCaught },
    { "Aunt's Sweater", backSweater }, { "Pompeii", backMosaic }, { "Number VIII", backTarot }, { "One Noticed", backMany },
    { "The Tenant", backSkull }, { "Going Down", backDoor }, { "Vacation", backVacation }, { "The Old Ones", backOld } };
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
