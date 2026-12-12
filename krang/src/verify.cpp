// verify.cpp - build-time check: every puzzle has a solution, none starts solved, and the hub can be walked to the end.
// build.bat compiles and runs this before building the game. Prints the shortest solution it finds for each puzzle.
#include "levels.h"

int main(int argc, char** argv) {
    int bad = 0; size_t cap = 3000000; const char* only = argc > 1 ? argv[1] : 0;
    for (int i = 0; i < NLEVELS; i++) {
        const LevelDef& d = LEVELS[i]; if (only && !strchr(only, d.key)) continue;
        static Board b; char err[128] = ""; if (!parseLevel(d, b, err)) { printf("%c %-18s PARSE ERROR: %s\n", d.key, d.name, err); bad++; continue; }
        if (isSolved(b)) { printf("%c %-18s starts solved!\n", d.key, d.name); bad++; continue; }
        SolveResult r = solve(b, cap);
        if (!r.found) { printf("%c %-18s %s after %zu states\n", d.key, d.name, r.capped ? "NOT FOUND (cap)" : "UNSOLVABLE", r.states); bad++; continue; }
        static Board t; t = b; for (char c : r.path) { int dd = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; tryMove(t, dd); }
        if (!isSolved(t)) { printf("%c replay mismatch\n", d.key); bad++; }
        printf("%c %-18s %3zu moves  %8zu states  %s\n", d.key, d.name, r.path.size(), r.states, r.path.c_str());
    }
    static HubMap m; loadHub(m);
    // every door and gate crystal appears exactly once
    for (int i = 0; i < NLEVELS; i++) { int n = 0; for (int k = 0; k < m.w * m.h; k++) n += m.ch[k] == LEVELS[i].key; if (n != 1) { printf("hub: door %c appears %d times\n", LEVELS[i].key, n); bad++; } }
    // gates: each courtyard is solved on its own, cut out of the hub with every puzzle's land up and no gate's land up
    for (int g = 0; g < 4; g++) {
        const GateDef& gd = GATES[g]; static Board full, sub;
        buildHubBoard(m, [&](int i) { return m.ch[i] < 'w'; }, full);
        memset(&sub, 0, sizeof sub); sub.w = gd.x1 - gd.x0 + 1; sub.h = gd.y1 - gd.y0 + 1; sub.px = gd.ex - gd.x0; sub.py = gd.ey - gd.y0; sub.pdir = 2;
        int cell = -1;
        for (int y = 0; y < sub.h; y++) for (int x = 0; x < sub.w; x++) { int fi = (gd.y0 + y) * m.w + gd.x0 + x, si = y * sub.w + x; sub.terr[si] = full.terr[fi]; sub.obj[si] = full.obj[fi]; if (m.ch[fi] == gd.key) cell = si; }
        if (cell < 0) { printf("gate %c: crystal not inside its box\n", gd.key); bad++; continue; }
        CellLit goal = { cell, sub.obj[cell].col };
        if (goal(sub)) { printf("gate %c starts lit!\n", gd.key); bad++; continue; }
        SolveResult r = solve(sub, cap, goal);
        if (!r.found) { printf("gate %c %-14s %s after %zu states\n", gd.key, gd.name, r.capped ? "NOT FOUND (cap)" : "UNSOLVABLE", r.states); bad++; continue; }
        printf("gate %c %-14s %3zu moves  %8zu states  %s\n", gd.key, gd.name, r.path.size(), r.states, r.path.c_str());
    }
    // progression: open whatever door or gate the land allows (pieces count as walkable), until the end is reached
    bool solved[32] = {}, gates[4] = {}; int nsolved = 0, ngates = 0;
    for (;;) {
        static Board b; buildHubBoard(m, [&](int i) { return riseUp(m.ch[i], solved, gates); }, b);
        std::vector<u8> seen(m.w * m.h, 0); std::vector<int> st; st.push_back(m.sy * m.w + m.sx); seen[st[0]] = 1; int openDoor = -1, openGate = -1; bool end = false;
        while (!st.empty()) { int c = st.back(); st.pop_back(); if (m.ch[c] == '!') end = true; int x = c % m.w, y = c / m.w;
            for (int dd = 0; dd < 4; dd++) { int nx = x + DX[dd], ny = y + DY[dd]; if (nx < 0 || ny < 0 || nx >= m.w || ny >= m.h) continue; int n = ny * m.w + nx; char ch = m.ch[n];
                if (isDoor(ch) && !solved[levelIndex(ch)] && openDoor < 0) openDoor = levelIndex(ch);
                if (gateOf(ch) >= 0 && !gates[gateOf(ch)] && openGate < 0) openGate = gateOf(ch);
                bool walk = (b.terr[n] == T_GROUND || b.terr[n] == T_BRIDGE) && (b.obj[n].type == O_NONE || movable(b.obj[n].type) || b.obj[n].type == O_TURN);
                if (!seen[n] && walk) { seen[n] = 1; st.push_back(n); } } }
        if (end) { printf("hub: lighthouse reached with %d/%d puzzles and %d/4 gates\n", nsolved, NLEVELS, ngates); if (nsolved != NLEVELS || ngates != 4) { printf("hub: the end is reachable too early\n"); bad++; } break; }
        if (openDoor >= 0) { solved[openDoor] = true; nsolved++; }
        else if (openGate >= 0) { gates[openGate] = true; ngates++; }
        else { printf("hub: STUCK after %d solved, %d gates:", nsolved, ngates); for (int i = 0; i < NLEVELS; i++) if (!solved[i]) printf(" %c", LEVELS[i].key); printf("\n"); bad++; break; }
    }
    printf(bad ? "VERIFY FAILED (%d)\n" : "verify ok\n", bad);
    return bad ? 1 : 0;
}
