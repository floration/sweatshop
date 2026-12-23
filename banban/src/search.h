// search.h - finds new boards. Used by the game for fresh boards and by gen.cpp for the chapters.
// It makes a random board, walks through every position that can be reached, takes the hardest one to reach as the goal,
// then keeps changing the board to make that harder. Boards that can be solved without their chapter's trick are thrown away.
#pragma once
#include "sim.h"
#include <set>

// need, need2, need3: what a board must not be solvable without. goal: the spare has to end up on a goal too
struct Spec {
    int n0, n1, c0, c1, b0, b1, turn0, turn1, mir0, mir1, lo, hi, need, need2; int minSw, minSp, spare; bool goal; int k0, k1, bt0, bt1, bed0, bed1; int need3;   // k: clingy ones, bt: buttons, bed: beds
    int l0, l1, h0, h1; bool two;   // l: ladders, h: raised cells, two: a second side
};
// The boards come in sets of 8. Sets 0 to 9 are the first ten chapters and 10 to 19 their remixes: two rules on one board, and it can't be done without either.
// Sets 20 to 22 are chapters 11 to 13 and 23 to 25 their remixes.
static const int KINDS = 13, NSPECS = 26;
static inline int setOf(int ch, bool remix) { return ch < 10 ? ch + remix * 10 : ch + 10 + remix * 3; }
static inline int chapterOf(int set) { return set < 20 ? set % 10 : 10 + (set - 20) % 3; }
static inline bool isRemix(int set) { return set < 20 ? set >= 10 : set >= 23; }
static const Spec SPECS[NSPECS] = {
    { 4, 5, 1, 2, 0, 0, 0, 0, 0, 0, 8, 30, OFF_SWALLOW, 0, 1, 0, 0, false },
    { 5, 6, 2, 3, 0, 0, 0, 0, 0, 0, 20, 75, OFF_SWALLOW, 0, 2, 0, 0, false },
    { 5, 6, 0, 2, 1, 2, 0, 0, 0, 0, 14, 70, OFF_SWALLOW, 0, 1, 0, 0, false },
    { 5, 6, 1, 3, 0, 0, 1, 2, 0, 0, 16, 80, OFF_SPIT, 0, 0, 1, 0, false },
    { 5, 6, 1, 3, 0, 0, 0, 1, 1, 2, 16, 85, OFF_SPIT, OFF_MIRROR, 0, 1, 0, false },
    { 5, 7, 1, 2, 1, 2, 1, 2, 0, 1, 25, 110, OFF_SPIT, OFF_SWALLOW, 1, 1, 0, false },
    { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 9, 90, OFF_SPARE, 0, 0, 0, 1, false },
    { 5, 6, 0, 2, 0, 1, 0, 1, 0, 0, 8, 90, OFF_CLING, OFF_SWALLOW | OFF_SPIT, 0, 0, 0, false, 1, 2, 0, 0, 0, 0 },
    { 5, 6, 1, 2, 0, 1, 0, 1, 0, 0, 8, 95, OFF_SHUT, 0, 0, 0, 0, false, 0, 1, 1, 2, 0, 0 },
    { 5, 6, 0, 2, 0, 0, 0, 1, 0, 1, 8, 100, OFF_BED, OFF_SWALLOW | OFF_SPIT | OFF_SPARE, 0, 0, 1, false, 0, 1, 0, 1, 1, 2 },
    { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 14, 100, OFF_SPARE, OFF_SWALLOW, 1, 0, 1, false, 0, 0, 0, 0, 0, 0 },
    { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 16, 110, OFF_CLING, OFF_SWALLOW, 1, 0, 0, false, 1, 2, 0, 0, 0, 0 },
    { 5, 6, 0, 1, 1, 2, 0, 0, 0, 0, 12, 100, OFF_SHUT, OFF_ROLL, 0, 0, 0, false, 0, 0, 1, 1, 0, 0 },
    { 5, 6, 0, 1, 0, 0, 1, 2, 0, 0, 14, 100, OFF_CLING, OFF_TURN, 0, 0, 0, false, 1, 2, 0, 0, 0, 0, OFF_SWALLOW | OFF_SPIT },
    { 5, 6, 0, 1, 0, 0, 0, 0, 1, 2, 12, 100, OFF_SPARE, OFF_MIRROR, 0, 0, 1, false, 0, 0, 0, 0, 0, 0 },
    { 5, 6, 1, 2, 0, 1, 1, 2, 0, 1, 18, 110, OFF_SHUT, OFF_TURN, 0, 0, 0, false, 0, 0, 1, 1, 0, 0 },
    { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 14, 100, OFF_SHUT, OFF_SPARE, 0, 0, 1, false, 0, 0, 1, 2, 0, 0 },
    { 5, 6, 0, 1, 1, 1, 0, 0, 0, 0, 14, 100, OFF_CLING, OFF_ROLL, 0, 0, 0, false, 1, 2, 0, 0, 0, 0, OFF_SWALLOW | OFF_SPIT },
    { 5, 6, 0, 1, 0, 0, 0, 0, 0, 0, 14, 110, OFF_SHUT, OFF_CLING, 0, 0, 0, false, 1, 2, 1, 2, 0, 0 },
    { 5, 6, 0, 1, 0, 0, 0, 0, 1, 2, 14, 110, OFF_BED, OFF_MIRROR, 0, 0, 1, false, 0, 0, 0, 0, 1, 2, OFF_SWALLOW | OFF_SPIT | OFF_SPARE },
    { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 8, 110, OFF_CLIMB, OFF_SWALLOW | OFF_SPIT, 0, 0, 0, false, 0, 0, 0, 0, 0, 0, 0, 1, 1, 3, 10, false },
    { 4, 5, 1, 2, 0, 0, 0, 0, 0, 0, 8, 110, OFF_WRAP, OFF_SWALLOW | OFF_SPIT, 0, 0, 0, false, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, true },
    { 4, 5, 0, 1, 0, 0, 0, 0, 0, 0, 8, 120, OFF_CLIMB, OFF_WRAP, 0, 0, 0, false, 0, 0, 0, 0, 0, 0, OFF_SWALLOW | OFF_SPIT, 1, 1, 3, 10, true },
    { 5, 6, 0, 1, 0, 0, 0, 0, 0, 0, 12, 120, OFF_CLIMB, OFF_CLING, 0, 0, 0, false, 1, 1, 0, 0, 0, 0, OFF_SWALLOW | OFF_SPIT, 1, 1, 3, 10, false },
    { 4, 5, 0, 1, 1, 1, 0, 0, 0, 0, 12, 120, OFF_WRAP, OFF_ROLL, 0, 0, 0, false, 0, 0, 0, 0, 0, 0, OFF_SWALLOW | OFF_SPIT, 0, 0, 0, 0, true },
    { 4, 5, 0, 1, 0, 0, 0, 0, 0, 0, 12, 120, OFF_CLIMB, OFF_WRAP, 0, 0, 0, false, 0, 0, 1, 1, 0, 0, OFF_SHUT, 1, 1, 3, 9, true } };
struct Cand { float score = 0; int moves = 0; Tally t; std::string text, path; Level L; State s; };

struct Hunter {
    Search S, S2; u32 r = 1; volatile bool* stop = 0;
    int ri(int a, int b) { return a + (int)(rnd32(r) % (u32)(b - a + 1)); }
    bool halt() const { return stop && *stop; }
    static bool sane(const Level& L, const State& s) {
        const int n = L.n, all = L.cells(); for (int i = 0; i < 8; i++) if (L.door[i] >= 0) { if (L.door[i] >= n || (i > 3 && !L.two)) return false; const int c = doorCell(L, i & 3, i / 4); if (L.t[c] == T_WALL || L.hi[c] || L.seam(i / 4, i & 3, L.door[i])) return false; } else if (L.shut >> i & 1) return false;
        if (L.two) { if (!(L.wr[0] | L.wr[1])) return false; for (int y = 0; y < n; y++) { if ((L.wr[0] >> y & 1) && (L.t[y * n + n - 1] == T_WALL || L.t[n * n + y * n] == T_WALL)) return false; if ((L.wr[1] >> y & 1) && (L.t[y * n] == T_WALL || L.t[n * n + y * n + n - 1] == T_WALL)) return false; } }
        if (L.t[s.you] != T_FLOOR) return false; for (int i = 0; i < s.no; i++) { if (L.t[s.at[i]] != T_FLOOR || s.at[i] == s.you) return false; for (int j = 0; j < i; j++) if (s.at[i] == s.at[j]) return false; }
        Sim q; q.L = &L; q.s = s; for (int i = 0; i < s.no; i++) if (q.ladder(i) && L.hi[s.at[i]]) return false;
        int walls = 0, first = -1; for (int i = 0; i < all; i++) if (L.t[i] == T_WALL) { walls++; if (L.hi[i]) return false; } else first = i; if (walls > all * 2 / 5) return false;
        std::vector<int> st = { first }; std::vector<char> v(all, 0); v[first] = 1; int cnt = 0; while (!st.empty()) { int c = st.back(); st.pop_back(); cnt++; for (int d = 0; d < 4; d++) { const int x = L.next(c, d); if (x < 0 || v[x] || L.t[x] == T_WALL) continue; v[x] = 1; st.push_back(x); } }
        return cnt + walls == all;
    }
    bool evaluate(const Spec& P, const Level& L0, const State& s0, Cand& best) {
        const int all = L0.cells(); const size_t cap = P.two || P.l1 ? 220000 : 130000, cap2 = cap + 70000; best.score = -1; if (P.bt0) { bool b = false; for (int i = 0; i < all; i++) b |= L0.t[i] == T_BUTTON; if (!b || !L0.shut) return false; }
        S.run(L0, s0, 0, cap, true, stop); if (S.full || halt() || S.key.size() < 40) return false; std::set<u64> seen; std::vector<std::pair<int, u32>> ends; Sim kind; kind.s = s0;
        // the end of a path makes a board if everything stands on plain floor, where the goals go. A sleeper and a ladder may be anywhere, and so may whatever holds down a button
        for (u32 i = 0; i < S.key.size(); i++) { if (S.dist[i] > P.hi) break; State s = unpackState(S.key[i], s0); if (s.o || s.m || L0.t[s.you] != T_FLOOR) continue; bool bad = false; int left = 0; u64 k = s.you; u8 a[MAXO]; for (int j = 0; j < s.no; j++) { a[j] = s.at[j]; if ((s.sp && !j && !P.goal) || kind.ladder(j)) a[j] = 0; else if (L0.t[a[j]] == T_BUTTON) { a[j] = 0; left++; } else if (L0.t[a[j]] != T_FLOOR) bad = true; } if (bad || (left && left >= s.no - s.sp - s.nl)) continue; std::sort(a, a + s.no); for (int j = 0; j < s.no; j++) k = k << 7 | a[j]; if (seen.insert(k).second) ends.push_back({ S.dist[i], i }); }
        float tidy = 0; for (int c = 0; c < all; c++) if (L0.hi[c]) { bool alone = true; for (int d = 0; d < 4; d++) { const int x = L0.next(c, d); if (x >= 0 && L0.hi[x]) alone = false; } tidy += alone ? 1.6f : 0.25f; } for (int y = 0; y < L0.n; y++) tidy += 0.5f * ((L0.wr[0] >> y & 1) + (L0.wr[1] >> y & 1));   // platforms, not pillars
        int tries = 0;
        for (size_t e = ends.size(); e-- > 0 && tries < 24;) {
            if (ends[e].first < P.lo || halt()) break; tries++; State g = unpackState(S.key[ends[e].second], s0); Level L = L0; bool loose = P.spare != 0; L.t[g.you] = T_PAD; for (int j = g.sp && !P.goal ? 1 : 0; j < g.no; j++) { if (!kind.ladder(j) && L.t[g.at[j]] == T_FLOOR) L.t[g.at[j]] = T_GOAL; else loose = true; } std::string p = S.path((int)ends[e].second); Tally t = replay(L, s0, p); if (!t.wins || t.swallow < P.minSw || t.spit < P.minSp) continue;
            if (loose) { int q = S2.run(L, s0, 0, cap2, false, stop); if (q < 0) continue; p = S2.path(q); t = replay(L, s0, p); if ((int)p.size() < P.lo || (P.need == OFF_SPARE && !t.into)) continue; }
            int already = 0; for (int j = 0; j < s0.no; j++) already += L.t[s0.at[j]] == T_GOAL; int walls = 0, dc = 0; for (int i = 0; i < all; i++) walls += L.t[i] == T_WALL; for (int i = 0; i < 8; i++) dc += L.door[i] >= 0; int trick = tmin(t.swallow, 5) * 3 + tmin(t.spit, 5) * 4 + tmin(t.turns, 6) + tmin(t.flips, 6) * 2 + tmin(t.into, 4) * 5 + tmin(t.sub, 4) * 4 + tmin(t.pulls, 8) + tmin(t.swaps, 5) * 5 + tmin(t.gates, 6) * 3 + tmin(t.climbs, 4) * 5 + tmin(t.wraps, 6) * 3;
            float sc = t.runs * 2.2f + trick + t.pushes * 0.25f - (float)p.size() * 0.12f - already * 4 - walls * 0.35f - (L.n - 5) * 3.0f - dc * 0.8f - tidy; if (sc <= best.score) continue; bool easy = false;
            for (int off : { P.need, P.need2, P.need3 }) if (off && !easy) easy = S2.run(L, s0, off, cap2, false, stop) >= 0 || S2.full || halt(); if (easy) continue;
            best.score = sc; best.moves = (int)p.size(); best.t = t; best.text = levelText(L, s0); best.path = p; best.L = L0; best.s = s0;
        }
        return best.score > 0;
    }
    // one climb from one random board. patience: how many changes in a row may fail
    bool climb(const Spec& P, int patience, Cand& cur) {
        Level L; State s; bool ok = false; cur = Cand(); const int doors = P.two ? 7 : 3;
        for (int tr = 0; tr < 400 && !ok && !halt(); tr++) {
            L = Level(); s = State(); L.n = ri(P.n0, P.n1); L.two = P.two; int nn = L.cells(), w = ri(nn / 9, nn / 4); for (int i = 0; i < w; i++) L.t[ri(0, nn - 1)] = T_WALL; for (int d = 0; d <= doors; d++) if (ri(0, 9) < (P.two ? 3 : 5)) L.door[d] = ri(0, L.n - 1); bool any = false; for (int d : L.door) any |= d >= 0; if (!any) L.door[ri(0, doors)] = ri(0, L.n - 1);
            int a = ri(P.turn0, P.turn1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = ri(0, 1) ? T_CW : T_CCW; a = ri(P.mir0, P.mir1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_MIRROR; a = ri(P.bt0, P.bt1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_BUTTON; if (a) for (int d = 0; d <= doors; d++) if (L.door[d] >= 0 && ri(0, 9) < 7) L.shut |= 1 << d; a = ri(P.bed0, P.bed1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_BED;
            if (P.two) for (int k = ri(1, 3); k > 0; k--) L.wr[ri(0, 1)] |= 1 << ri(0, L.n - 1); if (P.h1) { a = ri(P.h0, P.h1); int c = ri(0, nn - 1); for (int i = 0; i < a; i++) { if (L.t[c] != T_WALL) L.hi[c] = true; const int x = L.next(c, ri(0, 3)); c = x < 0 || ri(0, 5) == 0 ? ri(0, nn - 1) : x; } }
            s.nb = (u8)ri(P.b0, P.b1); s.nk = (u8)ri(P.k0, P.k1); s.nl = (u8)ri(P.l0, P.l1); s.sp = (u8)P.spare; s.no = (u8)(s.sp + s.nb + s.nk + s.nl + ri(P.c0, P.c1)); s.you = (u8)ri(0, nn - 1); for (int i = 0; i < s.no; i++) s.at[i] = (u8)ri(0, nn - 1); ok = sane(L, s);
        }
        if (!ok) return false; if (!evaluate(P, L, s, cur)) { cur.score = 0; cur.L = L; cur.s = s; } int stale = 0; std::vector<int> how = { 0, 0, 1, 2, 3, 4, 5 }; if (P.bt0) how.push_back(6); if (P.h1) { how.push_back(7); how.push_back(7); } if (P.two) how.push_back(8);
        for (int it = 0; it < 160 && stale < patience && !halt(); it++) {
            L = cur.L; s = cur.s; int nn = L.cells(), k = ri(1, 2); for (int q = 0; q < k; q++) switch (how[ri(0, (int)how.size() - 1)]) {
                case 0: { int c = ri(0, nn - 1); if (L.t[c] == T_WALL) L.t[c] = T_FLOOR; else if (L.t[c] == T_FLOOR) { L.t[c] = T_WALL; L.hi[c] = false; } break; }
                case 1: s.you = (u8)ri(0, nn - 1); break; case 2: s.at[ri(0, s.no - 1)] = (u8)ri(0, nn - 1); break; case 3: { const int d = ri(0, doors); L.door[d] = ri(-1, L.n - 1); if (L.door[d] < 0) L.shut &= ~(1 << d); break; }
                case 4: { int a = ri(0, nn - 1), b = ri(0, nn - 1); std::swap(L.t[a], L.t[b]); std::swap(L.hi[a], L.hi[b]); break; } case 5: { int c = ri(0, nn - 1); if (L.t[c] == T_CW) L.t[c] = T_CCW; else if (L.t[c] == T_CCW) L.t[c] = T_CW; break; } case 6: L.shut ^= 1 << ri(0, doors); break;
                case 7: { int c = ri(0, nn - 1); if (L.t[c] != T_WALL) L.hi[c] = !L.hi[c]; break; } case 8: L.wr[ri(0, 1)] ^= 1 << ri(0, L.n - 1); break; }
            if (!sane(L, s)) { it--; if (ri(0, 400) == 0) break; continue; } Cand c; stale++; if (evaluate(P, L, s, c) && c.score >= cur.score) { if (c.score > cur.score) stale = 0; cur = c; }
        }
        return cur.score > 8;
    }
};
