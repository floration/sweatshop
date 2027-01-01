#pragma once
// What the archipelago looks like: sky, lake, the players, what is left of them, and everything that is written on the screen.
static u32 g_skyKeep[H * W];   // the sky alone, for the water to look at
static bool g_showScore;   // Tab is held
static void isleSky(int sx, int sy, float time) {   // the same sky, moved more slowly, so that it fills the picture from the top of the map to the lake
    drawSkyC((sx + g_lap) * .62, (int)lerpf(-200, 56, tclamp(sy / (float)(WH - H), 0.f, 1.f)), time, g_isleSky, true, g_isleTint); memcpy(g_skyKeep, FB, sizeof FB);
}
// The lake is a dark mirror: every pixel looks up what is above the shore, the further down the higher, pushed around by
// slow swell and by streaks of noise that drift. Bright sky throws glints, the moon breaks into pieces, islands are black.
static void drawLake(int sx, int sy, float time) {
    int s0 = LAKE - sy; if (s0 >= H || s0 <= 0) return; static u8 level[256 * 3], pic[H][W]; static const u32* made = 0; auto sum = [](u32 c) { return (c & 255) + (c >> 8 & 255) + (c >> 16 & 255); };
    if (made != g_sky) { made = g_sky; memset(level, 0, sizeof level); for (int i = 0; i < 10; i++) level[sum(g_sky[i])] = (u8)i; }
    for (int i = 0; i < s0 * W; i++) pic[0][i] = FB[i] == g_skyKeep[i] ? level[sum(FB[i])] : 20;
    int t1 = (int)(time * 9), t2 = (int)(time * 15), t3 = (int)(time * 5);
    for (int d = 0; d + s0 < H; d++) {
        u32* out = &FB[(d + s0) * W]; const u32* keep = &g_skyKeep[(d + s0) * W]; float swell = sinf(d * .50f - time * 2.1f) * (.7f + d * .035f) + sinf(d * .17f + time * 1.2f) * (1 + d * .03f), up = s0 - 1 - d * 1.65f, dim = 1.5f + d * .011f; int show = 34 - d;
        const u8 *a = g_cloud[(d * 6 - t1) & DM], *b = g_cloud[(d * 10 + t2) & DM], *e = g_cloud[(d * 3 + t3 + 400) & DM];
        for (int x = 0; x < W; x++) {
            int wx = x + sx, n = a[(wx + t3) >> 1 & DM] - 128, g = b[(wx - t2 + 4096) & DM]; if (out[x] != keep[x] && bayer8(x, d) < show * 2) continue;   // whoever is sinking
            int px = tclamp((int)(x + swell * 2 + n * (.02f + d * .0009f)), 0, W - 1), py = tclamp((int)(up + n * (.02f + d * .0012f)), 0, s0 - 1), v = pic[py][px]; float k;
            if (v == 20) k = g > 196 ? 1.6f : .3f; else if (v == 9) k = g > 104 ? 9 : 5; else { k = v - dim; if (g > 214 - v * 9) k += 1.8f; if (e[wx >> 1 & DM] < 92) k -= 1.1f; }
            if (d == 0) k = tmax(k, g > 120 ? 6.f : 4.f); else if (d == 1) k -= 1;
            out[x] = g_sky[k >= 9 ? 9 : tclamp((int)floorf(k + (bayer8(wx, d) / 64.f) * .9f), 0, 8)];
        }
    }
}

// ---- the players ----
static void drawGib(const Gib& g, int sx, int sy) {   // in the colors of whoever it was. In the last moments it falls to dust
    float x = nearX(g.x, sx + W / 2.f) - sx, y = g.y - sy, c = cosf(g.rot), s = sinf(g.rot), k = tmin(1.f, g.life / 45.f); if (x < -20 || x > W + 20 || y < -20 || y > H + 20) return; const u32* S = HUE_PAL[g.slot]; g_hue = S;
    switch (g.kind) {
    case GIB_SKULL: {   // turns all the way around
        auto at = [&](int i, int j) { int a = (int)floorf(i * c + j * s + 8.5f), b = (int)floorf(-i * s + j * c + 7.5f); return a < 0 || a >= CHW || b < 0 || b >= CHH ? '.' : PROFILE_ART[b][a]; }; int ix = fl(x), iy = fl(y);
        for (int j = -14; j <= 14; j++) for (int i = -14; i <= 14; i++) { char h = at(i, j); if (h == '.') { if (at(i - 1, j) == '.' && at(i + 1, j) == '.' && at(i, j - 1) == '.' && at(i, j + 1) == '.') continue; h = 'k'; } if (bayer8(ix + i, iy + j) < k * 64) pset(ix + i, iy + j, skullColor(h)); } break; }
    case GIB_BONE: { float r = g.r * k, a = r * .9f; lineThick(x - c * a, y - s * a, x + c * a, y + s * a, r * 1.5f + 2, S[3]); lineThick(x - s * r, y + c * r, x + s * (r + 2), y - c * (r + 2), 2.8f, S[3]); lineThick(x - s * r, y + c * r, x + s * (r + 2), y - c * (r + 2), 1.1f, S[1]); lineThick(x - c * a, y - s * a, x + c * a, y + s * a, r * 1.5f, S[2]); lineThick(x - c * a + s, y - s * a - c, x + c * a + s, y + s * a - c, r * .7f, S[0]); lineThick(x - c * a - s * r * .5f, y - s * a + c * r * .5f, x + c * a - s * r * .5f, y + s * a + c * r * .5f, 1.1f, S[8]); break; }
    case GIB_RIB: { float l = g.r * k, mx = x - s * l * .5f, my = y + c * l * .5f; for (int p = 0; p < 2; p++) { float t = p ? 1.f : 2.6f; u32 q = p ? S[1] : S[3]; lineThick(x - c * l, y - s * l, mx, my, t, q); lineThick(mx, my, x + c * l, y + s * l, t, q); } break; }
    case GIB_MEAT: circleFill(x, y, g.r * k + 1, S[3]); circleFill(x, y, g.r * k, S[7]); circleFill(x - .6f, y - .6f, g.r * k * .5f, S[9]); break;
    }
    g_hue = SPIDER_PAL;
}
static void drawArm(int kind, int slot, float x, float y, float a, int fuse, int sx, int sy) {
    const u32* S = HUE_PAL[slot]; x = nearX(x, sx + W / 2.f) - sx; y -= sy; if (x < -20 || x > W + 20 || y < -20 || y > H + 20) return; if (kind != W_GRENADE) { drawItem(W_ROCKET, x, y, a, (float)g_tick, S); return; }
    int beat = fuse > 75 ? 20 : fuse > 40 ? 10 : 5; bool on = fuse % beat < (beat + 1) / 2; drawItem(W_GRENADE, x, y, a, (float)g_tick, S);   // it blinks, faster and faster
    if (on) { circleFill(x, y, 4.6f, S[3]); circleFill(x, y, 3.6f, S[10]); circleFill(x, y, 1.8f, S[0]); }
}
// Fire in the colors of whoever it was: a flash, then a torn ball that burns out from the inside. The thin ring runs out to where it stops hurting
static void drawBoom(const Boom& b, int sx, int sy) {
    const u32* S = HUE_PAL[b.slot]; const u32 FIRE[8] = { S[0], S[11], S[11], S[10], S[9], S[8], S[7], S[5] }; float x = b.x - sx, y = b.y - sy, k = b.t / 26.f; if (b.t < 2) { circleFill(x, y, b.r * .95f, S[3]); circleFill(x, y, b.r * .8f, S[0]); return; }
    float R = b.r * (1.02f + .30f * sqrtf(k)); int q = (int)(R * 1.25f) + 1, cx = fl(x), cy = fl(y), seed = (int)b.x * 7;
    for (int j = -q; j <= q; j++) for (int i = -q; i <= q; i++) {
        float d = sqrtf((float)(i * i + j * j)) / R; if (d > 1.25f) continue; float n = vnoise(i / 6.5f + 60, (j + b.t * .7f) / 6.5f + 60, seed + 3) * .65f + vnoise(i / 2.8f + 90, (j + b.t * 1.1f) / 2.8f + 90, seed + 4) * .35f, e = d + (n - .5f) * .9f;
        if (e > 1) continue; float heat = e * 2.6f + k * 6.5f + (n - .5f) * 3.2f; if (k > .25f && n < (k - .25f) * 1.15f) continue; if (bayer8(cx + i, cy + j) / 64.f < (k - .55f) * 2.2f) continue;
        pset(cx + i, cy + j, FIRE[tclamp((int)(heat + bayer8(cx + i, cy + j) / 64.f), 0, 7)]); }
    float w = b.r * 1.6f + 8, u = 1 - (1 - k) * (1 - k); if (k < .6f) ring(x, y, lerpf(b.r * .8f, w, tmin(1.f, u * 1.2f)), k < .2f ? 2.4f : 1.4f, S[10], .95f - k * 1.5f);
}
// What a railgun leaves behind: a white core that is gone at once, and a coil around it that widens and breaks up
static void drawBeam(const Beam& b, int sx, int sy) {
    const u32* S = HUE_PAL[b.slot]; float x = b.x - sx, y = b.y - sy, l = tmax(1.f, sqrtf(b.dx * b.dx + b.dy * b.dy)), c = b.dx / l, s = b.dy / l, k = b.t / 30.f;
    if (b.t < 16) { float w = 1 - b.t / 16.f; lineThick(x, y, x + b.dx, y + b.dy, 7.5f * w, S[8]); circleFill(x + b.dx, y + b.dy, 3.7f * w, S[8]); lineThick(x, y, x + b.dx, y + b.dy, 5 * w, S[11]); circleFill(x + b.dx, y + b.dy, 2.5f * w, S[11]); if (w > .25f) lineThick(x, y, x + b.dx, y + b.dy, 2.6f * w, S[0]); }
    float a = 3.6f + b.t * .20f; for (int i = 0; i < (int)(l * 1.5f); i++) { float d = i / 1.5f, ph = d * .30f - b.t * .10f, o = sinf(ph) * a; if ((hash2(i / 2, (int)b.x) & 255) / 255.f < k * 1.15f - .1f) continue; bool front = cosf(ph) > 0; if (!front && b.t < 5) continue; int px = fl(x + c * d - s * o), py = fl(y + s * d + c * o); u32 q = S[tmax(6, (front ? 11 : 8) - (int)(k * 4))]; pset(px, py, q); if (front && k < .6f) pset(px + 1, py, q); }
}
// ---- the heart in the middle of the map ----
// A real one, torn out, still beating: two chambers that lean to one side, fat along the grooves, and the stumps of the big vessels
static float heartShape(float x, float y, int& part) {   // how far outside; part: 0 muscle, 1 a chamber above, 2 a vessel, 3 the dark inside of a cut vessel
    auto ell = [](float x, float y, float cx, float cy, float a, float rx, float ry) { float c = cosf(a), s = sinf(a), u = ((x - cx) * c + (y - cy) * s) / rx, v = (-(x - cx) * s + (y - cy) * c) / ry; return (sqrtf(u * u + v * v) - 1) * tmin(rx, ry); };
    auto cap = [](float x, float y, float ax, float ay, float bx, float by, float r) { float dx = bx - ax, dy = by - ay, k = sat(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)), ex = ax + dx * k - x, ey = ay + dy * k - y; return sqrtf(ex * ex + ey * ey) - r; };
    float d = tmin(ell(x, y, 1.2f, 2.6f, -.55f, 6.4f, 8.6f), ell(x, y, -2.8f, 1.6f, .15f, 5.2f, 6.2f)); part = 0; auto add = [&](float e, int p) { if (e < d) { d = e; part = p; } };
    float muscle = d; add(tmin(ell(x, y, -5.8f, -3.2f, .4f, 3.2f, 3.8f), ell(x, y, 5.4f, -3.4f, -.3f, 2.8f, 2.6f)) + .4f, 1);
    float ves = tmin(cap(x, y, -5.4f, -5, -5.6f, -10.5f, 1.7f), tmin(cap(x, y, -1.2f, -4, -1, -8.5f, 2.3f), tmin(cap(x, y, -1, -8.5f, 2.6f, -9.6f, 2.1f), cap(x, y, 2.6f, -9.6f, 5, -7.2f, 1.7f)))); ves = tmin(ves, cap(x, y, .6f, -4, 6.6f, -6.2f, 1.6f)); if (muscle > -2) add(ves, 2);
    if (ell(x, y, -5.6f, -11, 0, 1.2f, .8f) < 0 || ell(x, y, -1.1f, -10.4f, 0, 1.1f, .8f) < 0) part = 3; return d;
}
static void drawHeartAt(float X, float Y, float time, float z) {
    float t = fmodf(time, 1.15f), beat = expf(-t * 9) * sinf(tmin(1.f, t * 14) * PI * .5f) + (t > .22f ? .6f * expf(-(t - .22f) * 10) * sinf(tmin(1.f, (t - .22f) * 14) * PI * .5f) : 0), s = z * (1 + beat * .17f); const u32* S = SPIDER_PAL; int cx = fl(X), cy = fl(Y), R = (int)(15 * s) + 2, q;
    glow(X, Y, 19 * z + beat * 8, S[10], .30f + beat * .5f);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float x = (i + .5f) / s, y = (j + .5f) / s, d = heartShape(x, y, q); if (d > 1.15f / s) continue; if (d > 0) { pset(cx + i, cy + j, S[3]); continue; } if (q == 3) { pset(cx + i, cy + j, S[4]); continue; }
        int q2; float gx = heartShape(x + .6f, y, q2) - heartShape(x - .6f, y, q2), gy = heartShape(x, y + .6f, q2) - heartShape(x, y - .6f, q2), in = sat(-d / (q == 2 ? 2.f : 5.f)), v = .52f - (gx * .28f + gy * .36f) * (1 - in * .75f) + (q == 1 ? -.10f : 0);
        if (!q) { float g = fabsf(x - y * .42f + .6f + sinf(y * .9f) * .6f), g2 = fabsf(y - x * .55f - 3.4f + sinf(x * 1.1f) * .7f), m = vnoise(x * .9f + 40, (y - x) * .35f + 40, 88); v += (m - .5f) * .34f; if (g < .55f) v = 1.25f - bayer8(i & 7, j & 7) / 210.f; else if (g < 1.5f) v -= .20f; else if (x > 0 && g2 < .5f) v -= .34f; if (y < -2.2f && m > .44f) v = 1.12f; }
        else if (q == 2) v = v * .8f + .30f;
        u32 c; if (v >= 1) c = v > 1.18f ? S[1] : S[2]; else c = S[tclamp(4 + (int)(v * 7.2f + bayer8(cx + i, cy + j) / 64.f * .9f), 4, 11)]; if (!q && in > .25f) { float hx = x + 4.4f, hy = y + .8f; if (hx * hx * 1.6f + hy * hy < 1.1f) c = S[0]; } pset(cx + i, cy + j, c); }
}
static void drawHeart(int sx, int sy, float time) { if (!g_heartOn) return; float x = nearX(g_heart.x, sx + W / 2.f) - sx, y = g_heart.y - sy; if (x < -40 || x > W + 40 || y < -40 || y > H + 40) return; drawHeartAt(x, y + 1 + (g_heartCave ? 0 : sinf(time * 1.7f) * 2), time, .86f); }
static void drawPlayers(int sx, int sy) {
    for (auto& g : g_gibs) drawGib(g, sx, sy);
    for (int i = 0; i < PLAYERS; i++) for (auto& f : g_pl[i].shots) drawArm(f.w.kind, i, f.x, f.y, f.w.ang / 256.f * TAU, f.w.fuse, sx, sy);
    for (auto& p : g_proj) if (p.age > 1) drawArm(p.kind, p.owner, p.x, p.y, p.kind == W_GRENADE ? p.rot : atan2f(p.vy, p.vx), p.fuse, sx, sy);
    for (int k = 1; k <= PLAYERS; k++) {   // yourself last, so that you are in front
        int i = (g_self + k) % PLAYERS; Pl& p = g_pl[i]; Mole& m = p.m; if (!p.in || (m.dead && p.how != BY_LAKE) || (p.safe && (p.safe / 4 & 1))) continue; float x = m.x - sx, y = m.y - sy; if (x < -170 || x > W + 170 || y < -170 || y > H + 170) continue;
        float aim = p.bot && p.mine ? (p.kick > .1f ? p.b.sa : p.b.a) : p.aim; g_hue = HUE_PAL[i]; drawCentipede(p.body, (float)sx, (float)sy, true, aim, tmax(p.kick, m.dig >= 0 ? .5f + .5f * sinf(m.dig * TAU) : 0.f), p.kick, (g_tick + i * 37) % 190 < 6, m.flash > 4, g_tick / 60.f + i); g_hue = SPIDER_PAL;
        if (i == g_self || m.dead) continue; if (!p.bot) textC(fl(x), fl(y) - 34, p.name, HUE_PAL[i][12]); if (m.hp != HEALTH) { int w = tmax(HEALTH, m.hp) * 22 / HEALTH; rectFill(fl(x) - w / 2 - 1, fl(y) - 20, w + 2, 4, HUE_PAL[i][3]); rectFill(fl(x) - w / 2, fl(y) - 19, tmax(1, m.hp * 22 / HEALTH), 2, HUE_PAL[i][12]); }
    }
}

// ---- what is written on the screen ----
static std::vector<int> ranking() { std::vector<int> o; for (int i = 0; i < PLAYERS; i++) if (g_pl[i].in) o.push_back(i); std::stable_sort(o.begin(), o.end(), [](int a, int b) { return g_pl[a].frags != g_pl[b].frags ? g_pl[a].frags > g_pl[b].frags : g_pl[a].deaths < g_pl[b].deaths; }); return o; }
static void scoreBoard() {
    auto o = ranking(); const int BW = 300, x = W / 2 - BW / 2, h = 46 + (int)o.size() * 17, y = H / 2 - h / 2 + 10; barBox(x, y, BW, h); text(x + 14, y + 9, fmt("%s, first to %d", mapName(g_isleMap), g_limit).c_str(), TK(7)); text(x + 190, y + 26, "Kills", TK(6)); text(x + 240, y + 26, "Deaths", TK(6)); int r = y + 42;
    for (int i : o) { Pl& p = g_pl[i]; if (i == g_self) rectFill(x + 4, r - 3, BW - 8, 16, TK(2)); rectFill(x + 12, r, 9, 9, HUE_PAL[i][12]); text(x + 28, r, fmt(p.bot ? "%s (bot)" : "%s", p.name).c_str(), HUE_PAL[i][12]); text(x + 202, r, fmt("%d", p.frags).c_str(), TK(7)); text(x + 256, r, fmt("%d", p.deaths).c_str(), TK(7)); r += 17; }
}
// The health bar: a centipede without a head in a golden frame, 5 health to every segment of it. What is lost comes off its
// end one segment after the other. Above 100 the frame grows along, up to 30 segments.
static const int HP_SEG = 5, SEG_W = 7, GOLD_T = 6, BAR_H = 27;
static void goldFrame(int x, int y, int w, int h, float time) {   // two raised lines with a groove between them, cut off at the corners in steps
    static const float RISE[GOLD_T] = { 0, 4.6f, 3.4f, .9f, 3.9f, 1.1f }; rectFill(x + 3, y + 3, w - 6, h - 6, GOLD[0]); float run = fmodf(time * 150, 900.f);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int dx = tmin(i, w - 1 - i), dy = tmin(j, h - 1 - j), l = tmin(tmin(dx, dy), tmax(dx, dy) - 3); if (l < 0 || l >= GOLD_T) continue;
        float v = RISE[l]; if (l) {   // lit from the upper left, as if it were round, with worn spots
            bool up = dy <= dx ? j < h / 2 : i < w / 2; v += up ? .9f : -1.1f; float u = i / (float)w; v += 1.3f * expf(-(u - .10f) * (u - .10f) * 90) + 1.1f * expf(-(u - .93f) * (u - .93f) * 300) * (j < h / 2) - u * .9f; v += (vnoise(i / 5.f, j / 3.f, 606) - .5f) * 1.5f;
            float g = fabsf(i + (h - j) * .8f - run); if (g < 9) v += 3.2f * (1 - g / 9); }
        pset(x + i, y + j, GOLD[tclamp((int)(v + bayer8(i, j) / 64.f * .9f), l ? 1 : 0, 7)]); }
    for (int s = 0; s < 4; s++) { int cx = s & 1 ? x + w - 3 : x + 2, cy = s & 2 ? y + h - 3 : y + 2; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (abs(i) + abs(j) < 4) pset(cx + i, cy + j, GOLD[abs(i) + abs(j) == 3 || abs(i) == 2 || abs(j) == 2 ? 0 : i + j < 0 ? 7 : i + j == 0 ? 5 : 3]); }   // a stud on each corner
}
// One segment from the side: a horny plate that shines, a bone thorn on its back, and two of its legs, which walk in a wave
// that runs along the body. size: 0 the last one, 1 the one before it and the first, 2 all others
static void barSegment(int cx, int cy, const u32* S, int size, int i, float time, bool flash, bool last) {
    static const char* const ART[3][9] = {
        { ".......", ".......", "..bw...", ".9AA9..", "9AwBA9.", "899A98.", ".8888..", ".......", "......." },
        { ".......", "..bw...", ".9BBA9.", "9BwwBA9", "9ABBBA8", "899AA98", ".78887.", "..77...", "......." },
        { "..bw...", "..bwb..", ".ABBBA.", "ABwwwBA", "ABBBBA9", "9ABBA98", "8999887", ".78877.", "..666.." } };
    static const signed char FOOT[4][4] = { { 0, -1, -1, -2 }, { 0, 0, 0, 0 }, { 0, 1, 1, 2 }, { 0, 0, 1, 1 } }; const int step = (int)floorf(time * 9), low = cy + 1 + size;
    for (int q = 1; q >= 0; q--) { int f = (step + i * 3 + q * 2) & 3, x = cx - 1 + q * 2; for (int k = 0; k < 4 - (size == 0); k++) { int u = x + FOOT[f][k], v = low + k; if (!q) { pset(u - 1, v, S[3]); pset(u + 1, v, S[3]); } pset(u, v, flash ? S[11] : k == 3 ? S[q ? 8 : 10] : S[q ? 7 : k ? 0 : 1]); } }
    if (last) for (int k = 0; k < 4; k++) { pset(cx + 2 + k, cy - 1 - (k > 1), S[k < 2 ? 1 : 9]); pset(cx + 2 + k, cy + 1 + (k > 1), S[k < 2 ? 2 : 8]); }
    for (int j = 0; j < 9; j++) for (int k = 0; k < 7; k++) { char h = ART[size][j][k]; if (h == '.') continue; int c = h == 'w' ? 0 : h == 'b' ? 1 : h == 'A' ? 10 : h == 'B' ? 11 : h - '0'; pset(cx - 3 + k, cy - 6 + j, flash ? S[c > 8 || c < 2 ? 0 : 11] : S[c]); }
}
static int healthBar(int x, int y, int hp, int slot, float time) {   // returns how wide it is
    static int shown = -1, tick = 0, gone[HEALTH_MAX / HP_SEG + 1] = {}; const int FULL = HEALTH / HP_SEG; int want = (tclamp(hp, 0, HEALTH_MAX) + HP_SEG - 1) / HP_SEG, steps = tclamp(g_tick - tick, 0, 60); tick = g_tick; if (shown < 0 || g_tick < 2) shown = want;
    for (; steps > 0; steps--) { for (int& g : gone) if (g) g--; if ((g_tick - steps) % 3 == 0) { if (shown > want) gone[--shown] = 12; else if (shown < want) shown++; } }
    int room = tmax(FULL, shown); for (int i = room; i < HEALTH_MAX / HP_SEG; i++) if (gone[i]) room = i + 1; const int w = room * SEG_W + GOLD_T * 2 + 6, cy = y + BAR_H / 2; goldFrame(x, y, w, BAR_H, time); const u32* S = HUE_PAL[slot]; int x0 = x + GOLD_T + 3 + SEG_W / 2;
    for (int i = 0; i < room; i++) pset(x0 + i * SEG_W, cy + 4, GOLD[1]);   // where segments were
    for (int i = shown - 1; i >= 0; i--) barSegment(x0 + i * SEG_W, cy + (int)floorf(sinf(time * 2.6f - i * .55f) * .7f + .5f), S, i == shown - 1 ? 0 : i == shown - 2 || !i ? 1 : 2, i, time, false, i == shown - 1 && i < room - 1);
    for (int i = 0; i < room; i++) if (gone[i]) { if (gone[i] > 6) barSegment(x0 + i * SEG_W, cy, S, 2, i, time, true, false); else for (int k = 0; k < 9; k++) pset(x0 + i * SEG_W + (int)(hash2(k, i) % 7) - 3, cy + (int)(hash2(i, k + 9) % 7) - 3 + (6 - gone[i]), S[8 + k % 3]); }
    return w;
}
static void weaponSlots(const Pl& me, int slot) {   // 1 to 4. Dark is what is still missing until the next shot
    const int BW = 46, BH = 26, x0 = W / 2 - BW * WEAPONS / 2 - 3, y = H - BH - 8; const u32* S = HUE_PAL[slot]; static const u32 GREY[12] = { TK(5), TK(4), TK(3), TK(0), TK(1), TK(1), TK(2), TK(2), TK(3), TK(4), TK(4), TK(5) };
    for (int i = 0; i < WEAPONS; i++) {
        int x = x0 + i * (BW + 2); bool on = me.wep == i; rectFill(x, y, BW, BH, on ? S[4] : TK(0)); int c = me.cool[i], fill = c ? (BH - 2) * c / RELOAD[i] : 0; if (on || c) rectBlend(x + 1, y + 1, BW - 2, BH - 2 - fill, S[6], on ? .75f : .3f); rectLine(x, y, BW, BH, on ? S[11] : TK(3)); if (on) rectLine(x - 1, y - 1, BW + 2, BH + 2, S[3]);
        drawItem(i, x + 27.f, y + BH / 2.f + (i == W_SHOTGUN || i == W_RAIL ? -1 : 0), 0, on ? (float)g_tick : 0, on ? S : GREY); text(x + 5, y + 8, fmt("%d", i + 1).c_str(), on ? S[12] : TK(5)); }
    textC(W / 2, y - 16, WNAME[me.wep], S[12]);
}
static void isleHud() {
    Pl& me = g_pl[g_self]; Mole& m = me.m; if (!me.in) { textC(W / 2, H / 2 - 20, "Waiting for the host", TK(7)); return; }
    float x = speedOf(m) / EAT0; const int BW = 152; barBox(8, 8, BW, 13); int w = tclamp((int)(x / 6 * (BW - 2)), 0, BW - 2); static const u32 HOT[4] = { SKY_PAL[6], SKY_PAL[7], SKY_PAL[8], PURE }; rectFill(9, 9, w, 11, HOT[tclamp((int)(x / 6 * 3.99f), 0, 3)]);
    for (int i = 1; i < 6; i++) rectFill(8 + i * (BW - 1) / 6, 9, 1, 11, TK(0)); text(BW + 15, 10, fmt("x%.1f", x).c_str(), TK(7));
    int hp = m.dead ? 0 : tclamp(m.hp, 0, HEALTH_MAX), hw = healthBar(8, 26, hp, g_self, g_tick / 60.f); text(hw + 15, 34, fmt("%d", hp).c_str(), TK(7)); if (!g_over) weaponSlots(me, g_self);
    // your score and the best of the others, then what has happened
    auto o = ranking(); int y = 10, lines = 0; for (int i : o) { if (i != g_self && (lines || o.size() < 2)) continue; if (i != g_self) lines = 1; std::string s = fmt("%s %d", i == g_self ? "You" : g_pl[i].name, g_pl[i].frags); text(W - 12 - textW(s.c_str()), y, s.c_str(), HUE_PAL[i][12]); y += 15; } { std::string s = fmt("of %d", g_limit); text(W - 12 - textW(s.c_str()), y, s.c_str(), TK(6)); y += 21; }
    for (auto& f : g_feed) { text(W - 12 - textW(f.s), y, f.s, HUE_PAL[f.who][12]); y += 14; }
    if (g_msgT && !g_over) textC(W / 2, 64, g_msg, g_msgT > 140 && (g_msgT & 2) ? TK(7) : TK(6));
    const int S = 32, mw = WW / S, mh = WH / S, mx0 = W - mw - 8, my0 = H - mh - 8; barBox(mx0 - 2, my0 - 2, mw + 4, mh + 4);
    for (int j = 0; j < mh; j++) for (int i = 0; i < mw; i++) { int n = 0; for (int q = 4; q < S; q += 8) n += popc(g_solid.get64(i * S, j * S + q) & 0xFFFFFFFFu); FB[(my0 + j) * W + mx0 + i] = j * S + 16 > LAKE ? g_sky[5] : n > 80 ? TK(5) : n > 30 ? TK(4) : TK(1); }
    if (g_heartOn) { int u = mx0 + tclamp((int)g_heart.x / S, 3, mw - 4), v = my0 + tclamp((int)g_heart.y / S, 3, mh - 4); rectFill(u - 2, v - 2, 5, 5, TK(0)); rectFill(u - 1, v - 2, 3, 5, PURE); rectFill(u - 2, v - 1, 5, 3, PURE); u32 c = SPIDER_PAL[g_tick % 69 < 12 ? 11 : 9]; rectFill(u, v - 1, 1, 3, c); rectFill(u - 1, v, 3, 1, c); }
    for (int k = 1; k <= PLAYERS; k++) { int i = (g_self + k) % PLAYERS; Pl& p = g_pl[i]; if (!p.in || p.m.dead) continue; int u = mx0 + tclamp(wrapX(fl(p.m.x)) / S, 1, mw - 2), v = my0 + tclamp(fl(p.m.y) / S, 1, mh - 2); rectFill(u - 1, v - 1, 3, 3, TK(0)); u32 c = HUE_PAL[i][12]; if (i == g_self) { rectFill(u - 1, v - 1, 3, 3, c); pset(u, v, g_tick / 10 & 1 ? PURE : c); } else { pset(u, v, c); pset(u + 1, v, c); pset(u, v + 1, c); pset(u + 1, v + 1, c); } }
    if (g_over) { if (g_winner >= 0 && g_winner < PLAYERS) titleBars(W / 2, 46, g_winner == g_self ? "You win" : fmt("%s wins", g_pl[g_winner].name).c_str(), 3, g_tick / 60.f); scoreBoard(); return; }
    if (g_showScore) scoreBoard(); if (m.dead) return; int up = g_scrY - fl(m.y);
    if (up > 14) { int u = tclamp(fl(m.x) - g_scrX, 14, W - 15), v = u < 275 ? 57 : 4; for (int j = 0; j < 6; j++) rectFill(u - j, v + j, 2 * j + 1, 1, j == 5 ? TK(0) : PURE); textC(u, v + 9, fmt("%d", up).c_str(), TK(7)); }   // above the picture
}
