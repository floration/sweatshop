// selftest.h - krang.exe --selftest: the game plays itself from the first islet to both endings through its real key handling.
// Runs without a window. build.bat runs it after every build. Included by main.cpp once the game itself is defined.
#pragma once

struct SelfTest {
    FILE* log; int fails = 0; std::vector<std::string> paths; std::vector<int> from, order;
    bool check(bool ok, const char* fmt, ...) { if (ok) return true; fails++; va_list a; va_start(a, fmt); fprintf(log, "FAIL "); vfprintf(log, fmt, a); fputc('\n', log); va_end(a); return false; }
    void tick(int n) { for (int i = 0; i < n; i++) G.update(1 / 60.0f); }
    void press(int k) { keyQ.push_back(k); tick(1); for (int i = 0; i < 60 && G.animT < 1; i++) tick(1); }
    void go(int d) { static const int K[4] = { VK_UP, VK_RIGHT, VK_DOWN, VK_LEFT }; press(K[d]); }
    // everywhere that can be walked to across empty land, nearest first. Courtyards are left alone past their entrance.
    void flood() {
        Board& b = G.hb; from.assign(b.w * b.h, -1); order.clear(); int s = b.idx(b.px, b.py); from[s] = s; order.push_back(s);
        for (size_t i = 0; i < order.size(); i++) for (int d = 0; d < 4; d++) {
            int x = order[i] % b.w + DX[d], y = order[i] / b.w + DY[d]; if (!b.in(x, y)) continue; int n = b.idx(x, y); u8 t = b.terr[n]; int g = gateAt(G.hub, x, y);
            if (from[n] >= 0 || (t != T_GROUND && t != T_BRIDGE && t != T_ICE) || b.obj[n].type || G.hub.deco[n] == D_PAD) continue;
            if (g >= 0 && (x != G.hub.gate[g].ex || y < G.hub.gate[g].ey)) continue;
            from[n] = order[i]; order.push_back(n);
        }
    }
    bool walk(int target) {   // along the way flood found
        Board& b = G.hb; int s = b.idx(b.px, b.py); std::vector<int> steps; for (int c = target; c != s; c = from[c]) steps.push_back(c);
        while (!steps.empty()) {
            int c = steps.back(); steps.pop_back(); int at = b.idx(b.px, b.py), d = c == at - b.w ? 0 : c == at + 1 ? 1 : c == at + b.w ? 2 : 3; go(d);
            if (b.idx(b.px, b.py) != c) return check(false, "hub walk blocked at %d,%d", c % b.w, c / b.w);
        }
        return true;
    }
    void puzzle(int li) {
        const char* name = LEVELS[li].name; tick(60); if (!check(G.mode == Game::PUZZLE && G.cur == li && !G.fadeDir, "%s did not open", name)) return;
        const std::string& p = paths[li]; for (size_t i = 0; i < p.size() / 2; i++) go(moveDir(p[i])); for (size_t i = 0; i < p.size() / 2; i++) press('Z');
        check(sameState(G.b, G.start) && G.b.n == 0, "%s: undo does not lead back to the start", name);
        if (p.size() < 20) { press('H'); for (int i = 0; i < 2000 && G.hint.kind == Hint::LOOKING; i++) { Sleep(5); tick(1); } check(G.hint.kind == Hint::PUSH || G.hint.kind == Hint::STAND, "%s: hint gave %d", name, (int)G.hint.kind); }
        for (char c : p) go(moveDir(c)); check(G.won && G.b.n == PAR[li], "%s not solved by its solution", name);
        if (li & 1) { tick(60); press(VK_SPACE); }   // half of them leave by key press, half by waiting
        int waited = 0; while (G.mode == Game::PUZZLE && waited++ < 900) tick(1);
        check(G.mode == Game::HUB, "%s never returned to the hub", name);
        for (int i = 0; i < 300; i++) { tick(1); if (!check(G.mode == Game::HUB && (i < 60 || !G.fadeDir), "%s: hub did not stay put after winning", name)) return; }   // longer than the 4 s after which a won puzzle leaves by itself
        check(G.pr.solved[li] && G.perfect(li), "%s not recorded", name);
    }
    void gate(int g) {
        Board& b = G.hb; const GateDef& gd = G.hub.gate[g]; const std::string& p = paths[NLEVELS + g];
        for (size_t i = 0; i < p.size() / 2; i++) go(moveDir(p[i])); press('R'); check(b.px == gd.ex && b.py == gd.ey, "reset in gate %d did not go back to its entrance", g + 1);
        for (char c : p) go(moveDir(c)); check(G.pr.gates[g], "gate %d not opened by its solution", g + 1); press('R');   // r also puts the pieces back, so nothing fences you in
    }
    void play() {
        int ends = 0;
        for (int guard = 0; guard < 400 && ends < 2 && !fails; guard++) {
            Board& b = G.hb; bool did = false; for (int i = 0; i < 1200 && !G.rising.empty(); i++) tick(1); if (!check(G.rising.empty(), "land never finished rising")) break; flood();
            for (size_t i = 0; i < order.size() && !did; i++) for (int d = 0; d < 4 && !did; d++) {
                int x = order[i] % b.w + DX[d], y = order[i] / b.w + DY[d]; if (!b.in(x, y)) continue; Obj o = b.obj[b.idx(x, y)];
                if (o.type != O_GATE || G.pr.solved[o.ori]) continue; did = true; if (walk(order[i])) { go(d); puzzle(o.ori); }
            }
            for (int g = 0; g < NGATES && !did; g++) { int e = b.idx(G.hub.gate[g].ex, G.hub.gate[g].ey); if (G.pr.gates[g] || from[e] < 0) continue; did = true; if (walk(e)) gate(g); }
            for (int k = 0; k < 2 && !did; k++) {
                int below = G.hub.pad[k] + b.w; if ((k == 0 && G.pr.kept) || from[below] < 0) continue; did = true; if (!walk(below)) break;
                go(0); check(G.mode == Game::ENDING, "no ending"); tick(300); press(VK_SPACE); check(G.mode == Game::HUB, "stuck in the ending"); ends++;
            }
            if (!did) { check(false, "stuck: nothing left to reach with %d puzzles, %d gates", G.nSolved(), G.nGates()); break; }
        }
        check(ends == 2 && G.nPerfect() == NLEVELS && G.nGates() == NGATES, "finished with %d endings, %d puzzles, %d gates", ends, G.nPerfect(), G.nGates());
    }
    void chart() {   // it takes you to every region
        for (int r = 0; r < NREGIONS && !fails; r++) {
            press(VK_TAB); check(G.map, "the chart did not open"); for (int i = 0; i < NREGIONS; i++) press(VK_UP); for (int i = 0; i < r; i++) press(VK_DOWN); press(VK_RETURN); tick(90);
            check(!G.map && G.hb.px == G.hub.startX[r] && G.hb.py == G.hub.startY[r] && G.here() == r, "the chart did not lead to region %d", r + 1);
        }
    }
    void saves(const char* dir) {
        snprintf(G.savePath, sizeof G.savePath, "%sobj\\test.sav", dir); G.noSave = false; G.save(); Prog was = G.pr; static int bw[160]; memcpy(bw, G.best, sizeof bw); G.load();
        check(!memcmp(&was, &G.pr, sizeof was) && !memcmp(bw, G.best, sizeof bw) && G.home == NREGIONS - 1, "the save does not load back the same");
        // and one from when the game had 25 puzzles
        FILE* old = fopen(G.savePath, "wb"); if (!check(old != 0, "cannot write obj\\test.sav")) return;
        for (int i = 0; i < NLEVELS; i++) if (LEVELS[i].key) fputc(LEVELS[i].key, old); fprintf(old, "%s!\n", GATE_SAVE);
        for (int i = 0; i < NLEVELS; i++) if (LEVELS[i].key) fprintf(old, "%c %d\n", LEVELS[i].key, 90); fclose(old);
        G.load(); for (int i = 0; i < NLEVELS; i++) if (LEVELS[i].key) check(G.pr.solved[i] && G.best[i] == 90, "an old save lost %s", LEVELS[i].name);
        check(G.nSolved() == 25 && G.nGates() == 7 && G.pr.kept && G.home == 7, "an old save loaded wrong: %d puzzles, %d gates, region %d", G.nSolved(), G.nGates(), G.home + 1);
    }
    int run(const char* dir) {
        char f[MAX_PATH]; snprintf(f, sizeof f, "%sobj\\selftest.txt", dir); log = fopen(f, "w"); if (!log) return 1;
        snprintf(f, sizeof f, "%sobj\\paths.txt", dir); FILE* pf = fopen(f, "r"); char line[512]; while (pf && fgets(line, sizeof line, pf)) { line[strcspn(line, "\r\n")] = 0; paths.push_back(line); } if (pf) fclose(pf);
        if (!check((int)paths.size() == NLEVELS + NGATES, "obj\\paths.txt is missing or old")) { fclose(log); return 1; }
        G.noSave = true; memset(&G.pr, 0, sizeof G.pr); memset(G.best, 0, sizeof G.best); G.home = 0; G.init(); press(VK_SPACE);
        play(); if (!fails) chart(); if (!fails) saves(dir);
        if (fails) fprintf(log, "playthrough FAILED (%d)\n", fails); else fprintf(log, "playthrough ok: every puzzle, gate and both endings, the chart, new and old saves\n");
        fclose(log); return fails ? 1 : 0;
    }
};
