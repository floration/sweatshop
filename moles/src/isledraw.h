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
    x = nearX(x, sx + W / 2.f) - sx; y -= sy; if (x < -20 || x > W + 20 || y < -20 || y > H + 20) return; if (kind != W_ACORN) { drawItem(W_DRILL, x, y, a, (float)g_tick); return; }
    int beat = fuse > 75 ? 20 : fuse > 40 ? 10 : 5; bool on = fuse % beat < (beat + 1) / 2; const u32* S = HUE_PAL[slot]; drawItem(W_ACORN, x, y, a, (float)g_tick);   // it blinks, faster and faster
    if (on) { circleFill(x, y, 4.6f, S[3]); circleFill(x, y, 3.6f, S[10]); circleFill(x, y, 1.8f, S[0]); }
}
static void drawPlayers(int sx, int sy) {
    for (auto& g : g_gibs) drawGib(g, sx, sy);
    for (int i = 0; i < PLAYERS; i++) for (auto& f : g_pl[i].shots) drawArm(f.w.kind, i, f.x, f.y, f.w.ang / 256.f * TAU, f.w.fuse, sx, sy);
    for (auto& p : g_proj) if (p.age > 1) drawArm(p.kind, p.owner, p.x, p.y, p.kind == W_ACORN ? p.rot : atan2f(p.vy, p.vx), p.fuse, sx, sy);
    for (int k = 1; k <= PLAYERS; k++) {   // yourself last, so that you are in front
        int i = (g_self + k) % PLAYERS; Pl& p = g_pl[i]; Mole& m = p.m; if (!p.in || (m.dead && p.how != BY_LAKE) || (p.safe && (p.safe / 4 & 1))) continue; float x = m.x - sx, y = m.y - sy; if (x < -170 || x > W + 170 || y < -170 || y > H + 170) continue;
        float aim = p.bot && p.mine ? (p.kick > .1f ? p.b.sa : p.b.a) : p.aim; g_hue = HUE_PAL[i]; drawCentipede(p.body, (float)sx, (float)sy, true, aim, tmax(p.kick, m.dig >= 0 ? .5f + .5f * sinf(m.dig * TAU) : 0.f), p.kick, (g_tick + i * 37) % 190 < 6, m.flash > 4, g_tick / 60.f + i); g_hue = SPIDER_PAL;
        if (i == g_self || m.dead) continue; if (!p.bot) textC(fl(x), fl(y) - 34, p.name, HUE_PAL[i][12]); if (m.hp < HEALTH) { rectFill(fl(x) - 12, fl(y) - 20, 24, 4, HUE_PAL[i][3]); rectFill(fl(x) - 11, fl(y) - 19, tmax(1, m.hp * 22 / HEALTH), 2, HUE_PAL[i][12]); }
    }
}

// ---- what is written on the screen ----
static std::vector<int> ranking() { std::vector<int> o; for (int i = 0; i < PLAYERS; i++) if (g_pl[i].in) o.push_back(i); std::stable_sort(o.begin(), o.end(), [](int a, int b) { return g_pl[a].frags != g_pl[b].frags ? g_pl[a].frags > g_pl[b].frags : g_pl[a].deaths < g_pl[b].deaths; }); return o; }
static void scoreBoard() {
    auto o = ranking(); const int BW = 300, x = W / 2 - BW / 2, h = 46 + (int)o.size() * 17, y = H / 2 - h / 2 + 10; barBox(x, y, BW, h); text(x + 14, y + 9, fmt("%s, first to %d", mapName(g_isleMap), g_limit).c_str(), TK(7)); text(x + 190, y + 26, "Kills", TK(6)); text(x + 240, y + 26, "Deaths", TK(6)); int r = y + 42;
    for (int i : o) { Pl& p = g_pl[i]; if (i == g_self) rectFill(x + 4, r - 3, BW - 8, 16, TK(2)); rectFill(x + 12, r, 9, 9, HUE_PAL[i][12]); text(x + 28, r, fmt(p.bot ? "%s (bot)" : "%s", p.name).c_str(), HUE_PAL[i][12]); text(x + 202, r, fmt("%d", p.frags).c_str(), TK(7)); text(x + 256, r, fmt("%d", p.deaths).c_str(), TK(7)); r += 17; }
}
static void isleHud() {
    Pl& me = g_pl[g_self]; Mole& m = me.m; if (!me.in) { textC(W / 2, H / 2 - 20, "Waiting for the host", TK(7)); return; }
    float x = speedOf(m) / EAT0; const int BW = 152; barBox(8, 8, BW, 13); int w = tclamp((int)(x / 6 * (BW - 2)), 0, BW - 2); static const u32 HOT[4] = { SKY_PAL[6], SKY_PAL[7], SKY_PAL[8], PURE }; rectFill(9, 9, w, 11, HOT[tclamp((int)(x / 6 * 3.99f), 0, 3)]);
    for (int i = 1; i < 6; i++) rectFill(8 + i * (BW - 1) / 6, 9, 1, 11, TK(0)); text(BW + 15, 10, fmt("x%.1f", x).c_str(), TK(7));
    barBox(8, 24, BW, 13); int hp = m.dead ? 0 : tclamp(m.hp, 0, HEALTH); rectFill(9, 25, hp * (BW - 2) / HEALTH, 11, HUE_PAL[g_self][12]); text(BW + 15, 26, fmt("%d", hp).c_str(), TK(7));
    // your score and the best of the others, then what has happened
    auto o = ranking(); int y = 10, lines = 0; for (int i : o) { if (i != g_self && (lines || o.size() < 2)) continue; if (i != g_self) lines = 1; std::string s = fmt("%s %d", i == g_self ? "You" : g_pl[i].name, g_pl[i].frags); text(W - 12 - textW(s.c_str()), y, s.c_str(), HUE_PAL[i][12]); y += 15; } { std::string s = fmt("of %d", g_limit); text(W - 12 - textW(s.c_str()), y, s.c_str(), TK(6)); y += 21; }
    for (auto& f : g_feed) { text(W - 12 - textW(f.s), y, f.s, HUE_PAL[f.who][12]); y += 14; }
    if (g_msgT && !g_over) textC(W / 2, 46, g_msg, g_msgT > 140 && (g_msgT & 2) ? TK(7) : TK(6));
    const int S = 32, mw = WW / S, mh = WH / S, mx0 = W - mw - 8, my0 = H - mh - 8; barBox(mx0 - 2, my0 - 2, mw + 4, mh + 4);
    for (int j = 0; j < mh; j++) for (int i = 0; i < mw; i++) { int n = 0; for (int q = 4; q < S; q += 8) n += popc(g_solid.get64(i * S, j * S + q) & 0xFFFFFFFFu); FB[(my0 + j) * W + mx0 + i] = j * S + 16 > LAKE ? g_sky[5] : n > 80 ? TK(5) : n > 30 ? TK(4) : TK(1); }
    for (int k = 1; k <= PLAYERS; k++) { int i = (g_self + k) % PLAYERS; Pl& p = g_pl[i]; if (!p.in || p.m.dead) continue; int u = mx0 + tclamp(wrapX(fl(p.m.x)) / S, 1, mw - 2), v = my0 + tclamp(fl(p.m.y) / S, 1, mh - 2); rectFill(u - 1, v - 1, 3, 3, TK(0)); u32 c = HUE_PAL[i][12]; if (i == g_self) { rectFill(u - 1, v - 1, 3, 3, c); pset(u, v, g_tick / 10 & 1 ? PURE : c); } else { pset(u, v, c); pset(u + 1, v, c); pset(u, v + 1, c); pset(u + 1, v + 1, c); } }
    if (g_over) { if (g_winner >= 0 && g_winner < PLAYERS) titleBars(W / 2, 46, g_winner == g_self ? "You win" : fmt("%s wins", g_pl[g_winner].name).c_str(), 3, g_tick / 60.f); scoreBoard(); return; }
    if (g_showScore) scoreBoard(); if (m.dead) return; int up = g_scrY - fl(m.y);
    if (up > 14) { int u = tclamp(fl(m.x) - g_scrX, 14, W - 15), v = u < 205 ? 41 : 4; for (int j = 0; j < 6; j++) rectFill(u - j, v + j, 2 * j + 1, 1, j == 5 ? TK(0) : PURE); textC(u, v + 9, fmt("%d", up).c_str(), TK(7)); }   // above the picture
}
