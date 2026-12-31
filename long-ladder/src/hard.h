// hard.h - how hard a job is to see through. The number of steps says nothing about that: a long job can be a walk, a short one can fool you.
// So a stand-in for a player goes at it: one who knows the rules, looks at the blue outline and always tries first what brings a ladder nearer to it.
//   tried    how many different set-ups that player goes through before it works (walking about with the same grip is one and the same set-up)
//   needed   how many of them the shortest solution goes through
//   lure     how near you get by doing the obvious before you have to turn round and go back, in tiles
#pragma once
#include "sim.h"
#include <unordered_set>

struct Hard { int tried = 0, needed = 0, lure = 0; bool full = false; float rate() const { return needed ? log2f((float)std::max(tried, needed)) - log2f((float)needed) * .5f + lure * .25f : 0; } };   // each set-up that has to be found counts a little, each one that leads nowhere a lot
// what a glance tells you: tiles still to go, a turn if it lies the wrong way, something for the wrong length
static int glance(const Board& b, const St& s, const Goal& g) {
    int best = 99; for (int k = 0; k < s.nl; k++) { const int cx = 2 * b.x(s.l[k]) + (s.ax[k] ? 0 : s.len[k] - 1), cy = 2 * b.y(s.l[k]) + (s.ax[k] ? s.len[k] - 1 : 0), gx = 2 * b.x(g.l) + (g.ax ? 0 : g.len - 1), gy = 2 * b.y(g.l) + (g.ax ? g.len - 1 : 0); int h = (abs(cx - gx) + abs(cy - gy) + 1) / 2 + (s.ax[k] != g.ax) * 2 + (s.len[k] != g.len) * 4 + !s.inHand(k); best = std::min(best, h); } return best;
}
static uint64_t setup(const Board& b, const St& s) {   // everything but where you walk with what you carry
    uint64_t k = 7; for (int i = 0; i < s.nl; i++) if (!s.inHand(i)) k += Solver::mix(1ull << 40 | (uint64_t)s.l[i] | (uint64_t)s.ax[i] << 8 | (uint64_t)s.len[i] << 9);
    auto man = [&](int p, int held) { if (held) { const int a = held - 1; k += Solver::mix(1ull << 42 | (uint64_t)s.on(b, a, p) | (uint64_t)s.ax[a] << 8 | (uint64_t)s.len[a] << 9); } }; man(s.p, s.held); if (s.p2 != NOBODY) man(s.p2, s.held2);
    for (int i = 0; i < s.n; i++) k += Solver::mix(1ull << 41 | (uint64_t)s.c[i] | (uint64_t)b.bl[i] << 8 | (uint64_t)b.bax[i] << 10 | (uint64_t)(s.sunk >> i & 1) << 11); return k;
}
static Hard howHard(const Board& b, const St& s0, const Goal& g, const std::vector<int>& path, size_t cap = 60000) {
    Hard r; std::unordered_set<uint64_t> seen, tried; { St s = s0; tried.insert(setup(b, s)); for (int m : path) { St o; if (m == MV_SWAP) o = s.swapped(); else if (!stepSim(b, s, m, o)) return r; s = o; tried.insert(setup(b, s)); } r.needed = (int)tried.size(); tried.clear(); }
    std::vector<std::vector<St>> q(128); std::vector<size_t> at(128, 0); auto put = [&](const St& s) { if (seen.insert(Solver::key(b, s)).second) q[glance(b, s, g)].push_back(s); }; put(s0); int low = 999; size_t n = 0;
    for (;;) {
        int h = 0; while (h < 128 && at[h] >= q[h].size()) h++; if (h == 128) return r; St s = q[h][at[h]++]; low = std::min(low, h); r.lure = std::max(r.lure, h - low); tried.insert(setup(b, s)); r.tried = (int)tried.size(); if (solved(b, s, g)) return r; if (++n > cap) { r.full = true; return r; }
        for (int w = 0; w < (s0.p2 == NOBODY ? 1 : 2); w++) { if (w) s = s.swapped(); for (int m = 0; m < MV_N; m++) { St o; if (stepSim(b, s, m, o)) put(o); } }
    }
}
