// gen.cpp - the level search. Not part of the game. build.bat builds and runs it only when gen.req exists.
// It makes a random board, walks through every position that can be reached, takes the hardest one to reach as the goal,
// then keeps changing the board to make that harder. Boards that can be solved without their chapter's trick are thrown away.
#include "sim.h"
#include <windows.h>
#include <thread>
#include <mutex>
#include <map>
#include <set>
void logf_(const char*, ...) {}
void fatal(const char* f, ...) { puts(f); exit(1); }

struct Spec { int n0, n1, c0, c1, b0, b1, turn0, turn1, mir0, mir1, lo, hi, need; int minSw, minSp, spare; };
static const Spec SP[7] = {
    { 4, 5, 1, 2, 0, 0, 0, 0, 0, 0, 8, 30, OFF_SWALLOW, 1, 0 },
    { 5, 6, 2, 3, 0, 0, 0, 0, 0, 0, 20, 75, OFF_SWALLOW, 2, 0 },
    { 5, 6, 0, 2, 1, 2, 0, 0, 0, 0, 14, 70, OFF_SWALLOW, 1, 0 },
    { 5, 6, 1, 3, 0, 0, 1, 2, 0, 0, 16, 80, OFF_SPIT, 0, 1 },
    { 5, 6, 1, 3, 0, 0, 0, 1, 1, 2, 16, 85, OFF_SPIT, 0, 1 },
    { 5, 7, 1, 2, 1, 2, 1, 2, 0, 1, 25, 110, OFF_SPIT, 1, 1 },
    { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 9, 90, OFF_SPARE, 0, 0, 1 } };
static int g_only = -1; static thread_local bool tl_goal = false;   // tl_goal: the spare has to end up on a goal too
struct Cand { float score; int moves; Tally t; std::string text, path; Level L; State s; };
static std::mutex mu; static std::map<std::string, Cand> found[7];

static bool sane(const Level& L, const State& s) {
    int n = L.n; for (int i = 0; i < 4; i++) if (L.door[i] >= 0) { if (L.door[i] >= n) return false; if (L.t[doorCell(L, i)] == T_WALL) return false; }
    if (L.t[s.you] != T_FLOOR) return false; for (int i = 0; i < s.no; i++) { if (L.t[s.at[i]] != T_FLOOR || s.at[i] == s.you) return false; for (int j = 0; j < i; j++) if (s.at[i] == s.at[j]) return false; }
    int walls = 0, first = -1; for (int i = 0; i < n * n; i++) if (L.t[i] == T_WALL) walls++; else first = i; if (walls > n * n * 2 / 5) return false;
    std::vector<int> st = { first }; std::vector<char> v(n * n, 0); v[first] = 1; int cnt = 0; while (!st.empty()) { int c = st.back(); st.pop_back(); cnt++; for (int d = 0; d < 4; d++) { int x = c % n + DX[d], y = c / n + DY[d]; if (x < 0 || y < 0 || x >= n || y >= n || v[y * n + x] || L.t[y * n + x] == T_WALL) continue; v[y * n + x] = 1; st.push_back(y * n + x); } }
    return cnt + walls == n * n;
}
static bool evaluate(int ch, const Level& L0, const State& s0, Search& S, Search& S2, Cand& best) {
    const Spec& P = SP[ch]; S.run(L0, s0, 0, 130000, true); if (S.full || S.key.size() < 40) return false; std::set<u64> seen; std::vector<std::pair<int, u32>> ends;
    for (u32 i = 0; i < S.key.size(); i++) { State s = unpackState(S.key[i], s0.no, s0.nb, s0.sp); if (s.o || s.m || L0.t[s.you] != T_FLOOR) continue; bool bad = false; u64 k = s.you; u8 a[MAXO]; for (int j = 0; j < s.no; j++) { a[j] = s.at[j]; if (s.sp && !j && !tl_goal) a[j] = 0; else if (L0.t[a[j]] != T_FLOOR) bad = true; } if (bad) continue; std::sort(a, a + s.no); for (int j = 0; j < s.no; j++) k = k << 7 | a[j]; if (!seen.insert(k).second) continue; if (S.dist[i] <= P.hi) ends.push_back({ S.dist[i], i }); }
    best.score = -1; int tries = 0;
    for (size_t e = ends.size(); e-- > 0 && tries < 24;) {
        if (ends[e].first < P.lo) break; tries++; State g = unpackState(S.key[ends[e].second], s0.no, s0.nb, s0.sp); Level L = L0; L.t[g.you] = T_PAD; for (int j = g.sp && !tl_goal ? 1 : 0; j < g.no; j++) L.t[g.at[j]] = T_GOAL; std::string p = S.path((int)ends[e].second); Tally t = replay(L, s0, p); if (!t.wins || t.swallow < P.minSw || t.spit < P.minSp) continue; if (P.spare) { int q = S2.run(L, s0, 0, 200000, false); if (q < 0) continue; p = S2.path(q); t = replay(L, s0, p); if ((int)p.size() < P.lo || !t.into) continue; }
        int already = 0; for (int j = 0; j < s0.no; j++) already += L.t[s0.at[j]] == T_GOAL; int walls = 0, dc = 0; for (int i = 0; i < L.n * L.n; i++) walls += L.t[i] == T_WALL; for (int i = 0; i < 4; i++) dc += L.door[i] >= 0; int trick = tmin(t.swallow, 5) * 3 + tmin(t.spit, 5) * 4 + tmin(t.turns, 6) + tmin(t.flips, 6) * 2 + tmin(t.into, 4) * 5 + tmin(t.sub, 4) * 4;
        float sc = t.runs * 2.2f + trick + t.pushes * 0.25f - (float)p.size() * 0.12f - already * 4 - walls * 0.35f - (L.n - 5) * 3.0f - dc * 0.8f; if (sc <= best.score) continue; if (S2.run(L, s0, P.need, 200000, false) >= 0 || S2.full) continue; if (ch == 5 && S2.run(L, s0, OFF_SWALLOW, 200000, false) >= 0) continue; if (ch == 4 && S2.run(L, s0, OFF_MIRROR, 200000, false) >= 0) continue;
        best.score = sc; best.moves = (int)p.size(); best.t = t; best.text = levelText(L, s0); best.path = p; best.L = L0; best.s = s0;
    }
    return best.score > 0;
}
static void worker(int id, DWORD endAt) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE); u32 r = 777 + id * 9176 + 13; for (int i = 0; i < 9; i++) rnd32(r); auto ri = [&](int a, int b) { return a + (int)(rnd32(r) % (u32)(b - a + 1)); }; Search S, S2; int ch = id % 6;
    while (GetTickCount() < endAt) {
        ch = g_only >= 0 ? g_only : (ch + 1) % 7; tl_goal = ri(0, 2) == 0; const Spec& P = SP[ch]; Level L; State s; bool ok = false;
        for (int tr = 0; tr < 200 && !ok; tr++) {
            L = Level(); s = State(); L.n = ri(P.n0, P.n1); int nn = L.n * L.n, w = ri(nn / 9, nn / 4); for (int i = 0; i < w; i++) L.t[ri(0, nn - 1)] = T_WALL; for (int d = 0; d < 4; d++) if (ri(0, 9) < 5) L.door[d] = ri(0, L.n - 1); if (L.door[0] < 0 && L.door[1] < 0 && L.door[2] < 0 && L.door[3] < 0) L.door[ri(0, 3)] = ri(0, L.n - 1);
            int a = ri(P.turn0, P.turn1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = ri(0, 1) ? T_CW : T_CCW; a = ri(P.mir0, P.mir1); for (int i = 0; i < a; i++) L.t[ri(0, nn - 1)] = T_MIRROR; s.nb = (u8)ri(P.b0, P.b1); s.sp = (u8)P.spare; s.no = (u8)(s.sp + s.nb + ri(P.c0, P.c1)); s.you = (u8)ri(0, nn - 1); for (int i = 0; i < s.no; i++) s.at[i] = (u8)ri(0, nn - 1); ok = sane(L, s);
        }
        if (!ok) continue; Cand cur; if (!evaluate(ch, L, s, S, S2, cur)) { cur.score = 0; cur.L = L; cur.s = s; } int stale = 0;
        for (int it = 0; it < 160 && stale < 45 && GetTickCount() < endAt; it++) {
            L = cur.L; s = cur.s; int nn = L.n * L.n, k = ri(1, 2); for (int q = 0; q < k; q++) switch (ri(0, 6)) {
                case 0: case 1: { int c = ri(0, nn - 1); L.t[c] = L.t[c] == T_WALL ? T_FLOOR : L.t[c] == T_FLOOR ? T_WALL : L.t[c]; break; }
                case 2: s.you = (u8)ri(0, nn - 1); break; case 3: s.at[ri(0, s.no - 1)] = (u8)ri(0, nn - 1); break; case 4: L.door[ri(0, 3)] = ri(-1, L.n - 1); break;
                case 5: { int a = ri(0, nn - 1), b = ri(0, nn - 1); std::swap(L.t[a], L.t[b]); break; } case 6: { int c = ri(0, nn - 1); if (L.t[c] == T_CW) L.t[c] = T_CCW; else if (L.t[c] == T_CCW) L.t[c] = T_CW; break; } }
            if (!sane(L, s)) { it--; if (ri(0, 400) == 0) break; continue; } Cand c; stale++; if (evaluate(ch, L, s, S, S2, c) && c.score >= cur.score) { if (c.score > cur.score) stale = 0; cur = c; }
        }
        if (cur.score > 8) { std::lock_guard<std::mutex> g(mu); found[ch][cur.text] = cur; }
    }
}
int main(int argc, char** argv) {
    int secs = argc > 1 ? atoi(argv[1]) : 60; g_only = argc > 2 ? atoi(argv[2]) - 1 : -1; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); DWORD end = GetTickCount() + secs * 1000; std::vector<std::thread> th; for (int i = 0; i < 10; i++) th.emplace_back(worker, i, end); for (auto& t : th) t.join();
    FILE* f = fopen("obj/gen.txt", "w"); for (int ch = 0; ch < 7; ch++) {
        std::vector<Cand> v; for (auto& k : found[ch]) v.push_back(k.second); std::sort(v.begin(), v.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; }); fprintf(f, "== chapter %d: %d boards\n", ch + 1, (int)v.size());
        // the best of each length band, so a chapter can get harder as it goes
        std::map<int, int> band; int w = tmax(4, (SP[ch].hi - SP[ch].lo) / 9); for (auto& c : v) { int b = c.moves / w; if (band[b]++ >= 4) continue; fprintf(f, "%5.1f moves %d pushes %d runs %d in %d out %d turn %d flip %d, into spare: you %d crates %d\n  %s\n  %s\n", c.score, c.moves, c.t.pushes, c.t.runs, c.t.swallow, c.t.spit, c.t.turns, c.t.flips, c.t.into, c.t.sub, c.text.c_str(), c.path.c_str()); }
    } fclose(f); return 0;
}
