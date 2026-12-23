// search.h - finds new boards. Used by the game for fresh boards and by gen.cpp for the chapters.
// It makes a random board, walks through every position that can be reached, takes the hardest one to reach as the goal,
// then keeps changing the board to make that harder. Boards that can be solved without their chapter's trick are thrown away.
#pragma once
#include "sim.h"
#include <set>

// need, need2: what a board must not be solvable without. goal: the spare has to end up on a goal too
struct Spec { int n0, n1, c0, c1, b0, b1, turn0, turn1, mir0, mir1, lo, hi, need, need2; int minSw, minSp, spare; bool goal; int k0, k1, bt0, bt1, bed0, bed1; int need3; };   // k: clingy ones, bt: buttons, bed: beds
// The first ten are the chapters, the second ten their remixes: two rules on one board, and it can't be done without either.
static const int KINDS = 10, NSPECS = 20;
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
    { 5, 6, 0, 1, 0, 0, 0, 0, 1, 2, 14, 110, OFF_BED, OFF_MIRROR, 0, 0, 1, false, 0, 0, 0, 0, 1, 2, OFF_SWALLOW | OFF_SPIT | OFF_SPARE } };
struct Cand { float score = 0; int moves = 0; Tally t; std::string text, path; Level L; State s; };

struct Hunter {
    Search S, S2; u32 r = 1; volatile bool* stop = 0;
    int ri(int a, int b) { return a + (int)(rnd32(r) % (u32)(b - a + 1)); }
    bool halt() const { return stop && *stop; }
    static bool sane(const Level& L, const State& s) {
        int n = L.n; for (int i = 0; i < 4; i++) if (L.door[i] >= 0) { if (L.door[i] >= n) return false; if (L.t[doorCell(L, i)] == T_WALL) return false; } else if (L.shut >> i & 1) return false;
        if (L.t[s.you] != T_FLOOR) return false; for (int i = 0; i < s.no; i++) { if (L.t[s.at[i]] != T_FLOOR || s.at[i] == s.you) return false; for (int j = 0; j < i; j++) if (s.at[i] == s.at[j]) return false; }
        int walls = 0, first = -1; for (int i = 0; i < n * n; i++) if (L.t[i] == T_WALL) walls++; else first = i; if (walls > n * n * 2 / 5) return false;
        std::vector<int> st = { first }; std::vector<char> v(n * n, 0); v[first] = 1; int cnt = 0; while (!st.empty()) { int c = st.back(); st.pop_back(); cnt++; for (int d = 0; d < 4; d++) { int x = c % n + DX[d], y = c / n + DY[d]; if (x < 0 || y < 0 || x >= n || y >= n || v[y * n + x] || L.t[y * n + x] == T_WALL) continue; v[y * n + x] = 1; st.push_back(y * n + x); } }
        return cnt + walls == n * n;
    }
    bool evaluate(const Spec& P, const Level& L0, const State& s0, Cand& best) {
        best.score = -1; if (P.bt0) { bool b = false; for (int i = 0; i < L0.n * L0.n; i++) b |= L0.t[i] == T_BUTTON; if (!b || !L0.shut) return false; }
        S.run(L0, s0, 0, 130000, true, stop); if (S.full || halt() || S.key.size() < 40) return false; std::set<u64> seen; std::vector<std::pair<int, u32>> ends;
        // the end of a path makes a board if everything stands on plain floor, where the goals go. A sleeper may be anywhere, and so may whatever holds down a button
        for (u32 i = 0; i < S.key.size(); i++) { if (S.dist[i] > P.hi) break; State s = unpackState(S.key[i], s0); if (s.o || s.m || L0.t[s.you] != T_FLOOR) continue; bool bad = false; int left = 0; u64 k = s.you; u8 a[MAXO]; for (int j = 0; j < s.no; j++) { a[j] = s.at[j]; if (s.sp && !j && !P.goal) a[j] = 0; else if (L0.t[a[j]] == T_BUTTON) { a[j] = 0; left++; } else if (L0.t[a[j]] != T_FLOOR) bad = true; } if (bad || (left && left >= s.no - s.sp)) continue; std::sort(a, a + s.no); for (int j = 0; j < s.no; j++) k = k << 7 | a[j]; if (seen.insert(k).second) ends.push_back({ S.dist[i], i }); }
        int tries = 0;
        for (size_t e = ends.size(); e-- > 0 && tries < 24;) {
            if (ends[e].first < P.lo || halt()) break; tries++; State g = unpackState(S.key[ends[e].second], s0); Level L = L0; bool loose = P.spare != 0; L.t[g.you] = T_PAD; for (int j = g.sp && !P.goal ? 1 : 0; j < g.no; j++) { if (L.t[g.at[j]] == T_FLOOR) L.t[g.at[j]] = T_GOAL; else loose = true; } std::string p = S.path((int)ends[e].second); Tally t = replay(L, s0, p); if (!t.wins || t.swallow < P.minSw || t.spit < P.minSp) continue;
            if (loose) { int q = S2.run(L, s0, 0, 200000, false, stop); if (q < 0) continue; p = S2.path(q); t = replay(L, s0, p); if ((int)p.size() < P.lo || (P.need == OFF_SPARE && !t.into)) continue; }
            int already = 0; for (int j = 0; j < s0.no; j++) already += L.t[s0.at[j]] == T_GOAL; int walls = 0, dc = 0; for (int i = 0; i < L.n * L.n; i++) walls += L.t[i] == T_WALL; for (int i = 0; i < 4; i++) dc += L.door[i] >= 0; int trick = tmin(t.swallow, 5) * 3 + tmin(t.spit, 5) * 4 + tmin(t.turns, 6) + tmin(t.flips, 6) * 2 + tmin(t.into, 4) * 5 + tmin(t.sub, 4) * 4 + tmin(t.pulls, 8) + tmin(t.swaps, 5) * 5 + tmin(t.gates, 6) * 3;
            float sc = t.runs * 2.2f + trick + t.pushes * 0.25f - (float)p.size() * 0.12f - already * 4 - walls * 0.35f - (L.n - 5) * 3.0f - dc * 0.8f; if (sc <= best.score) continue;
            if (S2.run(L, s0, P.need, 200000, false, stop) >= 0 || S2.full || halt()) continue; if (P.need2 && (S2.run(L, s0, P.need2, 200000, false, stop) >= 0 || S2.full || halt())) continue; if (P.need3 && (S2.run(L, s0, P.need3, 200000, false, stop) >= 0 || S2.full || halt())) continue;
            best.score = sc; best.moves = (int)p.size(); best.t = t; best.text = levelText(L, s0); best.path = p; best.L = L0; best.s = s0;
        }
        return best.score > 0;
    }
    // one climb from one random board. patience: how many changes in a row may fail
    bool climb(const Spec& P, int patience, Cand& cur) {
        Level L; State s; bool ok = false; cur = Cand();
        for (int tr = 0; tr < 200 && !ok; tr++) {
            L = Level(); s = State(); L.n = ri(P.n0, P.n1); int nn = L.n * L.n, w = ri(nn / 9, nn / 4); for (int i = 0; i < w; i++) L.t[ri(0, nn - 1)] = T_WALL; for (int d = 0; d < 4; d++) if (ri(0, 9) < 5) L.door[d] = ri(0, L.n - 1); if (L.door[0] < 0 && L.door[1] < 0 && L.door[2] < 0 && L.door[3] < 0) L.door[ri(0, 3)] = ri(0, L.n - 1);
            int a = ri(P.turn0, P.turn1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = ri(0, 1) ? T_CW : T_CCW; a = ri(P.mir0, P.mir1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_MIRROR; a = ri(P.bt0, P.bt1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_BUTTON; if (a) for (int d = 0; d < 4; d++) if (L.door[d] >= 0 && ri(0, 9) < 7) L.shut |= 1 << d; a = ri(P.bed0, P.bed1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_BED;
            s.nb = (u8)ri(P.b0, P.b1); s.nk = (u8)ri(P.k0, P.k1); s.sp = (u8)P.spare; s.no = (u8)(s.sp + s.nb + s.nk + ri(P.c0, P.c1)); s.you = (u8)ri(0, nn - 1); for (int i = 0; i < s.no; i++) s.at[i] = (u8)ri(0, nn - 1); ok = sane(L, s);
        }
        if (!ok) return false; if (!evaluate(P, L, s, cur)) { cur.score = 0; cur.L = L; cur.s = s; } int stale = 0;
        for (int it = 0; it < 160 && stale < patience && !halt(); it++) {
            L = cur.L; s = cur.s; int nn = L.n * L.n, k = ri(1, 2); for (int q = 0; q < k; q++) switch (ri(0, P.bt0 ? 7 : 6)) {
                case 0: case 1: { int c = ri(0, nn - 1); L.t[c] = L.t[c] == T_WALL ? T_FLOOR : L.t[c] == T_FLOOR ? T_WALL : L.t[c]; break; }
                case 2: s.you = (u8)ri(0, nn - 1); break; case 3: s.at[ri(0, s.no - 1)] = (u8)ri(0, nn - 1); break; case 4: { const int d = ri(0, 3); L.door[d] = ri(-1, L.n - 1); if (L.door[d] < 0) L.shut &= ~(1 << d); break; }
                case 5: { int a = ri(0, nn - 1), b = ri(0, nn - 1); std::swap(L.t[a], L.t[b]); break; } case 6: { int c = ri(0, nn - 1); if (L.t[c] == T_CW) L.t[c] = T_CCW; else if (L.t[c] == T_CCW) L.t[c] = T_CW; break; } case 7: L.shut ^= 1 << ri(0, 3); break; }
            if (!sane(L, s)) { it--; if (ri(0, 400) == 0) break; continue; } Cand c; stale++; if (evaluate(P, L, s, c) && c.score >= cur.score) { if (c.score > cur.score) stale = 0; cur = c; }
        }
        return cur.score > 8;
    }
};
