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
    // hub: open doors in any order the land allows and make sure everything is reachable
    static HubMap m; loadHub(m); bool solved[32] = {}; int nsolved = 0;
    for (;;) {
        bool all = nsolved == NLEVELS; std::vector<u8> seen(m.w * m.h, 0); std::vector<int> st; st.push_back(m.sy * m.w + m.sx); seen[st[0]] = 1; int opened = -1; bool end = false;
        while (!st.empty()) { int c = st.back(); st.pop_back(); if (m.ch[c] == '!') end = true; int x = c % m.w, y = c / m.w;
            for (int dd = 0; dd < 4; dd++) { int nx = x + DX[dd], ny = y + DY[dd]; if (nx < 0 || ny < 0 || nx >= m.w || ny >= m.h) continue; int n = ny * m.w + nx; char ch = m.ch[n];
                if (isDoor(ch) && !solved[levelIndex(ch)] && opened < 0) opened = levelIndex(ch);
                if (!seen[n] && hubWalk(ch, solved, all)) { seen[n] = 1; st.push_back(n); } } }
        if (end) { printf("hub: all %d puzzles reachable, lighthouse reached\n", NLEVELS); break; }
        if (opened < 0) { printf("hub: STUCK after %d solved:", nsolved); for (int i = 0; i < NLEVELS; i++) if (!solved[i]) printf(" %c", LEVELS[i].key); printf("\n"); bad++; break; }
        solved[opened] = true; nsolved++;
    }
    printf(bad ? "VERIFY FAILED (%d)\n" : "verify ok\n", bad);
    return bad ? 1 : 0;
}
