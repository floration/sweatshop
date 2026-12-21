// selftest.h - one frame of the program, plus the two developer modes: --selftest (rules, balance, career, netcode, no
// window) and --tour (plays the real game by its own input path in an off-screen window and saves pictures of it).
#pragma once

static void tick(float dt) {
    float s = R.H / 720.0f, aspect = R.W / (float)tmax(1, R.H); g_mx = g_cursor.x / s; g_my = g_cursor.y / s; F.clear(); g_blackT = tmax(0.0f, g_blackT - dt * 2);
    if (g_mode == MD_MENU) {
        if (g_page == PG_LOBBY) N.update(dt); g_acc += dt; int guard = 0; while (g_acc >= SIM_DT && guard++ < 24) { g_acc -= SIM_DT; Demo.step(SIM_DT); } Demo.ev.clear(); if (Demo.phase == PH_OVER && Demo.phaseT > 5) { Demo.start(&League[rndi(S.rs, 4)], &League[4 + rndi(S.rs, 4)], C_BOT, C_BOT, 9, 1, S.rs, false); Demo.phaseT = 6; }
        S.frame(dt, aspect, true); A.crowd = .22f; A.musicOn = 1;
    } else { playFrame(dt, aspect); A.crowd = g_page == PG_NONE ? .9f : .4f; A.musicOn = g_page == PG_POST ? 1.0f : 0.0f; }
    if (g_page != PG_NONE) menus(dt, aspect);
    if (g_stats) { Ui u; u.v = &F.ui; u.s = s; u.W = R.W / s; u.textf(u.W - 12, 6, GREEN, 1, 2, "%.0f FPS  GPU %.2f MS  %d PEOPLE", g_fps, R.gpuMs, (int)F.inst[M_FAN].size()); }
    F.black = g_blackT; cursor();
}

// ------------------------------------------------------------------ a stand-in for a person, used by both modes
struct Tester { u32 r; float err, aim; Tester(u32 s, float e, float a) { r = s; err = e; aim = a; }
    float g() { return (rnd01(r) + rnd01(r) + rnd01(r) + rnd01(r) - 2) * 1.22f; }
    void drive(Match& m, int side) {
        if (m.phase == PH_PREHURL && m.def() == side && !m.hurlReady && m.phaseT > .5f) { HurlCmd c; c.type = m.hurler().hurl[rndi(r, m.hurler().nh)]; c.tx = g() * .25f; c.ty = .85f + g() * .25f; c.power = .85f; c.acc = clampf(g() * .4f, -1, 1); m.hurlCommand(c); }
        if (m.phase == PH_HURL && m.off() == side && m.ht < 0 && plan != m.hurlCount[m.def()] * 100 + m.turn) { plan = m.hurlCount[m.def()] * 100 + m.turn; vec3 q = m.projFrame(m.hp.at(m.hp.tc)); s.has = m.hp.inFrame && m.hp.legal ? rnd01(r) < .88f : rnd01(r) < .3f; s.kind = 0; s.tp = m.hp.tc - TSW[0] + g() * err; s.rx = q.x + g() * aim; s.ry = q.y - .03f + g() * aim; }
        if (m.phase == PH_HURL && m.off() == side && s.has && !m.sw.has && m.ht >= s.tp && m.ht > 0) m.swingCommand(s);
        if (m.phase == PH_PLAY && m.off() == side) { float sp = m.act[7].spd, e = m.defenseETA(); if (m.runSt == RU_PIN && m.bst != B_OVER && 2 * LAMP_D / sp + .6f < e) m.runCommand(1); if (m.runSt == RU_OUT && !m.runQueue && (len(lampPos(m.lamp) - m.rp) + LAMP_D) / sp + .4f < e) m.runCommand(1); if (m.runSt == RU_LAMP && LAMP_D / sp + .2f < e) m.runCommand(1); }
    }
    int plan = -1; Swing s = {};
};
static int g_fails; static void check(bool ok, const char* what) { LOG("%s  %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }

// --check starts every part as its own process, all at once, and waits for them; each part writes obj\check_N.log
static int runChecks() {
    char exe[MAX_PATH], c[MAX_PATH * 2]; GetModuleFileNameA(0, exe, MAX_PATH); HANDLE h[8]; int id[8], n = 0; auto have = [](const char* f) { char p[MAX_PATH + 32]; snprintf(p, sizeof p, "%sobj\\%s", g_dir, f); return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; };
    auto start = [&](int k, const char* args) { snprintf(c, sizeof c, "\"%s\" %s %d --quiet --log obj\\check_%d.log", exe, args, k, k); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi = {}; if (CreateProcessA(0, c, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); id[n] = k; h[n++] = pi.hProcess; } else { LOG("could not start part %d", k); g_fails++; } };
    if (have("selftest.flag")) for (int k = 1; k <= 4; k++) start(k, "--selftest"); if (have("tour.flag")) for (int k = 5; k <= 6; k++) start(k, "--validate --tour");
    if (n) WaitForMultipleObjects(n, h, TRUE, 500000); for (int i = 0; i < n; i++) { DWORD code = 99; GetExitCodeProcess(h[i], &code); if (code == STILL_ACTIVE) { TerminateProcess(h[i], 3); code = 99; } LOG("part %d: exit code %u%s", id[i], (u32)code, code ? "  <-- FAILED" : ""); if (code) g_fails++; CloseHandle(h[i]); }
    LOG(g_fails ? "CHECKS FAILED" : "CHECKS PASSED"); return g_fails ? 1 : 0;
}
static int selfTest(int part) {
    static Match m; if (part == 1) { LOG("== bot against bot"); int games = 400, runs = 0, hits = 0, stands = 0, dials = 0, locks3 = 0, snares = 0, latched = 0, hurls = 0, gifts = 0, ties = 0, hung = 0, home = 0, most = 0; double secs = 0; int hr[13] = {}, still = 0, outs = 0, over = 0;
    for (int i = 0; i < games; i++) { m.start(&League[i % 8], &League[(i * 3 + 1 + i / 8) % 8], C_BOT, C_BOT, 5, 1, 1000 + i * 7919, true); int k = 0, lastPh = -1; for (; k < 6000000 && m.phase != PH_OVER; k++) { m.step(SIM_DT); if (m.phase == PH_DEAD && lastPh != PH_DEAD) { if (m.lastRes == 1) locks3++; if (m.lastRes == 4) snares++; if (m.lastRes == 5) latched++; if (m.lastRes == 7) still++; if (m.lastRes == 3) { over++; if (m.resVal > 1) hr[m.resHour]++; } } lastPh = m.phase; }
        if (m.phase != PH_OVER) hung++; secs += k * SIM_DT; runs += m.score[0] + m.score[1]; most = tmax(most, tmax(m.score[0], m.score[1])); if (m.winner < 0) ties++; if (m.winner == 1) home++; for (int s = 0; s < 2; s++) { hurls += m.hurlCount[s]; for (int p = 0; p < 7; p++) { const Line& l = m.st[s][p]; hits += l.contacts; stands += l.stands; dials += l.dials; gifts += l.gifts; outs += l.outs; } } }
    LOG("per side per game: tallies %.2f  stands %.1f  hits %.1f  dials %.2f  hurls %.1f  gifts %.2f   most %d", runs / (2.0 * games), stands / (2.0 * games), hits / (2.0 * games), dials / (2.0 * games), hurls / (2.0 * games), gifts / (2.0 * games), most);
    LOG("outs: locked %.0f%% snared %.0f%% latched %.0f%%   stills %d  over %d   ties %.1f%% home wins %.1f%%  sim minutes %.1f", 100.0 * locks3 / outs, 100.0 * snares / outs, 100.0 * latched / outs, still, over, 100.0 * ties / games, 100.0 * home / games, secs / games / 60); LOG("dials by hour: 1:%d 2:%d 3:%d 4:%d 5:%d 6:%d 7:%d 8:%d 9:%d 10:%d 11:%d 12:%d", hr[1], hr[2], hr[3], hr[4], hr[5], hr[6], hr[7], hr[8], hr[9], hr[10], hr[11], hr[12]);
    check(hung == 0, "every match ends"); check(runs / (2.0 * games) > 2 && runs / (2.0 * games) < 14, "scores look like a sport"); check(ties < games / 8, "few ties"); }
    if (part == 2) { int hung = 0; LOG("== a steady person against each level");
    for (int d = 0; d < 4; d++) { int f = 0, a = 0, w = 0, c = 0, sw = 0; const int n = 120; for (int i = 0; i < n; i++) { m.start(&League[i % 8], &League[(i + 3) % 8], C_BOT, C_HUMAN, 5, d, 77 + i * 3571, true); Tester t(99 + i * 17, .045f, .06f); int k = 0; for (; k < 6000000 && m.phase != PH_OVER; k++) { m.step(SIM_DT); t.drive(m, 1); } if (m.phase != PH_OVER) hung++; f += m.score[1]; a += m.score[0]; if (m.winner == 1) w++; for (int p = 0; p < 7; p++) c += m.st[1][p].contacts; sw += m.hurlCount[0]; } LOG("%-9s for %.2f  against %.2f  wins %.0f%%  contact on %.0f%% of hurls", DIFFN[d], f / (float)n, a / (float)n, 100.f * w / n, 100.f * c / sw); }
    check(hung == 0, "matches with a person end"); }

    if (part == 3) { LOG("== career"); int meet[8][8] = {}, hm[8] = {}; for (int r = 0; r < SEASON_GAMES; r++) { int seen = 0; for (int g = 0; g < 4; g++) { int a, h; Career::pairing(r, g, a, h); seen |= 1 << a | 1 << h; meet[a][h]++; hm[h]++; } if (seen != 255) check(false, "everybody plays every round"); } bool dbl = true; for (int a = 0; a < 8; a++) for (int h = 0; h < 8; h++) if (a != h && meet[a][h] + meet[h][a] != 2) dbl = false; check(dbl, "each pair meets twice"); LOG("home games: %d %d %d %d %d %d %d %d", hm[0], hm[1], hm[2], hm[3], hm[4], hm[5], hm[6], hm[7]);
    Car.create("TEST", "PORTER", 27, 0, 2, POS_WARDEN, 3, 12345); DWORD t0 = GetTickCount(); for (int s = 0; s < 3; s++) { while (Car.round < SEASON_GAMES + 2) Car.finishRound(-1, 0, 0, 5); int g = 0; for (int i = 0; i < 8; i++) g += Car.w[i] + Car.l[i] + Car.d[i]; check(g == 8 * SEASON_GAMES && Car.champ >= 0, "season played out, cup awarded"); if (s < 2) Car.nextSeason(); } LOG("three seasons in %u ms", (u32)(GetTickCount() - t0));
    char p[MAX_PATH + 32]; snprintf(p, sizeof p, "%sobj\\test.sav", g_dir); static Career c2; bool io = Car.save(p) && c2.load(p) && !memcmp(&c2, &Car, sizeof c2); check(io, "career saves and loads"); FILE* f = fopen(p, "r+b"); if (f) { fseek(f, 16, SEEK_SET); fputc(99, f); fclose(f); } check(!c2.load(p), "a damaged save is refused"); DeleteFileA(p); check(sizeof(Line) == 11 * sizeof(u16), "stat line layout"); }

    if (part == 4) { LOG("== netplay over loopback, the guest only reads its mail every 67 ms"); static Match H, Gm; static NetPlay nh, ng; g_netLocal = true; bool up = nh.host(&H, League, 2, 3, NET_PORT + 7) && ng.join(&Gm, League, 5, "127.0.0.1:28578"); check(up, "sockets open");
    if (up) { Tester th(5, .03f, .04f), tg(6, .03f, .04f); int frames = 0; bool same = false; int guestHits = 0, preh = -1; float phT = 0; Swing plan = {}; int pid = -1; int evs = 0; for (; frames < 60 * 60 * 40 && nh.role && ng.role; frames++) { nh.update(1 / 60.0f); if (nh.started) { for (int i = 0; i < 2; i++) { H.step(SIM_DT); th.drive(H, 1); } for (size_t i = 0; i < H.ev.size(); i++) { nh.forward(H.ev[i]); if (H.ev[i].type == E_CONTACT && H.ev[i].a == 0) guestHits++; } H.ev.clear(); }
            if (frames % 4 == 0) ng.update(4 / 60.0f); if (ng.started) { ng.guestAdvance(1 / 60.0f); evs += (int)ng.in.size(); ng.in.clear(); if (Gm.phase == PH_PREHURL && Gm.def() == 0 && !Gm.hurlReady) { phT += 1 / 60.0f; if (phT > .6f) { HurlCmd c = { Gm.hurler().hurl[0], 0, .85f, .8f, 0 }; ng.sendHurl(c); phT = 0; } } else phT = 0;
                if (ng.localOn && Gm.off() == 0) { if (pid != ng.localId) { pid = ng.localId; vec3 q = Gm.projFrame(Gm.hp.at(Gm.hp.tc)); plan.has = Gm.hp.inFrame; plan.kind = 0; plan.tp = Gm.hp.tc - TSW[0] + tg.g() * .03f; plan.rx = q.x; plan.ry = q.y - .04f; } if (plan.has && !ng.answered && Gm.ht >= plan.tp) { Swing s = plan; ng.sendSwing(s); } } if (Gm.phase == PH_PLAY && Gm.off() == 0 && Gm.runSt != preh) { preh = Gm.runSt; if (Gm.defenseETA() > 5.5f) ng.sendRun(1); } }
            if (nh.started && H.phase == PH_OVER && Gm.phase == PH_OVER) { same = H.score[0] == Gm.score[0] && H.score[1] == Gm.score[1]; break; } }
        LOG("online match: %d-%d on the host, %d-%d on the guest, %.1f minutes, %d guest hits, %d events", H.score[0], H.score[1], Gm.score[0], Gm.score[1], frames / 3600.0f, guestHits, evs); check(same, "both sides agree on the final score"); check(guestHits > 5, "the guest can hit"); ng.leave(); for (int i = 0; i < 20 && nh.role; i++) { Sleep(5); nh.update(.1f); } check(nh.role == 0, "leaving is noticed"); nh.leave(); }
    { Msg j; u32 r = 3; bool alive = true; static NetPlay nz; static Match mz; for (int i = 0; i < 20000; i++) { Msg q; int n = rndi(r, 400); for (int k = 0; k < n; k++) q.w8(rnd32(r)); nz.m = &mz; nz.lg = League; nz.role = 2; if (i % 50 == 0) nz.reset(); if (i % 2) nz.readSnap(q); else { mz.start(&League[0], &League[1], C_HUMAN, C_REMOTE, 3, 1, 1, false); q.rd = 0; nz.guestEvent(q); } nz.guestAdvance(.016f); } nz.role = 0; check(alive, "garbage packets do no harm"); }

    LOG("== sound"); static Audio au; au.prep(.8f); au.crowd = .9f; au.excite = 1; au.musicOn = 1; static short b[Audio::N * 2]; double e = 0; int clip = 0; for (int i = 0; i < 400; i++) { au.mixInto(b); for (int k = 0; k < Audio::N * 2; k++) { e += (double)b[k] * b[k]; if (abs(b[k]) >= 32000) clip++; } } e = sqrt(e / (400.0 * Audio::N * 2)); LOG("crowd and music rms %.0f, clipped %d", e, clip); check(e > 400 && e < 14000, "mix level sane"); for (int i = 0; i < S_COUNT; i++) for (size_t k = 0; k < au.snd[i].size(); k++) if (!(fabsf(au.snd[i][k]) <= 1.01f)) { LOG("sound %d sample %d is bad", i, (int)k); g_fails++; break; } }
    LOG(g_fails ? "SELFTEST: %d FAILED" : "SELFTEST: ALL PASSED", g_fails); return g_fails ? 1 : 0;
}

// ------------------------------------------------------------------ the tour
static const char* g_tourPre; static int g_tourDraw;
static void beat() { memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typedN = 0; }
static void show1() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { DispatchMessageA(&m); } R.draw(F); }
static void snap(const char* name) { snprintf(R.shotPath, sizeof R.shotPath, "%s%s%s.png", g_dir, g_tourPre, name); show1(); }
static void run(float secs) { for (float t = 0; t < secs; t += 1 / 60.0f) { beat(); tick(1 / 60.0f); } }
static void press(int key) { beat(); g_hit[key] = true; tick(1 / 60.0f); }
static void pageShot(int page, const char* name) { go(page); run(1.2f); snap(name); }
static void pointAt(float x, float y) { Ui u; u.v = &F.ui; u.s = R.H / 720.0f; u.W = R.W / u.s; float px, py; if (S.toUi(V(x, y, FRAME_Z), u, px, py)) { g_cursor.x = (LONG)(px * u.s); g_cursor.y = (LONG)(py * u.s); } }
static void autoPlay(float early) {   // plays through the same keys and mouse a person uses
    Match& g = G; beat(); if (g_page != PG_NONE || g_simming || S.replayOn || S.cardT < 1.8f) return; g_padUsed = false; static int queued = -1;
    if (S.canStrike && g.phase == PH_HURL) { vec3 q = g.projFrame(g.hp.at(g.hp.tc)); pointAt(q.x, q.y - .06f); if (g.ht > 0 && g.ht >= g.hp.tc - TSW[0] + early * g.window(g.striker())) g_hit[VK_SPACE] = true; }
    if (S.canHurl && g.phase == PH_PREHURL && !g.hurlReady && g.phaseT > 1) { if (S.meter == 0) { pointAt(.2f, .8f); if (S.markT < 0) g_hit['1' + rndi(S.rs, 4)] = true; g_mbHit[0] = g.phaseT > 1.4f; } else if (S.meter == 1) g_mbHit[0] = S.meterV > .85f; else g_mbHit[0] = S.meterV < .16f; }
    if (S.canStrike && g.phase == PH_PLAY && g.playT > .5f && g.bst != B_OVER) { float e = g.defenseETA(), sp = g.act[7].spd; if (g.runSt == RU_PIN && 2 * LAMP_D / sp + .5f < e) { g_hit[VK_SPACE] = true; queued = -1; } if (g.runSt == RU_OUT && queued != 1 && (len(lampPos(g.lamp) - g.rp) + LAMP_D) / sp + .3f < e) { g_hit[VK_SPACE] = true; queued = 1; } if (g.runSt == RU_LAMP && LAMP_D / sp + .2f < e) g_hit[VK_SPACE] = true; }
}
struct Want { const char* name; bool done; };
static void watch(const char* prefix, Want* w, int n, float early, float maxSecs) {
    int fr = 0; float overT = 0; for (float t = 0; t < maxSecs; t += 1 / 60.0f) { autoPlay(((int)(t / 20) & 1) ? early : -early); tick(1 / 60.0f); if (++fr % 10 == 0) show1(); Match& g = G; float sr = S.replayT - S.contactAt; bool pg = g_page == PG_NONE && !S.replayOn && !g_simming; bool left = false;
        for (int i = 0; i < n; i++) { if (w[i].done) continue; left = true; const char* k = w[i].name; bool hit = false;
            if (!strcmp(k, "intro")) hit = pg && g.phase == PH_INTRO && g.phaseT > 3; if (!strcmp(k, "card")) hit = pg && g.phase == PH_PREHURL && S.cardT > .8f && S.cardT < 1.4f; if (!strcmp(k, "aim")) hit = pg && S.canStrike && g.phase == PH_PREHURL && S.cardT > 2.2f; if (!strcmp(k, "strike")) hit = pg && S.canStrike && g.phase == PH_HURL && g.ht > g.hp.t1 * 1.02f; if (!strcmp(k, "swing")) hit = pg && S.canStrike && g.phase == PH_HURL && g.act[7].anim == A_SWING && g.act[7].at > .09f;
            if (!strcmp(k, "play")) hit = pg && g.phase == PH_PLAY && g.playT > .7f && g.bst == B_FREE; if (!strcmp(k, "field")) hit = pg && g.phase == PH_PLAY && (g.bst == B_HELD || g.bst == B_THROWN) && g.holder != 1; if (!strcmp(k, "run")) hit = pg && S.canStrike && g.phase == PH_PLAY && g.runSt == RU_OUT && len(g.rp) > 10; if (!strcmp(k, "dial")) hit = pg && g.phase == PH_DEAD && g.lastRes == 3 && g.resVal > 1 && g.phaseT > .5f; if (!strcmp(k, "replay1")) hit = S.replayOn && sr > -.1f; if (!strcmp(k, "replay2")) hit = S.replayOn && sr > 1.6f;
            if (!strcmp(k, "meter")) hit = pg && S.canHurl && S.meter == 1 && S.meterV > .5f; if (!strcmp(k, "hurl")) hit = pg && S.canHurl && g.phase == PH_HURL && g.ht > -.06f; if (!strcmp(k, "lock")) hit = pg && g.phase == PH_PREHURL && S.markT > 2 && S.markGood; if (!strcmp(k, "switch")) hit = pg && g.phase == PH_SWITCH && g.phaseT > 1; if (!strcmp(k, "sim")) hit = g_simming; if (!strcmp(k, "over")) hit = pg && g.phase == PH_OVER && g.phaseT > 1; if (!strcmp(k, "post")) hit = g_page == PG_POST && g_pageT > 1;
            if (hit) { w[i].done = true; char b[64]; snprintf(b, sizeof b, "%s%s", prefix, k); snap(b); } }
        if (g_page == PG_POST) { overT += 1 / 60.0f; if (overT > 1.5f) break; } if (!left && fr > 600 && g_page == PG_NONE && prefix[0] == 'x') break; }
    LOG("%s: %s %d-%d turn %d", prefix, g_page == PG_POST ? "finished" : "stopped", G.score[0], G.score[1], G.turn); for (int i = 0; i < n; i++) if (!w[i].done) LOG("never saw %s%s", prefix, w[i].name);
}
static void runTour(int part) {
    const char* pre = part == 5 ? "obj\\t5_" : "obj\\t6_"; g_tourPre = pre; snprintf(g_savPath, sizeof g_savPath, "%s%stest.sav", g_dir, pre); snprintf(g_cfgPath, sizeof g_cfgPath, "%s%stest.cfg", g_dir, pre); g_cursor.x = 40; g_cursor.y = 700; cfg.diff = 0; run(.3f); show1(); show1(); cfg.turns = 3; cfg.team = 0; cfg.opp = 5; cfg.home = 1;
    if (part == 5) { for (int i = 0; i < 7; i++) League[0].p[i].r[R_POWER] = 99; startExhibition(); G.rng = 424243; Want w[] = { {"intro"}, {"card"}, {"aim"}, {"strike"}, {"swing"}, {"play"}, {"field"}, {"run"}, {"dial"}, {"replay1"}, {"replay2"}, {"meter"}, {"hurl"}, {"lock"}, {"switch"}, {"over"}, {"post"} }; watch("g_", w, sizeof w / sizeof *w, .42f, 900); if (g_page == PG_NONE) { press(VK_ESCAPE); run(.8f); snap("g_pause"); } DeleteFileA(g_cfgPath); return; }
    pageShot(PG_MAIN, "01_main"); pageShot(PG_EXHIB, "02_exhib"); pageShot(PG_ONLINE, "03_online"); g_rulePage = 0; g_ruleBack = PG_MAIN; pageShot(PG_RULES, "04_rules"); g_rulePage = 1; pageShot(PG_RULES, "04_rules2"); g_rulePage = 2; pageShot(PG_RULES, "04_rules3"); pageShot(PG_SETTINGS, "05_settings"); pageShot(PG_CREATE, "06_create");
    toMenu(PG_MAIN); Car.create("ROOKIE", "PORTER", 27, 0, 2, POS_HURLER, 0, 4242); g_haveCar = true; pageShot(PG_HUB, "c_1hub"); pageShot(PG_UPGRADE, "c_2train"); startCareerGame(); Want cw[] = { {"sim"}, {"card"}, {"meter"}, {"strike"}, {"over"}, {"post"} }; watch("c_", cw, sizeof cw / sizeof *cw, .3f, 1500); if (g_page == PG_POST) { beat(); g_hit[VK_RETURN] = true; tick(1 / 60.0f); run(1.2f); snap("c_3hub"); pageShot(PG_TABLE, "c_4table"); LOG("career after a game: round %d, xp %d, points %d", Car.round, Car.xp, Car.points); }
    DeleteFileA(g_savPath); DeleteFileA(g_cfgPath);
}
