// verify.cpp - build-time check: every puzzle and gate has a solution, none starts solved, no two are the same, and the hub can be
// walked to both lighthouses but never past a gate that is still shut. Writes src\par.h (the fewest moves each puzzle can be done in)
// and obj\paths.txt (the solutions, which krang.exe --selftest then plays through the real game).
#include "levels.h"
#include <thread>
#include <atomic>

int main() {
    int bad = 0; const size_t cap = 4000000; const int TOTAL = NLEVELS + NGATES;
    static std::string line[200], path[200]; static bool fail[200]; static size_t states[200]; std::atomic<int> next(0);
    auto one = [&](int i) {
        static thread_local Board b; char err[128] = "", out[400]; bool gate = i >= NLEVELS; const LevelDef& d = gate ? GATE_MAPS[i - NLEVELS] : LEVELS[i];
        if (gate) snprintf(out, 400, "gate %-2d %-22s ", i - NLEVELS + 1, ""); else snprintf(out, 400, "%2d-%-4d %-22s ", d.region + 1, i - regionFirst(d.region) + 1, d.name);
        auto no = [&](const char* why) { line[i] = std::string(out) + why; fail[i] = true; };
        if (!parseLevel(d, b, err)) return no(err); if (isSolved(b)) return no("starts solved!");
        int crystals = 0; for (int k = 0; k < b.w * b.h; k++) crystals += b.obj[k].type == O_TARGET; if (gate && crystals != 1) return no("a gate needs exactly one crystal");
        if (gate && b.py != b.h - 2) return no("a gate is entered from its bottom row");
        SolveResult r = solve(b, cap); if (!r.found) return no(r.capped ? "NOT FOUND (cap)" : "UNSOLVABLE");
        char tail[64]; snprintf(tail, 64, "%3zu moves  %8zu states  ", r.path.size(), r.states); line[i] = std::string(out) + tail + r.path; path[i] = r.path; states[i] = r.states;
    };
    std::vector<std::thread> th; int nt = tmax(1, tmin(8, (int)std::thread::hardware_concurrency() / 2));
    for (int t = 0; t < nt; t++) th.emplace_back([&] { for (;;) { int i = next++; if (i >= TOTAL) return; one(i); } });
    for (auto& t : th) t.join();
    for (int i = 0; i < TOTAL; i++) { if (fail[i]) printf("%s\n", line[i].c_str()); bad += fail[i]; }
    for (int i = 0; i < NLEVELS; i++) for (int k = 0; k < i; k++) if (!strcmp(LEVELS[i].name, LEVELS[k].name)) { printf("two puzzles called %s\n", LEVELS[i].name); bad++; }
    FILE* f = fopen("obj\\solutions.txt", "wb"); if (f) { for (int i = 0; i < TOTAL; i++) fprintf(f, "%s\n", line[i].c_str()); fclose(f); }
    int moves = 0; for (int i = 0; i < NLEVELS; i++) moves += (int)path[i].size(); printf("%d puzzles and %d gates solved, %d moves in all (list in obj\\solutions.txt)\n", NLEVELS, NGATES, moves);

    // the hub: solve every door that can be walked to, then the gate, and so on. Only what is behind the open gates may be reachable.
    static HubMap m; loadHub(m); static Prog p; static Board b; int nsolved = 0, ngates = 0, fewest = 0; bool done = false;
    auto reach = [&](std::vector<u8>& seen, std::vector<int>& doors) {
        buildHubBoard(m, p, b); seen.assign(m.w * m.h, 0); doors.clear(); std::vector<int> st; st.push_back(b.idx(b.px, b.py)); seen[st[0]] = 1; std::vector<u8> got(NLEVELS, 0);
        while (!st.empty()) { int c = st.back(); st.pop_back(); for (int d = 0; d < 4; d++) { int x = c % m.w + DX[d], y = c / m.w + DY[d]; if (!b.in(x, y)) continue; int n = b.idx(x, y); if (seen[n]) continue;
            if (b.obj[n].type == O_GATE) { if (!got[b.obj[n].ori]) { got[b.obj[n].ori] = 1; doors.push_back(b.obj[n].ori); } continue; }
            u8 t = b.terr[n]; if (t == T_WATER || t == T_WALL || t == T_TREE || b.obj[n].type) continue; if (m.zone[n] && n != m.gate[m.zone[n] - 1].ey * m.w + m.gate[m.zone[n] - 1].ex && !(n % m.w == m.gate[m.zone[n] - 1].ex && n / m.w > m.gate[m.zone[n] - 1].ey)) continue;   // courtyards are dead ends
            seen[n] = 1; st.push_back(n); } } };
    std::vector<u8> seen; std::vector<int> doors;
    for (int r = 0; r < NREGIONS && !bad; r++) {
        if (r) { reach(seen, doors); int upto = regionFirst(r); for (int d : doors) if (d > upto) { printf("hub: %s can be reached before its region is open\n", LEVELS[d].name); bad++; } }
        const GateDef& gd = m.gate[r]; int entry = gd.ey * m.w + gd.ex, before = nsolved;
        // the shortest way: one puzzle at a time, in rows, until the gate can be reached
        { Prog keep = p; int need = 0; for (int k = regionFirst(r); k < regionFirst(r) + regionCount(r); k += 3) { reach(seen, doors); if (seen[entry]) { printf("hub: gate %d is reachable too early\n", r + 1); bad++; break; } if (std::find(doors.begin(), doors.end(), k) == doors.end()) { printf("hub: %s cannot be reached down the middle\n", LEVELS[k].name); bad++; break; } p.solved[k] = true; need++; }
            reach(seen, doors); if (!seen[entry]) { printf("hub: gate %d cannot be reached down the middle\n", r + 1); bad++; } fewest += need; p = keep; }
        for (;;) { reach(seen, doors); bool any = false; for (int d : doors) if (!p.solved[d]) { p.solved[d] = true; nsolved++; any = true; } if (!any) break; }
        if (nsolved - before != regionCount(r)) { printf("hub: only %d of %d puzzles reachable in region %d\n", nsolved - before, regionCount(r), r + 1); bad++; }
        reach(seen, doors); if (!seen[entry]) { printf("hub: gate %d cannot be reached\n", r + 1); bad++; }
        for (int k = 0; k < 2; k++) if (seen[m.pad[k]] != (k == 0 && r > LIGHT_REGION)) { printf("hub: lighthouse %d reachable at the wrong time (region %d)\n", k + 1, r + 1); bad++; }
        p.gates[r] = true; ngates++; reach(seen, doors);
        if (r == LIGHT_REGION) { if (!seen[m.pad[0]]) { printf("hub: first lighthouse out of reach\n"); bad++; } p.kept = true; }
        if (r == NREGIONS - 1) { if (!seen[m.pad[1]]) { printf("hub: last lighthouse out of reach\n"); bad++; } done = true; }
    }
    if (!bad && (!done || nsolved != NLEVELS)) { printf("hub: %d puzzles, %d gates and no ending\n", nsolved, ngates); bad++; }
    if (!bad) {
        printf("hub: %d by %d, both lighthouses reachable, at least %d puzzles and %d gates to the end\n", m.w, m.h, fewest, ngates);
        f = fopen("src\\par.h", "wb"); if (f) { fprintf(f, "// written by verify.cpp: the fewest moves each puzzle can be solved in, found by brute force\nstatic const int PAR[] = {"); for (int i = 0; i < NLEVELS; i++) fprintf(f, "%s%d,", i % 25 ? " " : "\n    ", (int)path[i].size()); fprintf(f, "\n};\n"); fclose(f); }
        f = fopen("obj\\paths.txt", "wb"); if (f) { for (int i = 0; i < TOTAL; i++) fprintf(f, "%s\n", path[i].c_str()); fclose(f); }
    }
    if (bad) printf("VERIFY FAILED (%d)\n", bad); else printf("verify ok\n");
    return bad ? 1 : 0;
}
