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
    // what's next, with a warning
    for (int r : {23, 29, 44, 59}) { startGame(0, 2); G.cash = 5000; g_scr = SC_PLAY; placeTower(r == 44 ? T_CANNON : T_DART, 390, 420); placeTower(T_DART, 700, 330); G.round = r; for (int i = 0; i < 8; i++) frame(); snap(fmt("next%d", r + 1).c_str()); if (r == 29) { IN.mx = 500; IN.my = 60; for (int i = 0; i < 30; i++) { IN.mx = 500; frame(); } snap("next_mouse"); IN.mx = -400; } }
    // the bell, early
    startGame(0, 1); G.cash = 9000; for (int i = 0; i < 6; i++) placeTower(T_DART, 390 + (i % 3) * 40.f, 420 + (i / 3) * 40.f); G.round = 17; startRound(); while (G.qi < G.q.size()) step(); IN.mx = 1190; IN.my = 580; frame(); IN.mx = 1190; IN.my = 580; frame(); snap("call"); const int r0 = G.round; const bool can = canCall(); click(1190, 580); check("the button rings it", can && G.round == r0 + 1 && G.active);
    startRound(); check("and the round after it still ends with everything gone", G.active);
    {   // markets side by side
        startGame(0, 1); G.cash = 9e6; int n = 0; for (float y = 60; y < 660 && n < 3; y += 60) for (float x = 90; x < 900 && n < 3; x += 60) if (canPlace(T_FRUIT, x, y)) { const int k = placeTower(T_FRUIT, x, y); for (int u = 0; u < 3 - n; u++) buyUp(k, 0); n++; } g_sel = 2; frame(); snap("market2"); check("the third market sells at half", fabsf(marketPart(G.tw[2]) - 0.5f) < 0.01f && marketPart(G.tw[0]) == 1); g_sel = -1;
    }
    {   // losing, and one more try
        const std::string keep = g_dir; g_dir = "obj\\attacktest_"; startGame(0, 1); g_scr = SC_PLAY; placeTower(T_DART, 390, 420); G.round = 29; G.cash = 777; G.lives = 40; IN.key[VK_SPACE] = true; frame(); check("the round starts", G.active && G.round == 30);
        auto lose = [&]() { for (int i = 0; i < 90; i++) frame(); G.lives = 1; Balloon b = mkBalloon(B_PHANTOM, 0, 0, G.path[0].len - 6); G.b.push_back(b); for (int i = 0; i < 200 && !G.over; i++) frame(); frame(); }; lose(); frame(); snap("lost"); check("lost, with one more try", G.over && g_chance == 30 && g_hasSave);
        IN.mx = 515; IN.my = 450; frame(); snap("lost_over"); click(515, 450); check("back to where round 30 began", !G.over && !G.active && G.round == 29 && G.lives == 40 && G.cash == 777 && G.second && G.tw.size() == 1); G = Game(); check("closing the window doesn't earn another", loadGame() && G.second); g_scr = SC_PLAY; IN.key[VK_RETURN] = true; frame(); lose(); snap("lost2"); check("the second time it is over", G.over && !g_chance && !g_hasSave);
        startGame(0, 1); G.vows = 1u << V_GLASS; G.lives = G.livesMax = 1; placeTower(T_DART, 390, 420); G.round = 3; frame(); IN.key[VK_SPACE] = true; frame(); lose(); check("who swore to one life has one", G.over && !g_chance); startGame(0, 1, 0); IN.key[VK_SPACE] = true; frame(); lose(); check("missions have none", G.over && !g_chance);
        if (FILE* f = fopen("obj\\attacktest_grimtroop.sav", "w")) { fprintf(f, "v2 0 1 12 500.0 90 0 1234 0 0 0\nhero -1\nvows 0 0\n"); fclose(f); } check("a save from before this loads", loadGame() && G.round == 12 && !G.second); dropSave(); DeleteFileA("obj\\attacktest_grimtroop.cfg"); g_dir = keep;
    }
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
        auto B = bots(); g_unl = 0; int calm = 0, rash = 0; for (int k = 0; k < NMIX; k++) for (int d = 0; d < 3; d++) { std::string a, b; const int up = DD[d].rounds; const int r0 = botPlay(B[k], 0, d, up, &a); const bool w0 = !G.over; g_botCalls = true; g_called = 0; const int r1 = botPlay(B[k], 0, d, up, &b); const bool w1 = !G.over; g_botCalls = false; calm += w0; rash += w1; LOG("%-24s %-6s waits: %s %d%s", B[k].name, DD[d].name, w0 ? "won" : "lost after", r0, a.c_str()); LOG("%-24s %-6s calls: %s %d, paid $%.0f for it%s", "", "", w1 ? "won" : "lost after", r1, g_called, b.c_str()); }
        LOG("won %d of 15 waiting, %d of 15 calling every round at once", calm, rash); check("  calling is not simply better", rash <= calm);
        startGame(0, 0); check("  nothing to call before the first round", !callEarly()); startRound(); check("  nor while they are still coming in", !canCall()); while (G.qi < G.q.size()) step(); const int v = callPay(); const double c0 = G.cash; const bool ok = callEarly(); check("  afterwards it is", ok && G.round == 2 && G.ran && G.cash >= c0 + v + 130 && !canCall()); LOG("  round 1 called with all of it alive pays $%d", v);
        startGame(0, 0); G.round = 29; startRound(); while (G.qi < G.q.size()) { step(); G.lives = G.livesMax; } check("  and never away from the last round", G.round == finalRound() && !canCall()); startGame(0, 1, 0); startRound(); while (G.qi < G.q.size() && !G.over) step(); check("  and not in a mission", !canCall());
    }
    {   // 6: the warning before a round has to be right
        auto see = [&](int type, int a, int b, int foe, int mods) { startGame(0, 1); Tower t; t.type = type; t.up[0] = a; t.up[1] = b; G.tw.push_back(t); refreshStats(); return blindSpot({{0, (uint8_t)foe, (uint8_t)mods}}); };
        check("warnings: shrouds, iron, neither", see(T_DART, 0, 0, B_PINK, MOD_CAMO) == 1 && see(T_DART, 2, 0, B_PINK, MOD_CAMO) == 0 && see(T_DART, 0, 0, B_METAL, 0) == 2 && see(T_CANNON, 0, 0, B_METAL, 0) == 0 && see(T_SAP, 0, 0, B_METAL, 0) == 2 && see(T_DART, 0, 0, B_PINK, 0) == 0 && see(T_CANNON, 0, 0, B_PHANTOM, 0) == 1);
        // the real thing: whatever the warning says must be true of a tower left alone with one such balloon
        int wrong = 0, tried = 0; std::string who; for (int t = 0; t < T_COUNT; t++) if (t != T_HERO && t != T_DRUMS && t != T_FRUIT && t != T_GATE && t != T_MAW && t != T_BELL && t != T_JAR) for (int a = 0; a <= 4; a++) for (int b = 0; b <= 4; b++) if (tmin(a, b) <= 2) for (int k = 0; k < 2; k++) {
            startGame(0, 1); g_unl = EVERY; G.active = true; G.round = 30; G.q.clear(); G.q.push_back({99999, B_RED, 0}); G.qi = 0; Tower w; w.type = t; w.up[0] = a; w.up[1] = b; float x, y; const float L = G.path[0].len; pathAt(0, L * 0.4f, x, y); w.x = x + 40; w.y = y; w.tgt = 0; G.tw.push_back(w); refreshStats(); const int foe = k ? B_METAL : B_PINK, mods = k ? 0 : MOD_CAMO; const bool warned = blindSpot({{0, (uint8_t)foe, (uint8_t)mods}}) != 0;
            for (int i = 0; i < 6; i++) G.b.push_back(mkBalloon(foe, mods, 0, L * 0.4f - 60 + i * 20)); for (int i = 0; i < 20 * 60 && G.pops == 0; i++) { step(); for (auto& o : G.b) if (o.s > L * 0.5f) o.s = L * 0.3f; } tried++; if ((G.pops > 0) == warned) { wrong++; if (who.size() < 300) who += fmt(" %s %d-%d %s", TD[t].name, a, b, k ? "iron" : "shroud"); } }
        LOG("  %d towers against %s: the warning was wrong %d times%s", tried, "iron and shrouds", wrong, who.c_str()); check("  the warning is true", wrong == 0); g_unl = 0;
    }
    g_headless = false; G = Game(); g_unl = 0;
}
