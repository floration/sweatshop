// search.h - finds the shortest way to an island's door, and places for the walkways to the next islands.
#pragma once
#include "sim.h"

struct Search {
    std::vector<State> st; std::vector<int> par; std::vector<u8> mv; std::vector<int> tab; bool full = false;
    static State canon(State s) { std::sort(s.it, s.it + s.n, [](const Item& a, const Item& b) { return a.k != b.k ? a.k < b.k : a.c != b.c ? a.c < b.c : a.u != b.u ? a.u < b.u : a.pl != b.pl ? a.pl < b.pl : a.l < b.l; }); return s; }
    static u32 hash(const State& s) { u32 w[sizeof(State) / 4], h = 2166136261u; memcpy(w, &s, sizeof w); for (int i = 0; i < 1 + (s.n * 6 + 3) / 4; i++) { h ^= w[i]; h *= 0x9E3779B1u; h ^= h >> 15; } return h; }
    bool add(const State& s, int p, int m) {
        if (st.size() * 2 >= tab.size()) { std::vector<int> t(tmax((size_t)4096, tab.size() * 4), -1); const u32 k = (u32)t.size() - 1; for (size_t i = 0; i < st.size(); i++) { u32 h = hash(st[i]) & k; while (t[h] >= 0) h = (h + 1) & k; t[h] = (int)i; } tab.swap(t); }
        const u32 k = (u32)tab.size() - 1; u32 h = hash(s) & k; while (tab[h] >= 0) { if (!memcmp(&st[tab[h]], &s, sizeof s)) return false; h = (h + 1) & k; } tab[h] = (int)st.size(); st.push_back(s); par.push_back(p); mv.push_back((u8)m); return true;
    }
    // the number of the winning position, or -1. With all set it doesn't stop at the door
    int run(const Island& L, const State& from, int off, size_t limit, bool all = false) {
        st.clear(); par.clear(); mv.clear(); std::fill(tab.begin(), tab.end(), -1); full = false; add(canon(from), -1, 0); Sim q; q.L = &L; q.off = off; q.s = from; if (!all && q.won()) return 0;
        for (size_t i = 0; i < st.size(); i++) {
            q.s = st[i]; q.power(); const State keep = q.s; const u8 pw = q.pw;
            for (int d = 0; d < 6; d++) { if (d == opp(keep.u)) continue; q.s = keep; q.pw = pw; if (!q.step(d)) continue; if (add(canon(q.s), (int)i, d) && !all && q.won()) return (int)st.size() - 1; } if (st.size() > limit) { full = true; return -1; }
        } return -1;
    }
    std::vector<u8> path(int e) const { std::vector<u8> p; for (; e > 0; e = par[e]) p.push_back(mv[e]); std::reverse(p.begin(), p.end()); return p; }
};

// A walkway leaves a cell c in direction d if there is nothing at all that way, neither at head height nor under foot.
static bool corridor(const Island& L, int c, int u, int d) {
    if ((d >> 1) == (u >> 1)) return false; const int f = L.nb(c, opp(u)); if (f < 0 || L.t[f] != T_ROCK) return false;
    if (L.railed(c, d)) return false; for (int a = L.nb(c, d); a >= 0; a = L.nb(a, d)) { const int b = L.nb(a, opp(u)); if (L.t[a] || b < 0 || L.t[b] || L.railed(a, opp(u))) return false; for (int i = 0; i < L.s0.n; i++) if (L.on(L.s0.it[i], a) || L.on(L.s0.it[i], b)) return false; } return true;
}
static void corridorCells(const Island& L, const Spot& e, std::vector<int>& o) { for (int a = e.c; a >= 0; a = L.nb(a, e.d)) { o.push_back(a); o.push_back(L.nb(a, opp(e.u))); } }
// Ways out you can walk to from the door without moving any cargo. They never share a cell with each other or the way in.
// end: how it looks when the mail has just been delivered. If there is one, they can be walked to from there as well.
static std::vector<Spot> findExits(const Island& L, int most, const State* end = 0) {
    State s = L.s0; s.c = L.mat.c; s.u = L.mat.u; Search S; std::vector<u32> too; if (end) { S.run(L, *end, OFF_PUSH, 20000, true); for (const State& q : S.st) too.push_back(q.c * 6u + q.u); std::sort(too.begin(), too.end()); }
    S.run(L, s, OFF_PUSH, 20000, true); std::vector<Spot> all, out; for (const State& q : S.st) { if (q.c == L.mat.c || q.c == L.start.c || (end && !std::binary_search(too.begin(), too.end(), q.c * 6u + q.u))) continue; for (int d = 0; d < 6; d++) if (corridor(L, q.c, q.u, d)) { Spot e = { q.c, q.u, (u8)d }; all.push_back(e); } }
    std::vector<int> used; corridorCells(L, L.start, used); used.push_back(L.mat.c);
    while ((int)out.size() < most) { // the one that differs most from those already taken
        int bi = -1; float bs = -1; for (size_t i = 0; i < all.size(); i++) { const Spot& e = all[i]; std::vector<int> k; corridorCells(L, e, k); bool hit = false; for (int a : k) for (int b : used) hit |= a == b; if (hit) continue; float sc = 9; for (size_t j = 0; j <= out.size(); j++) { const Spot& f = j ? out[j - 1] : L.start; sc = tmin(sc, len(L.pos(e.c) - L.pos(f.c)) * 0.25f + (e.d != f.d) * 2.0f + (e.u != f.u) * 1.0f); } if (sc > bs) { bs = sc; bi = (int)i; } }
        if (bi < 0) break; out.push_back(all[bi]); corridorCells(L, all[bi], used);
    } return out;
}
