#pragma once
// What everything costs, and the acid: it sticks, melts earth but not rock, drips, burns whoever it lands on, and is gone in the end.
static void crop6(const char* name, float wx, float wy) { static u32 keep[H * W]; memcpy(keep, FB, sizeof keep); int x0 = tclamp(fl(wx) - g_scrX - 95, 0, W - 190), y0 = tclamp(fl(wy) - g_scrY - 55, 0, H - 110); for (int y = 0; y < 110; y++) for (int x = 0; x < 190; x++) FB[y * W + x] = keep[(y + y0) * W + x + x0]; writePNG(fmt("test_results/%s.png", name).c_str(), 0, 0, 190, 110, 6); }
static void acidTests() {
    int theme = g_theme; auto use = [](int w, int ticks) { g_wep = w; memset(g_cool, 0, sizeof g_cool); int a = g_me.hp; for (int i = 0; i < ticks; i++) { Input k = aimAt(g_me.x + 90, g_me.y - 60); k.press = i == 0; k.fire = i < 2; tickGame(k); } return a - g_me.hp; };
    for (int t = 0; t < 2; t++) {
        g_theme = 1 - t; newGame(4); g_en.clear(); bool ok = g_me.hp == 1000; std::string s; for (int w = 0; w < WEAPONS; w++) { newGame(4); g_en.clear(); int c = use(w, 12); s += fmt(" %d", c); ok &= c == WCOST[w]; } LOG("a use of each weapon costs:%s", s.c_str()); expect(ok, "1000 health, 10 a shot, 50 for acid, tools free");
        newGame(4); g_en.clear(); g_grubs.clear(); int h = g_me.hp; float y = g_me.y; for (int i = 0; i < 200; i++) { Input k = aimAt(g_me.x, g_me.y + 40); k.dig = true; tickGame(k); } LOG("digging %.0f pixels took %d health", g_me.y - y, h - g_me.hp); expect(h - g_me.hp >= 15 && h - g_me.hp <= 20, "digging costs 1 a stroke");
        g_me.hp = 3; for (int i = 0; i < 100; i++) { Input k = aimAt(g_me.x + 40, g_me.y + 10); k.dig = true; tickGame(k); } ok = g_me.hp == 1 && !g_me.dead; g_me.hp = 10; ok &= use(W_PEPPER, 5) == 0; g_me.hp = 50; ok &= use(W_ACID, 5) == 0 && g_acid.empty(); expect(ok, "paying can't kill you");
        // the sweep: every tick's drops leave higher than the last, from straight down to 60 degrees, on the mouse's side
        for (int side = -1; side <= 1; side += 2) {
            newGame(4); g_en.clear(); g_me.y -= 80; g_wep = W_ACID; float first = 0, last = -9; bool up = true; int n = 0;
            for (int i = 0; i < SPRAY; i++) { g_me.vx = g_me.vy = 0; Input k = aimAt(g_me.x + side * 80, g_me.y - 5); k.press = k.fire = i == 0; tickGame(k); if (g_acid.size() < PER_TICK) continue; float sum = 0; for (int q = 0; q < PER_TICK; q++) { const Acid& d = g_acid[g_acid.size() - 1 - q]; if (d.on == A_FLY) sum += atan2f(.1f - d.vy, d.vx * side) / PER_TICK; } if (!n++) first = sum; up &= sum > last; last = sum; }
            LOG("spray to the %s: from %.0f to %.0f degrees", side < 0 ? "left" : "right", first * 180 / PI, last * 180 / PI); expect(up && fabsf(first + PI / 2) < .1f && fabsf(last - ARC_UP) < .1f, "acid sweeps up from straight down to 60 degrees");
        }
        // three walls one pixel thick in front of it: earth is cut, rock isn't
        for (int rock = 0; rock < 2; rock++) {
            newGame(4); g_en.clear(); g_me.y -= 90; float x0 = g_me.x, y0 = g_me.y; int past = 0; for (int k = 0; k < 3; k++) for (int j = -70; j <= 50; j++) { int x = fl(x0) + 24 + k * 6, y = fl(y0) + j; g_solid.set(x, y); if (rock) g_hard.set(x, y); } g_wep = W_ACID;
            for (int i = 0; i < 40; i++) { g_me.x = x0; g_me.y = y0; g_me.vx = g_me.vy = 0; Input k = aimAt(x0 + 80, y0); k.press = k.fire = i == 0; tickGame(k); int n = 0; for (auto& d : g_acid) n += d.x > x0 + 38 && d.y < y0 + 50; past = tmax(past, n); if (i == 26 && !rock) { snapCam(x0, y0); if (g_theme) shotB("91_tmp", false); else shot("91_tmp"); crop6(fmt("99_cut%d", g_theme).c_str(), x0 + 40, y0); } }
            LOG("three thin walls of %s: %d drops got past them", rock ? "rock" : "earth", past); expect(rock ? !past : past > 40, rock ? "rock stops the spray" : "the spray cuts through thin bits");
        }
        // sprayed on the ground
        newGame(4); g_en.clear(); g_msgT = 0; for (int j = 0; j < WH; j++) for (int w = 0; w < RW; w++) { g_solid.r[j][w] |= g_fog.r[j][w]; g_fog.r[j][w] = g_hide.r[j][w] = 0; }   // no caves: breaking into one takes rock away too
        Mask* hard = new Mask(g_hard); int earth0 = count(g_solid), at40 = 0, end = 0, most = 0; float ax = g_me.x + 70, ay = g_me.y + 10; g_wep = W_ACID; double worst = 0;
        for (int i = 0; i < 1400 && (i < 40 || !g_acid.empty()); i++) {
            Input k = aimAt(ax, ay); k.press = k.fire = i == 0; double a = nowUs(); tickGame(k); worst = tmax(worst, nowUs() - a); most = tmax(most, (int)g_acid.size()); if (i == 20) at40 =earth0 - count(g_solid); end = i;
            for (int p : { 14, 22, 32, 45, 110, 200, 330 }) if (i == p) { snapCam(g_me.x + 40, g_me.y); if (g_theme) shotB(fmt("99_acid%d_%03d", g_theme, i).c_str()); else shot(fmt("99_acid%d_%03d", g_theme, i).c_str()); crop6(fmt("99_acid%d_%03d_close", g_theme, i).c_str(), ax - 20, ay - 10); }
        }
        int gone = earth0 - count(g_solid); bool rock = true; for (int j = 0; j < WH; j++) rock &= !memcmp(hard->r[j], g_hard.r[j], sizeof g_hard.r[j]); delete hard;
        LOG("acid: %d drops, %d pixels melted after 20 ticks, %d in all, over after %.1f s, slowest tick %.1f ms", most, at40, gone, end / 60.f, worst / 1000); expect(most >= 100 && at40 < gone / 3&& gone > 1500 && end > 200 && end < 800, "acid sticks, then melts through the ground and stops"); expect(rock, "rock doesn't melt");
        // a hollow with a ceiling: it hangs there, drips and lands
        newGame(4); g_en.clear(); g_me.y += 260; g_me.x = 960; for (int k = -3; k <= 3; k++) discRows(g_me.x + k * 24, g_me.y, 44, [&](int j, int a, int b) { spanWords(a, b, [&](int w, u64 m) { g_hard.r[j][w] &= ~m; g_solid.r[j][w] &= ~m; g_fog.r[j][w] &= ~m; }); });
        for (int i = 0; i < 60; i++) tickGame(aimAt(g_me.x + 40, g_me.y - 60)); lightDisc(g_me.x + 40, g_me.y - 40, 90); g_wep = W_ACID; int drips = 0;
        for (int i = 0; i < 260; i++) {
            Input k = aimAt(g_me.x + 30, g_me.y - 60); k.press = k.fire = i == 0; tickGame(k); if (i > 60) for (auto& d : g_acid) drips += d.on == A_FLY;
            if (i == 60 || i == 120 || i == 190) { snapCam(g_me.x + 30, g_me.y - 30); if (g_theme) shotB("91_tmp", false); else shot("91_tmp"); crop6(fmt("99_drip%d_%03d", g_theme, i).c_str(), g_me.x + 40, g_me.y - 40); }
        }
        LOG("drops seen falling off the ceiling: %d", drips); expect(drips > 200, "it drips");
    }
    // people and a hut
    g_theme = 1; newGame(4); int id = 5; Hut& h = g_huts[id]; Cave& c = g_caves[g_caveId[fl(h.y)][fl(h.x)]]; c.lift = 1; for (int t = 0; t < 25; t++) dissolveFog(); int before = c.left, stuck = 0; g_me.x = h.x + 55; g_me.y = h.y - 25; g_wep = W_ACID; lightDisc(h.x, h.y, 120);
    for (int i = 0; i < 420; i++) {
        g_me.hp = 1000; g_me.x = h.x + 55; g_me.y = h.y - 25; Input k = aimAt(h.x, h.y - 6); k.press = k.fire = i % 100 == 0 && i < 300; tickGame(k); int on = 0; for (auto& d : g_acid) on += d.on == A_ENEMY; stuck = tmax(stuck, on);
        if (i == 30 || i == 80) { snapCam(h.x + 20, h.y); g_msgT = 0; shotB("91_tmp"); crop6(fmt("99_burn_%03d", i).c_str(), h.x + 10, h.y - 5); }
    }
    LOG("acid on a hut: %d hp left, %d of %d people dead, at most %d drops on people", h.hp, before - c.left, before, stuck); expect(h.hp <= 0 && before - c.left > 2 && stuck, "acid eats huts and people");
    g_theme = theme; newGame(4);
}
