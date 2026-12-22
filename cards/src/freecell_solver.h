#pragma once
// Developer tool: plays 100 numbered FreeCell deals in every tier with a serious search. Every win is replayed move by
// move through the game's own rules before it counts. build.bat runs it when obj\freecell contains the word run.
#include <queue>
#include <unordered_set>
struct FcMove { u8 from, i, to; };   // piles 0..10 are columns, 20..23 cells, 30 home
struct FcPos {
    u8 col[11][24], len[11], cell[4], f[6];   // cards are 0..77, 255 an empty cell; f: cards home per suit
};
struct FcNode { FcPos p; int parent; FcMove m; };
struct Fc {
    int cols, suits, color[6]; std::vector<FcNode> pool;
    static int R(int c) { return c % 13; }
    static int S(int c) { return c / 13; }
    bool fits(int a, int b) const { return R(a) == R(b) + 1 && color[S(a)] != color[S(b)]; }
    void load(const State& s) {
        cols = s.cols(); suits = s.suits; for (int u = 0; u < 6; u++) color[u] = suitColor(s.m().tier, u);
        FcNode n; memset(&n, 0, sizeof n); memset(n.p.cell, 255, 4); n.parent = -1; for (int c = 0; c < cols; c++) for (u16 q : s.p[P_COL + c]) n.p.col[c][n.p.len[c]++] = (u8)cid(q); pool.clear(); pool.push_back(n);
    }
    bool safe(const FcPos& p, int c) const { if (p.f[S(c)] != R(c)) return false; for (int u = 0; u < suits; u++) if (color[u] != color[S(c)] && p.f[u] < R(c)) return false; return true; }   // nothing could ever still need it
    // sends safe cards home; the replay does exactly the same
    template <class F> void tidy(FcPos& p, F each) const {
        for (bool any = true; any;) { any = false; for (int c = 0; c < cols; c++) while (p.len[c] && safe(p, p.col[c][p.len[c] - 1])) { p.f[S(p.col[c][p.len[c] - 1])]++; p.len[c]--; each(c); any = true; } for (int k = 0; k < 4; k++) if (p.cell[k] != 255 && safe(p, p.cell[k])) { p.f[S(p.cell[k])]++; p.cell[k] = 255; each(20 + k); any = true; } }
    }
    static void apply(FcPos& p, FcMove m) {
        if (m.from >= 20) { u8 c = p.cell[m.from - 20]; p.cell[m.from - 20] = 255; if (m.to == 30) p.f[S(c)]++; else p.col[m.to][p.len[m.to]++] = c; return; }
        if (m.to == 30) { p.f[S(p.col[m.from][--p.len[m.from]])]++; return; } if (m.to >= 20) { p.cell[m.to - 20] = p.col[m.from][--p.len[m.from]]; return; }
        for (int k = m.i; k < p.len[m.from]; k++) p.col[m.to][p.len[m.to]++] = p.col[m.from][k]; p.len[m.from] = m.i;
    }
    static unsigned long long mixu(unsigned long long h) { h ^= h >> 30; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 27; h *= 0x94D049BB133111EBull; return h ^ h >> 31; }
    unsigned long long key(const FcPos& p) const { unsigned long long h = 0; for (int c = 0; c < cols; c++) { unsigned long long k = 1469598103934665603ull; for (int i = 0; i < p.len[c]; i++) k = (k ^ (p.col[c][i] + 1)) * 1099511628211ull; h += mixu(k); } for (int k = 0; k < 4; k++) if (p.cell[k] != 255) h += mixu(p.cell[k] + 1000003ull); return h; }
    bool won(const FcPos& p) const { int n = 0; for (int u = 0; u < suits; u++) n += p.f[u]; return n == suits * 13; }
    int rate(const FcPos& p, const int* w) const {
        int left = suits * 13, h = 0; for (int u = 0; u < suits; u++) left -= p.f[u]; h = left * w[0];
        for (int c = 0; c < cols; c++) {
            if (!p.len[c]) { h -= w[4]; continue; } int low = 99;
            for (int i = 0; i < p.len[c]; i++) { int q = p.col[c][i], r = R(q); if (low < r) h += w[1]; low = tmin(low, r); if (i && !fits(p.col[c][i - 1], q)) h += w[2]; int d = r - p.f[S(q)]; if (d == 0) h += (p.len[c] - 1 - i) * w[5]; else if (d == 1) h += (p.len[c] - 1 - i) * w[5] / 2; }
        }
        for (int k = 0; k < 4; k++) if (p.cell[k] != 255) h += w[3]; return h;
    }
    // 1 solved (end is the last node), 0 gave up, -1 every reachable position was tried: this deal cannot be won
    int search(const int* w, int limit, int& end, DWORD stop) {
        pool.resize(1); tidy(pool[0].p, [](int) {}); std::unordered_set<unsigned long long> seen; seen.insert(key(pool[0].p)); typedef std::pair<int, int> II; std::priority_queue<II, std::vector<II>, std::greater<II>> q; q.push({ 0, 0 }); std::vector<FcMove> ms;
        while (!q.empty()) {
            if ((int)pool.size() > limit || (LONG)(GetTickCount() - stop) > 0) return 0; int at = q.top().second; q.pop(); FcPos p = pool[at].p; ms.clear();
            int freeCell = -1, cells = 0, hole = -1, holes = 0; for (int k = 0; k < 4; k++) if (p.cell[k] == 255) { cells++; if (freeCell < 0) freeCell = k; } for (int c = 0; c < cols; c++) if (!p.len[c]) { holes++; if (hole < 0) hole = c; }
            for (int c = 0; c < cols; c++) {
                int n = p.len[c]; if (!n) continue; u8 top = p.col[c][n - 1]; if (p.f[S(top)] == R(top)) ms.push_back({ (u8)c, (u8)(n - 1), 30 }); if (freeCell >= 0) ms.push_back({ (u8)c, (u8)(n - 1), (u8)(20 + freeCell) });
                for (int i = n - 1; i >= 0; i--) {
                    if (i < n - 1 && !fits(p.col[c][i], p.col[c][i + 1])) break; int k = n - i; if (k <= (cells + 1) << holes) for (int t = 0; t < cols; t++) if (t != c && p.len[t] && fits(p.col[t][p.len[t] - 1], p.col[c][i])) ms.push_back({ (u8)c, (u8)i, (u8)t });
                    if (hole >= 0 && i > 0 && k <= (cells + 1) << (holes - 1)) ms.push_back({ (u8)c, (u8)i, (u8)hole });
                }
            }
            for (int k = 0; k < 4; k++) if (p.cell[k] != 255) { u8 c = p.cell[k]; if (p.f[S(c)] == R(c)) ms.push_back({ (u8)(20 + k), 0, 30 }); if (hole >= 0) ms.push_back({ (u8)(20 + k), 0, (u8)hole }); for (int t = 0; t < cols; t++) if (p.len[t] && fits(p.col[t][p.len[t] - 1], c)) ms.push_back({ (u8)(20 + k), 0, (u8)t }); }
            for (auto& m : ms) { FcNode n; n.p = p; apply(n.p, m); tidy(n.p, [](int) {}); if (!seen.insert(key(n.p)).second) continue; n.parent = at; n.m = m; pool.push_back(n); if (won(n.p)) { end = (int)pool.size() - 1; return 1; } q.push({ rate(n.p, w) * 8 + (int)(rnd() & 7), (int)pool.size() - 1 }); }
        }
        return -1;
    }
    // plays the found line on a real table with the real rules. The number of moves, or 0 if anything was not allowed
    int replay(State s, int end) const {
        std::vector<FcMove> line; for (int k = end; pool[k].parent >= 0; k = pool[k].parent) line.push_back(pool[k].m); std::reverse(line.begin(), line.end()); bool ok = true;
        auto pile = [](int p) { return p >= 20 ? P_CELL + p - 20 : P_COL + p; };
        auto play = [&](int from, int i, int to) { int a = pile(from); if (s.p[a].empty()) { ok = false; return; } if (from >= 20 || to == 30) i = (int)s.p[a].size() - 1; int b = to == 30 ? homeOf(s, s.p[a][i]) : pile(to); if (b < 0 || !canDrop(s, a, i, b)) { ok = false; return; } doMove(s, a, i, b); ok = ok && isSane(s); };
        FcPos p; { Fc t; t.load(s); p = t.pool[0].p; } tidy(p, [&](int c) { if (ok) play(c, 0, 30); });
        for (auto& m : line) { if (ok) play(m.from, m.i, m.to); apply(p, m); tidy(p, [&](int c) { if (ok) play(c, 0, 30); }); }
        return ok && isWon(s) ? s.moves : 0;
    }
};
// one tier, one half of the hundred deals; hard deals get more and more tries until the time is up
static void testFreecell(int tier, int half) {
    const int N = 50; int state[N] = {}, moves[N] = {}, tries[N] = {}, bad = 0; DWORD t0 = GetTickCount(), stop = t0 + 170000; static const int W0[5][6] = { { 4, 3, 1, 3, 4, 0 }, { 6, 2, 1, 4, 6, 2 }, { 3, 3, 2, 2, 4, 1 }, { 8, 3, 2, 6, 10, 3 }, { 2, 2, 2, 2, 6, 1 } }; Fc fc;
    for (int round = 0; (LONG)(GetTickCount() - stop) < 0; round++) {
        bool left = false; for (int d = 0; d < N && (LONG)(GetTickCount() - stop) < 0; d++) {
            if (state[d]) continue; left = true; int w[6]; for (int k = 0; k < 6; k++) w[k] = round < 5 ? W0[round][k] : 1 + rnd(k == 0 || k == 4 ? 9 : 5); int limit = round < 2 ? 40000 : round < 5 ? 150000 : 350000, end = 0;
            State s = newDeal(modeOf(FREE, tier), 4, 1, half * N + d + 1); fc.load(s); state[d] = fc.search(w, limit, end, stop); tries[d]++; if (state[d] == 1) { moves[d] = fc.replay(s, end); if (!moves[d]) { bad++; state[d] = 0; } }
        }
        if (!left) break;
    }
    int won = 0, dead = 0, sum = 0, first = 0, lo = 9999, hi = 0; std::string open, no; for (int d = 0; d < N; d++) { if (state[d] == 1) { won++; sum += moves[d]; first += tries[d] == 1; lo = tmin(lo, moves[d]); hi = tmax(hi, moves[d]); } else (state[d] < 0 ? (dead++, no) : open) += " " + std::to_string(half * N + d + 1) + "(" + std::to_string(tries[d]) + ")"; }
    LOG("%s FreeCell %s, deals %d-%d: won %d, impossible %d, open %d, won at first try %d, moves %d..%d mean %d, bad replays %d, %.0f s", bad ? "FAIL" : "ok  ", TIER_NAMES[tier], half * N + 1, half * N + N, won, dead, N - won - dead, first, lo, hi, won ? sum / won : 0, bad, (GetTickCount() - t0) / 1000.);
    if (!no.empty()) LOG("  impossible:%s", no.c_str()); if (!open.empty()) LOG("  open (tries):%s", open.c_str());
}
