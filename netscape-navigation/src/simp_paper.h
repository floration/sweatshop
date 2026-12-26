// simp_paper.h - SimpCity 2027: the newspaper with its photos, and the picture of the title. Painted once, then only copied.
#pragma once

static const int SC_W = 632, SC_H = 400;                     // the screen of the game

// ------------------------------------------------------------------ photos. Painted in gray, printed in black and white dots
static void scPhotoOf(int kind, const ScPortrait& who, const ScCity* city, int seed, int W, int H) {
    Rng g(seed * 31 + 7); auto gray = [](float v) { const u32 k = (u32)(sat(v) * 255); return k << 16 | k << 8 | k; }; const float cx = W / 2.f;
    switch (kind) {
    case SP_DONOR: {                                         // from behind, in front of the only light in the room
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) dot1(x, y, gray(.55f - hypotf((x - cx) / 130.f, (y - 42) / 95.f) * .55f)); fillB(24, 12, 34, 46, 0x303030); lineB(24, 12, 34, 46, 0x707070); for (int i = 0; i < 3; i++) fillB(W - 62, 20 + i * 20, 42, 2, 0x808080); for (int i = 0; i < 9; i++) fillB(W - 60 + i * 4, 10 + (i % 3) + (i / 5) * 20, 3, 10 - i % 3, gray(.2f + .1f * (i % 4)));
        fillB((int)cx - 62, 4, 124, 78, 0x101010); fillB((int)cx - 57, 9, 114, 66, 0xF4F4F4); fillB((int)cx + 18, 12, 36, 60, 0xC0C0C0); for (int i = 0; i < 9; i++) fillB((int)cx + 21, 15 + i * 6, 14 + g.i(16), 2, 0x606060); const float hx = cx - 26; for (int j = -14; j < 14; j++) for (int i = -14; i < 14; i++) { const float u = i / 11.f, v = -j / 11.f, k = u * u + v * v - 1; if (k * k * k - u * u * v * v * v < 0) dot1((int)hx + i, 26 + j, 0x505050); }
        const float slump = seed % 3 * 3.f; fillB(0, H - 22, W, 22, 0x282828); fillB((int)cx + 70, H - 40, 9, 18, 0xB0B0B0); fillB((int)cx + 82, H - 38, 9, 16, 0x909090);
        area({ { cx - 58, (float)H }, { cx - 50, 88 + slump }, { cx - 22, 74 + slump }, { cx + 22, 74 + slump }, { cx + 50, 88 + slump }, { cx + 58, (float)H } }, 0x0C0C0C); disc(cx, 56 + slump, 21, 25, 0x0C0C0C); path({ { cx - 21, 50 + slump }, { cx - 16, 37 + slump }, { cx - 6, 31 + slump }, { cx + 8, 31 + slump }, { cx + 17, 38 + slump }, { cx + 21, 50 + slump } }, 0xE0E0E0); path({ { cx - 50, 87 + slump }, { cx - 23, 73 + slump } }, 0xD0D0D0); path({ { cx + 50, 87 + slump }, { cx + 23, 73 + slump } }, 0xD0D0D0); for (int s : { -1, 1 }) disc(cx + s * 22, 57 + slump, 4, 7, 0x1C1C1C); break; }
    case SP_STREAMER: {
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const float r = hypotf(x - cx, y - H * .46f); dot1(x, y, r > 62 && r < 74 ? 0xFFFFFFu : gray(.20f + .30f * expf(-fabsf(r - 68) / 16))); }
        const int S = H + 16; for (int y = 0; y < H; y++) for (int x = 0; x < S; x++) { const u32 c = who.soft[(size_t)(y * SC_FACE / S) * SC_FACE + x * SC_FACE / S]; const float l = lumu(c); if (l > .05f) dot1((int)cx - S / 2 + x, y + 2, gray(powf(l, .75f) * 1.15f)); } break; }
    case SP_POLITICS: {
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) dot1(x, y, gray(.40f + .22f * sinf(x * .28f) - y * .0008f)); fillB(18, 8, 2, H, 0xE0E0E0); area({ { 20, 10 }, { 56, 16 }, { 60, 70 }, { 20, 60 } }, 0x909090); for (int i = 0; i < 4; i++) area({ { 20, 14.f + i * 13 }, { 57, 21.f + i * 13 }, { 57, 26.f + i * 13 }, { 20, 19.f + i * 13 } }, 0xF0F0F0);
        area({ { cx - 40, (float)H }, { cx - 36, 72 }, { cx - 14, 60 }, { cx + 14, 60 }, { cx + 36, 72 }, { cx + 40, (float)H } }, 0x202020); area({ { cx - 9, 60 }, { cx + 9, 60 }, { cx, 90 } }, 0xF4F4F4); area({ { cx - 3, 62 }, { cx + 3, 62 }, { cx + 4, 84 }, { cx, 90 }, { cx - 4, 84 } }, 0x404040); path({ { cx + 34, 76 }, { cx + 62, 58 }, { cx + 58, 32 } }, 0x202020, 9); disc(cx + 58, 27, 6, 7, 0xD8D8D8); fillB((int)cx + 56, 12, 3, 12, 0xD8D8D8);
        oval(cx, 39, 17, 22, [&](float u, float v, int, int) { return gray(.55f + .45f * ballLight(u, v)); }); const int hair = seed % 3; if (hair != 1) area({ { cx - 18, 34 }, { cx - 15, 16 }, { cx + 4, 11 }, { cx + 18, 18 }, { cx + 18, 33 }, { cx + 12, 23 }, { cx - 10, 24 } }, hair ? 0xF0F0F0 : 0x282828); for (int s : { -1, 1 }) { disc(cx + s * 7, 36, 3.5f, 2.4f, 0xFFFFFF); disc(cx + s * 7, 36, 1.3f, 1.6f, 0); path({ { cx + s * 3, 32 }, { cx + s * 11, 30 } }, 0x303030, 2); disc(cx + s * 18, 40, 3, 5, 0xC0C0C0); } disc(cx, 42, 3, 5, 0xA0A0A0); disc(cx, 51, 7, 4, 0x181818); fillB((int)cx - 5, 48, 11, 2, 0xFFFFFF);
        area({ { cx - 46, 92 }, { cx + 46, 92 }, { cx + 40, (float)H }, { cx - 40, (float)H } }, 0x585858); fillB((int)cx - 48, 89, 96, 4, 0xB0B0B0); disc(cx, H - 10, 11, 11, 0xC8C8C8); disc(cx, H - 10, 7, 7, 0x707070); for (int i = -2; i <= 2; i++) { path({ { cx + i * 9, 90 }, { cx + i * 6, 74 } }, 0x101010, 2); disc(cx + i * 6, 72, 3, 4, 0x080808); } break; }
    case SP_CITY: {
        const PV p = ScCity::spot(12.f + g.i(14), 12.f + g.i(14), 40); const int X = (int)p.x - W / 2, Y = (int)p.y - H / 2; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const int a = X + x, b = Y + y; const float l = city && a >= 0 && b >= 0 && a < ScCity::W && b < ScCity::H ? lumu(city->px[(size_t)b * ScCity::W + a]) : .3f; dot1(x, y, gray((l - .42f) * 1.7f + .5f)); } break; }
    case SP_CHAIR: {                                         // an empty room and a chair, or what is used as one
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) dot1(x, y, gray(y < 78 ? .42f - fabsf(x - cx) * .0012f + .03f * sinf(x * .5f) : .24f + (y - 78) * .003f)); area({ { cx - 90, 84 }, { cx - 20, 84 }, { cx + 40, (float)H }, { cx - 60, (float)H } }, 0xB8B8B8); fillB((int)cx - 96, 10, 46, 48, 0xF8F8F8); lineB((int)cx - 96, 10, 46, 48, 0x202020); fillB((int)cx - 74, 10, 2, 48, 0x202020); fillB((int)cx - 96, 32, 46, 2, 0x202020); fillB((int)cx + 60, 16, 30, 38, 0x686868);   // a paler place where a picture was
        if (seed & 1) { const float x = cx + 6; for (float q : { -14.f, 12.f }) fillB((int)(x + q), 74, 3, 38, 0x0C0C0C); for (float q : { -20.f, 20.f }) fillB((int)(x + q), 78, 3, 34, 0x0C0C0C); area({ { x - 14, 72 }, { x + 15, 72 }, { x + 23, 82 }, { x - 20, 82 } }, 0x181818); fillB((int)x - 14, 34, 3, 40, 0x0C0C0C); fillB((int)x + 12, 34, 3, 40, 0x0C0C0C); for (int i = 0; i < 3; i++) fillB((int)x - 14, 36 + i * 10, 29, 4, 0x141414); }
        else { const float x = cx + 4; area({ { x - 20, 70 }, { x + 20, 70 }, { x + 15, 108 }, { x - 15, 108 } }, 0x484848); area({ { x - 20, 70 }, { x - 10, 70 }, { x - 8, 108 }, { x - 15, 108 } }, 0xC0C0C0); disc(x, 70, 20, 6, 0xE0E0E0); disc(x, 70, 17, 4.5f, 0x080808); path({ { x - 20, 72 }, { x - 14, 92 }, { x + 4, 98 }, { x + 20, 74 } }, 0x080808); } break; }
    default: {                                               // many heads from behind, and what they hold up
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) dot1(x, y, gray(.75f - y * .006f)); fillB((int)cx - 50, 6, 100, 30, 0x101010); fillB((int)cx - 46, 10, 92, 22, 0xF0F0F0); disc(cx, 24, 8, 9, 0x606060);
        for (int r = 0; r < 5; r++) for (int i = -1; i < 14; i++) { const float s = 7.f + r * 2.5f, x = i * s * 2.4f + (r & 1) * s * 1.2f + g.r(-2, 2), y = 46 + r * 17 + g.r(-3, 3); const float k = .42f - r * .08f + g.r(-.05f, .05f); disc(x, y + s * 1.5f, s * 1.35f, s * .9f, gray(k * .55f)); disc(x, y, s * .72f, s * .9f, gray(k)); if (g.ch(.35f)) { path({ { x + s, y + s }, { x + s * 1.2f, y - s } }, gray(k * .7f), 3); fillB((int)(x + s * .7f), (int)(y - s * 2), (int)(s * .9f), (int)(s * 1.3f), 0xFFFFFF); lineB((int)(x + s * .7f), (int)(y - s * 2), (int)(s * .9f), (int)(s * 1.3f), 0x101010); } } break; }
    }
}

// ------------------------------------------------------------------ the page
struct ScPage {
    std::vector<u32> px = std::vector<u32>((size_t)SC_W * SC_H, 0xFFFFFF); bool full = true;   // full: every text had room
    static constexpr int X = 14, COL = 116, GAP = 6; static int colX(int i) { return X + i * (COL + GAP); }
    static Face& body() { return face(TF_TIMES, 13); }

    int lines(int x, int y, int w, const std::vector<str>& l, size_t from, size_t to, Face& F, int step, bool mid = false) { for (size_t i = from; i < std::min(to, l.size()); i++, y += step) text(F, mid ? x + (w - textW(F, l[i])) / 2 : x, y, l[i], 0); return y; }
    static void filler(int x, int y, int w, int to, int seed) { for (int r = 0; y + 3 < to; y += 4, r++) { const int n = r % 7 == 6 ? w * (30 + (int)(hash2(r, seed, 2) % 50)) / 100 : w; for (int i = 0; i < n; i++) if (hash2(i / 2 + seed * 91, r, 6) % 6) dot1(x + i, y, 0); } }   // news that nobody reads
    void rule(int x, int y, int w) { fillB(x, y, w, 1, 0); }
    int side(int x, int y, const ScSide& s, int to) {        // a small story in one column
        Face& H = face(TF_TIMES, 15, true); y = lines(x, y, COL, wrapText(H, s.head, COL), 0, 99, H, 14, true) + 4; const auto l = wrapText(body(), s.body, COL); y = lines(x, y, COL, l, 0, 99, body(), 12); full &= y <= to; return y + 3;
    }
    ScPage(const ScIssue& p, const str& player, const ScPortrait* faces, const ScCity* city) {
        ScPaint on(px, SC_W, SC_H); lineB(0, 0, SC_W, SC_H, 0); lineB(2, 2, SC_W - 4, SC_H - 4, 0); const ScText s = scStory(p, player);
        // the headline, as large as it can be
        std::vector<str> h; int size = 38; for (; size > 18; size -= 2) { h = wrapText(face(TF_TIMES, size, true), s.head, SC_W - 60); if (h.size() == 1 || (h.size() == 2 && size <= 28)) break; }
        full &= h.size() <= 2; Face& HF = face(TF_TIMES, size, true); int y = lines(30, h.size() == 1 ? 8 + (38 - size) / 2 : 5, SC_W - 60, h, 0, 2, HF, size - 2, true); y = std::max(52, y + 3);
        bevel(7, 7, 13, 13, false, 0xFFFFFF); fillB(10, 13, 7, 1, 0);   // the button that puts it away
        rule(8, y, SC_W - 16); rule(8, y + 2, SC_W - 16); Face &N = face(TF_TIMES, 16, true), &B = body(); { const str n = SC_PAPERS[p.paper]; text(N, (SC_W - textW(N, n)) / 2, y + 4, n, 0); } text(B, 16, y + 6, "One Cent (she gets half)", 0); { const str d = scDate(p.day); text(B, SC_W - 16 - textW(B, d), y + 6, d, 0); } rule(8, y + 22, SC_W - 16); y += 27; const int foot = SC_H - 8;
        for (int i = 1; i < 5; i++) if (i != 2) fillB(colX(i) - GAP / 2 - 1, y, 1, foot - y, 0);
        {   // the first column: weather, and what the people think
            int q = y; const auto w = split(SC_WEATHER[p.weather], '|'); q = lines(colX(0), q, COL, { "WEATHER" }, 0, 1, face(TF_TIMES, 15, true), 16, true); q = lines(colX(0), q, COL, wrapText(B, w[0], COL), 0, 9, B, 12, true); q = lines(colX(0), q, COL, { w[1] }, 0, 1, face(TF_TIMES, 13, true), 16, true); rule(colX(0), q + 1, COL); q += 5;
            const auto v = split(SC_POLLS[p.poll], '|'); q = lines(colX(0), q, COL, { "OPINION POLL" }, 0, 1, face(TF_TIMES, 15, true), 16, true); q = lines(colX(0), q, COL, wrapText(B, v[0], COL), 0, 9, B, 12, true) + 3;
            for (size_t i = 1; i < v.size(); i++) { const size_t k = v[i].rfind(' '); const int n = atoi(v[i].c_str() + k); q = lines(colX(0), q, COL - 26, wrapText(B, v[i].substr(0, k), COL - 26), 0, 3, B, 12); const str t = num(n) + "%"; text(B, colX(0) + COL - textW(B, t), q - 12, t, 0); lineB(colX(0), q + 1, COL, 6, 0); for (int a = 0; a < (COL - 2) * n / 100; a++) for (int b = 0; b < 4; b++) if ((a + b) & 1 || b == 0) dot1(colX(0) + 1 + a, q + 2 + b, 0); q += 10; }
            rule(colX(0), q + 1, COL); q += 5; for (int i = 0; i < 2; i++) { const auto l = wrapText(B, SC_ADS[(p.ad + i) % (sizeof SC_ADS / sizeof *SC_ADS)], COL - 8); const int H = (int)l.size() * 12 + 5; if (q + H > foot) break; lineB(colX(0), q, COL, H, 0); lines(colX(0) + 4, q + 1, COL - 8, l, 0, 9, B, 12, true); q += H + 4; } filler(colX(0), q, COL, foot, p.day);
        }
        {   // the big story: a photo over two columns, and the text below it in both
            const int x = colX(1), w = 2 * COL + GAP, ph = 118; std::vector<u32> f((size_t)w * ph, 0); { ScPaint b(f, w, ph); scPhotoOf(s.photo, faces[p.who], city, p.day, w, ph); }
            for (int j = 0; j < ph; j++) for (int i = 0; i < w; i++) dot1(x + i, y + j, shadeOf(lumu(f[(size_t)j * w + i]) * 1.05f - .01f, { 0x000000, 0xFFFFFF }, i, j)); lineB(x, y, w, ph, 0); int q = y + ph + 1; q = lines(x, q, w, wrapText(face(TF_TIMES, 13, false, true), s.cap, w), 0, 2, face(TF_TIMES, 13, false, true), 12, true); rule(x, q + 2, w); q += 5;
            const auto l = wrapText(B, s.body, COL); const size_t half = (l.size() + 1) / 2; const int a = lines(x, q, COL, l, 0, half, B, 12), b = lines(colX(2), q, COL, l, half, 99, B, 12); full &= a <= foot; filler(x, a + 8, COL, foot, p.day + 1); filler(colX(2), b + 8, COL, foot, p.day + 2);
        }
        int q = side(colX(3), y, SC_POLITICS[p.politics], foot); filler(colX(3), q + 6, COL, foot, p.day + 3); q = side(colX(4), y, SC_POP[p.pop], foot); filler(colX(4), q + 6, COL, foot, p.day + 4);
    }
};

// ------------------------------------------------------------------ the title
static void scLetters(int x, int y, const str& s, int size, int deep, std::initializer_list<u32> front, u32 side) {   // letters made of a thick plate
    Face& F = face(TF_IMPACT, size); const int w = textW(F, s) + 8, h = F.h; std::vector<u32> m((size_t)w * h, 0); { ScPaint b(m, w, h); text(F, 2, 0, s, 1); } auto on = [&](int i, int j) { return i >= 0 && j >= 0 && i < w && j < h && m[(size_t)j * w + i]; };
    int top = h, foot = 0; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (on(i, j)) { top = std::min(top, j); foot = std::max(foot, j); }
    for (int k = deep; k > 0; k--) for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (on(i, j)) dot1(x + i - k, y + j + k, k == deep ? 0u : mixu(side, 0, .65f * k / deep));
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (on(i, j)) { const bool lit = !on(i - 1, j) || !on(i, j - 1) || !on(i - 1, j - 1), dim = !on(i + 1, j) || !on(i, j + 1); dot1(x + i, y + j, lit ? 0xFFFFFFu : dim ? mixu(side, 0, .5f) : shadeOf((float)(j - top) / std::max(1, foot - top), front, x + i, y + j)); }
}
static const Box SC_BOARD = { 226, 34, 386, 214 };           // the billboard
static void scTitle(const ScPortrait& face_) {
    for (int y = 0; y < SC_H; y++) for (int x = 0; x < SC_W; x++) dot1(x, y, shadeOf(y / 330.f, { 0x020210, 0x080838, 0x141468, 0x4030A0, 0xA04890 }, x, y)); for (int i = 0; i < 170; i++) { const int x = hash2(i, 1, 5) % SC_W, y = hash2(i, 2, 5) % 230; dot1(x, y, i % 3 ? 0x9098D0 : 0xFFFFFF); if (i % 23 == 0) { dot1(x - 1, y, 0x6068B0); dot1(x + 1, y, 0x6068B0); dot1(x, y - 1, 0x6068B0); dot1(x, y + 1, 0x6068B0); } }
    static const float BEAM[][3] = { { 70, -60, 26 }, { 250, 150, 34 }, { 420, 640, 30 }, { 560, 380, 22 } }; for (auto& b : BEAM) for (int y = 0; y < 300; y++) { const float t = y / 300.f, m = mixf(b[1], b[0], t), w = mixf(b[2], 3, t); for (int x = (int)(m - w); x <= m + w; x++) if (SF->c.in(x, y)) { u32& q = SF->p[y * SC_W + x]; const float k = (1 - fabsf(x - m) / w) * .42f; q = mixu(q, 0x70A0FF, floorf(k * 8 + hashf(x & 3, y & 3, 2)) / 8); } }
    for (int r = 0; r < 3; r++) for (int i = 0, x = -10; x < SC_W; i++) {   // the city, far away and closer
        const int w = 22 + hash2(i, r, 9) % 26, h = 40 + hash2(i, r, 10) % 70 - r * 14, y = 266 + r * 34 - h; const u32 c = r == 0 ? 0x281C58 : r == 1 ? 0x1C1440 : 0x120C28; fillB(x, y, w, SC_H - y, c); fillB(x, y, w, 1, mixu(c, 0xB080F0, .45f)); fillB(x + w - 3, y, 3, SC_H - y, mixu(c, 0, .4f));
        for (int v = y + 5; v < y + h + 20; v += 6) for (int u = x + 3; u < x + w - 5; u += 5) if (hash2(u, v, r) % 5 < 2) fillB(u, v, 2, 3, r == 2 ? 0xF8D860 : r ? 0xB08850 : 0x685088); if (hash2(i, r, 12) % 4 == 0) { fillB(x + w / 2, y - 14, 1, 14, c); dot1(x + w / 2, y - 15, 0xFF3030); } x += w + (r == 2 ? hash2(i, r, 11) % 14 : 0); }
    // it stands between the houses. It is the size of a hospital
    const float cx = 112, cy = 124; for (int s : { -1, 1 }) { path({ { cx, 216 }, { cx + s * 74.f, 398 } }, 0x08080C, 9); path({ { cx - 2, 216 }, { cx + s * 74.f - 2, 398 } }, 0x606078, 3); } path({ { cx, 206 }, { cx, 392 } }, 0x08080C, 9); path({ { cx - 2, 206 }, { cx - 2, 392 } }, 0x8080A0, 3); fillB((int)cx - 9, 224, 18, 12, 0x181820); fillB((int)cx - 9, 224, 18, 2, 0x9090B0);
    for (int j = -112; j <= 112; j++) for (int i = -112; i <= 112; i++) {
        const float r = hypotf((float)i, (float)j); const int x = (int)cx + i, y = (int)cy + j; if (!SF->c.in(x, y)) continue; u32& q = SF->p[y * SC_W + x];
        if (r < 74) { const int a = i + SC_FACE / 2, b = j + SC_FACE / 2 - 2; if (a >= 0 && b >= 0 && a < SC_FACE && b < SC_FACE) q = face_.big[(size_t)b * SC_FACE + a]; } else if (r < 78 || (r > 98 && r < 102)) q = i + j < 0 ? 0xA8A8C0 : 0x383848; else if (r <= 98) { const float k = 1 - fabsf(r - 88) / 10; q = shadeOf(k * 1.7f, { 0xE89858, 0xFFE0A0, 0xFFFFFF }, x, y); if (fmodf(atan2f((float)j, (float)i) * 180 / 3.14159f + 360, 15) < 1.2f) q = 0xE8B070; } else if (r < 112) q = mixu(q, 0xFFD890, floorf((112 - r) / 10 * .5f * 6 + hashf(x & 3, y & 3, 4)) / 6);
    }
    // the roof, seen from above, and the board on it
    area({ { 196, 336 }, { 632, 312 }, { 632, 400 }, { 178, 400 } }, 0x584850); area({ { 196, 336 }, { 632, 312 }, { 632, 317 }, { 196, 341 } }, 0x907880); area({ { 196, 336 }, { 201, 336 }, { 184, 400 }, { 178, 400 } }, 0x907880); for (int i = 0; i < 900; i++) { const int x = 200 + hash2(i, 5, 5) % 430, y = 345 + hash2(i, 6, 5) % 55; dot1(x, y, i & 1 ? 0x483840 : 0x685860); }
    const Box b = SC_BOARD; for (int x : { b.x + 26, b.x + b.w / 2 - 4, b.x + b.w - 34 }) { fillB(x, b.y + b.h, 8, 86, 0x282830); fillB(x, b.y + b.h, 2, 86, 0x9898A8); path({ { x + 4.f, b.y + b.h + 4.f }, { x + 44.f, b.y + b.h + 78.f } }, 0x383840, 3); } fillB(b.x + 10, b.y + b.h + 34, b.w - 20, 3, 0x484850);
    fillB(b.x - 9, b.y + 9, b.w, b.h, 0x08080C); bevel(b.x, b.y, b.w, b.h, false, 0x9C2020); for (int y = b.y + 14; y < b.y + b.h - 14; y++) for (int x = b.x + 14; x < b.x + b.w - 14; x++) dot1(x, y, shadeOf((y - b.y) / (float)b.h, { 0x000018, 0x101050, 0x3028A0 }, x, y)); lineB(b.x + 13, b.y + 13, b.w - 26, b.h - 26, 0x400808);
    { Face& F = face(TF_IMPACT, 90); const str a = "SIMPCITY"; scLetters(b.x + (b.w - textW(F, a)) / 2 + 2, b.y + 10, a, 90, 7, { 0xFFF060, 0xFF9020, 0xE82010, 0xA00810 }, 0xB02008); } { Face& F = face(TF_IMPACT, 84); const str a = "2027"; scLetters(b.x + (b.w - textW(F, a)) / 2 + 4, b.y + 100, a, 84, 7, { 0xFFFFFF, 0xA8C0E0, 0x405890, 0xC8E0FF }, 0x586890); }
    // the people who paid for it
    for (int i = 0; i < 9; i++) { const float x = 232.f + i * 43 + hash2(i, 1, 3) % 14, y = 352.f + hash2(i, 2, 3) % 20; for (int k = -8; k <= 10; k++) ditherB((int)x + k, (int)y + 25, 1, 3, 0x201820); fillB((int)x - 4, (int)y + 14, 3, 13, 0x101018); fillB((int)x + 2, (int)y + 14, 3, 13, 0x101018); static const u32 T[] = { 0x506080, 0x704838, 0x486050, 0x685070 }; fillB((int)x - 5, (int)y + 1, 11, 14, T[i % 4]); fillB((int)x - 5, (int)y + 1, 2, 14, mixu(T[i % 4], 0xFFFFFF, .3f)); disc(x, y - 4, 4, 5, 0xC89878); disc(x, y - 6, 4, 3.4f, i % 3 ? 0x302018 : 0xC89878); path({ { x + 5, y + 4 }, { x + 10, y - 6 } }, T[i % 4], 3); fillB((int)x + 9, (int)y - 13, 5, 8, 0x101010); fillB((int)x + 10, (int)y - 12, 3, 6, 0x90E0FF); }
}
