#pragma once
// Three more skies: the inside of a cathedral, the inside of a gut, and a drowned city seen from under the water. Part of sky.h.
// Each is a picture for the back (g_back3) and three strips in front of it that slide past at their own speeds: the far one hazy,
// the middle one darker, the near one all but black. Whatever moves is drawn on top, every frame (sky3).
//   Cathedral     gothic, but somebody wired it: three lancet windows whose panes are rows of signs, a sigil in the middle one, a ring
//                 of signs over the apse, shafts of light, columns with seams of light, banners, piers with cables and niches,
//                 censers on chains and an iron fence in front
//   Gut           a tunnel of folds that squeeze, slowly, one wave after the other; villi, cords of tissue, strands of slime
//   Drowned city  the surface is far above, with the sun in it; prefab blocks, some of them sunk to one side, lamp posts, cables,
//                 kelp and the concrete fence with the rhombs
enum { S3_CATH, S3_GUT, S3_CITY };
static u8 g_back3[3][SBH][SBW], g_gutBase[SBH][SBW], g_gutPh[SBH][SBW], g_gutDp[SBH][SBW]; static Strip g_lay3[3][3]; static bool g_made3[3]; static int g_white3[3];
static const int L3X[3] = { 352, 372, 300 }, L3Y[3] = { 150, 190, 66 };   // where the light comes from, in the back picture
static const int H3[3] = { 420, 440, 490 };   // how high the strips are, far to near

static void dot3(Strip& s, int x, int y, float v, float soft = 0) { if (y >= 0 && y < s.h) s.set(x, y, skyDither(v, x, y, soft)); }
// A box that leans: cx, by is the middle of its foot, a is in degrees. f(u, t, x, y) says what is u across from its middle and t above its foot: a tone, or less than 0 for nothing
template <class F> static void lean3(Strip& s, int cx, int by, int w, int h, float a, F f) {
    const float c = cosf(a * PI / 180), sn = sinf(a * PI / 180); const int R = h + w / 2 + 8;
    for (int y = by - R; y <= by + 70; y++) for (int x = cx - R; x <= cx + R; x++) { const float dx = x - cx + .5f, dy = by - y - .5f, u = dx * c - dy * sn, t = dx * sn + dy * c; if (fabsf(u) > w * .5f || t < -70 || t > h) continue; const float v = f(u, t, x, y); if (v >= 0) dot3(s, x, y, v, .5f); }
}
// inside a pointed window: how far from its edge; below 0 outside
static float lancet3(float dx, float y, float hw, float top, float bot) { if (y > bot) return -1; const float a = fabsf(dx) / hw; if (a >= 1) return -1; const float yt = top + powf(a, 1.7f) * hw * 2.2f; if (y < yt) return -1; return tmin(tmin((1 - a) * hw, y - yt), bot - y); }

static void makeCath() {
    const int CX = L3X[0]; const float SPR = 215; static const int PIER[6] = { -310, -195, -80, 80, 195, 310 };
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {
        const float dx = x - (float)CX, fy = (float)y; float v = .9f + (fbm(x / 30.f, y / 14.f, 401) - .5f) * 1.2f, glow = 0, in = -1; int which = 0;
        // the three windows of the apse, and their light on the wall around them
        for (int k = -1; k <= 1; k++) { const float wx = dx - k * 46, hw = k ? 13.f : 18.f, top = k ? 124.f : 88.f, e = lancet3(wx, fy, hw, top, 300); if (e >= 0) { in = e; which = k; } const float ddy = fy < top ? top - fy : fy > 300 ? fy - 300 : 0, ddx = tmax(0.f, fabsf(wx) - hw); glow = tmax(glow, expf(-sqrtf(ddx * ddx + ddy * ddy) / 46)); }
        v += 2.6f * glow;
        // the vault: pointed arches from pier to pier, and stone above them
        if (fy < SPR) for (int i = 0; i < 5; i++) { const float a = (float)(CX + PIER[i]), b = (float)(CX + PIER[i + 1]); if (x < a || x > b) continue; const float span = b - a, da = sqrtf((x - a) * (x - a) + (fy - SPR) * (fy - SPR)), db = sqrtf((x - b) * (x - b) + (fy - SPR) * (fy - SPR)), e = tmax(da, db) - span;
            if (e > 0) v = 1.1f + (fbm(x / 9.f, y / 5.f, 402) - .5f) * 1.3f + (e < 3 ? 2.2f : e < 6 ? -.6f : 0) + glow * 1.2f; }
        if (fy < SPR && (x < CX + PIER[0] || x > CX + PIER[5])) v = 1.1f + (fbm(x / 9.f, y / 5.f, 402) - .5f) * 1.3f;
        // the ring of signs over the apse
        { const float ry = fy - SPR, r = sqrtf(dx * dx + ry * ry); if (ry < -20 && fabsf(r - 178) < 4 && in < 0) { const int cell = (int)floorf(atan2f(ry, dx) * 60); const u32 h = hash2(cell, 77); if ((h & 3) && fabsf(r - 178) < 1.5f + (h >> 2 & 3)) v = tmax(v, 4.6f + (h >> 5 & 1)); } }
        // piers
        for (int i = 0; i < 6; i++) { const float px = x - (float)(CX + PIER[i]); if (fabsf(px) < 10 && fy > SPR - 8) { const float side = (PIER[i] < 0 ? px : -px) / 10; v = 2.3f + side * 1.4f + glow * 1.5f - (y % 17 == 0 ? .8f : 0) + (fbm(x / 4.f, y / 9.f, 403) - .5f); if (fy < SPR + 2) v += 1; } }
        // shafts of light from the windows, slanting down to the right
        if (fy > 150 && in < 0) { const float s = dx - (fy - 190) * .55f; if (fabsf(s) < 66) { const float band = vnoise(s / 7 + 50, 3.1f, 404); v += (band > .45f ? 1.25f : .5f) * sat((fy - 150) / 60) * sat(1 - (fy - 190) / 230); } }
        // a small dim window in every bay of the aisles
        for (int i = 0; i < 5; i++) if (i != 2) { const float wx = dx - (PIER[i] + PIER[i + 1]) * .5f, e = lancet3(wx, fy, 9, 236, 330); if (e >= 0) { const u32 h = hash2((int)floorf(wx / 4 + 20) + i * 17, y / 6); v = e < 1.3f ? 1.4f : 3.3f + (h & 3) * .45f; if (fabsf(wx) < 1 || y % 24 == 0) v = 1.8f; } }
        // the floor: steps, and the light that lies on them
        if (fy > 352) { const float d = fy - 352; v = 1.3f + 3.4f * expf(-fabsf(dx - d * .55f - 60) / (40 + d)) * (((int)(d / (2 + d * .06f)) & 1) ? 1 : .55f) + (fbm(x / 20.f, y / 3.f, 405) - .5f); }
        // the glass: leading, and panes like rows of writing; in the middle window a sigil, a triangle in a ring with an eye
        if (in >= 0) { const float wx = dx - which * 46; const int cu = (int)floorf(wx / 5 + 40), cv = y / 7; const u32 h = hash2(cu + which * 31, cv); v = 6.6f + ((int)(h & 7) - 3) * .25f;
            if (in < 1.6f) v = 2; else if (fabsf(wx) < 1 || y % 28 == 0) v = 2.4f; else if ((h >> 4 & 7) < 3 && fmodf(wx + 100, 5) > 1 && y % 7 > 1) v = 4.2f + (h >> 8 & 1);
            if (!which) { const float sy = fy - 132, r = sqrtf(wx * wx + sy * sy); if (r < 15) { v = r > 12.5f ? 9.f : 7.6f; const float ty = sy + 2; if ((fabsf(fabsf(wx) * 1.667f - ty - 9) < 1.3f && ty < 6) || (fabsf(ty - 6) < 1 && fabsf(wx) < 9)) v = 2; if (wx * wx + (sy - 1) * (sy - 1) < 5) v = 9; } } }
        g_back3[0][y][x] = (u8)tclamp(skyDither(tmin(v, in >= 0 ? 9.f : 7.f), x, y, in >= 0 ? .5f : 1.f), 0, 9); }
    // far: thin columns with a seam of light, and banners between some of them
    uint32_t q = 4011; Strip& F = g_lay3[0][0]; F.init(H3[0]);
    for (int x0 = 30; x0 < SKP - 40; x0 += 96 + (int)frange(q, 0, 90)) {
        const int w = 5 + (int)frange(q, 0, 4); for (int y = 0; y < F.h; y++) for (int i = -w; i <= w; i++) dot3(F, x0 + i, y, 3.2f + (i < 0 ? .6f : -.5f) - (y % 23 == 0 ? .7f : 0), .6f);
        for (int y = 30; y < F.h; y++) if ((hash2(x0, y / 9) & 3) != 0) F.set(x0, y, 6);
        if (frange(q, 0, 1) < .6f) { const int bx = x0 + 34 + (int)frange(q, 0, 20), top = 40 + (int)frange(q, 0, 50), len = 90 + (int)frange(q, 0, 80);
            for (int y = 0; y < len; y++) for (int i = -12; i <= 12; i++) { if (y > len - 12 && abs(abs(i) - 6) > (len - y) / 2) continue; const u32 h = hash2(i / 3 + bx, y / 5); float v = 4; if (abs(i) == 12 || y < 2) v = 5; else if (abs(i) < 9 && (h & 3) == 0) v = 2.6f; if (abs(i) < 4 && abs(y - len / 3) < 4 - abs(i)) v = 5.4f; dot3(F, bx + i, top + y, v); }
            for (int y = 0; y < top; y++) F.set(bx, y, 3); } }
    // middle: fluted piers with cables down their sides, small lights on the cables, and a niche with somebody standing in it
    Strip& M = g_lay3[0][1]; M.init(H3[1]);
    for (int x0 = 90; x0 < SKP - 120; x0 += 250 + (int)frange(q, 0, 130)) {
        const int w = 15 + (int)frange(q, 0, 7);
        for (int y = 0; y < M.h; y++) for (int i = -w - 4; i <= w + 4; i++) { const bool base = y > M.h - 60 || y < 26 || (y / 4) % 37 == 0; if (abs(i) > w && !base) continue; float v = 2 + (i < -w / 2 ? .8f : i > w / 2 ? -.7f : 0) + (fbm((x0 + i) / 5.f, y / 11.f, 411) - .5f) * .9f; if (i % 6 == 0 && abs(i) < w) v -= .7f; dot3(M, x0 + i, y, v, .5f); }
        for (int k = 0; k < 2; k++) { const int cx = x0 + (k ? w - 3 : -w + 4); for (int y = 0; y < M.h - 60; y++) { const int o = (int)(sinf(y * .05f + k + x0) * 1.5f); M.set(cx + o, y, 0); if (hash2(cx, y / 3) % 41 == 0 && y % 3 == 0) M.set(cx + o, y, 8); } }
        const int ny = 150 + (int)frange(q, 0, 90); for (int y = -34; y <= 30; y++) for (int i = -7; i <= 7; i++) { const float e = lancet3((float)i, (float)y, 8, -34, 30); if (e < 0) continue; float v = e < 1.2f ? 3.f : .8f; const int hy = y + 12; if (hy * hy + i * i * 2 < 14) v = 2.6f; else if (y > -9 && abs(i) <= 1 + (y + 9) / 9) v = 2.2f; dot3(M, x0 + i, ny + y, v); } }
    // near: censers on chains, and an iron fence over rubble, no two pikes alike
    Strip& N = g_lay3[0][2]; N.init(H3[2]);
    for (int x0 = 60; x0 < SKP - 60; x0 += 150 + (int)frange(q, 0, 200)) {
        const int len = 150 + (int)frange(q, 0, 150); for (int y = 0; y < len; y++) if (y % 4 < 3) N.set(x0 + ((y / 4) & 1), y, 1);
        for (int y = 0; y < 26; y++) for (int i = -9; i <= 9; i++) { const float wd = y < 6 ? 2 + y * .5f : y < 18 ? 8.5f - fabsf(y - 12.f) * .25f : (26 - y) * .9f + 1; if (abs(i) > wd) continue; int v = i < -wd + 1.5f ? 1 : 0; if (y > 8 && y < 16 && (i + 20) % 4 == 0) v = 6 + (int)(hash2(i, x0) & 1); N.set(x0 + i, len + y, v); }
        for (int k = -1; k <= 1; k++) for (int y = 0; y < 14 + abs(k) * 3; y++) if (y % 3 < 2) N.set(x0 + k * 5, len + 26 + y, 0); }
    for (int x = 0; x < SKP; x++) {
        const int cell = x / 7, in = x % 7; const u32 h = hash2(cell, 431); const int top = 392 - (int)(h & 15) - ((h >> 4 & 7) == 0 ? 22 : 0) + (int)(sinf(x * TAU * 3 / SKP) * 8), ground = 430 + (int)((skyNoise((float)x, 2.2f, 40, 1, 432) - .5f) * 26);
        for (int y = top; y < N.h; y++) { const int d = y - top; const bool on = y >= ground || in == 3 || (in >= 2 && in <= 4 && d > 2 && d < 8) || (d > 16 && d < 19) || (y > ground - 14 && y < ground - 11); if (y >= ground) N.set(x, y, hash2(x, y / 2) % 9 == 0 ? 1 : 0); else if (on && (h >> 8 & 15) != 0) N.set(x, y, 0); } }
}

static void makeGut() {
    const float VX_ = (float)L3X[1], VY_ = (float)L3Y[1];
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {
        const float dx = x - VX_, dy = (y - VY_) * 1.3f, r0 = sqrtf(dx * dx + dy * dy) + 1, a = atan2f(dy, dx), r = r0 * (1 + .16f * sinf(a * 3 + 1.3f) + .07f * sinf(a * 7 + .4f)), dp = logf(r + 10);
        float v = .2f + 4.6f * powf(sat((r - 14) / 330), .75f);   // the near walls have the light, the far end is black
        // veins, fine wrinkles across the folds, and blotches
        const float u = cosf(a) * 2.2f + 9, w = sinf(a) * 2.2f + 9, vein = fabsf(fbm(u * 2 + dp * 1.1f, w * 2 - dp * .7f, 451) - .5f); if (r > 40 && vein < .011f) v -= .7f;
        v += sinf(a * 46 + fbm(u * 3, dp * 4, 452) * 9) * .28f * sat((r - 30) / 80) + (fbm(x / 26.f, y / 26.f, 453) - .5f) * .9f; if (r < 16) v = 0;
        g_gutBase[y][x] = (u8)tclamp((int)(v * 30), 0, 255); g_gutPh[y][x] = (u8)(int)(dp * 2.4f * 256); g_gutDp[y][x] = (u8)tclamp((int)(dp * 40), 0, 255);
        g_back3[1][y][x] = (u8)tclamp(skyDither(v + sinf(dp * 2.4f * TAU) * (.35f + v * .22f), x, y, 1), 0, 7); }
    // far: villi hanging from above, never two alike, and mounds below
    uint32_t q = 4511; Strip& F = g_lay3[1][0]; F.init(H3[0]);
    for (int x0 = 0; x0 < SKP;) { const int w = 6 + (int)frange(q, 0, 12), len = 30 + (int)(frange(q, 0, 1) * frange(q, 0, 1) * 170); const float bend = frange(q, -.12f, .12f);
        for (int y = 0; y < len + w; y++) { const float t = y / (float)(len + w), hw = w * (t < .75f ? 1 - t * .35f : sqrtf(tmax(0.f, 1 - (t - .75f) * (t - .75f) * 16)) * .74f) + (y < 14 ? (14 - y) * .8f : 0), cx = x0 + w + bend * y + sinf(y * .07f + x0) * 2;
            for (int i = (int)-hw - 1; i <= (int)hw + 1; i++) { if (fabsf((float)i) > hw) continue; const float e = i / tmax(hw, 1.f); dot3(F, (int)cx + i, y, 3.4f - e * 1.1f + (fbm((x0 + i) / 3.f, y / 8.f, 454) - .5f) * .8f - (y % 9 == 0 && fabsf(e) < .7f ? .5f : 0), .7f); } }
        x0 += w * 2 + (int)frange(q, -3, 14); }
    for (int x = 0; x < SKP; x++) { const int top = 372 - (int)(skyNoise((float)x, 1.5f, 60, 1, 455) * 70 + fabsf(sinf(x * TAU * 10 / SKP + skyNoise((float)x, 4, 30, 1, 456) * 6)) * 16); for (int y = top; y < F.h; y++) { const int d = y - top; dot3(F, x, y, 3.3f - tmin(1.5f, d * .04f) + (d < 2 ? .9f : 0) + (fbm(x / 6.f, y / 6.f, 457) - .5f), .7f); } }
    // middle: cords of tissue from top to bottom, thin in the middle, twisted
    Strip& M = g_lay3[1][1]; M.init(H3[1]);
    for (int x0 = 110; x0 < SKP - 100; x0 += 210 + (int)frange(q, 0, 190)) { const float w0 = 34 + frange(q, 0, 26), waist = frange(q, .22f, .45f), lean = frange(q, -.12f, .12f), mid = frange(q, .4f, .6f);
        for (int y = 0; y < M.h; y++) { const float t = y / (float)M.h, k = fabsf(t - mid) / (t < mid ? mid : 1 - mid), hw = w0 * (waist + (1 - waist) * k * k) + sinf(y * .06f + x0) * 2, cx = x0 + lean * (y - M.h / 2) + sinf(y * .017f + x0) * 7;
            for (int i = (int)-hw; i <= (int)hw; i++) { const float e = i / hw, cord = sinf((cx + i) * .55f + sinf(y * .03f) * 2); float v = 2 - e * .9f + cord * .45f + (fbm((x0 + i) / 5.f, y / 14.f, 458) - .5f) * .8f; if (fabsf(e) > .93f) v = e < 0 ? 3.2f : 1.f; dot3(M, (int)cx + i, y, v, .6f); } } }
    // near: strands of slime that sag, with drops on them, a ragged edge above and fat lobes below
    Strip& N = g_lay3[1][2]; N.init(H3[2]);
    for (int x0 = 20; x0 < SKP - 240;) { const int span = 60 + (int)frange(q, 0, 170), sag = 30 + (int)frange(q, 0, 120);
        for (int i = 0; i <= span; i++) { const float t = i / (float)span, y = sag * 4 * t * (1 - t), e = fabsf(t - .5f) * 2, th = 1.2f + 2.2f * e * e; for (int j = 0; j <= (int)th; j++) N.set(x0 + i, (int)y + j, 0); if (hash2(x0 + i, 461) % 23 == 0) { const int len = 4 + (int)(hash2(i, x0) % 22); for (int j = 0; j < len; j++) N.set(x0 + i, (int)y + j, j > len - 3 ? 1 : 0); } }
        x0 += span - 10 + (int)frange(q, 0, 40); }
    for (int x = 0; x < SKP; x++) { const int top = (int)(5 + skyNoise((float)x, 7.5f, 24, 1, 462) * 22), low = 432 - (int)(fabsf(sinf(x * TAU * 7 / SKP + skyNoise((float)x, 9, 50, 1, 463) * 5)) * 44 + skyNoise((float)x, 3, 14, 1, 464) * 12);
        for (int y = 0; y < top; y++) N.set(x, y, 0); for (int y = low; y < N.h; y++) N.set(x, y, y == low && hash2(x, 465) % 3 == 0 ? 1 : 0); }
}

static void makeCity() {
    const float LX = (float)L3X[2], LY = (float)L3Y[2];
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {
        const float fy = (float)y, rx = x - fy * .42f, ray = vnoise(rx / 34 + 20, 2.5f, 471) * .6f + vnoise(rx / 11 + 60, 6.5f, 472) * .4f, d = sqrtf((x - LX) * (x - LX) + (fy - LY) * (fy - LY) * 2.6f);
        float v = 6.3f - 5.4f * powf(sat(fy / 430), .7f) + smooth01(.5f, .62f, ray) * 1.5f * sat(1 - fy / 380) + 2.6f * expf(-d / 90) + (fbm(x / 90.f, y / 60.f, 474) - .5f) * 1.2f;
        // the surface from below: bright straight overhead, broken up by the waves
        if (fy < 80) { const float wv = fbm(x / 18.f + fy * .3f, fy / 5.f, 473); v += (wv > .55f ? 1.6f : wv < .4f ? -1.4f : 0) * (1 - fy / 80); }
        const bool sun = d < 11 + vnoise(x / 3.f, y / 3.f, 475) * 9; g_back3[2][y][x] = sun ? 9 : (u8)tclamp(skyDither(tmin(v, 7.6f), x, y, 1), 0, 8); }
    // far: blocks in the haze, some of them sunk to one side
    uint32_t q = 4711; Strip& F = g_lay3[2][0]; F.init(H3[0]);
    for (int x0 = 40; x0 < SKP - 170;) { const int w = 50 + (int)frange(q, 0, 110), h = 110 + (int)frange(q, 0, 190), seed = x0; const float a = frange(q, 0, 1) < .3f ? frange(q, -9, 9) : 0;
        lean3(F, x0 + w / 2, 404, w, h, a, [&](float u, float t, int x, int y) { if (t > h - 3 && ((int)(u + 400) / 9 + seed) % 5 == 0) return -1.f; const int au = (int)floorf(u + w * .5f), at = (int)floorf(t + 70), cu = au / 7, ct = at / 10, iu = au % 7, it = at % 10; const u32 hh = hash2(cu + seed, ct);
            float v = 3.2f + (fbm(x / 14.f, y / 30.f, 481) - .5f) * .8f - (t < 40 ? (40 - t) * .03f : 0); if (iu >= 2 && iu <= 4 && it >= 3 && it <= 7 && t < h - 6 && (hh & 7)) v -= 1; if (it == 0) v += .3f; return v; });
        x0 += w + (int)frange(q, -14, 50); }
    for (int x = 0; x < SKP; x++) { const int top = 398 - (int)(skyNoise((float)x, 1.5f, 70, 1, 483) * 22); for (int y = top; y < F.h; y++) dot3(F, x, y, 3 - tmin(1.f, (y - top) * .05f), .6f); }
    // middle: prefab slabs. Seams between the panels, rows of windows with nothing behind them, balconies, streaks of algae under
    // every ledge, and the top floors of some of them eaten away
    Strip& M = g_lay3[2][1]; M.init(H3[1]);
    for (int x0 = 60; x0 < SKP - 330;) { const int w = 120 + (int)frange(q, 0, 140), h = 150 + (int)frange(q, 0, 180), seed = x0 * 3 + 1; const float a = frange(q, 0, 1) < .35f ? frange(q, -7, 7) : 0, eat = frange(q, 0, 1) < .5f ? frange(q, 20, 70) : 0;
        lean3(M, x0 + w / 2, 424, w, h, a, [&](float u, float t, int x, int y) { const int au = (int)floorf(u + w * .5f), at = (int)floorf(t + 80), cu = au / 21, ct = at / 16, iu = au % 21, it = at % 16; const u32 hh = hash2(cu + seed, ct); if (t > h - floorf(vnoise(cu * .9f + seed, 1.5f, 482) * eat / 16) * 16 - (hash2(x / 3, seed) & 3)) return -1.f; const bool stairs = cu % 6 == 4, balc = !stairs && (cu + seed) % 3 == 0;
            float v = 2 + (fbm(x / 11.f, y / 40.f, 484) - .5f) * .9f - (u > w * .5f - 3 ? .8f : 0) + (u < -w * .5f + 2 ? .7f : 0); if (iu == 0) v -= .6f; if (it == 0) v += .6f; v += ((int)(hh >> 12 & 3) - 1.5f) * .2f; if ((hh >> 7 & 31) == 0 && iu > 1 && it > 1) return .5f;
            if (stairs ? (iu >= 8 && iu <= 12 && it >= 9 && it <= 13) : (iu >= 5 && iu <= 15 && it >= 5 && it <= 12 && (hh & 15))) v = (hh >> 4 & 7) == 0 ? 1.4f : .7f; else if (balc && it >= 13 && iu >= 3 && iu <= 17) v = it == 15 ? 3.f : 1.5f; else if (it < 5 && hash2(x, seed) % 6 == 0 && fbm(x / 5.f, ct * 3.1f, 485) > .5f) v -= .7f; return tmax(v, 0.f); });
        x0 += w + (int)frange(q, 10, 110); }
    for (int x = 0; x < SKP; x++) { const int top = 420 - (int)(skyNoise((float)x, 5.5f, 34, 1, 486) * 16); for (int y = top; y < M.h; y++) dot3(M, x, y, 1.8f - tmin(1.f, (y - top) * .08f), .5f); }
    // near: lamp posts that lean, cables that sag from one to the next with weed on them, kelp, and the concrete fence, with slabs missing
    Strip& N = g_lay3[2][2]; N.init(H3[2]); int last = -1, lastY = 0;
    for (int x0 = 50; x0 < SKP - 80; x0 += 170 + (int)frange(q, 0, 150)) { const int h = 170 + (int)frange(q, 0, 90), dir = frange(q, 0, 1) < .5f ? -1 : 1; const float lean = frange(q, -.09f, .09f); int tx = x0; const int ty = 420 - h;
        for (int t = 0; t < h; t++) { tx = x0 + (int)(lean * t); for (int i = 0; i < (t < 30 ? 3 : 2); i++) N.set(tx + i, 420 - t, 0); }
        for (int i = 0; i < 26; i++) { const float e = 1 - i / 26.f; const int y = ty - (int)(sqrtf(tmax(0.f, 1 - e * e)) * 12); N.set(tx + dir * i, y, 0); N.set(tx + dir * i, y + 1, 0); if (i > 20) { N.set(tx + dir * i, y + 2, 0); N.set(tx + dir * i, y + 3, 1); } }
        if (last >= 0 && tx - last < 300) for (int x = last; x <= tx; x++) { const float t = (x - last) / (float)tmax(1, tx - last), y = lerpf((float)lastY, (float)ty, t) + 40 * 4 * t * (1 - t); N.set(x, (int)y + 14, 0); if (hash2(x, 491) % 37 == 0) for (int j = 0; j < 3 + (int)(hash2(x, 492) % 12); j++) N.set(x, (int)y + 15 + j, 0); }
        last = tx; lastY = ty; }
    for (int x0 = 10; x0 < SKP; x0 += 9 + (int)frange(q, 0, 60)) { if (frange(q, 0, 1) < .45f) continue; const int h = 50 + (int)(frange(q, 0, 1) * frange(q, 0, 1) * 220); const float ph = frange(q, 0, 6), amp = frange(q, 2, 7);
        for (int t = 0; t < h; t++) { const int x = x0 + (int)(sinf(t * .045f + ph) * amp * t / h * 2); N.set(x, 432 - t, 0); N.set(x + 1, 432 - t, 0); if (t % 9 < 5 && t > 8) { const int sd = (t / 9) & 1 ? 1 : -1, l = 2 + (t % 9 < 3 ? t % 9 : 4 - t % 9); for (int i = 1; i <= l + 1; i++) N.set(x + sd * i, 432 - t, 0); } } }
    for (int x = 0; x < SKP; x++) { const int slab = x / 34, in = x % 34; const u32 h = hash2(slab, 493); const bool gone = (h & 7) < 2; const int drop = (int)(h >> 3 & 7) - 2, top = gone ? 436 + (int)(skyNoise((float)x, 1, 9, 1, 494) * 10) : 394 + drop + (int)((int)(h >> 6 & 3) * (in - 17) * .06f);
        for (int y = top; y < N.h; y++) { int v = 0; const int d = y - top; if (!gone && y < 430 && in > 2 && in < 32) { const int rx = (in - 3) % 14 - 7, ry = (d - 4) % 14 - 7; if (d > 3 && d < 32 && abs(rx) + abs(ry) == 5) v = 1; } if (!gone && in < 1) v = 1; N.set(x, y, v); } }
}
static void makeSky3(int k) {
    if (g_made3[k]) return; g_made3[k] = true; if (k == S3_CATH) makeCath(); else if (k == S3_GUT) makeGut(); else makeCity();
    int n = 0; for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) n += g_back3[k][y][x] == 9; g_white3[k] = tmax(1, n);
}
// A frame of one of them, after its back picture is on the screen. lay: drawSkyC's way to put a strip there. sx, sy: the corner of the screen in the back picture
template <class L> static void sky3(int k, double camx, int camy, float time, int mx, int my, int sx, int sy, L lay) {
    const u32* P = g_sky; auto wrapAt = [&](u32 h, double speed, int wide) { return (int)floor(posMod((double)(h % (u32)wide) - camx * speed, (double)wide)); };
    if (k == S3_GUT) {   // the folds squeeze: a slow wave runs down the tunnel and pushes every ring ahead of it
        const int t = (int)(time * 58); par(12, [&](int part) { for (int y = part * 30; y < part * 30 + 30; y++) { u32* o = &FB[y * W]; const u8 *b = &g_gutBase[y + sy][sx], *ph = &g_gutPh[y + sy][sx], *dp = &g_gutDp[y + sy][sx];
            for (int x = 0; x < W; x++) { const float s1 = g_sine[(t - dp[x] * 5) & 1023], base = b[x] / 30.f, v = base + g_sine[(ph[x] * 4 + (int)(s1 * 150) + 4096) & 1023] * (.6f + base * .3f); o[x] = P[tclamp((int)floorf(v + bayer8(x + sx, y + sy) / 64.f), 0, 7)]; } } });
    }
    if (k == S3_CATH) for (int i = 0; i < 56; i++) {   // dust in the shafts of light
        const u32 h = hash2(i, 707); const float t = fmodf(time * (5 + (h & 7)) + (h >> 3 & 511), 300.f), y = my - 10 + t * .75f, x = mx - 64 + (float)((h >> 12) % 150) + (y - my - 40) * .55f + sinf(t * .05f + i) * 5; if (((h >> 20) + (int)(time * 5)) % 6 == 0) continue; pset(fl0(x), fl0(y), P[t < 170 ? 8 : 6]); }
    if (k == S3_CITY) for (int i = 0; i < 40; i++) {   // light that runs along the underside of the waves
        const u32 h = hash2(i, 808); const int y = 3 + (int)(h & 63) - sy, x = (int)posMod((double)((h >> 5) % 760) + time * (6 + (h >> 16 & 7)) * (h >> 20 & 1 ? 1. : -1.) - camx * .05, 760.) - 60, len = 3 + (int)(h >> 22 & 7); for (int j = 0; j < len; j++) pset(x + j, y + (int)(sinf(time * 2 + i + j * .5f) * 1.2f), P[8]); }
    lay(g_lay3[k][0], -40 - camy * .2f, .10f, 0, false);
    if (k == S3_CITY) for (int s = 0; s < 3; s++) {   // fish, in schools, dark against the water
        const float cx = (float)posMod(time * (14. + s * 5) + s * 300 - camx * .15, 900.) - 130, cy = 110 + s * 55 + sinf(time * .4f + s) * 14 - camy * .15f;
        for (int f = 0; f < 11; f++) { const u32 h = hash2(f, s + 820); const int x = fl0(cx + (float)(h & 63) - 32 + sinf(time * 1.3f + f) * 3), y = fl0(cy + (float)(h >> 6 & 31) - 16); for (int i = 0; i < 4; i++) pset(x + i, y, P[1]); pset(x + 1, y - 1, P[1]); pset(x - 1, y - 1, P[1]); pset(x - 1, y + 1, P[1]); } }
    lay(g_lay3[k][1], -60 - camy * .3f, .22f, 0, false); lay(g_lay3[k][2], -100 - camy * .48f, .42f, 0, false);
    if (k == S3_GUT) for (int i = 0; i < 16; i++) {   // slime that drips
        const u32 h = hash2(i, 909); const int x = wrapAt(h >> 4, .42, SKP); if (x >= W) continue; const int y = (int)fmodf(time * (90 + (h >> 11 & 63)) + (h >> 17 & 511), 700.f) - 60; for (int j = 0; j < 4; j++) pset(x, y + j, P[j == 3 ? 7 : 5]); }
    if (k == S3_CITY) {   // bubbles that rise, and whatever sinks slowly through the water
        for (int i = 0; i < 24; i++) { const u32 h = hash2(i, 910); const int x = wrapAt(h, .3, 700) - 30 + (int)(sinf(time * 1.5f + i) * 4), y = 380 - (int)fmodf(time * (22 + (h >> 10 & 15)) + (h >> 14 & 511), 460.f); pset(x, y, P[7]); if (h >> 24 & 1) pset(x + 1, y, P[7]); }
        for (int i = 0; i < 50; i++) { const u32 h = hash2(i, 911); const int x = wrapAt(h, .2 + (h >> 28) * .02, 700) - 30 + (int)(sinf(time * .6f + i) * 6), y = (int)fmodf(time * (3 + (h >> 10 & 3)) + (h >> 14 & 511), 400.f) - 20; pset(x, y, P[5]); }
    }
}
