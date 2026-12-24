// (part of struct Painter, tools\beauty.h) leaves, palms, trunks and bushes
    // a bunch of leaves: a small ragged dome, light from the upper left. tone 0 in the shade, 1 between, 2 in the light
    template <class In> void clump(Img& I, float x, float y, float w, float h, int tone, Rng& r, In in) {
        float p = r.f() * 6, q = 4 + (float)r.n(3); u32 a = tone ? G3 : G2, b = tone ? G2 : G1, c = tone ? G1 : K;
        auto rad = [&](float i, float j) { float u = i / w, v = j / h, t = atan2f(v, u); return sqrtf(u * u + v * v) / (1 + .13f * sinf(t * q + p)); };
        for (int j = (int)-h - 1; j <= (int)h + 2; j++) for (int i = (int)-w - 2; i <= (int)w + 2; i++) {
            int px = (int)x + i, py = (int)y + j; if (!in(px, py)) continue; float d = rad((float)i, (float)j); if (d >= 1) { if (j > 0 && (rad((float)i, j - 1.f) < 1 || rad(i - 1.f, j - 1.f) < 1)) I.set(px, py, K); continue; }
            float hx = i / w + .3f, hy = j / h + .5f, l = sqrtf(hx * hx + hy * hy) + (hs(px, py, 64) % 5) * .035f; u32 k = l < (tone == 2 ? .62f : tone ? .36f : .42f) ? a : l < (tone == 2 ? 1.12f : tone ? 1.0f : .85f) ? b : c;
            if (k == b && rad(i + 1.f, j + 1.f) >= 1) k = c; I.set(px, py, k); }
    }
    // the crown of a tree; kind 0 round, 1 light and bushy, 2 dark with big leaves and creepers, 3 flowering. leaf: how big its bunches are
    void crown(Img& I, float cx, float cy, float rx, float ry, u32 seed, int kind, float leaf = 1) {
        Rng r(seed); float a = r.f() * 6, b = r.f() * 6, lean = r.in(-.3f, .15f), big = leaf * (kind == 2 ? 1.55f : kind == 1 ? .8f : kind == 3 ? .95f : 1.12f);
        auto in = [&](int x, int y) { float dx = (x + .5f - cx) / rx, dy = (y + .5f - cy) / ry, t = atan2f(dy, dx); return powf(fabsf(dx), 2.3f) + powf(fabsf(dy), 2.3f) < 1 + .1f * sinf(t * 3 + b) + .13f * sinf(t * 5 + a) + .12f * sinf(t * 9 + b); };
        int x0 = (int)(cx - rx * 1.25f), x1 = (int)(cx + rx * 1.25f), y0 = (int)(cy - ry * 1.25f), y1 = (int)(cy + ry * 1.25f);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (in(x, y)) I.set(x, y, K);
        int row = 0; for (float y = cy - ry * .8f; y < cy + ry * 1.05f; y += 5.3f * big, row++) for (float x = cx - rx + (row & 1 ? 4.2f : 0) * big; x < cx + rx + 2; x += r.in(7.2f, 9.4f) * big) {
            float px = x + r.in(-1, 1), py = y + r.in(-1.4f, 1.4f), u = (px - cx) / rx, v = (py - cy) / ry, lit = -v * .95f - u * (.4f - lean) + r.in(-.18f, .18f) + (kind == 1 ? .3f : kind == 2 ? -.42f : 0);
            clump(I, px, py, r.in(4.4f, 5.6f) * big, r.in(3.7f, 4.7f) * big, lit > .3f ? 2 : lit > -.42f ? 1 : 0, r, in); }
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (in(x, y) && (!in(x - 1, y) || !in(x + 1, y) || !in(x, y - 1) || !in(x, y + 1))) I.set(x, y, K);
        if (kind == 3) for (int i = 0; i < 8; i++) { int x = (int)(cx + r.in(-.7f, .7f) * rx), y = (int)(cy + r.in(-.65f, .5f) * ry); flower(I, x, y, seed & 1 ? PINK : YEL, FOAMC); }
        if (kind == 2) for (int i = 0; i < 2; i++) { int x = (int)(cx + (i ? 1 : -1) * r.in(.25f, .75f) * rx), y = (int)(cy + ry * r.in(-.05f, .25f)), n = 6 + r.n(7); for (int j = 0; j < n; j++) { int xx = x + (int)roundf(sinf(j * .7f + i)); if (in(xx, y + j)) { I.set(xx, y + j, j % 3 == 2 ? G3 : G2); I.set(xx + 1, y + j, K); } } }
    }
    // puts a drawing on another with a dark line round it
    void inked(Img& I, const Img& t) { int w = t.w, h = t.h; for (int p = 0; p < 2; p++) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (t.at(x, y) == CLEAR) continue; if (p) I.set(x + ix, y + iy, t.at(x, y)); else for (int k = 0; k < 4; k++) I.set(x + ix + (k == 0) - (k == 1), y + iy + (k == 2) - (k == 3), K); } }
    int ix = 0, iy = 0;
    // a palm leaf from x,y: a bright rib with fingers hanging off it
    void frond(Img& I, float x, float y, float ang, float len, float droop, Rng& r, bool back) {
        Img t; t.make(56, 56); ix = (int)x - 28; iy = (int)y - 28; float dx = cosf(ang), dy = sinf(ang) * .8f; int n = (int)(len * 1.5f), side = r.n(2); u32 rib = back ? G2 : G3, leaf = back ? G1 : G2, tip = G1; int lastx = 999;
        for (int i = 0; i <= n; i++) { float k = i / (float)n, px = 28 + dx * len * k, py = 28 + dy * len * k + droop * len * k * k; int X = (int)roundf(px), Y = (int)roundf(py); float l = 5.4f * sinf(3.1416f * std::min(1.f, k * .8f + .16f));
            if (X != lastx && (X + side) % 3) { for (int j = 1; j <= (int)roundf(l); j++) t.set(X + (j > 3 ? (dx < 0 ? 1 : -1) : 0), Y + j, j + 1 >= (int)roundf(l) ? tip : leaf); if (l > 2.5f) t.set(X, Y - 1, leaf); } lastx = X; }
        for (int i = 0; i <= n; i++) { float k = i / (float)n; t.set((int)roundf(28 + dx * len * k), (int)roundf(28 + dy * len * k + droop * len * k * k), rib); }
        inked(I, t);
    }
    void palm(int x, int y, u32 seed) {
        Rng r(seed); bool two = r.n(3) != 0; float bx = x + 16.f, by = y + 30.f, s0 = r.n(2) ? 1.f : -1.f;
        for (int t = two ? 1 : 0; t >= 0; t--) {
            float side = t ? -s0 : s0, fx = bx + (two ? side * 2.5f : 0), tx = bx + side * (t ? r.in(6, 8) : two ? r.in(2, 4) : r.in(0, 2)), ty = y + (t ? r.in(12, 15) : r.in(5, 8));
            int n = (int)(by - ty); for (int j = 0; j <= n; j++) { float k = j / (float)n, xx = fx + (tx - fx) * k * k; int w = j < 3 ? 5 : t ? 3 : 4; for (int i = -1; i <= w; i++) O.set((int)xx - 2 + i, (int)by - j, i < 0 || i == w ? K : j % 4 == 0 ? B1 : i == 0 && j % 4 != 1 ? B3 : i == w - 1 ? B1 : B2); }
            float s = t ? .72f : 1.f; static const float A[7] = { -2.05f, -1.05f, 3.35f, -.2f, 2.65f, .5f, 1.6f }; int skip = r.n(5); for (int i = 0; i < 7; i++) { if (i == 6 && skip < 3) continue; frond(O, tx, ty, A[i] + r.in(-.25f, .25f), r.in(12.5f, 16.5f) * s * (i == 6 ? .5f : i < 2 ? .75f : 1), i < 2 ? .35f : i < 4 ? .5f : .28f, r, i < 2); }
            for (int i = 0; i < 2 + (int)(seed % 2); i++) { int cx = (int)tx - 3 + i * 3, cy = (int)ty + 2 + (i & 1); for (int j = -1; j < 3; j++) for (int m = -1; m < 3; m++) if ((j != -1 && j != 2) || (m != -1 && m != 2)) O.set(cx + m, cy + j, j < 0 || m < 0 || j > 1 || m > 1 ? K : !j && !m ? B3 : B2); } }
        Img g; g.make(48, 24); ix = x - 8; iy = y + 14; for (int i = 0; i < 9; i++) { float o = (i - 4) * 3.f + r.in(-1, 1); blade(g, 24 + o * .7f, 17 - fabsf(o) * .12f, o * .6f, r.in(4, 8) - fabsf(o) * .15f, 2, i % 3 == 1 ? G3 : G2, G1); } inked(O, g);
        if (r.n(2)) rock(O, bx + s0 * 10, by - 1, 4.5f, 3.6f, seed + 5, 0);
    }
    void log(int x, int y, u32 seed) {
        Rng r(seed); for (int i = 1; i < 47; i++) { float w = 6.2f + (vn(i * .16f, 0, seed & 255) - .5f) * 2.6f; int c = y + 8 + (int)roundf((vn(i * .07f, 9, seed & 255) - .5f) * 2);
            for (int j = (int)-w; j <= (int)w; j++) { float v = j / w; bool rim = j == (int)-w || j == (int)w || i == 46; float g = vn(i * .22f, j * .9f, 21); O.set(x + i, c + j, rim ? K : v < -.55f ? (g > .45f ? B3 : B2) : v < .25f ? (g > .68f ? K : g > .5f ? B1 : B2) : v < .7f ? (g > .6f ? K : B1) : K); } }
        for (int j = -7; j <= 7; j++) for (int i = -5; i <= 5; i++) { float d = sqrtf(i * i / 20.f + j * j / 44.f), q = d + (vn(i * .5f, j * .5f, 4) - .5f) * .15f; if (d <= 1.04f) O.set(x + 5 + i, y + 8 + j, d > .88f ? K : d > .72f ? B1 : fmodf(q * 3.3f, 1.f) < .35f ? B1 : B3); }   // the sawn end
        for (int i = 13; i < 44; i++) { if (vn(i * .19f, 3, seed & 511) < .46f) continue; int n = 2 + (int)(hs(i, seed, 2) % 4); for (int j = 0; j < n; j++) O.set(x + i, y + 1 + j, j == 0 ? G3 : j == n - 1 ? K : j == n - 2 ? G1 : G2); }
        for (int j = 0; j < 6; j++) for (int i = 0; i < 5; i++) O.set(x + 36 + i + j / 2, y + 2 - j, i == 0 || i == 4 || j == 5 ? K : i < 3 ? B2 : B1);   // the stub of a branch
    }
    void trunk(int x, int y, u32 seed) {   // from y to y+19, spreading into roots
        Img t; t.make(48, 24); ix = x - 24; iy = y; float p = (float)(seed % 7); for (int j = 0; j < 20; j++) { float k = j / 19.f, hw = 5.5f + 7.5f * k * k * k; for (int i = -15; i <= 15; i++) { float u = (i + (vn(j * .4f, 0, seed & 255) - .5f) * 2) / hw; if (fabsf(u) > 1) continue; float g = sinf(u * 10 + p + sinf(j * .35f + p) * .6f); if (k > .92f && g < -.3f) continue; t.set(24 + i, j, j < 4 ? K : g < -.8f && (hs(24 + i, j / 4, 65) % 3 || k > .7f) && hs(j / 5, (int)(u * 3 + 9), 66) % 2 ? K : g > .8f && u < .1f && j > 8 ? B3 : g > -.2f && u < .45f ? B2 : B1); } }
        inked(O, t); Rng r(seed); for (int i = 0; i < 6; i++) tuft(O, x - 15 + i * 6 + r.n(3), y + 20 + r.n(2), r, G2, G3);
    }
    // a bush you can cut, all inside its 16x16, and what is left of it
    void bush(int x, int y, u32 seed) {
        Rng r(seed); Img t; t.make(32, 32); crown(t, 16, 16.3f, r.in(6.7f, 7.3f), r.in(6.2f, 6.8f), seed, 1, .82f); if (seed % 3 == 0) for (int i = 0; i < 4; i++) { int a = 11 + r.n(9), b = 12 + r.n(7); t.set(a, b, RED); t.set(a + 1, b, RED); t.set(a, b + 1, RED); t.set(a + 1, b + 1, K); }
        B.blit(t, 8, 8, 16, 16, x, y); for (int i = 0; i < 6; i++) { int px = x + 4 + r.n(8), py = y + 7 + r.n(5); C.set(px, py, B1); C.set(px, py - 1, i & 1 ? G1 : B2); } for (int i = 0; i < 5; i++) C.set(x + 2 + r.n(12), y + 4 + r.n(9), i & 1 ? G1 : G3);
    }
