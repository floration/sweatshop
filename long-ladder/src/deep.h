// deep.h - part of gen.cpp: looks for boards on which the player of player.h walks far more than it would have to.
// gen.req: "0 -1" lists that ratio for all jobs, "90 -1 3 5" searches 90 seconds each for the kinds 3 and 5 of DEEP
#pragma once
#include "player.h"

static const Spec DEEP[] = {
    { "0 crates and a gap", 9, 7, "11", 1, 0, 0, 6, 0, "5", 0, 0, 0, 0 },
    { "1 long crates in a small room", 8, 7, "221", 0, 0, 0, 3, 0, "4", 0, 0, 0, 0 },
    { "2 two ladders, two waters", 9, 7, "", 2, 0, 0, 4, 0, "43", 0, 0, 0, 0 },
    { "3 two ladders, gate, water", 9, 8, "", 1, 0, 0, 3, 1, "53", 0, 0, 0, 0 },
    { "4 two gates, a crate", 9, 8, "1", 0, 0, 0, 3, 2, "4", 0, 0, 0, 0 },
    { "5 ice and crates", 9, 7, "11", 0, 2, 0, 5, 0, "4", 0, 0, 0, 0 },
    { "6 saw, gate, water", 9, 7, "", 1, 0, 0, 3, 1, "6", 0, 0, 0, 0, 1 },
    { "7 weld, gate, crate", 9, 7, "1", 0, 0, 0, 3, 1, "32", 0, 0, 0, 0, 0, 1 },
    { "8 two men, gate, crate", 9, 7, "1", 0, 0, 0, 3, 1, "4", 0, 0, 0, 0, 0, 0, 1 },
    { "9 two men, two ladders, water", 9, 7, "", 0, 0, 0, 3, 0, "43", 0, 0, 0, 0, 0, 0, 2 },
    { "10 beams, gap, gate", 9, 8, "21", 1, 0, 0, 3, 1, "4", 0, 0, 0, 0 },
    { "11 two ladders, crate, gate, water", 9, 7, "1", 1, 0, 0, 3, 1, "43", 0, 0, 0, 0 },
    { "12 two ladders, two gates", 9, 8, "", 0, 0, 0, 3, 2, "43", 0, 0, 0, 0 },
    { "13 two ladders, two gates, a crate", 9, 7, "1", 0, 0, 0, 3, 2, "43", 0, 0, 0, 0 },
    { "14 two gates, a long crate and a short one", 9, 7, "21", 0, 0, 0, 3, 2, "4", 0, 0, 0, 0 },
};
static const int NDEEP = sizeof DEEP / sizeof *DEEP;

static float untidy(const Cand& c) {   // pieces standing about in the room; the edge may have any shape
    const Board& b = c.b; const int NT = b.w * b.h; float m = 0; bool seen[MAXT] = {}; std::vector<int> z;
    for (int i = 0; i < NT; i++) { if (b.t[i] == T_GATE) { auto w = [&](int j) { return b.t[j] == T_WALL || b.t[j] == T_GATE; }; if (!(w(i - 1) && w(i + 1)) && !(w(i - b.w) && w(i + b.w))) m += 6; } if (rim(b, i) || seen[i] || b.t[i] == T_FLOOR || b.t[i] == T_GATE) continue; bool touch = false; z.assign(1, i); seen[i] = true; while (!z.empty()) { const int k = z.back(); z.pop_back(); for (int d = 0; d < 4; d++) { const int j = nextTile(b, k, DX[d], DY[d]); if (rim(b, j)) { touch = true; continue; } if (!seen[j] && b.t[j] == b.t[i]) { seen[j] = true; z.push_back(j); } } } m += touch ? .8f : 1.6f; } return m;
}
static int setups(const Board& b, const St& s0, const std::vector<int>& p, int* pushes = 0) { std::unordered_set<uint64_t> t; St s = s0; t.insert(setup(b, s)); for (int m : p) { St o; Info I; if (m == MV_SWAP) o = s.swapped(); else stepSim(b, s, m, o, &I); if (pushes) *pushes += (int)I.seg.size(); s = o; t.insert(setup(b, s)); } return (int)t.size(); }
static float average(const Player& P, int think, int runs, int cap) { float a = 0; for (int k = 0; k < runs; k++) a += P.walk(think, 77 + k * 1313, cap); return a / runs; }

static void evalDeep(Cand& c, const Spec&, Graph& S, size_t cap, float floor1) {
    c.score = -1e9f; c.g.l = -1; if (!sane(c.b, c.s)) return; const Board& b = c.b; const int NT = b.w * b.h; if (!S.run(b, c.s, cap)) return;
    struct Try { float v; Goal g; int e, pr; }; std::vector<Try> tr; int most = 0;
    for (int L = 2; L <= MAXLEN; L++) for (int a = 0; a < 2; a++) for (int i = 0; i < NT; i++) { const int k = S.best[L][a][i]; if (k < 0) continue; most = std::max(most, S.dist[k]); if (S.dist[k] < 9) continue; bool ok = true; for (int j = 0; j < L && ok; j++) { const int t = i + j * (a ? b.w : 1); ok = b.t[t] == T_FLOOR && !b.ch[t]; } if (!ok) continue; Goal g; g.l = i; g.ax = a; g.len = L; const int pr = prizeAt(b, g); if (pr < 0) continue; tr.push_back({ (float)S.dist[k], g, k, pr }); }
    if (tr.empty()) { c.score = -300.f + most; return; } for (Try& t : tr) { std::vector<int> p = S.path(t.e); int push = 0; const int n = setups(b, c.s, p, &push); t.v = n * 1.f + std::min(push, 8) * .4f - std::max(0, stepsIn(p) - 45) * .5f; }
    std::sort(tr.begin(), tr.end(), [](const Try& x, const Try& y) { return x.v > y.v; }); const float mess = untidy(c) * 1.5f; float best = -1e9f; Goal bg; std::vector<int> bp; int pr = -1;
    c.score = -100 + tr[0].v; if (c.score + 100 < floor1) return;   // not deep enough to be worth a walk
    for (size_t k = 0; k < tr.size() && k < 2; k++) { c.g = tr[k].g; c.p = S.path(tr[k].e); const Player P(b, S, c.g); const float w = sqrtf(average(P, 100, 1, 2500) * average(P, 300, 1, 1500)); const int n = stepsIn(c.p); const float v = 10 * log2f(w + 1) - 5 * log2f((float)n) + tr[k].v * .5f - mess - std::max(0, n - 50) * .8f; if (v > best) { best = v; bg = c.g; bp = c.p; pr = tr[k].pr; } }
    c.g = bg; c.p = bp; c.prop = pr; c.score = best;
}
static std::string reportDeep(const Cand& c) {
    Graph G; G.run(c.b, c.s, 1000000); const Player P(c.b, G, c.g); const float n = (float)stepsIn(c.p); char h[400]; std::string lost; Solver T; int need = 0; for (int f = 1; f <= R_LAST; f <<= 1) { T.run(c.b, c.s, f, c.g, 400000); if (T.best[c.g.len][c.g.ax][c.g.l] < 0 && !T.full) need |= f; }
    snprintf(h, sizeof h, "score %.1f  ratio %.1f %.1f %.1f (thinking 40, 150, 500)  %d steps  %d set-ups  %d places, %d of them alive  ", c.score, average(P, 40, 3, 6000) / n, average(P, 150, 3, 6000) / n, average(P, 500, 3, 6000) / n, stepsIn(c.p), setups(c.b, c.s, c.p), (int)G.st.size(), P.alive); std::string r = h + pathText(c.p) + "\n" + show(c);
    snprintf(h, sizeof h, "%d, %d,\n      \"%s\", \"%s\", %d, %d, %d, %d, %d, %d\n", c.b.x(c.prop), c.b.y(c.prop), mapText(c.b).c_str(), thingText(c.b, c.s).c_str(), c.b.x(c.g.l), c.b.y(c.g.l), c.g.ax, c.g.len, stepsIn(c.p), need); return r + "  " + h;
}
static void listDeep(FILE* out) { for (int i = 0; i < NLV; i++) { Cand c; Graph G; if (!load(LV[i], c.b, c.s, c.g)) continue; if (!G.run(c.b, c.s, 1500000)) { fprintf(out, "id %3d too big\n", i); continue; } const int e = G.best[c.g.len][c.g.ax][c.g.l]; if (e < 0) continue; const Player P(c.b, G, c.g); const float n = (float)G.dist[e]; fprintf(out, "id %3d %-22s %2.0f steps %2d set-ups  ratio %6.1f %6.1f %6.1f  %7d places, %7d alive\n", i, LV[i].name, n, setups(c.b, c.s, G.path(e)), average(P, 40, 5, 20000) / n, average(P, 150, 5, 20000) / n, average(P, 500, 5, 20000) / n, (int)G.st.size(), P.alive); fflush(out); } }
static void searchDeep(FILE* out, float secs, int id) {
    const Spec& q = DEEP[id]; const size_t cap = id > 11 ? 110000 : 60000; std::vector<Cand> top; std::mutex mx; auto t0 = std::chrono::steady_clock::now(); auto over = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() > secs; }; std::vector<std::thread> th; long long evals = 0; int climbs = 0;
    for (int t = 0; t < 9; t++) th.emplace_back([&, t]() {
        R r; r.s = (uint32_t)(t * 7919 + id * 104729 + 17 + GetTickCount()) | 1; Graph S; long long n0 = 0;
        while (!over()) {
            Cand c; for (int k = 0; k < 12 && !over(); k++) { Cand n; random(n, q, r); if (!sane(n.b, n.s)) continue; evalDeep(n, q, S, cap, 8); n0++; if (n.score > c.score) c = n; } if (c.score < -1e8f) continue; int stuck = 0; Cand best = c;
            for (int i = 0; i < 1500 && stuck < 350 && !over(); i++) { Cand n = c; mutate(n, q, r); evalDeep(n, q, S, cap, 8); n0++; const float T = 5.f * (1 - i / 1500.f) + .1f; if (n.score >= c.score || r.f() < expf((n.score - c.score) / T)) c = n; if (c.score > best.score + .01f) { best = c; stuck = 0; } else stuck++; }
            if (best.score < 0) continue; for (int i = 0; i < best.b.w * best.b.h && std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() < secs + 25; i++) { if (rim(best.b, i) || (best.b.t[i] == T_FLOOR && !best.b.ch[i])) continue; Cand n = best; n.b.t[i] = T_FLOOR; n.b.ch[i] = 0; evalDeep(n, q, S, cap, 8); if (n.score >= best.score - .3f) best = n; }
            std::lock_guard<std::mutex> g(mx); climbs++; top.push_back(best); std::sort(top.begin(), top.end(), [](const Cand& a, const Cand& b2) { return a.score > b2.score; }); if (top.size() > 5) top.pop_back();
        } std::lock_guard<std::mutex> g(mx); evals += n0; });
    for (auto& x : th) x.join(); fprintf(out, "==== %s (%d climbs, %lld boards)\n", q.name, climbs, evals); for (Cand& c : top) { fprintf(out, "%s\n", reportDeep(c).c_str()); fflush(out); }
}
