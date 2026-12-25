#pragma once
// Included by test.h after attack.h. The second attack on the rules: mixed troops instead of one kind, and what every upgrade is worth.
struct Kit { int type, a, b, c; };
static Tower kitTower(const Kit& k, float x, float y) { Tower t; t.type = k.type; t.up[0] = k.a; t.up[1] = k.b; t.up[2] = k.c; t.x = x; t.y = y; t.spent = 1000; if (k.type == T_SNIPER) t.tgt = 3; return t; }
// How long something unkillable needs for the middle of the road past n of everything in the kit. 0: it never got through.
static float holdMix(const std::vector<Kit>& kit, int n, int foe) {
    startGame(0, 1); G.cash = 9e6; G.active = true; G.round = 50; G.q.clear(); G.q.push_back({99999, B_RED, 0}); G.qi = 0; const float L = G.path[0].len; int k = 0;
    for (int i = 0; i < n; i++) for (auto& q : kit) { float x, y; pathAt(0, L * (0.46f + 0.008f * k), x, y); G.tw.push_back(kitTower(q, x + (k & 1 ? 46 : -46), y)); k++; } refreshStats();
    for (int i = 0; i < 120; i++) step();  // gates come down first
    Balloon q = mkBalloon(foe, 0, 0, L * 0.25f); q.hp = q.maxHp = 1e15f; G.b.push_back(q); float t = 0;
    while (t < 900) { step(); t += DT; if (G.b.empty()) return t; float far = 0; for (auto& o : G.b) if (o.type == foe) far = tmax(far, o.s); if (far > L * 0.75f) return t; G.lives = G.livesMax; } return 0;
}
// One real round on Bonewood Clearing with this one tower, and nothing can be lost. friends: with a small troop beside it.
struct Worth { double dmg; int leak; };
static Worth worthOf(const Kit& k, int round, bool friends, bool there = true, bool legend = false, int fed = 0) {
    startGame(0, 1); G.cash = 9e8; float x = 500, y = 360; static float sx[T_COUNT] = {}, sy[T_COUNT] = {};
    if (friends) { static const Kit f[] = {{T_DART, 3, 2, 0}, {T_CANNON, 2, 3, 0}, {T_MAGE, 0, 3, 0}}; static float fx[3] = {}, fy[3] = {}; for (int i = 0; i < 3; i++) { if (!fx[i]) bestSpot(f[i].type, fx[i], fy[i]); G.tw.push_back(kitTower(f[i], fx[i], fy[i])); } refreshStats(); sx[k.type] = 0; }
    if (!sx[k.type]) { bestSpot(k.type, x, y); if (!friends) { sx[k.type] = x; sy[k.type] = y; } } else { x = sx[k.type]; y = sy[k.type]; }
    if (k.type == T_JAR && !friends) { float u, v; bestSpot(T_DART, u, v); G.tw.push_back(kitTower({T_DART, 2, 3, 0}, u, v)); }
    if (there) { Tower t = kitTower(k, x, y); t.legend = legend; if (fed) { t.horror = t.legend = true; t.fed = fed; } G.tw.push_back(t); } if (friends) sx[k.type] = 0; refreshStats();
    G.round = round - 1; startRound(); G.lives = G.livesMax = 100000000; float t = 0; while (G.active && t < 110) { step(); t += DT; } int left = 0; for (auto& b : G.b) { const int e = tmin(leakCost(b.type, b.hp), G.owes[b.fam]); G.owes[b.fam] -= e; left += e; } return {G.dmgBy[k.type], G.livesMax - G.lives + left};
}
static int kitCost(const Kit& k) { int c = TD[k.type].cost; const int u[3] = {k.a, k.b, k.c}; for (int p = 0; p < 3; p++) for (int i = 0; i < u[p]; i++) c += upDef(k.type, p, i).cost; return c; }
static void probeWorth() {  // a table to read, not a pass or fail
    static const int R1[] = {28, 41, 53, 74}; int base[4]; for (int r = 0; r < 4; r++) base[r] = worthOf({T_DART, 0, 0, 0}, R1[r], true, false).leak; LOG("three friends alone leak %d %d %d %d", base[0], base[1], base[2], base[3]);
    for (int t = 0; t < T_COUNT; t++) if (t != T_HERO && t != T_FRUIT) {
        LOG("%s", TD[t].name); for (int p = 0; p < 3; p++) for (int n = p ? 1 : 0; n <= 5; n++) {
            Kit k = {t, 0, 0, 0}; (p == 0 ? k.a : p == 1 ? k.b : k.c) = n; if (n > 2) (p == 0 ? k.b : k.a) = 2; std::string s; for (int r = 0; r < 4; r++) { const Worth w = worthOf(k, R1[r], false), f = worthOf(k, R1[r], true); s += fmt(" | %8.0f %6d", w.dmg, base[r] - f.leak); } LOG("  %d%d%d $%6d%s", k.a, k.b, k.c, kitCost(k), s.c_str()); }
        Kit k = {t, 5, 5, 5}; const int fed = kitCost({t, 5, 2, 0}) + kitCost({t, 2, 5, 0}); std::string s; for (int r = 0; r < 4; r++) { const Worth w = worthOf(k, R1[r], false, true, true, fed), f = worthOf(k, R1[r], true, true, true, fed); s += fmt(" | %8.0f %6d", w.dmg, base[r] - f.leak); } LOG("  horror $%d%s", fed + HR[t].cost, s.c_str());
    }
}
static void probeTop() {  // the expensive end: fourths, fifths, legends and horrors against rounds that nothing finishes alone
    for (int t = 0; t < T_COUNT; t++) if (t != T_HERO && t != T_FRUIT && t != T_DRUMS) {
        LOG("%s", TD[t].name); auto row = [&](const char* n, Kit k, int cost, bool leg, int fed) { std::string s; for (int r : {60, 96, 139}) { const Worth w = worthOf(k, r, false, true, leg, fed); s += fmt(" | %9.0f %6.1f per $", w.dmg, w.dmg / cost); } LOG("  %-10s $%6d%s", n, cost, s.c_str()); };
        for (int p = 0; p < 3; p++) for (int n = 4; n <= 5; n++) { Kit k = {t, p == 0 ? n : 2, p == 1 ? n : p == 0 ? 2 : 0, p == 2 ? n : 0}; row(fmt("%d%d%d", k.a, k.b, k.c).c_str(), k, kitCost(k), false, 0); if (n == 4) row("  legend", k, kitCost(k) + LG[t].cost, true, 0); }
        const int fed = kitCost({t, 5, 2, 0}) + kitCost({t, 2, 5, 0}); row("horror", {t, 5, 5, 5}, fed + HR[t].cost, true, fed);
    }
}
static void probeHold() {
    struct { const char* name; std::vector<Kit> k; } S[] = {
        {"Last Winter", {{T_SNOW, 0, 4, 0}}}, {"White Death", {{T_SNOW, 4, 2, 0}}}, {"Executioner", {{T_SNIPER, 4, 2, 0}}}, {"Long Way Back", {{T_HOOK, 4, 2, 0}}}, {"Gates of Hell", {{T_GATE, 4, 2, 0}}}, {"No Way Home", {{T_GATE, 2, 0, 4}}}, {"Exorcism", {{T_BELL, 2, 4, 0}}}, {"Black Dog", {{T_HOUND, 2, 0, 4}}}, {"Maelstrom", {{T_BOAT, 0, 2, 4}}}, {"Long Scream", {{T_TACK, 0, 2, 4}}}, {"Flood of Filth", {{T_SAP, 2, 4, 0}}}, {"Hungry Ground", {{T_MILL, 0, 2, 4}}}, {"The Web", {{T_HOOK, 2, 0, 4}}},
        {"winter + World Breaker", {{T_SNOW, 0, 4, 0}, {T_TITAN, 0, 4, 0}}}, {"winter + hook", {{T_SNOW, 0, 4, 0}, {T_HOOK, 4, 2, 0}}}, {"winter + gates", {{T_SNOW, 0, 4, 0}, {T_GATE, 4, 2, 0}}}, {"winter + Executioner", {{T_SNOW, 0, 4, 0}, {T_SNIPER, 4, 2, 0}}}, {"winter + Executioner + World Breaker", {{T_SNOW, 0, 4, 0}, {T_SNIPER, 4, 2, 0}, {T_TITAN, 0, 4, 0}}}, {"cheap: Endless Winter + Anchor Hook", {{T_SNOW, 0, 3, 0}, {T_HOOK, 3, 0, 0}}}, {"cheap: Dead of Winter + Hook", {{T_SNOW, 0, 2, 0}, {T_HOOK, 0, 0, 0}}}, {"cheap: Clotted Sap + Hook", {{T_SAP, 1, 0, 0}, {T_HOOK, 1, 0, 0}}}, {"cheap: gate + Dead of Winter", {{T_GATE, 2, 0, 0}, {T_SNOW, 0, 2, 0}}}, {"everything", {{T_SNOW, 0, 4, 0}, {T_SNIPER, 4, 2, 0}, {T_TITAN, 0, 4, 0}, {T_GATE, 4, 2, 0}, {T_HOOK, 4, 2, 0}}}, {"fifths: Nobody Passes + Back Where You Began + No Spring", {{T_GATE, 5, 2, 0}, {T_HOOK, 5, 2, 0}, {T_SNOW, 0, 5, 0}}}};
    for (int foe : {(int)B_CLAY, (int)B_MINNOW, (int)B_LEVIATHAN, (int)B_KNOT}) { LOG("--- %s, seconds past 1, 3, 6 of each (nobody: %.0f)", BD[foe].name, holdMix({}, 0, foe)); for (auto& s : S) { std::string o; for (int n : {1, 3, 6}) { const float t = holdMix(s.k, n, foe); o += t > 0 ? fmt(" %5.0f", t) : " NEVER"; } LOG("%-50s%s", s.name, o.c_str()); } }
}
static void probePercent() {  // how much money kills a late Leviathan in 60 seconds, standing still
    struct { const char* name; Kit k; } S[] = {{"Drain", {T_MAGE, 0, 0, 2}}, {"Drain+Third Eye", {T_MAGE, 0, 2, 2}}, {"Empty Word", {T_MAGE, 0, 2, 4}}, {"Never Were", {T_MAGE, 0, 2, 5}}, {"Possession", {T_JAR, 2, 0, 3}}, {"Bane of Beasts", {T_CANNON, 2, 4, 0}}, {"Executioner", {T_SNIPER, 4, 2, 0}}, {"Fallen Star", {T_TITAN, 4, 2, 0}}, {"You Are Next", {T_OMEN, 4, 2, 0}}, {"Death Roll", {T_MAW, 2, 4, 0}}, {"Butcher", {T_HOOK, 2, 4, 0}}, {"Grim Appointment", {T_RANG, 2, 0, 4}}};
    for (int round : {55, 90, 139}) { LOG("--- Leviathan of round %d", round); for (auto& q : S) { startGame(0, 4); G.round = round; G.active = true; G.q.push_back({99999, B_RED, 0}); float x, y; pathAt(0, 1200, x, y); G.tw.push_back(kitTower(q.k, x + 46, y)); refreshStats(); Balloon b = mkBalloon(B_LEVIATHAN, 0, 0, 1200); G.b.push_back(b); float t = 0; while (t < 300 && !G.b.empty() && G.b[0].type == B_LEVIATHAN) { G.b[0].s = 1200; G.tw[0].heat = tmax(G.tw[0].heat, q.k.type == T_JAR ? 60.f : G.tw[0].heat); step(); t += DT; } const float left = G.b.empty() || G.b[0].type != B_LEVIATHAN ? 0 : G.b[0].hp / b.maxHp; LOG("%-18s $%6d: %s, $ x s = %.0fk", q.name, kitCost(q.k), left > 0 ? fmt("%.0f%% left after 300 s", left * 100).c_str() : fmt("dead in %.0f s", t).c_str(), kitCost(q.k) * t / (1 - left + 1e-6) / 1000); } }
}
static void probeMoney() {  // sticky money against a market of the same price
    for (int round : {30, 44, 58, 75}) { std::string o; double none = 0; for (auto& k : std::vector<Kit>{{T_DART, 0, 0, 0}, {T_SAP, 0, 2, 2}, {T_SAP, 0, 2, 3}, {T_SAP, 0, 2, 4}, {T_SAP, 0, 2, 5}}) {
        startGame(0, 1); G.cash = 0; static const Kit f[] = {{T_CANNON, 4, 2, 0}, {T_MAGE, 0, 4, 0}, {T_TITAN, 4, 2, 0}, {T_PLANE, 4, 2, 0}, {T_CANNON, 2, 4, 0}}; float x, y; G.tw.reserve(20); { pathAt(0, 250, x, y); G.tw.push_back(kitTower(k, x, y + 46)); } for (auto& q : f) { bestSpot(q.type, x, y); G.tw.push_back(kitTower(q, x, y)); } refreshStats(); G.round = round - 1; startRound(); G.lives = G.livesMax = 1000000; const double c0 = G.earned; float t = 0; while (G.active && t < 200) { step(); t += DT; } const double e = G.earned - c0; if (k.type == T_DART) none = e; o += fmt("  %d%d%d ($%d): $%.0f", k.a, k.b, k.c, kitCost(k), e - (k.type == T_DART ? 0 : none)); } LOG("round %d, a round's money without, then what sap adds:%s", round, o.c_str()); }
}
static void probeGames() {  // where games end, and which rounds are dull: nobody gets anywhere and it takes ages
    auto B = bots(); g_unl = 0; maxAll(); for (int d : {1, 2}) { std::vector<int> dead(80), slow(80), n(80); std::vector<double> len(80), tail(80), reach(80); int games = 0, wins = 0;
        for (int b = 0; b < NMIX; b++) for (int m : {0, 1, 2, 3, 6, 7, 8, 14}) { startGame(m, d); BotRun r; games++; while (!G.over && G.round < DD[d].rounds) { botBuy(B[b], r); startRound(); float t = 0, last = 0, far = 0; while (G.active && t < 400) { step(); t += DT; if (G.qi < G.q.size()) last = t; if ((int)(t * 60) % 60 == 0) { botBuy(B[b], r); bool big = false; for (auto& q : G.b) { far = tmax(far, q.s / G.path[q.path].len); big |= isBlimp(q.type); } if (big || G.b.size() > 60) { useCry(); useRally(); } } } const int k = G.round; if (G.over) { dead[k]++; break; } n[k]++; len[k] += t; tail[k] += t - last; reach[k] += far; } wins += !G.over; }
        LOG("%s: %d of %d won. Round: games that ended there, seconds, of those after the last one came, how far the best one got", DD[d].name, wins, games); for (int k = 1; k <= DD[d].rounds; k++) if (n[k]) LOG("  %2d: %2d died  %3.0f s  %3.0f s  %3.0f%%  %s", k, dead[k], len[k] / n[k], tail[k] / n[k], 100 * reach[k] / n[k], RD[k - 1].s); }
}
// The checks that stay: what the tables above found, so that it can't come back.
static void testAttack2() {
    auto check = [](const char* what, bool ok) { LOG("%s: %s", what, ok ? "ok" : "WRONG"); }; g_headless = true; g_unl = EVERY; g_vows = 0; maxAll();
    {   // 6: slow it, drag it, gate it, all at once
        struct { const char* name; std::vector<Kit> k; } S[] = {{"Hook with The Long Way Back", {{T_HOOK, 4, 2, 0}}}, {"The Web", {{T_HOOK, 2, 0, 4}}}, {"sap and a cheap hook", {{T_SAP, 1, 0, 0}, {T_HOOK, 1, 0, 0}}}, {"Endless Winter and Anchor Hook", {{T_SNOW, 0, 3, 0}, {T_HOOK, 3, 0, 0}}}, {"Last Winter and World Breaker", {{T_SNOW, 0, 4, 0}, {T_TITAN, 0, 4, 0}}}, {"Last Winter and gates", {{T_SNOW, 0, 4, 0}, {T_GATE, 4, 2, 0}}}, {"three fifths: gates, hook and winter", {{T_GATE, 5, 2, 0}, {T_HOOK, 5, 2, 0}, {T_SNOW, 0, 5, 0}}}};
        for (auto& s : S) { std::string o; bool held = false; for (int foe : {(int)B_CLAY, (int)B_LEVIATHAN, (int)B_KNOT}) { o += fmt("  %s", BD[foe].name); for (int n : {1, 6}) { const float t = holdMix(s.k, n, foe); held |= t <= 0; o += t > 0 ? fmt(" %.0f s", t) : " NEVER"; } } LOG("%s, one and six of each:%s", s.name, o.c_str()); check("  nothing is held for ever", !held); }
    }
    {   // 7: let beasts through whole, because opening them used to cost more
        startGame(0, 1); G.active = true; G.round = 50; G.q.push_back({99999, B_RED, 0}); bool ok = true; std::string o;
        for (int foe : {(int)B_CLAY, (int)B_COFFIN, (int)B_GLASS, (int)B_WHALE, (int)B_LEVIATHAN, (int)B_CYAN}) { int cost[2]; for (int k = 0; k < 2; k++) { G.b.clear(); G.owes.clear(); G.lives = G.livesMax = 100000; G.b.push_back(mkBalloon(foe, 0, 0, G.path[0].len - 200)); if (k) hurt(0, G.b[0].hp + 0.5f, -1); for (int i = 0; i < 60 * 40 && !G.b.empty(); i++) { step(); if (k && i == 30) { const int n = (int)G.b.size(); for (int j = 0; j < n; j++) hurt(j, G.b[j].hp, -1); } } cost[k] = G.livesMax - G.lives; } ok &= cost[1] <= cost[0] && cost[0] > 0; o += fmt("  %s %d whole, %d opened", BD[foe].name, cost[0], cost[1]); }
        LOG("lives lost:%s", o.c_str()); check("  opening something never costs more than leaving it", ok);
        G.b.clear(); G.owes.clear(); G.lives = G.livesMax = 100000; Balloon k = mkBalloon(B_FOGHORN, 0, 0, G.path[0].len - 100); G.b.push_back(k); hurt(0, G.b[0].hp, -1); for (int i = 0; i < 60 * 40 && !G.b.empty(); i++) step(); check("  what a boss carries still counts", G.livesMax - G.lives > 20 && G.livesMax - G.lives < 9999);
        startGame(0, 1, UN_HORRORS); G.active = true; G.q.push_back({99999, B_RED, 0}); G.lives = G.livesMax = 1000; G.b.push_back(mkBalloon(B_PINK, 0, 0, G.path[0].len - 10)); for (int i = 0; i < 20; i++) step(); const int a = G.lives; G.b[0].s = G.path[0].len - 10; for (int i = 0; i < 20; i++) step(); LOG("  round again: %d, then %d", 1000 - a, a - G.lives); check("  the Long Way Round takes its lives every time", a < 1000 && G.lives < a);
    }
    {   // 8: a cheap Drain against the biggest there is
        auto drain = [](int round) { startGame(0, 1); G.round = round; G.active = true; G.q.push_back({99999, B_RED, 0}); float x, y; pathAt(0, 1200, x, y); G.tw.push_back(kitTower({T_MAGE, 0, 0, 2}, x + 46, y)); refreshStats(); G.b.push_back(mkBalloon(B_LEVIATHAN, 0, 0, 1200)); for (int i = 0; i < 60 * 60; i++) { G.b[0].s = 1200; step(); } return 1 - G.b[0].hp / G.b[0].maxHp; };
        const float e = drain(55), l = drain(139); LOG("one Drain for a minute: %.0f%% of a Leviathan in round 55, %.0f%% in round 139", e * 100, l * 100); check("  it doesn't grow with them for free", l < e * 0.5f && e > 0.3f);
    }
    {   // 9: every fourth and fifth upgrade that is there to hurt has to hurt, in at least one kind of late round
        static const Kit dead[] = {{T_DART, 2, 4, 0}, {T_CANNON, 4, 2, 0}, {T_SNIPER, 2, 4, 0}, {T_SNIPER, 4, 2, 0}, {T_MAGE, 2, 4, 0}, {T_MAGE, 4, 2, 0}, {T_MILL, 4, 2, 0}, {T_MILL, 2, 4, 0}, {T_PLANE, 4, 2, 0}, {T_BOAT, 2, 4, 0}, {T_HOUND, 4, 2, 0}, {T_OMEN, 2, 4, 0}, {T_MAGE, 2, 5, 0}, {T_SNIPER, 2, 5, 0}, {T_MILL, 5, 2, 0}, {T_CANNON, 5, 2, 0}}; std::string low; for (auto& k : dead) { double best = 0; for (int r : {60, 74, 96, 139}) best = tmax(best, worthOf(k, r, false).dmg); if (best / kitCost(k) < 0.4) low += fmt(" %s %d%d%d", TD[k.type].name, k.a, k.b, k.c); } LOG("fourths and fifths that hurt too little for their price:%s", low.empty() ? " none" : low.c_str()); check("  none is a waste of money", low.empty());
    }
    g_headless = false; G = Game(); g_unl = 0;
}
static void testProbe(const char* what) {
    g_headless = true; g_unl = EVERY; g_vows = 0; maxAll(); if (strstr(what, "probeW")) probeWorth(); if (strstr(what, "probeT")) probeTop(); if (strstr(what, "probeH")) probeHold(); if (strstr(what, "probeP")) probePercent(); if (strstr(what, "probeM")) probeMoney(); if (strstr(what, "probeG")) probeGames(); g_headless = false; G = Game(); g_unl = 0;
}
