#pragma once
// Developer self-test (moles.exe --test): no window, no sound. Returns the number of failures.
static int g_fails;
static void expect(bool ok, const char* what) { LOG("%s  %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }
static void shot(const char* name) { g_shake = 0; drawWorld(g_tick / 60.f); drawLabels(); drawHud(-1, -1); drawCursor(fl(g_mx) - g_scrX, fl(g_my) - g_scrY); writePNG(fmt("test_results/%s.png", name).c_str(), 0, 0, W, H, 2); }
static double nowUs() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1e6 / f.QuadPart; }
static void park() { g_cpu[0] = g_cpu[1] = false; g_phase = PH_TURN; g_pt = 0; g_turnT = TURN_TICKS; }
static Input aimAt(float x, float y) { Input in; in.tx = x; in.ty = y; return in; }
static void run(Input in, int n) { for (int i = 0; i < n; i++) { tickGame(in); in.press = in.jump = false; in.sel = -1; } }
static void snapCam(float x, float y) { g_camX = tclamp(x - W / 2, -60.f, (float)WW - W + 60); g_camY = tclamp(y - H / 2, -260.f, (float)WH - H); }
static int solidCount() { int n = 0; for (int y = 0; y < WH; y++) for (int w = 0; w < RW; w++) n += popc(g_solid.r[y][w]); return n; }

static int runTests() {
    strcpy(g_logPath, "test_results/log.txt"); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    double t = nowUs(); newMatch(4, false, false); LOG("map made in %.0f ms", (nowUs() - t) / 1000);
    // the bitmap operations against one-pixel-at-a-time versions
    static Mask ref; uint32_t s = 99; bool okDisc = true, okCap = true, okRead = true, okBody = true;
    for (int k = 0; k < 300; k++) {
        ref = g_solid; float x = frange(s, -20, WW + 20.f), y = frange(s, -20, WH + 20.f), r = frange(s, 1, 60), bx = x + frange(s, -90, 90), by = y + frange(s, -90, 90); int n = 0; bool cap = k & 1; if (cap) r *= 0.3f;
        for (int j = tmax(0, (int)(tmin(y, by) - r - 2)); j < tmin(WH, (int)(tmax(y, by) + r + 3)); j++) for (int i = tmax(0, (int)(tmin(x, bx) - r - 2)); i < tmin(WW, (int)(tmax(x, bx) + r + 3)); i++) {
            float dx = i - x, dy = j - y; if (cap) { float ex = bx - x, ey = by - y, u = sat((dx * ex + dy * ey) / tmax(1e-6f, ex * ex + ey * ey)); dx -= ex * u; dy -= ey * u; }
            float d = sqrtf(dx * dx + dy * dy); if (d <= r && ref.get(i, j) && !g_hard.get(i, j)) { ref.r[j][(i >> 6) + 1] &= ~(1ull << (i & 63)); n++; }
        }
        int got = cap ? carveCapsule(x, y, bx, by, r) : carveDisc(x, y, r), diff = 0; for (int j = 0; j < WH; j++) for (int w = 0; w < RW; w++) diff += popc(ref.r[j][w] ^ g_solid.r[j][w]);
        if (diff > 2 || abs(got - n) > 2) (cap ? okCap : okDisc) = false;   // a pixel exactly on the rim may round either way
        if (k % 40 == 39) genMap(4 + k);
    }
    for (int k = 0; k < 20000; k++) {
        int x = (int)frange(s, -80, WW + 20.f), y = (int)frange(s, -5, WH + 5.f); u64 v = g_solid.get64(x, y); int b = xrand(s) & 63; if ((v >> b & 1) != (u64)g_solid.get(x + b, y)) okRead = false;
        bool h = false; for (int j = 0; j < 13; j++) for (int i = -BODY_HALF[j]; i <= BODY_HALF[j]; i++) h |= g_solid.get(x + i, y - 6 + j); if (h != bodyHit(x, y)) okBody = false;
    }
    expect(okDisc, "disc carve matches per-pixel"); expect(okCap, "capsule carve matches per-pixel"); expect(okRead, "unaligned 64-pixel reads"); expect(okBody, "13x13 body collision");
    genMap(4); int before = solidCount(), out = 0; for (int i = 0; i < 200; i++) out += carveDisc(300.f + i * 6, 380.f + (i * 37 % 200), 30); expect(before - solidCount() == out, "popcount of dug earth adds up");
    genMap(4); for (int w = 0; w < 2; w++) { float r = w ? 62.f : 31.f; t = nowUs(); for (int i = 0; i < 20000; i++) out += carveDisc(200.f + i % 1500, 350.f + i % 170, r); LOG("crater r=%.0f: %.2f us", r, (nowUs() - t) / 20000); }
    { t = nowUs(); int h = 0; for (int i = 0; i < 1000000; i++) h += bodyHit(200 + i % 1500, 300 + i % 300); LOG("mole collision test: %.1f ns (%d)", (nowUs() - t) / 1000, h & 1); }

    // the map, whole, at a quarter of its size
    newMatch(4, false, false);
    for (int pass = 0; pass < 3; pass++) {
        static u32 big[H * W]; genMap(4 + pass * 11);
        for (int ty = 0; ty < 2; ty++) for (int tx = 0; tx < 3; tx++) { drawSky(tx * 640, ty * 360, 0); drawGround(tx * 640, ty * 360, WH - 34, 0); for (int y = 0; y < H; y += 3) for (int x = 0; x < W; x += 3) { int X = (tx * 640 + x) / 3, Y = (ty * 360 + y) / 3; if (X < W && Y < H) big[Y * W + X] = FB[y * W + x]; } }
        memcpy(FB, big, sizeof FB); writePNG(fmt("test_results/map%d.png", pass).c_str(), 0, 0, 640, 240, 2);
    }

    newMatch(4, false, false); shot("01_ready"); { t = nowUs(); for (int i = 0; i < 50; i++) { drawWorld(i * 0.1f); drawLabels(); drawHud(-1, -1); } LOG("drawing a frame: %.2f ms", (nowUs() - t) / 50000); }
    // walking and jumping never put a mole inside the ground
    { bool in = false; park(); for (int i = 0; i < 1500; i++) { Input k = aimAt(me().x + 50, me().y); k.mx = (i / 200) & 1 ? -1 : 1; k.jump = i % 70 == 0; g_turnT = TURN_TICKS; tickGame(k); if (!me().dead && bodyHit(fl(me().x), fl(me().y))) in = true; } expect(!in, "walking stays out of the ground"); }
    // claws: down, sideways, then up again
    {
        newMatch(4, false, false); while (g_act & 1) nextTurn(); park(); float x0 = me().x, y0 = me().y; Input k; int i0 = g_dugTotal;
        for (int i = 0; i < 130; i++) { k = aimAt(me().x + 8, me().y + 40); k.dig = true; tickGame(k); } float y1 = me().y;
        for (int i = 0; i < 110; i++) { k = aimAt(me().x + 60, me().y + 4); k.dig = true; tickGame(k); } snapCam(me().x, me().y); shot("02_dig"); float x1 = me().x;
        for (int i = 0; i < 90; i++) { k = aimAt(me().x + 15, me().y - 50); k.dig = true; tickGame(k); }
        LOG("dig: down %.0f, across %.0f, up %.0f, %d pixels", y1 - y0, x1 - x0, y1 - me().y, g_dugTotal - i0); expect(y1 - y0 > 40 && me().y < y1 - 30, "digging down and climbing back up"); expect(x1 - x0 > 70, "digging sideways gets past a rock");
        // packing dirt, then the auger
        g_wep = W_PACK; int d0 = g_dirt[g_team]; for (int i = 0; i < 40; i++) { k = aimAt(me().x - 50 + i * 2.5f, me().y - 70); k.fire = true; k.press = i == 0; tickGame(k); } expect(g_dirt[g_team] < d0 || g_dirt[g_team] == 0, "packing spends dirt"); snapCam(me().x, me().y); shot("03_pack");
        g_wep = W_AUGER; k = aimAt(me().x + 80, me().y + 50); k.press = true; int s0 = solidCount(); run(k, 24); snapCam(me().x + 60, me().y); shot("04_auger"); run(aimAt(me().x + 80, me().y + 50), 60); expect(solidCount() < s0 - 1000, "auger bores"); expect(g_phase == PH_TURN, "tools don't end the turn");
    }
    // the rope under a ceiling: hang, swing, stay on
    {
        newMatch(4, false, false); while (g_act & 1) nextTurn(); park(); Mole& m = me(); float gx = m.x, gy = m.y - 190; for (int i = 0; i < 90; i++) for (int j = 0; j < 16; j++) putGround((int)gx + i - 20, (int)gy + j, C(150, 97, 62));
        for (int j = 0; j < 70; j++) for (int i = 0; i < 9; i++) putGround((int)gx + 24 + i, (int)gy + j, C(150, 97, 62));
        g_wep = W_ROPE; Input k = aimAt(m.x + 8, m.y - 100); k.press = true; tickGame(k); bool on = g_rope.on; k.press = false; k.up = true; run(k, 50); k.up = false; float lo = m.x, hi = m.x; size_t wraps = 0; bool in = false;
        for (int i = 0; i < 500; i++) { k = aimAt(m.x + 20, m.y - 60); k.mx = m.vx >= 0 ? 1 : -1; g_turnT = TURN_TICKS; tickGame(k); lo = tmin(lo, m.x); hi = tmax(hi, m.x); if (g_rope.x.size() > wraps) { wraps = g_rope.x.size(); snapCam(m.x, m.y); shot("05_rope"); } if (bodyHit(fl(m.x), fl(m.y))) in = true; }
        LOG("rope: attached %d, still on %d, swung %.0f wide, up to %d anchors", on, g_rope.on, hi - lo, (int)wraps); expect(on && hi - lo > 60 && !in, "rope swings"); expect(wraps > 1, "rope wraps around a corner");
    }
    // every weapon
    for (int w = 0; w <= W_TNT; w++) {
        newMatch(4, false, false); while (g_act & 1) nextTurn(); park(); g_wind = 0; g_wep = w; int f = me().x < WW / 2 ? 1 : -1; int s0 = solidCount(); bool shotDone = false; Input k = aimAt(me().x + 90 * f, me().y - (w == W_PEPPER ? -30 : w == W_DRILL ? 20 : 70)); k.fire = true; k.press = true;
        for (int i = 0; i < 700; i++) { tickGame(k); k.press = w == W_PEPPER && i == 30; if (g_power > 0.55f) k.fire = false; bool drilling = false; for (auto& p : g_proj) drilling |= p.drilling && p.fuse < 45; if (!shotDone && (drilling || (!g_booms.empty() && g_booms[0].t == 7) || (w == W_PEPPER && i == 34))) { shotDone = true; if (!g_booms.empty()) snapCam(g_booms[0].x, g_booms[0].y); shot(fmt("1%d_%s", w, w == W_PEPPER ? "pepper" : w == W_DRILL ? "drill" : w == W_TNT ? "tnt" : w == W_SEED ? "seed" : w == W_ACORN ? "acorn" : "turnip").c_str()); } }
        int gone = s0 - solidCount(); LOG("%s removed %d pixels", WNAME[w], gone); expect(gone > 60, "weapon opens the ground");
    }
    // whole CPU matches
    int wins[3] = {}; for (int g = 0; g < 6; g++) {
        newMatch(100 + g * 17, true, true); int i = 0; bool stuck = false; double worst = 0;
        for (; i < 60 * 60 * 40 && g_phase != PH_OVER; i++) { double a = nowUs(); tickGame(Input()); worst = tmax(worst, nowUs() - a); for (auto& m : g_m) if (!m.dead && bodyHit(fl(m.x), fl(m.y))) stuck = true; if (g == 0 && (i == 1400 || i == 5000 || i == 9000)) shot(fmt("2_match_%d", i).c_str()); }
        LOG("match %d: %s after %d turns, %.1f min, slowest tick %.1f ms", g, g_phase != PH_OVER ? "UNFINISHED" : g_winner < 0 ? "draw" : TEAM_NAME[g_winner], g_round, i / 3600.f, worst / 1000); expect(g_phase == PH_OVER && !stuck, "match finishes, nobody buried"); wins[g_winner + 1]++;
    }
    // digging straight across the map in many places, right through the rocks' neighborhood
    { int good = 0, n = 0; newMatch(4, false, false); for (int k = 0; k < 24; k++) { Mole& m = me(); float x = 300.f + k * 40, y = 470.f + k * 37 % 130; carveDisc(x, y, 10); if (bodyHit(fl(x), fl(y))) continue; m.x = x; m.y = y; m.dead = false; n++; for (int i = 0; i < 300; i++) { park(); Input q = aimAt(m.x + 60, m.y); q.dig = true; tickGame(q); } good += m.x - x > 120; } LOG("long digs: %d of %d got through", good, n); expect(good * 10 >= n * 7, "rocks rarely stop a digging mole"); }
    newMatch(4, false, false); g_mode = M_TITLE; g_curX = 320; g_curY = 160; drawMenu(3); writePNG("test_results/00_title.png", 0, 0, W, H, 2); drawWorld(0); g_mode = M_HELP; drawMenu(0); writePNG("test_results/00_help.png", 0, 0, W, H, 2); LOG("%d failures", g_fails); return g_fails;
}
