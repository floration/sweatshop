// careertests.h - part of the self test: what counts and what does not, what opens what, the menus around it, and the sound.
#pragma once

static void audioTests(Renderer& R, Game& G, Audio& A) {
    // the mixer without a sound card: the game's numbers jump about, the sound must not. The seams between blocks have to be as smooth as the inside of one
    static Audio B; B.prepare(0.8f); static short o[Audio::N * 2]; double seam = 0, in = 0; int ns = 0, ni = 0, loud = 0; short last = 0;
    for (int k = 0; k < 3000; k++) { bool hi = (k / 7) & 1; B.windK = hi ? 1.6f : 0.14f; B.windHi = 0.2f; B.flutterK = hi ? 0.0f : 2.5f; B.volume = (k / 50) & 1 ? 0.8f : 0.3f; B.mixInto(o); if (k) { seam += abs(o[0] - last); ns++; } for (int i = 1; i < Audio::N; i++) { in += abs(o[i * 2] - o[i * 2 - 2]); ni++; loud += abs(o[i * 2]) > 31900; } last = o[Audio::N * 2 - 2]; }
    LOG("mixer: a step across a seam is %.0f on average, inside a block %.0f, %d samples at the limit", seam / ns, in / ni, loud);
    // the real one, silent, while the game does its heaviest work
    FrameDesc fd; const float dt = 1.0f / 60; const int d0 = A.dry; G.botOn = true; for (int l = 0; l < NLEVELS; l++) { G.buildLevel(l); G.lv = l; G.startJump(); for (int i = 0; i < 400; i++) { Input b = G.botInput(); G.update(dt, b); G.render(fd, dt); R.draw(fd); } pump(); }
    LOG("sound card: %s, ran dry %d times while building and flying all zones, never fewer than %d blocks waiting, keeps %d ready", A.ok ? "on" : "NONE", A.dry - d0, (int)A.lowest, (int)A.want);
}

static void careerTests(Renderer& R, Game& G, Audio& A) {
    FrameDesc fd; const float dt = 1.0f / 60; int wrong = 0; Input no; memset(&no, 0, sizeof no); G.botOn = true; G.set.suit = false; for (int i = 0; i < NLEVELS; i++) { G.foundMask[i] = G.goalMask[i] = 0; for (int s = 0; s < 2; s++) G.best[s][i] = G.bestMedal[s][i] = 0; }
    auto must = [&](bool ok, const char* what) { if (!ok) wrong++; LOG("  %s %s", ok ? "ok   " : "WRONG", what); };
    auto press = [&](int k) { Input in = no; if (k == 0) in.act = true; if (k == 1) in.up = true; if (k == 2) in.down = true; if (k == 3) in.right = true; if (k == 4) in.back = in.pause = true; G.update(dt, in); };
    auto wait = [&](float t) { for (int i = 0; i < t * 60; i++) G.update(dt, no); };
    auto fly = [&]() { for (int i = 0; i < 60 * 300 && G.ph != P_LANDED; i++) { Input b = G.botInput(); G.update(dt, b); G.render(fd, dt); if (i % 60 == 0) pump(); } };
    auto pic = [&](const char* n) { shot(R, G, fd, n); };
    G.buildLevel(0); G.lv = G.sel = G.wantLv = 0; G.goTitle(); wait(0.2f); pic("c_main"); press(0); must(G.menu == MN_CAREER && G.sel == 0, "CAREER opens the zones"); pic("c_career_new");
    int open = 0; for (int i = 0; i < NLEVELS; i++) open += G.isOpen(i); must(open == 1, "only one zone is open at the start"); press(2); press(0); must(G.ph == P_TITLE, "a locked one does not start"); pic("c_locked"); press(1); press(0); must(G.ph == P_LEDGE && G.lv == 0, "the first one does"); wait(0.5f); pic("c_edge");
    // a ring, and then into the ground
    G.launch(0, 0); G.got[0] = true; G.ringsHit = 1; G.score = 900; G.exitPts = 200; G.landHard(false, true); must(G.score == 0, "dead: no score"); wait(4); must(G.ph == P_RESULTS && G.total == 0 && G.medal == 0 && !G.newBest && G.best[0][0] == 0, "dead: no total, no medal, no best"); must(G.foundCount(0) == 0 && G.goalsDone(0) == 0, "dead: the ring and the goals are not his"); wait(6); pic("c_dead"); press(0); must(G.ph == P_LEDGE && G.lv == 0 && !G.got[0], "space jumps again");
    G.launch(0, 0); G.got[1] = true; G.landHard(false, true); wait(1); press(0); must(G.ph == P_LEDGE && G.foundCount(0) == 0, "space right after a crash jumps again");
    G.launch(0, 0); G.got[2] = true; G.ph = P_CANOPY; G.vel = V(0, -12, 0); G.land(false, false); must(G.crashed, "12 m/s down is a crash"); G.toResults(); must(G.total == 0 && G.foundCount(0) == 0, "crash landing: nothing counts"); press(0); G.toResults(); (void)0;
    // a proper jump
    G.startJump(); G.botFind = -1; fly(); G.got[3] = true; must(!G.failed(), "the bot lands"); wait(1); press(0); must(G.ph == P_RESULTS, "space after landing shows the score"); must(G.total > 0 && G.best[0][0] == G.total && (G.foundMask[0] & 8), "a good landing counts, and the ring with it"); LOG("  goals %d, new %d, opened %d", G.goalMask[0], G.goalNew, G.opened);
    must(G.isOpen(1) && G.opened == 1 && !G.isOpen(2), "two goals open the next zone and no more"); wait(6); pic("c_opened"); wait(0.4f); press(0); must(G.ph == P_LEDGE && G.lv == 0, "space repeats the same zone");
    G.toResults(); wait(0.5f); press(3); press(0); must(G.ph == P_LEDGE && G.lv == 1, "NEXT ZONE goes on"); G.toResults(); wait(0.5f); press(3); must(G.resSel == 2, "a locked next zone is skipped"); press(0); must(G.menu == MN_CAREER && G.sel == 1, "LEVEL OVERVIEW goes back to the zones"); wait(0.5f); pic("c_career_two"); press(0); must(G.ph == P_LEDGE, "and from there into a jump"); press(4); press(1); press(0); must(G.menu == MN_CAREER, "so does the pause menu"); press(4); must(G.menu == MN_MAIN, "back goes to the main menu");
    G.goalMask[1] = 3; G.goalMask[2] = 7; G.goalMask[3] = 5; G.foundMask[2] = 63; G.foundMask[1] = 7; G.best[0][1] = 1831; G.best[0][2] = 2248; G.bestMedal[0][1] = 2; G.bestMedal[0][2] = 4; G.openCareer(4); wait(1); pic("c_career_mid");
    for (int f = 1; f < NFONT; f++) { G.set.type.font = f; char nm[24]; snprintf(nm, sizeof nm, "c_career_f%d", f); pic(nm); } G.set.type = Type();
    LOG("career: %d wrong", wrong); audioTests(R, G, A);
    RECT rc = { 0, 0, 1920, 1080 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); SetWindowPos(g_wnd, 0, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER | SWP_NOACTIVATE); G.goCareer(4); for (int i = 0; i < 6; i++) { pump(); G.render(fd, dt); R.draw(fd); }
    pic("c_hd_career"); G.menu = MN_MAIN; pic("c_hd_main"); G.lv = 0; G.startJump(); wait(0.5f); pic("c_hd_edge"); G.nearCount = 3; fly(); wait(12); pic("c_hd_results");
}
