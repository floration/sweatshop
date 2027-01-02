#pragma once
// A title logo built like the iron of the HUD (forge.h), only as pictures for now ("forged" in obj\autotest).
// Every stroke of a letter is a slab with slanted ends, riveted to the next one. The letters are bolted to a girder with a tube of
// blood in it, and the girder walks on the legs of the first health bar. It is old: slabs hang, are broken off or missing their
// rivets, legs are stumps, nails stick out.
typedef ForgeT<560, 170> BigForge;   // 1.9 MB: made when it is first needed, so that it is neither in the exe nor in the memory of a server
struct FSeg { float a, b, c, d; };
static const std::vector<FSeg>& forgedLetter(char ch) {
    static const std::vector<FSeg> G = { { .15f, .27f, .15f, .92f }, { .15f, .27f, .38f, .08f }, { .38f, .08f, .85f, .08f }, { .15f, .92f, .85f, .92f }, { .85f, .92f, .85f, .52f }, { .85f, .52f, .5f, .52f } };
    static const std::vector<FSeg> R = { { .15f, .08f, .15f, .92f }, { .15f, .08f, .68f, .08f }, { .68f, .08f, .84f, .22f }, { .84f, .22f, .84f, .42f }, { .15f, .5f, .8f, .5f }, { .45f, .5f, .88f, .94f } };
    static const std::vector<FSeg> A = { { .1f, .94f, .4f, .08f }, { .9f, .94f, .6f, .08f }, { .34f, .07f, .66f, .07f }, { .24f, .6f, .76f, .6f } };
    static const std::vector<FSeg> V = { { .1f, .06f, .5f, .94f }, { .9f, .06f, .5f, .94f } };
    static const std::vector<FSeg> E = { { .15f, .08f, .15f, .92f }, { .15f, .08f, .85f, .08f }, { .15f, .5f, .68f, .5f }, { .15f, .92f, .85f, .92f } };
    static const std::vector<FSeg> C = { { .15f, .27f, .15f, .92f }, { .15f, .27f, .38f, .08f }, { .38f, .08f, .85f, .08f }, { .15f, .92f, .85f, .92f }, { .85f, .08f, .85f, .3f }, { .85f, .92f, .85f, .7f } };
    static const std::vector<FSeg> Wl = { { .06f, .06f, .27f, .94f }, { .27f, .94f, .5f, .3f }, { .5f, .3f, .73f, .94f }, { .73f, .94f, .94f, .06f } };
    static const std::vector<FSeg> L = { { .15f, .08f, .15f, .92f }, { .15f, .92f, .85f, .92f }, { .85f, .92f, .85f, .7f } };
    switch (ch) { case 'g': return G; case 'r': return R; case 'a': return A; case 'v': return V; case 'e': return E; case 'c': return C; case 'w': return Wl; default: return L; }
}
static void forgeWord(BigForge& f, const char* word, u32 seed) {
    f.begin(BigForge::FW, BigForge::FH);
    auto R = [&](int i, int k) { return (hash2(i * 131 + (int)seed, k * 17 + 5) & 1023) / 1023.f; };
    auto origin = [&](float x, float y, float a) { f.ox = x; f.oy = y; f.c = cosf(a); f.s = sinf(a); };
    const float CW = 34, CH = 70, BASE = 101, GY = 111, HW = 5;
    // the girder, the blood in it, the clamps
    for (int i = 0; i < 11; i++) { float gx = 27 + i * 46.f; f.plate({ { gx, GY - 8 + R(i, 1) * 1.6f }, { gx + 47, GY - 8 + R(i, 2) * 1.6f }, { gx + 47, GY + 8 - R(i, 3) * 1.6f }, { gx, GY + 8 - R(i, 4) * 1.6f } }, 2, 1.6f, i % 4 == 2 || i == 7 ? MT_RUST : MT_IRON, .3f); }
    f.cone(40, GY, 4.6f, 521, GY, 4.2f, 3.4f, MT_VOID); f.cone(42, GY, 3.3f, 519, GY, 2.9f, 5, MT_DEAD);
    { const float e = 42 + 477 * .57f; f.cone(42, GY, 3.4f, e, GY, 3.2f, 5.5f, MT_LIFE); for (int i = 0; i < 3; i++) { float y = GY - 2 + i * 2; f.cone(e - 3, y, 1.5f, e + 3 + R(i, 50) * 9, y, .4f, 6.6f, MT_LIFE); } }
    for (int i = 0; i < 13; i++) { float x = 46 + i * 38.5f + R(i, 6) * 4; int m = R(i, 7) < .3f ? MT_RUST : MT_IRON; f.plate({ { x - 3.2f, GY - 9.5f }, { x + 3.2f, GY - 9.5f }, { x + 3.2f, GY + 9.5f }, { x - 3.2f, GY + 9.5f } }, 8, 1.2f, m); for (int s = -1; s <= 1; s += 2) f.dome(x, GY + s * 6.6f, 1.7f, 1.7f, 9.6f, 1.6f, R(i, 8 + s) < .15f ? MT_VOID : MT_IRON); }
    // its legs
    for (int i = 0; i < 14; i++) {
        const float x = 44 + i * 35.5f + R(i, 60) * 6, on = R(i, 61) > .27f ? 1.f : .34f + R(i, 62) * .2f, w = (R(i, 63) - .5f) * 5, ay = GY + 7, bx = x + 1 + w * .4f, by = ay + 12 * on, ex = bx + 12 * on + w, ey = by + 23 * on;
        f.cone(x, ay, 3.2f, bx, by, 2.4f, 1, MT_IRON); if (on == 1) { f.dome(bx, by, 3.1f, 3.1f, 2, 2.8f, MT_IRON); f.hook(bx, by, ex + 1, by + 7, ex, ey, 2.6f, .2f, 1, R(i, 64) < .3f ? MT_RUST : MT_IRON, true, 6); } else f.hook(bx, by, bx + 1, by + 6, bx + 6, by + 3, 1.5f, .4f, 1, MT_RUST, false, 4);
    }
    // head and tail
    f.plate({ { 8, GY }, { 12, GY - 9 }, { 20, GY - 12.5f }, { 28, GY - 9 }, { 30, GY + 9 }, { 20, GY + 12.5f }, { 12, GY + 9 } }, 12, 2.2f, MT_IRON); f.dome(19, GY, 5.6f, 6, 13.8f, .2f, MT_VOID); f.dome(19.4f, GY, 4.1f, 4.5f, 14, 1.8f, MT_LIFE);
    for (int s = -1; s <= 1; s += 2) { f.hook(13, GY + s * 6, 1, GY + s * 17, 5, GY + s * 3, 3, .3f, 10, MT_IRON, true); f.hook(17, GY + s * 9, 8, GY + s * 33, 1, GY + s * 22, 1.5f, .3f, 6, MT_IRON); f.hook(526, GY + s * 4, 543, GY + s * 5, 556, GY + s * 19, 2.6f, .3f, 4, MT_IRON, true); }
    f.cone(524, GY, 4.2f, 554, GY + 1, .2f, 3, MT_IRON, true);
    // the letters
    auto slab = [&](float x0, float y0, float x1, float y1, float hw, float z, int m) {
        if (y1 < y0 - .01f || (fabsf(y1 - y0) < .01f && x1 < x0)) { std::swap(x0, x1); std::swap(y0, y1); }
        float dx = x1 - x0, dy = y1 - y0, l = tmax(.01f, sqrtf(dx * dx + dy * dy)); dx /= l; dy /= l; const float nx = -dy, ny = dx, cut = hw * .75f, e = hw * .5f; x0 -= dx * e; y0 -= dy * e; x1 += dx * e; y1 += dy * e;
        f.plate({ { x0 + nx * hw + dx * cut, y0 + ny * hw + dy * cut }, { x1 + nx * hw + dx * cut, y1 + ny * hw + dy * cut }, { x1 - nx * hw - dx * cut, y1 - ny * hw - dy * cut }, { x0 - nx * hw - dx * cut, y0 - ny * hw - dy * cut } }, z, 1.9f, m, .45f);
    };
    float x = 31; const int n = (int)strlen(word);
    for (int i = 0; i < n; i++) {
        const std::vector<FSeg>& S = forgedLetter(word[i]); const float w = CW * (word[i] == 'w' ? 1.4f : 1); const bool loose = i == 8; float a = (R(i, 1) - .5f) * .07f, drop = R(i, 2) * 2; if (loose) { a = -.12f; drop = 5; }
        origin(x + w / 2, BASE + drop, a);
        for (int k = 0; k < (int)S.size(); k++) {
            float x0 = S[k].a * w - w / 2 + (R(i, 10 + k) - .5f) * 1.6f, y0 = (S[k].b - 1) * CH + (R(i, 20 + k) - .5f) * 1.6f, x1 = S[k].c * w - w / 2 + (R(i, 30 + k) - .5f) * 1.6f, y1 = (S[k].d - 1) * CH + (R(i, 40 + k) - .5f) * 1.6f;
            int m = R(i, 50 + k) < .24f ? MT_RUST : MT_IRON; const float z = 10 + k * 1.2f + (i & 1) * .3f;
            if (i == 4 && k == 3) { x1 = x0 + (x1 - x0) * .55f; m = MT_RUST; }      // the E has lost half of its foot
            if (i == 7 && k == 3) { y1 += CH * .2f; x1 -= 2; m = MT_RUST; }         // the bar of the second A hangs by one rivet
            if (i == 11 && k == 5) { x1 = x0 + (x1 - x0) * .6f; y1 = y0 + (y1 - y0) * .6f; }   // the last R stands on a stump
            if (i == 1 && k == 3) m = MT_RUST;
            slab(x0, y0, x1, y1, HW, z, m);
            const float dx = x1 - x0, dy = y1 - y0, l = tmax(1.f, sqrtf(dx * dx + dy * dy));
            for (int e = 0; e < 2; e++) { const float px = e ? x1 - dx / l * 1.5f : x0 + dx / l * 1.5f, py = e ? y1 - dy / l * 1.5f : y0 + dy / l * 1.5f, r = R(i, 60 + k * 2 + e); if ((i == 7 && k == 3 && e) || (i == 4 && k == 3 && e) || (i == 11 && k == 5 && e)) continue; f.dome(px, py, 1.9f, 1.9f, z + 2.3f, 1.8f, r < .13f ? MT_VOID : r < .3f ? MT_BRASS : MT_IRON); if (r > .86f) f.cone(px, py, 1.1f, px + (R(i, 80 + k) - .3f) * 9, py - 8 - R(i, 81 + k) * 4, .2f, z + 3, MT_RUST); }
            if (l > 34 && R(i, 90 + k) < .4f) { const float mx = x0 + dx * (.35f + R(i, 91 + k) * .3f), my = y0 + dy * (.35f + R(i, 91 + k) * .3f), ox = -dy / l, oy = dx / l; f.cone(mx + ox * 4, my + oy * 4, .6f, mx + ox * 1 + dx / l * 2, my + oy * 1 + dy / l * 2, .6f, z + 2.4f, MT_VOID); f.cone(mx + ox * 1 + dx / l * 2, my + oy * 1 + dy / l * 2, .6f, mx - ox * 2 - dx / l, my - oy * 2 - dy / l, .5f, z + 2.4f, MT_VOID); }
            // a spike on everything that stands up to the top, a jagged end on what broke
            if (fabsf(dx) < l * .5f && tmin(S[k].b, S[k].d) < .12f && R(i, 100 + k) < .62f) { const float tx = S[k].b < S[k].d ? x0 : x1, ty = tmin(y0, y1); f.cone(tx, ty - HW + 1, HW * .78f, tx + (R(i, 101 + k) - .5f) * 7, ty - HW - 9 - R(i, 102 + k) * 12, .2f, z - 1, R(i, 103 + k) < .3f ? MT_RUST : MT_IRON, true); }
            if ((i == 4 && k == 3) || (i == 11 && k == 5)) for (int q = -1; q <= 1; q++) f.cone(x1 + q * 2.f * -dy / l, y1 + q * 2.f * dx / l, 1.6f, x1 + dx / l * (5 + q * 2.f) + q * 2.5f * -dy / l, y1 + dy / l * (5 + q * 2.f) + q * 2.5f * dx / l, .2f, z - .5f, MT_RUST, true);
            // bolted to the girder where it stands on it
            if (!loose && tmax(S[k].b, S[k].d) > .9f && fabsf(dx) < l * .6f) { const float bx = S[k].b > S[k].d ? x0 : x1; f.plate({ { bx - 6.5f, -3 }, { bx + 6.5f, -3 }, { bx + 7.5f, 6 }, { bx - 7.5f, 6 } }, 9, 1.4f, R(i, 110 + k) < .5f ? MT_RUST : MT_IRON); f.dome(bx - 4, 2.5f, 1.6f, 1.6f, 10.6f, 1.5f, MT_IRON); f.dome(bx + 4, 2.5f, 1.6f, 1.6f, 10.6f, 1.5f, R(i, 111 + k) < .2f ? MT_VOID : MT_IRON); }
        }
        x += w + 6;
    }
    origin(0, 0, 0);
}
static void forgedLogo(Stamp& out, const char* word) { static BigForge* f = new BigForge; forgeWord(*f, word, 7); f->shade(out, 0, 41, -.35f); }
static void forgedTests() {
    LOG("---- the forged logo ----"); static Stamp s; forgedLogo(s, "gravecrawler"); static u32 both[W * 2 * 200];
    for (u32& c : FB) c = METAL[0][0]; s.draw(40, 14); for (int y = 0; y < 200; y++) memcpy(&both[y * W * 2], &FB[y * W], W * 4);
    makeDirt(); drawSkyC(300, -140, 0, 0, true); s.draw(40, 14); for (int y = 0; y < 200; y++) memcpy(&both[y * W * 2 + W], &FB[y * W], W * 4);
    writePNG("test_results/forged_logo.png", 0, 0, W * 2, 200, 2, both, W * 2);
    writePNG("test_results/forged_close0.png", 40, 14, 280, 170, 4, both, W * 2); writePNG("test_results/forged_close1.png", 320, 14, 280, 170, 4, both, W * 2);
    g_tunAt = -9; drawTunnel(9, 0, 0); s.draw(40, 2); g_curX = 500; g_curY = 300; button(190, "Play game"); button(214, "Options"); button(238, "Quit"); paintRest(0); writePNG("test_results/forged_title.png", 0, 0, W, H, 2);
}
