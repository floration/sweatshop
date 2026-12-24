// (part of struct Painter, tools\beauty.h) Everything that stands on the ground, drawn like an 80s cel: big round shapes, one
// even outline, one light and one hard shadow, always from the upper left. Chance only picks and places; it never draws a pixel.

    // ---- stamps, drawn by hand. # outline, 1 2 3 browns dark to light, d m h greens dark to light, s S sand dark and light ----
    typedef std::vector<const char*> Art;
    u32 ink(char c) const { switch (c) { case '#': return K; case '1': return B1; case '2': return B2; case '3': return B3; case 'd': return G1; case 'm': return G2; case 'h': return G3; case 's': return S2; case 'S': return S3; case 'w': return FOAMC; case 'y': return YEL; case 'p': return PINK; case 'r': return RED; } return CLEAR; }
    void stamp(Img& I, const Art& a, int x, int y) const { for (size_t j = 0; j < a.size(); j++) for (int i = 0; a[j][i]; i++) { u32 c = ink(a[j][i]); if (c != CLEAR) I.set(x + i, y + (int)j, c); } }
    static const Art& boulderArt(int i) {
        static const Art A[5] = {
            { "....######......", "..##333322##....", ".#3333322221#...", "#333322222211#..", "#3332222221111#.", "#33222222#1111#.", "#32222222#11111#", "#22222222211111#", "#222##222211111#", "#2222#222111111#", "#122222221111111#", ".#11222211111##.", ".##1111111111#..", "...##########..." },
            { "......#####.....", "....##33322##...", "...#3333222211#.", "..#333322222111#", ".#3333222222111#", "#33332222#22111#", "#3322222##22111#", "#32222222221111#", "#22222222211111#", "#22222222211111#", "#2222222211111#.", "#122222211111##.", ".#1111111111#...", "..##########...." },
            { "...#####........", "..#33332####....", ".#3333222#332#..", "#33332222#3221#.", "#3332222#322211#", "#332222#3222211#", "#322222#2222111#", "#322222#2222111#", "#2222221#222111#", "#2222221#221111#", "#2222211#211111#", "#112211111#1111#", ".##1111111#1##..", "...##########..." },
            { "....#####.......", "...#33322##.....", "..#33332221#....", ".#333322222#....", ".#3333222211#...", "#33332222211##..", "#333222222#111#.", "#332222222#1111#", "#322222222#1111#", "#22222222211111#", "#22222222111111#", "#12222221111111#", ".#1122211111##..", "..############.." },
            { ".....######.....", "...##3333322#...", "..#333333222##..", ".#33333#222211#.", ".#3333#2222211#.", "#33332#22222111#", "#3332222222211 #", "#33222222222111#", "#22222222221111#", "#22222222211111#", "#1222222111111#.", ".#11222111111#..", "..##########....", "................" } };
        return A[i % 5];
    }
    static const Art& tuftArt(int i) { static const Art A[5] = { { ".h...h.", "..h.h..", ".dh.hd.", "..ddd.." }, { "h..h.", ".h.h.", ".dhd.", "..d.." }, { "..h..h.", "h.h.h..", "dh.hdh.", ".ddddd." }, { "h.h", "dhd" }, { "...h..", "h.h..h", ".hd.h.", "..ddd." } }; return A[i % 5]; }
    static const Art& sandTuft(int i) { static const Art A[3] = { { "..m....", "m.m..m.", ".mm.md.", ".dmmd..", "..dd..." }, { "...m..", "m..m.m", "mm.mmd", ".dmmd.", "..dd.." }, { ".m...", ".m.m.", "dmmd.", ".dd.." } }; return A[i % 3]; }

    // a boulder. No two alike: one of the drawings, a row or a column shorter, with or without something growing at it
    void rock(int x, int y, u32 seed, bool green, bool wet) {
        const Art& a = boulderArt((int)(seed % 5)); int cutX = 5 + (int)(seed / 5 % 6), cutY = 5 + (int)(seed / 31 % 8); const bool split = seed % 5 == 2; if (split) cutX = cutY = 99; int h = (int)a.size() - (cutY < 9);
        for (int j = 0, r = 0; j < (int)a.size(); j++) { if (j == cutY) continue; int o = 0; for (int i = 0; a[j][i]; i++) { if (i == cutX && cutX < 9) continue; u32 c = a[j][i] == ' ' ? B1 : ink(a[j][i]); if (c == K && !split && i > 2 && a[j][i + 1] && a[j][i + 1] != '.' && a[j][i + 1] != '#' && a[j][i - 1] != '.' && j > 2 && j < 10 && i < 12) c = B1; if (c != CLEAR) O.set(x + o, y + 16 - h + r, c); o++; } r++; }
        if (green) stamp(O, { "..mm.mm...", ".mhhmhhmm.", "dmmmmmmdd.", ".dd.dd.d.." }, x + 2, y + 15 - h);
        else if (!wet && seed / 7 % 3 == 0) stamp(O, { ".###..", "#322#.", "#2211#", ".####." }, seed / 3 % 2 ? x + 12 : x - 3, y + 12);
    }

    // one stone of a wall, w x h from its middle: seven straight sides, light above, dark below, like those in the wall behind it
    void boulder(float cx, float cy, float w, float h, Rng& r) {
        float a[7], cut[7], t0 = r.in(0, .9f); for (int i = 0; i < 7; i++) { a[i] = t0 + i * .8976f + r.in(-.16f, .16f); cut[i] = r.in(.86f, 1); }
        for (int y = (int)(cy - h) - 1; y <= (int)(cy + h) + 1; y++) for (int x = (int)(cx - w) - 1; x <= (int)(cx + w) + 1; x++) {
            float m = 9, nx = 0, ny = 0; for (int i = 0; i < 7; i++) { float c = cosf(a[i]), s = sinf(a[i]), e = (cut[i] - ((x - cx) / w * c + (y - cy) / h * s)) / sqrtf(c * c / (w * w) + s * s / (h * h)); if (e < m) { m = e; nx = c; ny = s; } }
            if (m < 0) continue; float face = -(nx * .45f + ny * .9f); O.set(x, y, m < 1 ? K : face > .3f && m < 2.1f ? B3 : face < -.25f && m < 3.3f ? B1 : B2); }
    }

    // ---- leaves: a crown is a handful of round bunches, each with its light, its body and its shadow ----
    struct Lobe { int x, y, r; };
    // tone 2 in the light, 1 between, 0 in the shade
    void lobe(Img& I, int cx, int cy, int r, int tone, u32 lite, int pick) {
        // the edge is leaves too: points of one size all the way round, as many as fit
        const float leaves = r < 4 ? 0.f : floorf(r * 6.2832f / 5.2f); auto in = [&](int i, int j) { float d = sqrtf((float)(i * i + j * j)), u = (atan2f((float)j, (float)i) / 6.2832f + 1) * leaves + pick * .37f; u -= floorf(u); return d <= r + (leaves ? 1.15f - fabsf(u - .5f) * 3.6f : .3f); }; u32 body = G2, dark = G1;
        for (int j = -r - 1; j <= r + 1; j++) for (int i = -r - 1; i <= r + 1; i++) {
            if (!in(i, j)) { if ((in(i - 1, j) || in(i + 1, j) || in(i, j - 1) || in(i, j + 1)) && I.at(cx + i, cy + j) != CLEAR) I.set(cx + i, cy + j, tone == 2 ? G1 : I.at(cx + i, cy + j) == G1 ? K : G1); continue; }
            // the shadow is what a disc moved to the light leaves uncovered, its edge cut into leaves of one size
            int a = i + (r + 1) / 3, b = j + (r + 2) / 3; float ang = atan2f((float)b, (float)a) * r / 4.4f; float tooth = fabsf(ang - floorf(ang) - .5f) * 3.4f; bool shade = sqrtf((float)(a * a + b * b)) > r + (tone == 2 ? 1.2f : tone ? .2f : -r * .3f) - tooth; I.set(cx + i, cy + j, shade ? dark : body); }
        static const Art HI[4] = { { "..hhh...", ".hhhhhh.", "hhhhhhh.", "hhh.hh..", ".h...h.." }, { ".hhhh...", "hhhhhhh.", "hhhhh.h.", ".hh.h...", "..h....." }, { ".hhh.", "hhhhh", "hh.h.", ".h..." }, { ".hh.", "hhhh", "h.h." } };
        const Art& h = HI[tone == 2 ? (r >= 8 ? pick % 2 : r >= 6 ? 2 : 3) : r >= 6 ? 3 : 3]; if (r < 4) { I.set(cx - 1, cy - 2, tone ? lite : G2); I.set(cx, cy - 2, tone ? lite : G2); I.set(cx - 2, cy - 1, tone ? lite : G2); I.set(cx - 1, cy - 1, tone ? lite : G2); return; }
        int ox = cx - r + (r >= 8 ? 3 : 2), oy = cy - r + 2; for (size_t j = 0; j < h.size(); j++) for (int i = 0; h[j][i]; i++) if (h[j][i] == 'h') I.set(ox + i, oy + (int)j, tone ? lite : G2);
        // a leaf or two in the body
        if (r >= 6 && tone) { static const int L[3][2][2] = { { { 1, -1 }, { -5, 2 } }, { { 2, -3 }, { -2, 2 } }, { { -4, 1 }, { 1, 1 } } }; for (auto& p : L[pick % 3]) { I.set(cx + p[0], cy + p[1], G1); I.set(cx + p[0] + 1, cy + p[1] + 1, G1); I.set(cx + p[0] + 2, cy + p[1], G1); } }
    }
    // form: which arrangement of bunches; the seed moves and sizes them a little. kind 0 plain, 1 dark, 2 in bloom
    void crown(Img& I, int x, int y, int form, u32 seed, int kind, int grow = 0) {
        static const std::vector<Lobe> F[6] = {
            { { 9, 10, 7 }, { 23, 10, 7 }, { 16, 7, 8 }, { 6, 19, 7 }, { 26, 19, 7 }, { 16, 17, 9 }, { 10, 26, 6 }, { 22, 26, 6 } },
            { { 17, 8, 9 }, { 7, 14, 8 }, { 25, 15, 8 }, { 6, 24, 6 }, { 15, 20, 8 }, { 25, 25, 7 }, { 15, 28, 5 } },
            { { 16, 6, 7 }, { 9, 13, 7 }, { 23, 13, 7 }, { 5, 21, 6 }, { 27, 21, 6 }, { 16, 18, 8 }, { 10, 27, 6 }, { 22, 27, 6 } },
            { { 22, 11, 9 }, { 11, 11, 10 }, { 24, 22, 9 }, { 9, 23, 9 }, { 17, 27, 6 } },
            { { 9, 8, 7 }, { 21, 8, 8 }, { 27, 16, 6 }, { 5, 17, 7 }, { 15, 17, 8 }, { 24, 24, 7 }, { 9, 26, 6 }, { 17, 27, 5 } },
            { { 16, 10, 10 }, { 6, 18, 7 }, { 26, 18, 7 }, { 12, 23, 8 }, { 22, 25, 7 } } };
        Rng r(seed); Img t; t.make(64, 64); bool flip = r.n(2) != 0; u32 lite = kind == 2 ? (seed & 1 ? PINK : YEL) : G3; int k = 0;
        for (auto& l : F[form % 6]) {
            int lx = flip ? 32 - l.x : l.x, ly = l.y, lr = l.r + (grow ? 1 : 0); if (grow) { lx = 16 + (lx - 16) * 9 / 8; ly = 16 + (ly - 16) * 9 / 8; } lx += r.n(3) - 1; ly += r.n(3) - 1; lr += r.n(4) == 0;
            int lit = (16 - ly) * 2 + (16 - lx); int tone = lit > 2 ? 2 : lit > -26 ? 1 : 0; if (kind == 1) tone = tone == 2 ? 1 : tone == 1 && lit < -8 ? 0 : tone; lobe(t, 16 + lx, 16 + ly, lr, tone, lite, (int)(seed >> 4) + k++); }
        ix = x - 16; iy = y - 16; inked(I, t);
    }
    // puts a drawing on another with an even dark line round it
    int ix = 0, iy = 0;
    void inked(Img& I, const Img& t) { for (int p = 0; p < 2; p++) for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) { if (t.at(x, y) == CLEAR) continue; if (p) I.set(x + ix, y + iy, t.at(x, y)); else for (int k = 0; k < 4; k++) I.set(x + ix + (k == 0) - (k == 1), y + iy + (k == 2) - (k == 3), K); } }

    // ---- palms: a leaf is one clean curve, light along its back, with teeth of one size below ----
    void frond(int x, int y, float ang, float len, float droop, bool back) {
        Img t; t.make(64, 64); ix = x - 32; iy = y - 32; float dx = cosf(ang), dy = sinf(ang) * .8f; int dir = dx < 0 ? -1 : 1, n = std::max(1, (int)roundf(fabsf(dx) * len));
        for (int i = 0; i <= n; i++) { float k = i / (float)n; int X = 32 + dir * i, Y = (int)roundf(32 + dy * len * k + droop * len * k * k); int l = (int)roundf(5.2f * sinf(3.1416f * std::min(1.f, k * .8f + .14f))); if (i % 3 == 2) l -= 2; if (i == n) l = 0;
            for (int j = 0; j <= l; j++) t.set(X, Y + j, j == 0 ? (back ? G2 : G3) : j == 1 ? (back ? G1 : i % 3 == 2 ? G2 : G3) : j >= l - 1 ? G1 : back ? G1 : G2); }
        inked(O, t);
    }
    void palm(int x, int y, u32 seed) {
        Rng r(seed); int side = r.n(2) ? 1 : -1, lean = 2 + r.n(4), by = y + 29, ty = y + 9 + r.n(3), h = by - ty; auto tx = [&](int j) { float k = j / (float)h; return x + 15 - side * 2 + (int)roundf(side * lean * k * k); };
        for (int j = 0; j <= h; j++) { int w = j < 2 ? 5 : 4, X = tx(j) - (j < 2); O.set(X - 1, by - j, K); O.set(X + w, by - j, K); for (int i = 0; i < w; i++) O.set(X + i, by - j, j % 4 == 0 || i == w - 1 ? B1 : B2); }
        int cx = tx(h) + 1, cy = ty; float v = r.in(-.12f, .12f), l0 = (float)r.n(3);
        frond(cx, cy, -2.35f + v, 11, .3f, true); frond(cx, cy, -.8f + v, 11, .3f, true); frond(cx, cy + 1, 3.4f + v, 13 + l0 / 2, .55f, false); frond(cx, cy + 1, -.25f + v, 15 - l0 / 2, .55f, false); frond(cx, cy + 2, 2.55f + v, 11, .42f, false); frond(cx, cy + 2, .6f + v, 11, .42f, false);
        stamp(O, seed % 2 ? Art{ ".##.##.", "#32#32#", "#21#21#", ".##.##." } : Art{ "..##...", ".#32##.", ".#21#2#", "..####." }, cx - 3, cy);
        stamp(O, seed % 3 ? Art{ "...#.......#...", ".##h#..##.#h##.", "#hmm##hh##hmmd#", ".#dmm#mmm#mmd#.", "..#dmmmdmmmd#..", "...#########..." } : Art{ "..#....#....##.", ".#h#..#h#..#h#.", ".#mh##hm#.#hm#.", "..#dm#mm##mmd#.", "...#dmmdmmdd#..", "....########..." }, tx(0) - 6, by - 4);
    }
    void log(int x, int y, u32 seed) {
        static const Art A = {
            "..........................................##....",
            "...###...................................#22#...",
            "..#333###################################221####",
            ".#32223#3333333333mmmmmm33333333333mmmm3#221#33#",
            ".#23332#222222222mmmmmmmm222222222mmmmmm221#222#",
            "#3231232#22222222dmmdmmmd221112222dmdmmd222#222#",
            "#3231132#2211111222d2dmd22222222222d2dd22222211#",
            "#3231132#22222222222222d222222222222222111122221",
            "#3231232#222222222111111112222222222222222222211",
            "#3233332#111222222222222222221111111222222222111",
            ".#32222#1111111222222222222222222222222211111111",
            ".#23332#111111111111111222222222111111111111111#",
            "..#222#1111111111111111111111111111111111111111#",
            "...############################################." };
        (void)seed; stamp(O, A, x, y + 1); for (int j = 0; j < 3; j++) O.set(x + 47, y + 8 + j, K);
    }
    void trunk(int x, int y) {   // 24x15 with its foot at y+14
        static const Art A = { "......#1111111111#......", "......#1211112111#......", "......#2221122111#......", "......#3221222111#......", "......#3221221111#......", "......#3222221111#......", "......#3221221111#......", ".....#32221221111#......", ".....#32211222111#......", "....#3322122211111#.....", "...#33221#222#11111#....", "..#33221#d#22#d#1111#...", ".#3222##dd#22#dd##111#..", "#322##dddd#221#ddd#111#.", "####ddddddd###ddddd####." };
        stamp(O, A, x, y);
    }
    // a bush you can cut, all inside its 16x16, and what is left of it
    void bush(int x, int y, u32 seed) {
        static const std::vector<Lobe> F[3] = { { { 8, 5, 4 }, { 4, 9, 3 }, { 11, 9, 3 }, { 8, 11, 3 } }, { { 5, 6, 4 }, { 10, 6, 4 }, { 7, 10, 4 }, { 12, 11, 2 } }, { { 10, 6, 4 }, { 4, 8, 3 }, { 9, 11, 3 }, { 5, 11, 3 } } };
        Img t; t.make(18, 18); for (auto& l : F[seed % 3]) lobe(t, l.x, l.y + 1, l.r, l.y < 9 ? 2 : 1, G3, 2); for (int j = 0; j < 18; j++) for (int i = 0; i < 18; i++) if (i < 1 || j < 1 || i > 14 || j > 14) t.set(i, j, CLEAR);
        ix = x; iy = y; inked(B, t); if (seed / 3 % 3 == 0) { static const int P[3][2] = { { 5, 8 }, { 10, 6 }, { 9, 11 } }; for (auto& p : P) { B.set(x + p[0], y + p[1], RED); B.set(x + p[0] + 1, y + p[1], RED); B.set(x + p[0], y + p[1] + 1, RED); B.set(x + p[0] + 1, y + p[1] + 1, RED); } }
        stamp(C, { "..h.....h...", "..1h..h.1...", "..1d.h.d1.h.", ".d1d.1.d1d..", "..dd.1.ddd..", "....ddd....." }, x + 2, y + 7);
    }
