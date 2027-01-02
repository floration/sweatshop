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
static void drawGib(const Gib& g, int sx, int sy) {   // without color, whoever it was. In the last moments it falls to dust
    float x = nearX(g.x, sx + W / 2.f) - sx, y = g.y - sy, c = cosf(g.rot), s = sinf(g.rot), k = tmin(1.f, g.life / 45.f); if (x < -20 || x > W + 20 || y < -20 || y > H + 20) return; const u32* S = monoPal();
    if (g.style && g.kind != GIB_MEAT) { drawPiece(g.style, g.kind == GIB_SKULL ? -1 : g.kind == GIB_RIB ? -2 : g.part, g.slot, x, y, g.rot, g.r, k, true); return; }
    g_hue = S; switch (g.kind) {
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
    x = nearX(x, sx + W / 2.f) - sx; y -= sy; if (x < -20 || x > W + 20 || y < -20 || y > H + 20) return; const int beat = fuse > 75 ? 20 : fuse > 40 ? 10 : 5; const bool on = kind == W_GRENADE && fuse % beat < (beat + 1) / 2;   // a grenade blinks, faster and faster
    if (on) glow(x, y, 17, HUE_PAL[slot][10], .6f); drawShot(kind == W_GRENADE ? W_GRENADE : W_ROCKET, x, y, a, (float)g_tick, slot, on);
}
static void drawNail(const Nail& n, int sx, int sy) {   // a forged nail with a hot tip, and its trail in the color of whoever shot it
    float d = n.t * NAIL_V, e = tmin(d + 15, n.len); const u32* S = HUE_PAL[n.slot]; float x = n.x - sx, y = n.y - sy;
    // the smoke it leaves: one thin line of loose pixels, which drifts apart, rises a little and thins out until it is gone, the oldest end first
    { const int seed = (int)(n.x * 13 + n.y * 7 + n.c * 977); const float far_ = tmin(d, n.len); for (float u = 4; u < far_; u += 1) {
        const float age = n.t - u / NAIL_V; if (age >= NAIL_SMOKE) continue; const float k = age / NAIL_SMOKE, wob = (vnoise(u / 11.f, seed * .37f, 61) - .5f) * (1.5f + age * .55f), px = x + n.c * u - n.s * wob, py = y + n.s * u + n.c * wob - age * .16f; if (px < 0 || px >= W || py < 0 || py >= H) continue;
        const u32 h = hash2((int)u, seed); if ((h & 255) / 255.f > (1 - k) * (1 - k) * .85f) continue; const u32 c = S[k < .15f ? 9 : k < .5f ? 7 : 6]; pset(fl(px), fl(py), c); if (k < .3f && (h >> 8 & 3) == 0) pset(fl(px), fl(py) - 1, c); } }
    if (d >= n.len) return; auto L = [&](float a, float b, float t, u32 c) { a = tmax(a, 0.f); if (b > a) lineThick(x + n.c * a, y + n.s * a, x + n.c * b, y + n.s * b, t, c); };
    L(d - 30, d, 1, S[7]); L(d - 16, d, 1.4f, S[9]); L(d - 1, e + 1, 4.6f, METAL[0][0]); L(d, e, 2.6f, METAL[0][4]); L(d, e - 4, 1, METAL[0][6]); L(d - 1, d + 2, 5.4f, METAL[0][2]); L(e - 4, e + 1, 2, S[11]); L(e - 2, e + 1, 1.2f, S[0]);
}
// The smoke of rockets and grenades, painted the way the clouds of the sky are (clouds.h), only thinner and in small bubbles: every
// puff is one flat dark tone, and what shows it is the light on its upper right edge, a bright line with a softer one inside. The newer
// ones lie over the older ones, so a trail is one mass with many small arcs in it. Hot at the shot, darker as it gets old and shrinks
static void drawSmoke(int sx, int sy) {
    for (auto& p : g_puffs) {
        const float u = p.t / (float)p.life, r = p.r * (.5f + .5f * sat(u / .18f)) * (1 - .85f * smooth01(.6f, 1, u)), x = p.x - sx, y = p.y - sy; if (r < .6f || x < -8 || x > W + 8 || y < -8 || y > H + 8) continue;
        const u32* S = HUE_PAL[p.slot]; const int age = u < .10f ? 0 : u < .55f ? 1 : 2, body = age == 0 ? 9 : age == 1 ? 7 : 6, mid = age == 0 ? 10 : age == 1 ? 9 : 8, rim = age == 0 ? 0 : age == 1 ? 11 : 10, cx = fl(x), cy = fl(y), R = (int)ceilf(r);
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
            float dx = cx + i + .5f - x, dy = cy + j + .5f - y, d = sqrtf(dx * dx + dy * dy); if (d > r) continue; float in = r - d, lit = (dx * .34f - dy * .94f) / tmax(d, .01f), w = r * .72f * smooth01(-.35f, .7f, lit);
            int k = body; if (w > .45f) { if (in < w * .5f) k = rim; else if (in < w) k = mid; } else if (in < 1 && lit < -.45f && r > 1.6f) k = body - 2;   // the underside, away from the light, is a dark line
            pset(cx + i, cy + j, S[k]); }
    }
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
// What a railgun leaves behind: a white core that is gone at once, and along it the spine of a centipede, whose iron legs spread out. Then its segments go out in order, starting at the mouth
static void drawBeam(const Beam& b, int sx, int sy) {
    const u32* S = HUE_PAL[b.slot]; float x = b.x - sx, y = b.y - sy, l = tmax(1.f, sqrtf(b.dx * b.dx + b.dy * b.dy)), c = b.dx / l, s = b.dy / l, k = b.t / 30.f;
    auto at = [&](float u, float v, float& X, float& Y) { v += railOff(u, b.ph); X = x + c * u - s * v; Y = y + s * u + c * v; };   // it winds: the same wave that is burned into the ground
    if (b.t < 16) { float w = 1 - b.t / 16.f; for (int pass = 0; pass < 3; pass++) { if (pass == 2 && w <= .25f) break; float ax, ay; at(0, 0, ax, ay); for (float u = 6;; u += 6) { float bx, by; at(tmin(u, l), 0, bx, by); lineThick(ax, ay, bx, by, (pass == 0 ? 7.5f : pass == 1 ? 5 : 2.6f) * w, pass == 0 ? S[8] : pass == 1 ? S[11] : S[0]); ax = bx; ay = by; if (u >= l) break; } } }
    // the segments go one after the other, from the mouth to the far end
    const float grow = tmin(1.f, .55f + b.t * .07f); const int n = (int)((l - 8) / 9); for (int i = 0; i < n; i++) {
        float d = 10 + i * 9.f; if (i + .5f < (k * 1.25f - .25f) * n) continue;
        for (int side = -1; side <= 1; side += 2) { float w = sinf(i * .9f + b.t * .35f + side) * 1.4f, r = grow * (1 + .25f * k), ax, ay, bx, by, ex, ey; at(d, side * 1.5f, ax, ay); at(d + 3 + w, side * 6.5f * r, bx, by); at(d - 3.5f + w, side * 12.5f * r, ex, ey); for (int pass = 0; pass < 2; pass++) { lineThick(ax, ay, bx, by, pass ? 1.5f : 3.4f, pass ? METAL[0][k < .4f ? 5 : 4] : METAL[0][0]); lineThick(bx, by, ex, ey, pass ? 1.1f : 2.8f, pass ? S[k < .3f ? 11 : k < .6f ? 9 : 8] : METAL[0][0]); } }
        if (b.t > 4) { float ax, ay, bx, by; at(d - 3, 0, ax, ay); at(d + 3, 0, bx, by); lineThick(ax, ay, bx, by, 5, METAL[0][0]); lineThick(ax, ay, bx, by, 3, METAL[0][k < .5f ? 5 : 3]); at(d + 1, 0, ax, ay); circleFill(ax, ay, 1.3f, S[k < .4f ? 11 : 8]); }
    }
    // its head at the far end, fangs first; it is the last thing to go
    { float hx, hy, ax, ay; at(l + 3 * RAIL_HEAD, 0, hx, hy); at(l - 4, 0, ax, ay); if (hx > -30 && hx < W + 30 && hy > -30 && hy < H + 30) drawRailHead(hx, hy, atan2f(hy - ay, hx - ax), b.slot, k < .6f ? 0 : k < .85f ? 1 : 2); }
}
// One shot of the laser: a thin line that is white at first and gone after five ticks, with a spark where it ends
static void drawRay(const Ray& b, int sx, int sy) {
    const u32* S = HUE_PAL[b.slot]; const float x = b.x - sx, y = b.y - sy, ex = x + b.dx, ey = y + b.dy; if (b.t < 2) lineThick(x, y, ex, ey, 3, S[b.t ? 9 : 11]); lineThick(x, y, ex, ey, 1, b.t < 2 ? S[0] : b.t < 3 ? S[11] : b.t < 4 ? S[9] : S[7]);
    if (b.t < 3) { const float r = 2.6f - b.t * .7f; circleFill(ex, ey, r, S[11]); circleFill(ex, ey, r * .5f, S[0]); }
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
static void drawHeartAt(float X, float Y, float time, float z, bool shine = true) {
    float t = fmodf(time, 1.15f), beat = expf(-t * 9) * sinf(tmin(1.f, t * 14) * PI * .5f) + (t > .22f ? .6f * expf(-(t - .22f) * 10) * sinf(tmin(1.f, (t - .22f) * 14) * PI * .5f) : 0), s = z * (1 + beat * .17f); const u32* S = SPIDER_PAL; int cx = fl(X), cy = fl(Y), R = (int)(15 * s) + 2, q;
    if (shine) glow(X, Y, 19 * z + beat * 8, S[10], .30f + beat * .5f);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float x = (i + .5f) / s, y = (j + .5f) / s, d = heartShape(x, y, q); if (d > 1.15f / s) continue; if (d > 0) { pset(cx + i, cy + j, S[3]); continue; } if (q == 3) { pset(cx + i, cy + j, S[4]); continue; }
        int q2; float gx = heartShape(x + .6f, y, q2) - heartShape(x - .6f, y, q2), gy = heartShape(x, y + .6f, q2) - heartShape(x, y - .6f, q2), in = sat(-d / (q == 2 ? 2.f : 5.f)), v = .52f - (gx * .28f + gy * .36f) * (1 - in * .75f) + (q == 1 ? -.10f : 0);
        if (!q) { float g = fabsf(x - y * .42f + .6f + sinf(y * .9f) * .6f), g2 = fabsf(y - x * .55f - 3.4f + sinf(x * 1.1f) * .7f), m = vnoise(x * .9f + 40, (y - x) * .35f + 40, 88); v += (m - .5f) * .34f; if (g < .55f) v = 1.25f - bayer8(i & 7, j & 7) / 210.f; else if (g < 1.5f) v -= .20f; else if (x > 0 && g2 < .5f) v -= .34f; if (y < -2.2f && m > .44f) v = 1.12f; }
        else if (q == 2) v = v * .8f + .30f;
        u32 c; if (v >= 1) c = v > 1.18f ? S[1] : S[2]; else c = S[tclamp(4 + (int)(v * 7.2f + bayer8(cx + i, cy + j) / 64.f * .9f), 4, 11)]; if (!q && in > .25f) { float hx = x + 4.4f, hy = y + .8f; if (hx * hx * 1.6f + hy * hy < 1.1f) c = S[0]; } pset(cx + i, cy + j, c); }
}
// The glow behind everything that can be picked up: dithered, a shade duller than the thing itself, and it fills its ring
static void itemGlow(float x, float y, u32 c, float time, float ph) {
    const float k = .78f + .14f * sinf(time * 3 + ph); const int X = fl(x), Y = fl(y); for (int j = -25; j <= 25; j++) for (int i = -25; i <= 25; i++) { const float d = sqrtf((i + .5f) * (i + .5f) + (j + .5f) * (j + .5f)); if (d < 24.5f) pblend(X + i, Y + j, c, (1 - d / 33) * k); } }
static void drawHeart(int sx, int sy, float time) { if (!g_heartOn) return; float x = nearX(g_heart.x, sx + W / 2.f) - sx, y = g_heart.y - sy; if (x < -50 || x > W + 50 || y < -50 || y > H + 50) return; y += 1 + (g_heartCave ? 0 : sinf(time * 1.7f) * 2); itemGlow(x, y, SPIDER_PAL[8], time, 0); drawFrame(x, y, time, .4f); drawHeartAt(x, y, time, .86f * ITEM_BIG, false); }
static void drawItems(int sx, int sy, float time) {
    for (auto& q : g_items) { if (!q.on) continue; float x = nearX(q.x, sx + W / 2.f) - sx, y = q.y - sy + sinf(time * 2 + q.x) * 2; if (x < -50 || x > W + 50 || y < -50 || y > H + 50) continue; bool heal = q.kind == IT_HEAL; itemGlow(x, y, heal ? SPIDER_PAL[8] : HUE_PAL[2][8], time, q.x); drawFrame(x, y, time, q.x * .013f); if (heal) drawPhial(x, y, time); else drawSpur(x, y, time); }
}
static void drawPlayers(int sx, int sy) {
    for (auto& g : g_gibs) drawGib(g, sx, sy);
    for (int i = 0; i < PLAYERS; i++) for (auto& f : g_pl[i].shots) drawArm(f.w.kind, i, f.x, f.y, f.w.ang / 256.f * TAU, f.w.fuse, sx, sy);
    for (auto& p : g_proj) if (p.age > 1) drawArm(p.kind, p.owner, p.x, p.y, p.kind == W_GRENADE ? p.rot : atan2f(p.vy, p.vx), p.fuse, sx, sy);
    for (int k = 1; k <= PLAYERS; k++) {   // yourself last, so that you are in front
        int i = (g_self + k) % PLAYERS; Pl& p = g_pl[i]; Mole& m = p.m; if (!p.in || (m.dead && p.how != BY_LAKE) || (p.safe && p.drop <= 0 && (p.safe / 4 & 1))) continue; float x = m.x - sx, y = m.y - sy; if (x < -170 || x > W + 170 || y < -170 || y > H + 170) continue;
        float aim = p.bot && p.mine ? (p.kick > .1f ? p.b.sa : p.b.a) : p.aim; g_hue = HUE_PAL[i]; g_sawRun = m.dig >= 0 && !m.dead; drawBody(styleOf(p), p.body, (float)sx, (float)sy, true, aim, m.dig >= 0 ? .5f + .5f * sinf(m.dig * TAU) : 0.f, p.kick, p.spit, p.heat, (g_tick + i * 37) % 190 < 6, m.flash > 4, g_tick / 60.f + i); g_sawRun = false; g_hue = SPIDER_PAL;
        if (i == g_self || m.dead) continue; if (!p.bot) textC(fl(x), fl(y) - 34, p.name, HUE_PAL[i][12]); if (m.hp != HEALTH) { int w = tmax(HEALTH, m.hp) * 22 / HEALTH; rectFill(fl(x) - w / 2 - 1, fl(y) - 20, w + 2, 4, HUE_PAL[i][3]); rectFill(fl(x) - w / 2, fl(y) - 19, tmax(1, m.hp * 22 / HEALTH), 2, HUE_PAL[i][12]); }
    }
}

// ---- what is written on the screen ----
static std::vector<int> ranking() { std::vector<int> o; for (int i = 0; i < PLAYERS; i++) if (g_pl[i].in) o.push_back(i); std::stable_sort(o.begin(), o.end(), [](int a, int b) { return g_pl[a].frags != g_pl[b].frags ? g_pl[a].frags > g_pl[b].frags : g_pl[a].deaths < g_pl[b].deaths; }); return o; }
static void scoreBoard() {
    auto o = ranking(); const int BW = 300, x = W / 2 - BW / 2, h = 46 + (int)o.size() * 17, y = H / 2 - h / 2 + 10; barBox(x, y, BW, h); text(x + 14, y + 9, fmt("%s, first to %d", mapName(g_isleMap), g_limit).c_str(), TK(7)); text(x + 190, y + 26, "Kills", TK(6)); text(x + 240, y + 26, "Deaths", TK(6)); int r = y + 42;
    for (int i : o) { Pl& p = g_pl[i]; if (i == g_self) rectFill(x + 4, r - 3, BW - 8, 16, TK(2)); rectFill(x + 12, r, 9, 9, HUE_PAL[i][12]); text(x + 28, r, fmt(p.bot ? "%s (bot)" : "%s", p.name).c_str(), HUE_PAL[i][12]); text(x + 202, r, fmt("%d", p.frags).c_str(), TK(7)); text(x + 256, r, fmt("%d", p.deaths).c_str(), TK(7)); r += 17; }
}
// The health bar of g_bar's kind (forge.h). What a hit takes stays lit for a moment; above 100 the bar fills a second time, white hot.
// It is forged again only when something about it has changed, ten times a second at most for its breathing
// With little health left its legs twitch, twenty times a second. panic: see panicOf
static void healthBar(int x, int y, int hp, int slot, float time, float panic) {
    static float shown = -1, was = 0; static int tick = 0; static u32 key = ~0u; static Stamp s; const float want = (float)tclamp(hp, 0, HEALTH_MAX); int steps = tclamp(g_tick - tick, 0, 60); tick = g_tick; if (shown < 0 || g_tick < 2) shown = was = want;
    for (; steps > 0; steps--) { shown = want < shown ? want : tmin(want, shown + 3); was = was > shown ? tmax(shown, was - 1.2f) : shown; }
    const float rate = panic > 0 ? 20.f : 10.f; const int beat = (int)(time * rate) % 1000; const u32 k = ((((u32)shown * 256 + (u32)was) * 1000 + beat) * 8 + slot) * BARS + g_bar; if (k != key) { key = k; Fill q = { tmin(1.f, shown / HEALTH), tmin(1.f, was / HEALTH), tmax(0.f, (shown - HEALTH) / (HEALTH_MAX - HEALTH)), panic }; makeBar(g_forge, g_bar, q, beat / rate); g_forge.shade(s, slot, g_bar * 9); }
    s.draw(x, y);
}
// The weapons, each in a plate of its own. The rod below fills up until the weapon can shoot again; then it flares and the weapon glows
static void weaponSlots(const Pl& me, int slot) {
    static int was[WEAPONS], flare[WEAPONS]; const u32* S = HUE_PAL[slot]; const int cy = H - 30;
    for (int i = 0; i < WEAPONS; i++) {
        const bool on = me.wep == i; const int cx = W / 2 + i * SLOT_W - SLOT_W * (WEAPONS - 1) / 2; float u = 1 - me.cool[i] / (float)RELOAD[i]; if (on && me.draw) u = tmin(u, 1 - me.draw / (float)DRAW); const bool ready = u >= 1;
        if (ready && was[i] && RELOAD[i] > 9) flare[i] = g_tick + (RELOAD[i] > 30 ? 9 : 4); was[i] = !ready; const bool lit = g_tick < flare[i] && flare[i] - g_tick < 10;
        drawSlot(cx, cy, slot, i, on, g_tick / 60.f); drawIcon(i, cx, cy - 3, slot, ready); const int w = (int)(ROD * sat(u)); for (int j = 0; j < 3; j++) rectFill(cx - ROD / 2, cy + 11 + j, w, 1, lit ? S[0] : ready ? S[j ? 12 - j * 2 : 0] : S[j ? 9 - j : 9]); if (!ready && w > 1) rectFill(cx - ROD / 2 + w - 2, cy + 11, 2, 3, S[0]); }
}
// Where the others are whose heads are outside of the picture, the shorter way around the map, and where the heart is while it can be
// taken. The pointers run along a path with round corners. The further away, the smaller and darker; the closest are in front
static const float NEAR_BY = 450, FAR_OFF = 1700;   // pixels: as big and bright as they get, and as small and dark
static int pointLevel(float d, int was) { float u = (1 - sat((d - NEAR_BY) / (FAR_OFF - NEAR_BY))) * (POINT_LV - 1); return was >= 0 && fabsf(u - was) < .65f ? was : (int)(u + .5f); }   // doesn't flicker between two sizes
static void pointers(const Pl& me) {
    static float ang[PLAYERS + 1]; static int seen[PLAYERS + 1], lvl[PLAYERS + 1]; const float A = W / 2.f - 25, B = H / 2.f - 25, N = 3.2f, mx = g_scrX + W / 2.f, my = g_scrY + H / 2.f; struct Show { float x, y, a; int who, lv; } show[PLAYERS + 1]; int n = 0;
    for (int i = PLAYERS; i >= 0; i--) {
        float tx, ty; if (i == PLAYERS) { if (!g_heartOn) continue; tx = g_heart.x; ty = g_heart.y; } else { const Pl& p = g_pl[i]; if (i == g_self || !p.in || p.m.dead) continue; tx = p.m.x; ty = p.m.y; } float dx = nearX(tx, me.m.x) - mx, dy = ty - my; if (fabsf(dx) < W / 2 + 4 && fabsf(dy) < H / 2 + 4) continue;
        float a = atan2f(dy, dx); int gap = g_tick - seen[i]; const bool fresh = gap < 0 || gap > 3; lvl[i] = pointLevel(apart(tx, ty, me.m.x, me.m.y), fresh ? -1 : lvl[i]); if (fresh) ang[i] = a; else ang[i] = wrapAngle(ang[i] + wrapAngle(a - ang[i]) * (1 - powf(.72f, (float)gap))); seen[i] = g_tick; a = ang[i];
        float c = cosf(a), s = sinf(a), r = powf(powf(fabsf(c) / A, N) + powf(fabsf(s) / B, N), -1 / N); show[n++] = { W / 2 + c * r, H / 2 + s * r, a, i, lvl[i] }; }
    for (int lv = 0; lv < POINT_LV; lv++) for (int k = 0; k < n; k++) { const Show& q = show[k]; if (q.lv != lv) continue; if (q.who < PLAYERS) { drawPointer(q.x, q.y, q.a, q.who, lv); continue; } drawHeartPointer(q.x, q.y, q.a, lv); drawHeartAt(q.x, q.y, g_tick / 60.f, .6f * pointSize(lv), false); }
}
// ---- dying ----
// The health bar and the weapon slots of whoever dies break off the screen: the bar in slices, every slot by itself. They are struck,
// hang there shaking for a moment, hop up, each to its own side and turning, and then fall out of the picture, heavy
struct Shard { Stamp s; float x, y, vx, vy, a, va; int wait; };
static std::vector<Shard> g_shards;
static void drawTurned(const Stamp& s, float cx, float cy, float a) {
    const float c = cosf(a), sn = sinf(a); const int R = (int)(sqrtf((float)(s.w * s.w + s.h * s.h)) / 2) + 1, X = fl(cx), Y = fl(cy);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const int u = (int)floorf(i * c + j * sn + s.w / 2.f), v = (int)floorf(-i * sn + j * c + s.h / 2.f); if ((unsigned)u >= (unsigned)s.w || (unsigned)v >= (unsigned)s.h) continue; const u32 q = s.px[v * s.w + u]; if (q != CLEAR) pset(X + i, Y + j, q); }
}
static void hudBreak(const Pl& me) {
    g_shards.clear(); static u32 keep[H * W]; memcpy(keep, FB, sizeof keep); const u32 KEY = 0x00FE01FDu; for (int i = 0; i < H * W; i++) FB[i] = KEY;
    healthBar(4, 3, 0, g_self, g_tick / 60.f, 0); if (!g_over) weaponSlots(me, g_self); int idx = 0;
    auto cut = [&](int x0, int y0, int w, int h, float heavy) {
        Shard q; q.s.w = w; q.s.h = h; q.s.px.assign(w * h, CLEAR); int n = 0; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { const int X = x0 + i, Y = y0 + j; if ((unsigned)X >= (unsigned)W || (unsigned)Y >= (unsigned)H || FB[Y * W + X] == KEY) continue; q.s.px[j * w + i] = FB[Y * W + X]; n++; } if (n < 6) return;
        auto r = [&](int k) { return (hash2(g_tick * 31 + idx * 977, k * 131 + idx) & 1023) / 1023.f; }; const float side = r(0) < .5f ? -1.f : 1.f;
        q.x = x0 + w / 2.f; q.y = y0 + h / 2.f; q.vx = side * (.5f + 2.6f * r(1)) / heavy; q.vy = -(3.6f + 3.6f * r(2)) / heavy; q.a = 0; q.va = side * (.03f + .09f * r(3)); q.wait = 9 + (int)(r(4) * 9); g_shards.push_back(q); idx++; };
    for (int x = 0; x < 315; x += 15) cut(x, 0, 15, 66, 1); for (int i = 0; i < WEAPONS; i++) cut(W / 2 + i * SLOT_W - SLOT_W * (WEAPONS - 1) / 2 - 31, H - 60, 62, 60, 1.25f);
    memcpy(FB, keep, sizeof keep); g_shake = tmax(g_shake, 8.f);
}
static void shards() {
    static int last = 0; int steps = tclamp(g_tick - last, 0, 4); last = g_tick;
    for (; steps > 0; steps--) { size_t n = 0; for (auto& q : g_shards) { if (q.wait > 0) q.wait--; else { q.vy += .42f; q.x += q.vx; q.y += q.vy; q.a += q.va; } if (q.y < H + 60) g_shards[n++] = q; } g_shards.resize(n); }
    for (auto& q : g_shards) { if (q.wait > 0) { const u32 h = hash2(g_tick, (int)q.x); q.s.draw(fl(q.x) - q.s.w / 2 + (int)(h % 3) - 1, fl(q.y) - q.s.h / 2 + (int)(h >> 4 & 1)); } else drawTurned(q.s, q.x, q.y, q.a); }
}
// And their picture loses its colors: everything turns to the greys of the iron, with a ghost of itself to the left and to the right,
// fine lines, grain, and stripes that are torn sideways and jump. Hardest in the first moment
static void deathScreen(int t) {
    static u32 src[H * W]; static int off[H]; memcpy(src, FB, sizeof src); const float hit = expf(-t / 16.f); const int bucket = g_tick / 3, split = 2 + (int)(7 * hit + .5f) + (hash2(bucket / 5, 71) % 6 == 0 ? 3 : 0);
    memset(off, 0, sizeof off); const int bands = 2 + (int)(9 * hit) + (hash2(bucket / 4, 5) % 4 == 0 ? 5 : 0);
    for (int k = 0; k < bands; k++) { const u32 h = hash2(bucket * 131 + k, 977 + k * 7); const int y0 = (int)(h % H), n = 2 + (int)((h >> 10) % (k % 3 ? 7 : 22)), d = (int)(((int)(h >> 16 & 63) - 31) * (.35f + 1.4f * hit)); for (int y = y0; y < tmin(H, y0 + n); y++) off[y] += d; }
    const int roll = hash2(bucket / 2, 313) % 17 == 0 ? (int)(hash2(bucket, 9) % 9) - 4 : 0;
    par(H / 30, [&](int part) { for (int y = part * 30; y < part * 30 + 30; y++) {
        const u32* row = &src[tclamp(y + roll, 0, H - 1) * W]; const bool tear = hash2(y, bucket * 7 + 3) % 233 == 0;
        for (int x = 0; x < W; x++) {
            const int sx = ((x + off[y]) % W + W) % W; float v = monoLevel(row[sx]) * .62f + monoLevel(row[tmax(0, sx - split)]) * .36f + monoLevel(row[tmin(W - 1, sx + split)]) * .22f; if (y & 1) v -= .3f;
            const u32 g = hash2(x + bucket * 57, y * 3 + bucket); if ((g & 31) == 0) v += g >> 5 & 1 ? 1.f : -1.f; if (tear) v = 3.f + (g >> 8 & 3);
            FB[y * W + x] = METAL[0][tclamp((int)(v + bayer8(x, y) / 64.f * .9f), 0, 7)]; } } });
}
static void isleHud0() {
    Pl& me = g_pl[g_self]; Mole& m = me.m; if (!me.in) { textC(W / 2, H / 2 - 20, "Waiting for the host", TK(7)); return; }
    { static bool broke = false; const bool dying = m.dead && me.how != BY_NOTHING; if (dying && !broke) hudBreak(me); if (!dying) g_shards.clear(); broke = dying;   // BY_NOTHING: still waiting for the first start
      if (dying) shards(); else { healthBar(4, 3, tclamp(m.hp, 0, HEALTH_MAX), g_self, g_tick / 60.f, panicOf(me)); if (!g_over) weaponSlots(me, g_self); } } if (!g_over && !m.dead) pointers(me);
    // your score and the best of the others, then what has happened
    auto o = ranking(); int y = 10, lines = 0; for (int i : o) { if (i != g_self && (lines || o.size() < 2)) continue; if (i != g_self) lines = 1; std::string s = fmt("%s %d", i == g_self ? "You" : g_pl[i].name, g_pl[i].frags); text(W - 12 - textW(s.c_str()), y, s.c_str(), HUE_PAL[i][12]); y += 15; } { std::string s = fmt("of %d", g_limit); text(W - 12 - textW(s.c_str()), y, s.c_str(), TK(6)); y += 21; }
    for (auto& f : g_feed) { text(W - 12 - textW(f.s), y, f.s, HUE_PAL[f.who][12]); y += 14; }
    if (g_msgT && !g_over) textC(W / 2, 92, g_msg, g_msgT > 140 && (g_msgT & 2) ? TK(7) : TK(6));
    if (g_over) { if (g_winner >= 0 && g_winner < PLAYERS) titleBars(W / 2, 46, g_winner == g_self ? "You win" : fmt("%s wins", g_pl[g_winner].name).c_str(), 3, g_tick / 60.f); scoreBoard(); return; }
    if (g_showScore) scoreBoard(); if (m.dead) return; int up = g_scrY - fl(m.y);
    // above the picture: one of the pointers in your own color shows where you are. The higher you are, the smaller and darker it is
    static int lv = -1; if (up > 14 && me.drop <= 0) { const int u = tclamp(fl(m.x) - g_scrX, 25, W - 26); lv = pointLevel(NEAR_BY + up * 2.5f, lv); drawPointer((float)u, u < 285 ? 82.f : 25.f, -PI / 2, g_self, lv); } else lv = -1;
}
static void isleHud() { isleHud0(); const Pl& me = g_pl[g_self]; if (me.in && me.m.dead && me.how != BY_NOTHING && !g_over) deathScreen(g_deadT); }
