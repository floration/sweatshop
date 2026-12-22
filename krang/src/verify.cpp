// verify.cpp - build-time check: every puzzle and gate has a solution, none starts solved, and the hub can be walked to both ends
// but never too early. Writes src\par.h (the fewest moves each puzzle can be done in) and obj\paths.txt (the solutions, which
// krang.exe --selftest then plays through the real game).
#include "levels.h"
#include <thread>
#include <atomic>

int main() {
    int bad = 0; const size_t cap = 3000000; const int TOTAL = NLEVELS + NGATES;
    static HubMap m; loadHub(m); static std::string line[64], path[64]; static bool fail[64]; std::atomic<int> next(0);
    auto one = [&](int i) {
        static thread_local Board b, full; char err[128] = "", out[400]; SolveResult r;
        if (i < NLEVELS) {
            const LevelDef& d = LEVELS[i]; if (!parseLevel(d, b, err)) { snprintf(out, 400, "%c %-18s PARSE ERROR: %s", d.key, d.name, err); line[i] = out; fail[i] = true; return; }
            if (isSolved(b)) { snprintf(out, 400, "%c %-18s starts solved!", d.key, d.name); line[i] = out; fail[i] = true; return; }
            r = solve(b, cap); snprintf(out, 400, "%c %-18s ", d.key, d.name);
        } else {   // gates: cut out of the hub with every puzzle's land up and no gate's land up
            int g = i - NLEVELS; const GateDef& gd = GATES[g]; buildHubBoard(m, [&](int k) { return findIn(GATE_RISE, m.ch[k]) < 0; }, full); full.px = gd.ex; full.py = gd.ey;
            int cell = cutGate(m, full, g, b); snprintf(out, 400, "gate %d %-18s ", g, gd.name); if (cell < 0) { line[i] = std::string(out) + "has no crystal in its box"; fail[i] = true; return; }
            CellLit goal = { cell, b.obj[cell].col }; if (goal(b)) { line[i] = std::string(out) + "starts lit!"; fail[i] = true; return; }
            r = solve(b, cap, goal);
        }
        char tail[64]; if (!r.found) { fail[i] = true; line[i] = std::string(out) + (r.capped ? "NOT FOUND (cap)" : "UNSOLVABLE"); return; }
        snprintf(tail, 64, "%3zu moves  %8zu states  ", r.path.size(), r.states); line[i] = std::string(out) + tail + r.path; path[i] = r.path;
    };
    std::vector<std::thread> th; int nt = tmax(1, tmin(8, (int)std::thread::hardware_concurrency()));
    for (int t = 0; t < nt; t++) th.emplace_back([&] { for (;;) { int i = next++; if (i >= TOTAL) return; one(i); } });
    for (auto& t : th) t.join();
    for (int i = 0; i < TOTAL; i++) { printf("%s\n", line[i].c_str()); bad += fail[i]; }

    for (int i = 0; i < NLEVELS; i++) { int n = 0; for (int k = 0; k < m.w * m.h; k++) n += m.ch[k] == LEVELS[i].key; if (n != 1) { printf("hub: door %c appears %d times\n", LEVELS[i].key, n); bad++; } }
    // progression: open whatever door or gate the land allows (pieces, ice and lilies count as walkable), until the end is reached
    static Prog p; int nsolved = 0, ngates = 0;
    for (;;) {
        static Board b; buildHubBoard(m, [&](int i) { return riseUp(m.ch[i], p); }, b);
        std::vector<u8> seen(m.w * m.h, 0); std::vector<int> st; st.push_back(m.sy * m.w + m.sx); seen[st[0]] = 1; int openDoor = -1, openGate = -1; bool end1 = false, end2 = false;
        while (!st.empty()) { int c = st.back(); st.pop_back(); if (m.ch[c] == '!') end1 = true; if (m.ch[c] == H_PAD2) end2 = true; int x = c % m.w, y = c / m.w;
            for (int dd = 0; dd < 4; dd++) { int nx = x + DX[dd], ny = y + DY[dd]; if (nx < 0 || ny < 0 || nx >= m.w || ny >= m.h) continue; int n = ny * m.w + nx; char ch = m.ch[n];
                if (isDoor(ch) && !p.solved[levelIndex(ch)] && openDoor < 0) openDoor = levelIndex(ch);
                if (gateOf(ch) >= 0 && !p.gates[gateOf(ch)] && openGate < 0) openGate = gateOf(ch);
                u8 t = b.terr[n]; bool walk = (t == T_GROUND || t == T_BRIDGE || t == T_ICE || t == T_LILY) && (b.obj[n].type == O_NONE || movable(b.obj[n].type) || b.obj[n].type == O_TURN);
                if (!seen[n] && walk) { seen[n] = 1; st.push_back(n); } } }
        if (end1 && !p.kept) { printf("hub: first lighthouse with %d puzzles and %d gates\n", nsolved, ngates); if (nsolved != 16 || ngates != 4) { printf("hub: too early\n"); bad++; } p.kept = true; continue; }
        if (end2) { printf("hub: other lighthouse with %d/%d puzzles and %d/%d gates\n", nsolved, NLEVELS, ngates, NGATES); if (nsolved != NLEVELS || ngates != NGATES) { printf("hub: too early\n"); bad++; } break; }
        if (openDoor >= 0) { p.solved[openDoor] = true; nsolved++; }
        else if (openGate >= 0) { p.gates[openGate] = true; ngates++; }
        else { printf("hub: STUCK after %d solved, %d gates\n", nsolved, ngates); bad++; break; }
    }
    if (!bad) {
        FILE* f = fopen("src\\par.h", "wb"); if (f) { fprintf(f, "// written by verify.cpp: the fewest moves each puzzle can be solved in, found by brute force\nstatic const int PAR[] = {"); for (int i = 0; i < NLEVELS; i++) fprintf(f, " %d,", (int)path[i].size()); fprintf(f, " };\n"); fclose(f); }
        f = fopen("obj\\paths.txt", "wb"); if (f) { for (int i = 0; i < TOTAL; i++) fprintf(f, "%s\n", path[i].c_str()); fclose(f); }
    }
    if (bad) printf("VERIFY FAILED (%d)\n", bad); else printf("verify ok\n");
    return bad ? 1 : 0;
}
