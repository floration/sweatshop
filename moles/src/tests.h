#pragma once
// Developer self-test (moles.exe --test): no window, no sound. Returns the number of failures.
static int g_fails;
static void expect(bool ok, const char* what) { LOG("%s  %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }
static int g_off, g_pics; static u32 g_used;   // pixels that are none of the 22 colors, pictures looked at, colors seen
static void offPalette() { g_pics++; for (u32 c : FB) { int k = 0; while (k < 22 && PALETTE[k] != c) k++; if (k == 22) g_off++; else g_used |= 1u << k; } }
static void snapCam(float x, float y) { g_camX = tclamp(x - W / 2, 0.f, (float)WW - W); g_camY = tclamp(y - H / 2, -200.f, (float)WH - H); }
static void shot(const char* name) { g_shake = 0; drawWorld(g_tick / 60.f); drawHud(); drawCursor(fl(g_mx) - g_scrX, fl(g_my) - g_scrY); offPalette(); writePNG(fmt("test_results/%s.png", name).c_str(), 0, 0, W, H, 2); }
static double nowUs() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1e6 / f.QuadPart; }
static Input aimAt(float x, float y) { Input in; in.tx = x; in.ty = y; return in; }
static int count(const Mask& m) { int n = 0; for (int y = 0; y < WH; y++) for (int w = 0; w < RW; w++) n += popc(m.r[y][w]); return n; }

// puts the mole in the earth beside a cave, outside its wall; returns the direction to dig (0: no room)
static int beside(const Cave& c) {
    for (int side = -1; side <= 1; side += 2) {
        float x = c.d[0].x, y = c.d[0].y; while (x > 60 && x < WW - 60 && g_fog.countBox(fl(x) - 8, fl(y) - 12, 17, 25)) x += side; x += side * 14;
        if (x < 60 || x > WW - 60 || g_hard.countBox(fl(x) - 24, fl(y) - 12, 49, 25)) continue;
        respawn(); carveDisc(x, y, 9); g_me.x = x; g_me.y = y; return -side;
    }
    return 0;
}

// can a 13x13 box slide from the middle of a cave to right beside the mole?
static bool wayOut(const Cave& c) {
    static u8 seen[WH][WW]; memset(seen, 0, sizeof seen); std::vector<int> q; int x = fl(c.d[0].x), y = fl(c.d[0].y); if (boxHit(x, y, 6, 6)) return false; q.push_back(y * WW + x); seen[y][x] = 1;
    for (size_t i = 0; i < q.size(); i++) {
        x = q[i] % WW; y = q[i] / WW; if (dist((float)x, (float)y, g_me.x, g_me.y) < 4) return true;
        for (int s = 0; s < 4; s++) { int u = x + (s == 0) - (s == 1), v = y + (s == 2) - (s == 3); if (u < 8 || v < 8 || u >= WW - 8 || v >= WH - 8 || seen[v][u] || boxHit(u, v, 6, 6)) continue; seen[v][u] = 1; q.push_back(v * WW + u); }
    }
    return false;
}

static int runTests() {
    strcpy(g_logPath, "test_results/log.txt"); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    // the font: which characters it has, and every one of them big enough to read
    { std::string miss; int lo = 0; for (int c = 1; c < 95; c++) { if (!g_pf.has[c]) miss += (char)(c + 32); for (int y = 0; y < 32; y++) if (g_pf.rows[c][y]) lo = tmax(lo, y); }
      LOG("font: cell %d, capitals on rows %d-%d, lowest row %d, space %d wide, missing: %s", g_pf.h, g_pf.top, g_pf.base, lo, g_pf.adv[0], miss.empty() ? "none" : miss.c_str());
      expect(miss.empty() && g_pf.base - g_pf.top == 7, "font loaded, complete, capitals 8 pixels tall");
      for (int i = 0; i < W * H; i++) FB[i] = INK; const char* L[] = { "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 .,:;!?'\"()+-/%&", "Something lives in here...", "Dark patches in the ground are caves." }; for (int i = 0; i < 5; i++) text(8, 12 + i * 24, L[i], WHITE); writePNG("test_results/51_font.png", 0, 0, 320, 132, 4); }
    double t = nowUs(); newGame(4); LOG("map made in %.0f ms: %d caves, %d enemies, %d crates, %d worms", (nowUs() - t) / 1000, (int)g_caves.size(), (int)g_en.size(), (int)g_crates.size(), (int)g_grubs.size());
    // the bitmap operations against one-pixel-at-a-time versions
    static Mask ref; uint32_t s = 99; bool okDisc = true, okCap = true, okRead = true, okBody = true;
    for (int k = 0; k < 200; k++) {
        ref = g_solid; float x = frange(s, -20, WW + 20.f), y = frange(s, -20, WH + 20.f), r = frange(s, 1, 60), bx = x + frange(s, -90, 90), by = y + frange(s, -90, 90); int n = 0; bool cap = k & 1; if (cap) r *= 0.3f; else { bx = x; by = y; }
        for (int j = tmax(0, (int)(tmin(y, by) - r - 2)); j < tmin(WH, (int)(tmax(y, by) + r + 3)); j++) for (int i = tmax(0, (int)(tmin(x, bx) - r - 2)); i < tmin(WW, (int)(tmax(x, bx) + r + 3)); i++) {
            float dx = i - x, dy = j - y; if (cap) { float ex = bx - x, ey = by - y, u = sat((dx * ex + dy * ey) / tmax(1e-6f, ex * ex + ey * ey)); dx -= ex * u; dy -= ey * u; }
            float d = sqrtf(dx * dx + dy * dy); if (d <= r && ref.get(i, j) && !g_hard.get(i, j)) { ref.r[j][(i >> 6) + 1] &= ~(1ull << (i & 63)); n++; }
        }
        int got = cap ? carveCapsule(x, y, bx, by, r) : carveDisc(x, y, r), diff = 0; for (int j = 0; j < WH; j++) for (int w = 0; w < RW; w++) diff += popc(ref.r[j][w] ^ g_solid.r[j][w]);
        if (diff > 2 || abs(got - n) > 2) (cap ? okCap : okDisc) = false;   // a pixel exactly on the rim may round either way
    }
    for (int k = 0; k < 20000; k++) {
        int x = (int)frange(s, -80, WW + 20.f), y = (int)frange(s, -5, WH + 5.f); u64 v = g_solid.get64(x, y); int b = xrand(s) & 63; if ((v >> b & 1) != (u64)g_solid.get(x + b, y)) okRead = false;
        bool h = false; for (int j = 0; j < 13; j++) for (int i = -BODY_HALF[j]; i <= BODY_HALF[j]; i++) h |= g_solid.get(x + i, y - 6 + j); if (h != bodyHit(x, y)) okBody = false;
    }
    expect(okDisc, "disc carve matches per-pixel"); expect(okCap, "capsule carve matches per-pixel"); expect(okRead, "unaligned 64-pixel reads"); expect(okBody, "13x13 body collision");

    // sealed: on ten maps no cave opens by itself
    { int bad = 0, few = 99, en = 0; for (int g = 0; g < 10; g++) { newGame(50 + g * 13); bad += openCaves(); few = tmin(few, (int)g_caves.size()); en += (int)g_en.size(); } LOG("ten maps: at least %d caves, %d enemies on average", few, en / 10); expect(!bad, "caves stay fogged until opened"); expect(few >= 18, "enough caves"); }
    newGame(4); t = nowUs(); for (int i = 0; i < 1000; i++) openCaves(); LOG("looking for opened caves: %.0f us", (nowUs() - t) / 1000); t = nowUs(); for (int i = 0; i < 200; i++) buildFlow(); LOG("path field: %.0f us", (nowUs() - t) / 200);
    // the soil fog: hidden from the start except around the mole, and digging uncovers a small radius and nothing else
    // (without caves: opening one shows its walls too)
    { newGame(4); g_en.clear(); for (int y = 0; y < WH; y++) for (int w = 0; w < RW; w++) { g_solid.r[y][w] |= g_fog.r[y][w]; g_fog.r[y][w] = g_hide.r[y][w] = 0; } int a = count(g_dark), near_ = 0, far_ = 0; Mask* was = new Mask(g_dark); float px = g_me.x, py = g_me.y; for (int i = 0; i < 160; i++) { Input k = aimAt(g_me.x + 4, g_me.y + 40); k.dig = true; tickGame(k); }
      for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) { if (dist((float)x, (float)y, g_me.x, g_me.y) < SIGHT - SOFT - 1) near_ += g_dark.get(x, y); if (was->get(x, y) && !g_dark.get(x, y)) { float u = tclamp((y - py) / tmax(1.f, g_me.y - py), 0.f, 1.f); if (dist((float)x, (float)y, lerpf(px, g_me.x, u), lerpf(py, g_me.y, u)) > SIGHT + 24) far_++; } }
      delete was; LOG("soil fog: %d pixels hidden at the start, %d after digging, %d hidden beside the mole, %d uncovered far off", a, count(g_dark), near_, far_); expect(a > WW * WH / 2 && !near_ && !far_, "soil is hidden except around the mole"); newGame(4); }
    g_seeAll = true;
    { static u32 big[H * W]; memset(big, 0, sizeof big); for (int ty = 0; ty < 5; ty++) for (int tx = 0; tx < 3; tx++) { drawSky(tx * 640, ty * 360, 0); drawGround(tx * 640, ty * 360, 0); for (int y = 0; y < H; y += 5) for (int x = 0; x < W; x += 5) { int X = (tx * 640 + x) / 5, Y = (ty * 360 + y) / 5; if (Y < H) big[Y * W + X] = FB[y * W + x]; } } memcpy(FB, big, sizeof FB); writePNG("test_results/map.png", 0, 0, 384, 307, 3); }
    g_seeAll = false; snapCam(g_me.x, g_me.y); shot("01_start"); t = nowUs(); for (int i = 0; i < 50; i++) { drawWorld(i * 0.1f); drawHud(); } LOG("drawing a frame: %.2f ms", (nowUs() - t) / 50000);

    // idle: nobody moves on the mole while the caves are shut
    { for (int i = 0; i < 600; i++) tickGame(aimAt(g_me.x + 40, g_me.y)); int up = 0; for (auto& e : g_en) up += e.state != IDLE; expect(!up && g_me.hp == 100 && !g_found, "everything sleeps while the caves are closed"); }
    // digging down from the surface with no time limit
    { float y0 = g_me.y; bool in = false; for (int i = 0; i < 160; i++) { Input k = aimAt(g_me.x + 10, g_me.y + 40); k.dig = true; tickGame(k); in |= bodyHit(fl(g_me.x), fl(g_me.y)); } LOG("dug %.0f down", g_me.y - y0); expect(g_me.y > y0 + 60 && !in, "claws dig"); snapCam(g_me.x, g_me.y); shot("02_dig"); }

    // tunnel toward every cave from out of range: it stays hidden until the mole's radius touches it, then all of it shows, still fogged
    {
        int tried = 0, felt = 0, whole = 0, kept = 0, pics = 0; float lo = 999, hi = 0; newGame(4); int nc = (int)g_caves.size(), start = 0; for (auto& c : g_caves) start += c.felt != 0; int same = count(g_fog) == count(g_hide);
        for (int c = 0; c < nc; c++) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; Cave& cv = g_caves[c]; float x = g_me.x - dir * 56, y = g_me.y; if (x < 60 || x > WW - 60 || g_fog.countBox(fl(x) - 20, fl(y) - 20, 41, 41) || g_hard.countBox(fl(x) - 30, fl(y) - 12, 61, 25)) continue; carveDisc(x, y, 9); g_me.x = x; g_me.y = y;
            auto pixels = [&](const Mask& m) { int n = 0; for (int j = cv.y0; j <= cv.y1; j++) for (int i = cv.x0; i <= cv.x1; i++) n += m.get(i, j) && g_caveId[j][i] == c; return n; };
            auto away = [&] { float d = 999; for (int j = cv.y0; j <= cv.y1; j++) for (int i = cv.x0; i <= cv.x1; i++) if (g_fog.get(i, j) && g_caveId[j][i] == c) d = tmin(d, dist((float)i, (float)j, g_me.x, g_me.y)); return d; };
            if (away() < SIGHT + 2) continue; tried++; int fog = pixels(g_fog); bool pic = pics < 2; if (pic) { snapCam(x + dir * 90, y); shot(fmt("60_near%d_a", pics).c_str()); }
            for (int i = 0; i < 200 && !cv.felt; i++) { Input k = aimAt(g_me.x + dir * 60, g_me.y); k.dig = true; tickGame(k); } if (!cv.felt) { LOG("  cave %d: never noticed", c); continue; } felt++; float d = away(); lo = tmin(lo, d); hi = tmax(hi, d);
            for (int i = 0; i < LIFT_TICKS; i++) { if (pic && i == 8) { snapCam(x + dir * 90, y); shot(fmt("60_near%d_b", pics).c_str()); } tickGame(aimAt(g_me.x + dir * 60, g_me.y)); }
            whole += !pixels(g_hide); kept += pixels(g_fog) == fog && !cv.found; if (pic) { snapCam(x + dir * 90, y); shot(fmt("60_near%d_c", pics).c_str()); pics++; }
        }
        LOG("hidden caves: %d noticed at the start; dug up to %d, noticed %d at %.0f to %.0f pixels, all of it showing in %d, still fogged inside in %d", start, tried, felt, lo, hi, whole, kept);
        expect(same && !start, "every cave is hidden at the start"); expect(tried > 5 && felt == tried && lo > SIGHT - 6 && hi <= SIGHT, "a cave shows when the mole's radius touches it"); expect(whole == tried && kept == tried, "then all of it shows, with the fog still inside");
    }
    // break into every cave: fog lifts, whoever is in there wakes and comes
    {
        int late = 0, tried = 0, lifted = 0, woke = 0, hurtBy = 0, had = 0, buried = 0, pics = 0; int bites[ENEMIES] = {}, met[ENEMIES] = {}; double worst = 0; newGame(4); int nc = (int)g_caves.size();
        for (int c = 0; c < nc; c++) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; tried++; had += g_caves[c].left > 0; bool wide = false, up = false; int hp = 100, foe[ENEMIES] = {}; for (auto& e : g_en) if (e.cave == c) foe[e.kind]++;
            shot("tmp"); if (pics < 5) shot(fmt("3%d_before", c).c_str()); int openAt = -1;
            for (int i = 0; i < 900 && !g_me.dead; i++) {
                Input k = aimAt(g_me.x + dir * 60, g_me.y); k.dig = openAt < 0; double a = nowUs(); tickGame(k); worst = tmax(worst, nowUs() - a); if (g_caves[c].found && openAt < 0) openAt = i;
                for (auto& e : g_en) { if (e.cave == c && e.state != IDLE) up = true; if (e.state == HUNT && boxHit(fl(e.x), fl(e.y), EK[e.kind].hw, EK[e.kind].hh)) buried++; }
                if (openAt >= 0 && i == openAt + LIFT_TICKS) { int left = 0; for (int y = g_caves[c].y0; y <= g_caves[c].y1; y++) for (int x = g_caves[c].x0; x <= g_caves[c].x1; x++) left += g_fog.get(x, y) && g_caveId[y][x] == c; if (left) late++; }
                if (openAt >= 0 && (i == openAt + 4 || i == openAt + 9 || i == openAt + 14 || i == openAt + 70) && pics < 12) { pics++; snapCam(g_me.x + dir * 60, g_me.y); shot(fmt("3%d_open%d", c, i - openAt).c_str()); }
            }
            int fog = 0; for (auto& d : g_caves[c].d) fog += g_fog.get(fl(d.x), fl(d.y)); wide = openAt >= 0 && !fog; hp = g_me.hp; lifted += wide; woke += up; hurtBy += hp < 100;
            for (int e = 0; e < ENEMIES; e++) if (foe[e]) { met[e]++; if (hp < 100) bites[e]++; }
            if (!wide || (g_caves[c].left && !up)) LOG("  cave %d: opened at %d, fogged %d, woke %d, hp %d", c, openAt, fog, up, hp);
        }
        LOG("%d caves dug into: fog lifted in %d, woke %d of %d lived-in, hurt a mole that just stands there in %d; buried ticks %d; slowest tick %.1f ms", tried, lifted, woke, had, hurtBy, buried, worst / 1000);
        for (int e = 0; e < ENEMIES; e++) LOG("  caves with a %s: %d, hurt in %d", EK[e].name, met[e], bites[e]); expect(tried > 10 && lifted == tried, "the fog lifts off the whole cave"); expect(!late, "all of it is gone in 18 ticks"); expect(woke == had, "breaking in wakes them"); expect(hurtBy * 10 >= had * 8, "they really attack");
    }
    // a hole one pixel wide into every cave, in plain earth and with rock all around it, and then the same with shots
    for (int kind = 0; kind < 4; kind++) {
        int tried = 0, was = 0, now = 0; double worst = 0; newGame(4); int nc = (int)g_caves.size();
        for (int c = 0; c < nc; c++) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; int x = fl(g_me.x), y = fl(g_me.y); if (kind > 1) { g_wep = kind == 2 ? W_PEPPER : W_DRILL; }
            if (kind == 1) for (int j = -30; j <= 30; j++) for (int i = 0; i < 60; i++) if (g_solid.get(x + dir * i, y + j)) g_hard.set(x + dir * i, y + j);
            if (kind < 2) for (int i = 0; i < 70 && !g_fog.get(x, y); i++, x += dir) { g_solid.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); g_hard.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); }
            g_en.clear(); if (kind < 2) { was += wayOut(g_caves[c]); if (c == 0) shot(fmt("56_hole%d_before", kind).c_str()); }
            for (int i = 0; i < 400 && !g_caves[c].found; i++) { Input k = aimAt(g_me.x + dir * 60, g_me.y); k.fire = kind > 1 && i % 60 < 30; double a = nowUs(); tickGame(k); worst = tmax(worst, nowUs() - a); }
            if (!g_caves[c].found) continue; tried++; bool ok = wayOut(g_caves[c]); now += ok; if (!ok) LOG("  cave %d: still no way through", c);
            if (c == 0) { for (int i = 0; i < 24; i++) tickGame(aimAt(g_me.x + dir * 60, g_me.y)); shot(fmt("56_hole%d_after", kind).c_str()); }
        }
        static const char* const N[4] = { "one pixel hole", "one pixel hole in rock", "pepper gun", "drill rocket" }; LOG("%s: %d caves opened, passable before %d, after %d; slowest tick %.1f ms", N[kind], tried, was, now, worst / 1000);
        expect(tried > 10 && !was && now == tried, "every opening is wide enough");
    }
    // each kind alone against a standing mole, in a hollow of its own, then against one that shoots back
    for (int kind = 0; kind < ENEMIES; kind++) for (int fight = 0; fight < 2; fight++) {
        newGame(4); g_en.clear(); float cx = 960, cy = 900; auto hollow = [&](float x, float y, float r) { discRows(x, y, r, [&](int j, int a, int b) { spanWords(a, b, [&](int w, u64 m) { g_hard.r[j][w] &= ~m; g_solid.r[j][w] &= ~m; g_fog.r[j][w] &= ~m; }); }); };
        for (int y = 780; y < 1020; y++) for (int x = 760; x < 1160; x++) { g_solid.set(x, y); g_fog.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); g_hide.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); }   // no real cave may run into it
        for (int i = -4; i <= 4; i++) hollow(cx + i * 24, cy, 30); respawn(); g_me.x = cx - 80; g_me.y = cy; Enemy e = {}; e.kind = kind; e.hp = EK[kind].hp; e.x = cx + 80; e.y = cy; e.state = HUNT; e.face = -1; g_caves[0].left = 1; g_en.push_back(e); int i = 0, first = -1; bool pic = false;
        for (; i < 3000 && !g_me.dead && !g_en.empty(); i++) { Input k = aimAt(g_en[0].x, g_en[0].y); k.fire = fight != 0; tickGame(k); if (g_me.hp < 100 && first < 0) first = i; if (!fight && !pic && i == 60) { pic = true; snapCam(cx, cy); shot(fmt("4%d_%s", kind, EK[kind].name).c_str()); } }
        LOG("%s, mole %s: first hurt at %.1f s, ends at %.1f s with %d hp, enemy %s", EK[kind].name, fight ? "shooting" : "standing", first / 60.f, i / 60.f, g_me.hp, g_en.empty() ? "dead" : "alive");
        if (fight) expect(g_en.empty() && !g_me.dead, "a mole that shoots back wins"); else expect(g_me.dead, "a mole that stands there dies");
    }
    // every animal up close: asleep, then awake in four frames
    for (int i = 0; i < W * H; i++) FB[i] = INK;
    for (int k = 0; k < ENEMIES; k++) for (int f = 0; f < 5; f++) drawCritter(k, 20.f + f * 34, 16.f + k * 26, f > 2 ? -1 : 1, f == 4 && k != E_BAT ? .8f : 0, f * 1.3f, f == 0, false);
    drawCrate(190, 20, false, 0); drawCrate(190, 46, true, 0); drawMole(190, 80, 1, 0, 0, -1, 0, false, false); writePNG("test_results/50_animals.png", 0, 0, 210, 110, 5);
    // weapons still open the ground
    for (int w = 0; w <= W_TNT; w++) { newGame(4); g_wep = w; int s0 = count(g_solid); for (int i = 0; i < 500; i++) { Input k = aimAt(g_me.x + 60, g_me.y + 30); k.fire = i < 25; k.press = i == 0; tickGame(k); } int gone = s0 - count(g_solid); LOG("%s removed %d pixels", WNAME[w], gone); expect(gone > 30, "weapon opens the ground"); }
    // dying and coming back
    { g_me.hp = 1; g_me.inv = 0; bite(5, 0); expect(g_me.dead, "dies"); for (int i = 0; i < 80; i++) tickGame(Input()); respawn(); for (int i = 0; i < 60; i++) tickGame(aimAt(g_me.x + 9, g_me.y)); expect(!g_me.dead && g_me.hp == 100 && !bodyHit(fl(g_me.x), fl(g_me.y)), "back on the surface"); }
    newGame(4); g_seeAll = true; g_mode = M_TITLE; g_curX = 320; g_curY = 160; drawMenu(3); offPalette(); writePNG("test_results/00_title.png", 0, 0, W, H, 2); drawWorld(0); g_mode = M_HELP; drawMenu(0); offPalette(); writePNG("test_results/00_help.png", 0, 0, W, H, 2);
    // every layer up close: its main pattern and both kinds of pocket, then what the mole packs and rock
    rectFill(0, 0, W, H, INK); for (int l = 0; l < 10; l++) for (int p = 0; p < 3; p++) for (int y = 0; y < 66; y++) for (int x = 0; x < 58; x++) pset(4 + (l % 5) * 63 + x, 4 + (l / 5) * 70 * 1 + y, LAYER[l].col[pattern(LAYER[l].pat[y / 22], x + 600, y + 700, x / 57.f)]);
    writePNG("test_results/52_patterns.png", 0, 0, 317, 144, 4);
    // every plant up close, the worms, and the sky by itself
    { static u32 sheet[H * W]; for (u32& v : sheet) v = INK; for (size_t i = 0; i < g_plants.size() && i < 10; i++) { int px = tclamp(g_plants[i] - 64, 0, WW - W), py = g_surf[g_plants[i]] - 75; drawSky(px, py, 0); drawGround(px, py, 0); int ox = (int)(i % 5) * 128, oy = (int)(i / 5) * 180, from = tclamp(g_plants[i] - 63 - px, 0, W - 126); for (int y = 0; y < 178; y++) for (int x = 0; x < 126; x++) sheet[(oy + y) * W + ox + x] = FB[y * W + x + from]; }
      memcpy(FB, sheet, sizeof FB); offPalette(); writePNG("test_results/57_plants.png", 0, 0, W, H, 3); }
    for (int k = 0; k < 160 * W; k++) FB[k] = LAYER[1 + (k / W) / 40].col[pattern(LAYER[1 + (k / W) / 40].pat[0], k % W, k / W, 0)]; for (int k = 0; k < 4; k++) for (int f = 0; f < 5; f++) drawWorm(24.f + f * 38, 20.f + k * 40, f & 1 ? 1 : -1, f * 0.45f, k == 3 ? 1.35f : k == 2 ? 0.8f : 1); writePNG("test_results/58_worms.png", 0, 0, 200, 160, 6);
    drawSky(300, 60, 0); offPalette(); writePNG("test_results/59_sky.png", 0, 0, W, 240, 3);
    // one tall slice of the hill, dug through and blasted, at full size
    { static u32 keep[H * W]; for (int k = 0; k < 4; k++) { for (int i = 0; i < 9; i++) { float x = 830.f + i * 34, y = 330.f + k * 300 + sinf(i * 1.3f + k) * 34; carveCapsule(x, y, x + 34, 330.f + k * 300 + sinf((i + 1) * 1.3f + k) * 34, 11); } burnDisc(1000, 330.f + k * 300, 44); carveDisc(1000, 330.f + k * 300, 38); }
      for (int k = 0; k < 4; k++) { drawSky(800, 150 + k * 300, 0); drawGround(800, 150 + k * 300, 0); offPalette(); memcpy(keep, FB, sizeof keep); writePNG(fmt("test_results/53_hill%d.png", k).c_str(), 0, 0, 400, 300, 3); } }
    // tunnels in the two deepest layers, whose colors are the closest to the soil fog
    g_seeAll = false; for (int k = 0; k < 2; k++) { newGame(4); g_me.x = 760; g_me.y = 1080.f + k * 270; carveDisc(g_me.x, g_me.y, 9); for (int i = 0; i < 200; i++) { Input q = aimAt(g_me.x + 40, g_me.y + 8 * sinf(i * .05f)); q.dig = true; tickGame(q); } snapCam(g_me.x - 60, g_me.y); shot(fmt("55_deep%d", k).c_str()); }
    // explosion frames
    g_seeAll = false; { newGame(4); snapCam(g_me.x, g_me.y); blast(g_me.x + 80, g_me.y + 20, 40, 1, 1); for (int i = 0; i < 24; i++) { tickGame(aimAt(g_me.x + 80, g_me.y)); if (i == 1 || i == 7 || i == 14 || i == 20) shot(fmt("54_boom%02d", i).c_str()); } }
    LOG("palette: %d pictures, %d pixels off it, %d of 22 colors used", g_pics, g_off, popc(g_used)); expect(!g_off, "every pixel is one of the 22 colors");
    LOG("%d failures", g_fails); return g_fails;
}
