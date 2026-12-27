#pragma once
// Included by test.h. Attacks on the rules: each one tries to break the game the way a stubborn player would, and says how far it got.
// How long something that can't be killed needs for the middle of the road, past n towers of one kind. 0: it never got through.
static float holdTime(int type, int a, int b, int c, int n, int foe) {
    startGame(0, 1); G.cash = 9e6; G.active = true; G.round = 50; G.q.clear(); G.q.push_back({99999, B_RED, 0}); G.qi = 0; const float L = G.path[0].len;
    for (int i = 0; i < n; i++) { float x, y; pathAt(0, L * (0.47f + 0.012f * i), x, y); Tower t; t.type = type; t.up[0] = a; t.up[1] = b; t.up[2] = c; t.x = x + 46; t.y = y; G.tw.push_back(t); } refreshStats();
    Balloon q = mkBalloon(foe, 0, 0, L * 0.25f); q.hp = q.maxHp = 1e15f; G.b.push_back(q); float t = 0;
    while (t < 600) { step(); t += DT; if (G.b.empty()) return t; float far = 0; for (auto& o : G.b) if (o.type == foe) far = tmax(far, o.s); if (far > L * 0.75f) return t; G.lives = G.livesMax; } return 0;
}
// shotsA: every map with nothing on it, four to a picture, and the new screens, clicked through the way a player would.
static void testAttackShots() {
    auto check = [](const char* what, bool ok) { LOG("%s: %s", what, ok ? "ok" : "WRONG"); }; auto click = [](float x, float y) { IN.mx = x; IN.my = y; IN.click = true; frame(); IN.mx = -400; };
    for (int p = 0; p * 4 < NMAPS; p++) { g_pr.clear(); X = Xf(); for (int k = 0; k < 4 && p * 4 + k < NMAPS; k++) { startGame(p * 4 + k, 0); Push q(at((k & 1) * 640.f + 5, (k / 2) * 361.f, 0, 0.5f)); drawWorld(7.3f + k, -1, false); } snap(fmt("dress%d", p).c_str()); }
    for (int m : {0, 8, 14}) { startGame(m, 0); G.cash = 9999; g_scr = SC_PLAY; g_place = g_sel = -1; int n = 0; for (float y = 60; y < 660 && n < 3; y += 37) for (float x = 90; x < 900 && n < 3; x += 83) if (canPlace(T_DART, x, y)) { placeTower(T_DART, x, y); n++; x += 200; } G.round = 21; G.lastIncome = 0; frame(); frame(); snap(fmt("bare%d", m).c_str()); }
    {   // nothing under a tower, nothing on the road
        int bad = 0, few = 99, all = 0; for (int m = 0; m < NMAPS; m++) { startGame(m, 0); std::vector<Spot> a, b, c; findSpots(a, c, b); for (auto& s : a) bad += distToPath(s.x, s.y) < 60; for (auto& s : c) bad += distToPath(s.x, s.y) < 46; for (auto& s : b) bad += distToPath(s.x, s.y) < 28; few = tmin(few, (int)a.size()); all += (int)a.size(); LOG("  %-18s %d props, %d stones and tufts along the road", MD[m].name, (int)a.size(), (int)b.size()); } LOG("%d props on %d maps, the fewest %d", all, NMAPS, few); check("nothing lies on the road", !bad);
    }
    // the bell, early: in a mission, and nowhere else
    for (int mis = 0; mis < 2; mis++) {
        const int m = 8; if (mis) startGame(0, 1, m); else startGame(0, 1); g_scr = SC_PLAY; G.cash = 9000; int n = 0; for (float y = 60; y < 660 && n < 6; y += 37) for (float x = 90; x < 900 && n < 6; x += 41) if (canPlace(T_DART, x, y)) { placeTower(T_DART, x, y); n++; } G.round = 6; startRound(); while (G.qi < G.q.size() && G.active) { step(); G.lives = G.livesMax; }
        IN.mx = 1190; IN.my = 580; frame(); IN.mx = 1190; IN.my = 580; frame(); snap(mis ? "call" : "call_none"); const int r0 = G.round, sp = g_speed; const bool can = canCall(); click(1190, 580); if (mis) check("a mission: the button rings it", can && G.round == r0 + 1 && G.active); else { check("a normal game: there it is only the speed button", !can && G.round == r0 && g_speed != sp); IN.key[VK_RETURN] = true; frame(); IN.key[VK_RETURN] = false; check("and Enter does nothing", G.round == r0); } g_speed = 1;
    }
    startGame(0, 2); G.cash = 5000; g_scr = SC_PLAY; placeTower(T_DART, 390, 420); G.round = 29; for (int i = 0; i < 8; i++) frame(); snap("between");
    {   // markets side by side
        startGame(0, 1); G.cash = 9e6; int n = 0; for (float y = 60; y < 660 && n < 3; y += 60) for (float x = 90; x < 900 && n < 3; x += 60) if (canPlace(T_FRUIT, x, y)) { const int k = placeTower(T_FRUIT, x, y); for (int u = 0; u < 3 - n; u++) buyUp(k, 0); n++; } g_sel = 2; frame(); snap("market2"); check("the third market sells at half", fabsf(marketPart(G.tw[2]) - 0.5f) < 0.01f && marketPart(G.tw[0]) == 1); g_sel = -1;
    }
    {   // losing is final
        const std::string keep = g_dir; g_dir = "obj\\attacktest_"; startGame(0, 1); g_scr = SC_PLAY; placeTower(T_DART, 390, 420); G.round = 29; G.cash = 777; G.lives = 40; IN.key[VK_SPACE] = true; frame(); check("the round starts", G.active && G.round == 30);
        auto lose = [&]() { for (int i = 0; i < 90; i++) frame(); G.lives = 1; Balloon b = mkBalloon(B_PHANTOM, 0, 0, G.path[0].len - 6); G.b.push_back(b); for (int i = 0; i < 200 && !G.over; i++) frame(); frame(); }; lose(); frame(); snap("lost"); check("lost, and the saved game is gone", G.over && !g_hasSave && !loadGame());
        startGame(0, 1); g_scr = SC_PLAY; placeTower(T_DART, 390, 420); G.round = 29; IN.key[VK_SPACE] = true; frame(); lose(); click(540, 450); check("Try again starts at the beginning", !G.over && !G.active && G.round == 0);
        if (FILE* f = fopen("obj\\attacktest_balloonsurplus.sav", "w")) { fprintf(f, "v2 0 1 12 500.0 90 0 1234 0 0 0\nhero -1\nvows 0 0\nsecond 1\n"); fclose(f); } check("a save from when there were second chances loads", loadGame() && G.round == 12); dropSave(); DeleteFileA("obj\\attacktest_balloonsurplus.cfg"); g_dir = keep;
    }
    // the longest texts there are: they have to fit the handbook and the side panel
    g_unl = EVERY; maxAll(); for (int t : {(int)T_MAGE, (int)T_JAR, (int)T_HOOK, (int)T_SAP, (int)T_SNIPER}) { g_scr = SC_BOOK; g_bookPage = 0; g_bookTab = 6; g_bookTower = t; frame(); snap(fmt("long_book%d", t).c_str()); startGame(0, 1); G.cash = 99999; g_scr = SC_PLAY; for (int k = 0; k < 2; k++) { G.tw.clear(); placeTower(t, 390, 420); for (int i = 0; i < 1 + k * 2 && t != T_HOOK; i++) buyUp(0, 2); if (t == T_SNIPER) for (int i = 0; i < 3; i++) buyUp(0, 1); g_sel = 0; frame(); snap(fmt("long_side%d_%d", t, k).c_str()); } g_sel = -1; } g_bookTab = g_bookTower = 0; g_unl = 0;
    G = Game(); g_scr = SC_TITLE; memset(g_best, 0, sizeof g_best);
}
static void testAttack() {
    auto check = [](const char* what, bool ok) { LOG("%s: %s", what, ok ? "ok" : "WRONG"); }; g_headless = true; g_unl = EVERY; g_vows = 0; maxAll();
    {   // 1 and 2: push it back again and again until it never arrives
        struct { const char* name; int type, a, b, c, foe; } H[] = {{"World Breaker on a Leviathan", T_TITAN, 0, 4, 0, B_LEVIATHAN}, {"World Breaker on a boss", T_TITAN, 0, 4, 0, B_FOGHORN}, {"World Breaker on a Minnow", T_TITAN, 0, 4, 0, B_MINNOW}, {"Warlock storm on clay", T_MAGE, 0, 4, 0, B_CLAY}, {"Ferryman's third path on a boss", T_BOAT, 0, 0, 4, B_FOGHORN}};
        for (auto& h : H) { std::string s; bool held = false; for (int n : {0, 1, 2, 3, 6, 10}) { const float t = holdTime(h.type, h.a, h.b, h.c, n, h.foe); held |= t <= 0; s += t > 0 ? fmt("  %d: %.0f s", n, t) : fmt("  %d: NEVER", n); } LOG("%s, by how many stand there:%s", h.name, s.c_str()); check("  nothing is held for ever", !held); }
    }
    {   // 3: put every coin into markets
        std::string s; double one = 0, many = 0; for (int most : {1, 2, 4, 8, 99}) { startGame(0, 1); G.cash = 5000; int n = 0; for (int r = 1; r <= 45; r++) { while (n < most && G.cash >= 2050 * 1.0) { Tower t; t.type = T_FRUIT; t.up[0] = 2; t.x = 60.f + n % 20 * 40; t.y = 60.f + n / 20 * 40; t.spent = 2050; G.cash -= 2050; G.tw.push_back(t); n++; } refreshStats(); G.round = r; payRound(); } double worth = G.cash; for (auto& t : G.tw) worth += t.spent * 0.8; (most == 1 ? one : many) = worth; s += fmt("  up to %d: $%.0f (%d built)", most, worth, n); }
        LOG("worth after 45 rounds of nothing but markets:%s", s.c_str()); check("  a field of markets is not worth more than six times a single one", many < one * 6);
    }
    {   // 4: keep one balloon alive and let Penny collect all night
        startGame(0, 1); g_heroPick = H_PENNY; Tower t; t.type = T_HERO; t.lv = 10; t.x = 400; t.y = 400; G.tw.push_back(t); G.hero = H_PENNY; refreshStats(); G.active = true; G.round = 60; const double c0 = G.cash; int used = 0; for (int i = 0; i < 20; i++) { G.cdRally = 0; used += useRally(); }
        LOG("Old Debts, 20 tries in one round: %d times, $%.0f", used, G.cash - c0); check("  the dead pay once a round", used == 1); G.round++; G.cdRally = 0; check("  and again in the next", useRally()); g_heroPick = 0;
    }
    {   // 5: call every round the moment that's allowed. It has to be a gamble: neither free money nor certain death
        auto B = bots(); g_unl = 0; int calm = 0, rash = 0, all = 0; for (int i = 0; i < NMIS; i++) for (int k = 0; k < NMIX; k++) { const int up = MI[i].rounds; const int r0 = botPlay(B[k], MI[i].map, 1, up, 0, i); const bool w0 = !G.over && r0 >= up; g_botCalls = true; g_called = 0; const int r1 = botPlay(B[k], MI[i].map, 1, up, 0, i); const bool w1 = !G.over && r1 >= up; g_botCalls = false; calm += w0; rash += w1; all++; if (w0 || w1 || g_called > 500) LOG("%-20s %-24s waits: %s %d   calls: %s %d, paid $%.0f for it", MI[i].name, B[k].name, w0 ? "won" : "lost at", r0, w1 ? "won" : "lost at", r1, g_called); }
        LOG("missions won: %d of %d waiting, %d calling every round at once", calm, all, rash); check("  calling is not simply better", rash <= calm);
        auto out = [] { while (G.qi < G.q.size() && G.active) { step(); G.lives = G.livesMax; } }; const int m = 8;
        startGame(MI[m].map, 1, m); check("  nothing to call before the first round", !callEarly()); startRound(); check("  nor while they are still coming in", !canCall()); out(); const int v = callPay(); const double c0 = G.cash; const bool ok = callEarly(); check("  afterwards it is", ok && G.round == 2 && G.cash >= c0 + v && !canCall()); LOG("  round 1 called with all of it alive pays $%d", v);
        startGame(MI[m].map, 1, m); G.round = finalRound() - 1; startRound(); out(); check("  and never away from the last round", G.round == finalRound() && !canCall()); startGame(0, 0); startRound(); out(); check("  and not in a normal game", G.active && !canCall());
        int bad = 0; for (int i = 0; i < NMIS; i++) if (MI[i].flags & MF_PURSE) { startGame(MI[i].map, 1, i); startRound(); out(); const double c = G.cash; if (canCall()) { callEarly(); bad += G.cash != c; } } check("  a purse stays a purse", !bad);
    }
    g_headless = false; G = Game(); g_unl = 0;
}
