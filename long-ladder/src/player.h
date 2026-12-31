// player.h - another stand-in for a player, for the measure that counts here: all the steps you take until it works, divided by the fewest possible.
// It walks the board for real. From where it stands it thinks a little way ahead (think: how many positions), goes to the most promising of them, remembers
// that the ones it has seen through were worse than they looked, and carries on from there. Every step it walks counts, also the ones back.
// What looks promising: how far the ladder still has to go in this room if there were no crates, no gates and no ice.
// When it can't be done any more it notices after a few steps, takes them back, and doesn't put the crates like that again.
#pragma once
#include "sim.h"
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <functional>

struct Eye {   // how far every place for the ladder is from the goal, in moves, with nothing but the walls in the way
    int d[2][MAXT];
    static bool fits(const Board& b, int l, int ax, int L) { const int x = b.x(l), y = b.y(l); if ((ax ? y : x) + L > (ax ? b.h : b.w)) return false; for (int j = 0; j < L; j++) if (b.t[l + j * (ax ? b.w : 1)] == T_WALL) return false; return true; }
    void look(const Board& b, const Goal& g) {
        for (int a = 0; a < 2; a++) for (int i = 0; i < MAXT; i++) d[a][i] = 60; std::vector<int> q(1, g.l * 2 + g.ax); d[g.ax][g.l] = 0; std::vector<int> sw;
        for (size_t k = 0; k < q.size(); k++) {
            const int l = q[k] / 2, ax = q[k] & 1, n = d[ax][l] + 1; auto put = [&](int l2, int a2) { if (d[a2][l2] > n) { d[a2][l2] = n; q.push_back(l2 * 2 + a2); } };
            for (int m = 0; m < 4; m++) { const int l2 = nextTile(b, l, DX[m], DY[m]); if (l2 >= 0 && fits(b, l2, ax, g.len)) put(l2, ax); }
            St s; s.nl = 1; s.held = 1; s.len[0] = (uint8_t)g.len; s.l[0] = (uint8_t)l; s.ax[0] = (uint8_t)ax; for (int j = 0; j < g.len; j++) { s.p = (uint8_t)s.tile(b, 0, j); if (b.t[s.p] == T_WATER || b.t[s.p] == T_FENCE) continue; for (int c = 0; c < 2; c++) {
                sweepTiles(b, s, c == 0, sw); bool ok = true; for (int i : sw) if (i < 0 || b.t[i] == T_WALL) { ok = false; break; } if (!ok) continue; const int k2 = (c == 0) == (ax == 1) ? g.len - 1 - j : j; put(s.p - k2 * (ax ? 1 : b.w), !ax); } }
        }
    }
    int see(const Board& b, const St& s, const Goal& g) const {
        int best = 99; for (int k = 0; k < s.nl; k++) {
            int h; if (s.len[k] == g.len) h = d[s.ax[k]][s.l[k]]; else { const int cx = 2 * b.x(s.l[k]) + (s.ax[k] ? 0 : s.len[k] - 1), cy = 2 * b.y(s.l[k]) + (s.ax[k] ? s.len[k] - 1 : 0), gx = 2 * b.x(g.l) + (g.ax ? 0 : g.len - 1), gy = 2 * b.y(g.l) + (g.ax ? g.len - 1 : 0); h = 6 + (abs(cx - gx) + abs(cy - gy) + 1) / 2 + (s.ax[k] != g.ax); }
            if (!s.inHand(k)) { int near1 = 99; for (int j = 0; j < s.len[k]; j++) { const int t = s.tile(b, k, j); near1 = std::min(near1, abs(b.x(t) - b.x(s.p)) + abs(b.y(t) - b.y(s.p))); if (s.p2 != NOBODY) near1 = std::min(near1, abs(b.x(t) - b.x(s.p2)) + abs(b.y(t) - b.y(s.p2))); } h += 1 + near1; } best = std::min(best, h);
        } return best;
    }
};
// every position of a board and what leads where
struct Graph {
    std::vector<St> st; std::vector<int> dist, from, next; std::vector<uint8_t> mv; std::vector<uint64_t> tab, crates; std::vector<int> id; int men = 1, best[MAXLEN + 1][2][MAXT]; bool full = false;
    int find(uint64_t k, bool& fresh) { size_t m = tab.size() - 1, i = k & m; while (tab[i]) { if (tab[i] == k) { fresh = false; return id[i]; } i = (i + 1) & m; } tab[i] = k; id[i] = (int)st.size(); fresh = true; return id[i]; }
    int put(const Board& b, const St& s, int f, int m, int d) { bool fresh; const int i = find(Solver::key(b, s), fresh); if (!fresh) return i; st.push_back(s); dist.push_back(d); from.push_back(f); mv.push_back((uint8_t)m); if (s.held) { const int a = s.held - 1; int& e = best[s.len[a]][s.ax[a]][s.l[a]]; if (e < 0) e = i; } return i; }
    bool run(const Board& b, const St& s0, size_t cap) {
        size_t T = 1024; while (T < cap * 3) T *= 2; tab.assign(T, 0); id.resize(T); st.clear(); dist.clear(); from.clear(); mv.clear(); next.clear(); full = false; memset(best, -1, sizeof best); men = s0.p2 == NOBODY ? 1 : 2; put(b, s0, -1, 0, 0);
        for (size_t i = 0; i < st.size(); i++) { if (st.size() > cap) { full = true; return false; } St s = st[i]; const int d = dist[i] + 1; for (int w = 0; w < men; w++) { if (w) s = s.swapped(); for (int m = 0; m < MV_N; m++) { St o; next.push_back(stepSim(b, s, m, o) ? put(b, o, (int)i, m, d) : -1); } } } return true;
    }
    std::vector<int> path(int i) const { std::vector<int> p; for (; i > 0; i = from[i]) { p.push_back(mv[i]); if (st[i].who != st[from[i]].who) p.push_back(MV_SWAP); } std::reverse(p.begin(), p.end()); return p; }
};
struct Player {
    const Board& b; const Graph& G; Goal g; std::vector<int> togo; std::vector<float> h; std::vector<uint64_t> crates; int alive = 0;   // togo: the fewest steps from there to the goal, or -1
    Player(const Board& B, const Graph& Gr, const Goal& Go) : b(B), G(Gr), g(Go) {
        const int N = (int)G.st.size(), W = G.men * MV_N; std::vector<int> head(N + 1, 0), back; for (int v : G.next) if (v >= 0) head[v + 1]++; for (int i = 0; i < N; i++) head[i + 1] += head[i]; back.resize(head[N]); std::vector<int> at(head.begin(), head.end() - 1); for (int i = 0; i < N; i++) for (int m = 0; m < W; m++) { const int v = G.next[(size_t)i * W + m]; if (v >= 0) back[at[v]++] = i; }
        togo.assign(N, -1); std::vector<int> q; for (int i = 0; i < N; i++) if (solved(b, G.st[i], g)) { togo[i] = 0; q.push_back(i); } for (size_t k = 0; k < q.size(); k++) for (int e = head[q[k]]; e < head[q[k] + 1]; e++) if (togo[back[e]] < 0) { togo[back[e]] = togo[q[k]] + 1; q.push_back(back[e]); } alive = (int)q.size();
        Eye e; e.look(b, g); h.resize(N); crates.resize(N); for (int i = 0; i < N; i++) { const St& s = G.st[i]; h[i] = (float)e.see(b, s, g); uint64_t k = 1; for (int c = 0; c < s.n; c++) k += Solver::mix(1ull << 41 | (uint64_t)s.c[c] | (uint64_t)b.bl[c] << 8 | (uint64_t)b.bax[c] << 10); for (int c = 0; c < s.nl; c++) k += Solver::mix(1ull << 43 | s.len[c]); crates[i] = k; }
    }
    int walk(int think, uint32_t seed, int cap) const {   // all the steps this one needs, or cap if that is not enough
        const int W = G.men * MV_N, N = (int)G.st.size(); std::vector<float> f1(h); for (int i = 0; i < N; i++) f1[i] += (Solver::mix(i * 7919ull + seed) & 255) / 256.f * 1.5f; std::unordered_set<uint64_t> lost; std::vector<int> gd(N, -1), seen, shut; int s = 0, total = 0; typedef std::pair<float, int> Q;
        while (total < cap) {
            for (int i : seen) gd[i] = -1; seen.clear(); shut.clear(); std::priority_queue<Q, std::vector<Q>, std::greater<Q>> open; auto put = [&](int i, int d) { if (gd[i] >= 0) return; if (togo[i] < 0 && lost.count(crates[i])) return; gd[i] = d; seen.push_back(i); open.push({ d + f1[i], i }); };
            if (!togo[s]) return total; put(s, 0); int to = -1; float f = 0; while (!open.empty()) { f = open.top().first; to = open.top().second; if ((int)shut.size() >= think || !togo[to]) break; open.pop(); shut.push_back(to); for (int m = 0; m < W; m++) { const int v = G.next[(size_t)to * W + m]; if (v >= 0) put(v, gd[to] + 1); } to = -1; }
            if (to < 0) { for (int i : shut) f1[i] = 900; total += 10; if (!s) return cap; s = 0; continue; }
            for (int i : shut) f1[i] = std::max(f1[i], f - gd[i]); if (to == s) return cap; total += gd[to];
            if (togo[to] < 0) { total += 4; lost.insert(crates[to]); f1[to] += 30; continue; }   // spoiled: a few steps more, then all of it back
            s = to;
        } return cap;
    }
};
