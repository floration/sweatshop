// gen.cpp - searches for boards. It only proposes: choosing the good ones, and writing the sentence each one is about, is done by hand.
// gen.req: seconds per kind, then the kinds: w0.. warehouse, g0.. gas, c0.. cable (see the tables), or a whole letter. Result: obj\gen.txt
#include <string>
#include <algorithm>
#include <thread>
#include <mutex>
#include <chrono>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "ware_sim.h"
#include "gas_sim.h"
#include "cable_sim.h"

struct R { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } int i(int n) { return n <= 0 ? 0 : (int)(u() % (uint32_t)n); } float f() { return (u() >> 8) / 16777216.f; } };
static FILE* out; static float secs = 20;
struct Clock { std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now(); bool over() const { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() > secs; } };
struct Found { float score; std::string id, txt; };
struct Best { std::vector<Found> v; std::mutex m; void add(float s, const std::string& id, const std::string& t, int keep = 6) { std::lock_guard<std::mutex> g(m); for (Found& f : v) if (f.id == id) { if (s > f.score) { f.score = s; f.txt = t; } return; } v.push_back({ s, id, t }); std::sort(v.begin(), v.end(), [](const Found& a, const Found& b) { return a.score > b.score; }); if ((int)v.size() > keep) v.pop_back(); } void print(const char* name) { fprintf(out, "==== %s\n", name); for (Found& f : v) fprintf(out, "score %.1f\n%s\n", f.score, f.txt.c_str()); fflush(out); } };
template <class F> static void crowd(F f) { std::vector<std::thread> t; for (int i = 0; i < 9; i++) t.emplace_back([=] { R r; r.s = (uint32_t)(i * 7919 + 17 + GetTickCount() * 31) | 1; f(r); }); for (auto& x : t) x.join(); }

// ---------------------------------------------------------------- warehouse
struct WS { const char* name; int w, h, crates, marks, ice, walls, doors; int need, lo, hi, want; };   // lo..hi, want: pushes
using namespace ware;
static const WS WK[] = {
    { "w0 plain, 2 crates, off the mark", 7, 7, 2, 2, 0, 4, 0, F_OFF, 5, 20, 9 },
    { "w1 plain, 2 crates, wrong way first", 7, 6, 2, 2, 0, 4, 0, F_AWAY, 5, 20, 9 },
    { "w2 plain, 3 crates, both", 8, 7, 3, 3, 0, 5, 0, F_OFF | F_AWAY, 7, 26, 13 },
    { "w3 ice helps", 8, 7, 1, 1, 2, 4, 0, F_ICE, 2, 10, 4 },
    { "w4 crate stops crate", 8, 7, 2, 1, 2, 3, 0, F_CRATESTOP, 2, 12, 5 },
    { "w5 crate stops you", 8, 7, 2, 1, 2, 4, 0, F_BRAKE, 2, 12, 5 },
    { "w6 slide along behind", 8, 7, 2, 2, 2, 4, 0, F_FOLLOW, 3, 14, 6 },
    { "w7 stops both ways", 9, 7, 2, 2, 2, 4, 0, F_CRATESTOP | F_BRAKE, 3, 16, 7 },
    { "w8 stops, three crates", 9, 8, 3, 2, 3, 4, 0, F_CRATESTOP | F_FOLLOW | F_ICE, 4, 18, 8 },
    { "w9 crate in the beam", 8, 7, 2, 1, 0, 2, 1, F_CRATEBLOCK, 4, 16, 8 },
    { "w10 you in the beam", 8, 7, 1, 1, 0, 3, 1, F_BODYBLOCK, 3, 16, 7 },
    { "w11 crate in the doorway", 8, 7, 2, 2, 0, 3, 1, F_WEDGE | F_CRATEBLOCK, 4, 18, 9 },
    { "w12 doorway, all crates needed", 9, 7, 2, 2, 0, 3, 1, F_WEDGE | F_BODYBLOCK, 5, 20, 10 },
    { "w13 two doors", 9, 8, 2, 2, 0, 3, 2, F_WEDGE | F_CRATEBLOCK, 6, 24, 12 },
    { "w14 break it while sliding", 9, 7, 1, 1, 2, 3, 1, F_MOVING, 2, 12, 5 },
    { "w15 two crates, one slides by", 9, 7, 2, 1, 2, 3, 1, F_MOVING | F_CRATESTOP, 2, 14, 6 },
    { "w16 the shut door stops it", 9, 7, 2, 1, 2, 3, 1, F_DOORSTOP | F_CRATEBLOCK, 2, 14, 6 },
    { "w17 slide by, two marks", 9, 7, 2, 2, 2, 3, 1, F_MOVING | F_ICE, 3, 16, 7 },
    { "w18 shut door and doorway", 9, 7, 2, 2, 2, 3, 1, F_DOORSTOP | F_WEDGE, 3, 16, 7 },
    { "w19 everything", 9, 8, 3, 2, 2, 3, 1, F_MOVING | F_DOORSTOP, 4, 20, 8 },
    { "w20 you slide through the beam", 9, 7, 1, 1, 2, 3, 1, F_MOVING | F_BRAKE, 2, 14, 5 },
};
struct WC { Board b; State s; float score = -1e9f; std::vector<int> p; int pushes = 0; };
static bool rim(const Board& b, int i) { return !b.x(i) || !b.y(i) || b.x(i) == b.w - 1 || b.y(i) == b.h - 1; }
static bool wsane(Board& b, const State& s) {
    if (!b.index()) return false; if (b.t[s.p] != FLOOR) return false; for (int k = 0; k < s.n; k++) { if (b.t[s.c[k]] != FLOOR || s.c[k] == s.p) return false; for (int j = 0; j < k; j++) if (s.c[j] == s.c[k]) return false; }
    for (int i = 0; i < b.w * b.h; i++) { if (b.t[i] == DOOR) { auto W = [&](int d) { int j = b.next(i, d); return j < 0 || b.t[j] == WALL; }; auto O = [&](int d) { int j = b.next(i, d); return j >= 0 && b.t[j] == FLOOR; }; if (!((W(0) && W(2) && O(1) && O(3)) || (W(1) && W(3) && O(0) && O(2)))) return false; } if (b.t[i] != FLOOR && b.mark[i]) return false; } return true;
}
struct Tally { int sw = 0, push = 0, turn = 0, off = 0; };
static Tally tally(const WC& c) { Tally t; State s = c.s, o; int last = -1, ld = -1; for (int m : c.p) { Trace r; step(c.b, s, m, o, 0, &r); if (r.crate >= 0) { t.push++; if (last >= 0 && r.crate != last) t.sw++; if (ld >= 0 && ld != m) t.turn++; last = r.crate; ld = m; } s = o; } return t; }
static float mess(const WC& c) { const Board& b = c.b; float m = c.s.n * 2.f; for (int i = 0; i < b.w * b.h; i++) { if (rim(b, i)) continue; if (b.t[i] == WALL) { bool alone = true; for (int d = 0; d < 4; d++) if (b.t[b.next(i, d)] == WALL) alone = false; m += alone ? 1.6f : .5f; } for (int d = 0; d < 2; d++) { int j = b.next(i, d); if (b.t[i] == FLOOR && b.t[j] == FLOOR && b.ice[i] != b.ice[j]) m += .30f; } } return m; }
typedef std::unordered_map<uint64_t, int> Reach;
static void reach(const Solver& S, int marks, Reach& r) { r.clear(); uint64_t last = ~0ull; for (size_t i = 0; i < S.q.size(); i++) { const State& s = S.q[i].s; uint64_t k = crateKey(s); if (k == last) continue; last = k; if (marks == s.n) r.emplace(k, (int)i); else for (int a = 0; a < s.n; a++) { State t; t.n = 0; for (int j = 0; j < s.n; j++) if (j != a) t.c[t.n++] = s.c[j]; if (marks == t.n) r.emplace(crateKey(t), (int)i); else for (int e = 0; e < t.n; e++) { State u; u.n = 0; for (int j = 0; j < t.n; j++) if (j != e) u.c[u.n++] = t.c[j]; r.emplace(crateKey(u), (int)i); } } } }
static void weval(WC& c, const WS& q, Solver& S, Solver& T) {
    c.score = -1e9f; if (!wsane(c.b, c.s)) return; const size_t cap = 60000; const bool fixed = (q.need & (F_OFF | F_AWAY)) != 0;
    if (fixed) {
        if (solved(c.b, c.s)) return; int e = S.run(c.b, c.s, 0, cap); if (e < 0) { c.score = S.full ? -900.f : -400.f; return; } c.p = S.path(e); int miss = 0, n = 0; for (int f = 1; f <= F_LAST; f <<= 1) if (q.need & f) { n++; if (T.run(c.b, c.s, f, cap) >= 0) miss++; if (T.full) return; } Tally t = tally(c); if (miss) { c.score = -100.f - miss * 60 + t.push; return; }
        c.pushes = t.push; if (t.push < q.lo || t.push > q.hi) { c.score = -50; return; } c.score = 100 + std::min(t.sw, 5) * 3.f + std::min(t.turn, 8) - fabsf((float)t.push - q.want) * 1.2f - mess(c) - std::max(0, (int)c.p.size() - 45) * .3f; return;
    }
    memset(c.b.mark, 0, sizeof c.b.mark); S.run(c.b, c.s, 0, cap, true); if (S.full) return; static thread_local Reach all, left; reach(S, q.marks, all); std::vector<std::pair<uint64_t, int>> ok; for (auto& k : all) if (S.q[k.second].d >= q.lo && S.q[k.second].d <= 60) ok.push_back(k); int had = 0, n = 0;
    for (int f = 1; f <= F_LAST; f <<= 1) if (q.need & f) { n++; T.run(c.b, c.s, f, cap, true); if (T.full) return; reach(T, q.marks, left); std::vector<std::pair<uint64_t, int>> k2; for (auto& k : ok) if (!left.count(k.first)) k2.push_back(k); if (!k2.empty()) { ok.swap(k2); had++; } } if (had < n || ok.empty()) { c.score = -300.f + had * 60 + std::min<float>(40, S.q.size() * .01f); return; }
    std::sort(ok.begin(), ok.end(), [&](auto& a, auto& b) { return S.q[a.second].d > S.q[b.second].d; }); if (ok.size() > 60) { std::vector<std::pair<uint64_t, int>> k2; for (int i = 0; i < 60; i++) k2.push_back(ok[ok.size() * i / 60]); ok.swap(k2); }
    float bs = -80; WC best = c; const float ms = mess(c);
    for (auto& k : ok) { WC t = c; bool bad = false; for (int j = 0; j < q.marks; j++) { int i = (int)(k.first >> (7 * j) & 127); if (t.b.t[i] != FLOOR || t.s.at(i) >= 0) bad = true; t.b.mark[i] = 1; } if (bad) continue; t.p = S.path(k.second); Tally y = tally(t); if (y.push < q.lo || y.push > q.hi) continue; t.pushes = y.push; t.score = 100 + std::min(y.sw, 5) * 3.f + std::min(y.turn, 7) - fabsf((float)y.push - q.want) * 1.2f - ms - std::max(0, (int)t.p.size() - 30) * .4f; if (t.score > bs) { bs = t.score; best = t; } } c = best; c.score = bs;
}
static int inner(const Board& b, R& r) { return (1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2); }
static void beamAt(Board& b, R& r, int k) { for (int t = 0; t < 60; t++) { Beam& e = b.beam[k]; e.from = (uint8_t)r.i(b.w * b.h); e.dir = (uint8_t)r.i(4); int n = b.next(e.from, e.dir); if (b.t[e.from] == WALL && n >= 0 && b.t[n] == FLOOR) return; } }
static void wrandom(WC& c, const WS& q, R& r) {
    Board& b = c.b; for (int tries = 0; tries < 300; tries++) {
        b = Board(); c.s = State(); b.w = q.w; b.h = q.h; for (int i = 0; i < b.w * b.h; i++) b.t[i] = rim(b, i) ? WALL : FLOOR; auto put = [&](int x, int y, bool ice) { if (x > 0 && y > 0 && x < b.w - 1 && y < b.h - 1) { if (ice) b.ice[y * b.w + x] = 1; else b.t[y * b.w + x] = WALL; } };
        for (int k = 0; k < q.ice; k++) { int x = 1 + r.i(b.w - 3), y = 1 + r.i(b.h - 3), w = 2 + r.i(4), h = 1 + r.i(4); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put(x + i, y + j, true); }
        for (int k = 0; k < q.walls;) { int x = 1 + r.i(b.w - 2), y = 1 + r.i(b.h - 2), d = r.i(2), n = 1 + r.i(3); for (int i = 0; i < n; i++) put(x + d * i, y + !d * i, false); k += n; }
        for (int k = 0; k < q.doors; k++) { bool v = k ? r.i(2) != 0 : true; int at = v ? 3 + r.i(b.w - 6) : 2 + r.i(b.h - 4), n = v ? b.h : b.w, g = 1 + r.i(n - 2); for (int j = 1; j < n - 1; j++) { int i = v ? j * b.w + at : at * b.w + j; if (b.t[i] != DOOR) b.t[i] = WALL; } int i = v ? g * b.w + at : at * b.w + g; b.t[i] = DOOR; b.ch[i] = (uint8_t)(k + 1); b.nb = k + 1; b.beam[k].ch = (uint8_t)(k + 1); }
        for (int k = 0; k < b.nb; k++) beamAt(b, r, k); c.s.n = (uint8_t)q.crates; for (int k = 0; k < q.crates; k++) c.s.c[k] = (uint8_t)inner(b, r); c.s.p = (uint8_t)inner(b, r); if (q.need & (F_OFF | F_AWAY)) for (int k = 0; k < q.marks;) { int i = inner(b, r); if (b.t[i] == FLOOR && !b.mark[i]) { b.mark[i] = 1; k++; } } if (wsane(b, c.s)) return;
    }
}
static void wmutate(WC& c, const WS& q, R& r) {
    Board& b = c.b; for (int n = 1 + r.i(3); n > 0; n--) { int i = inner(b, r), k = r.i(14); if (k < 4) { if (b.t[i] != DOOR) b.t[i] = b.t[i] == WALL ? FLOOR : WALL; } else if (k < 7 && q.ice) { if (r.i(2)) b.ice[i] ^= 1; else { int d = r.i(2), v = r.i(2); for (int j = i, l = 0; j >= 0 && !rim(b, j) && l < 4; j = b.next(j, d), l++) b.ice[j] = (uint8_t)v; } } else if (k == 7 && b.nb) beamAt(b, r, r.i(b.nb)); else if (k == 8 && b.nb) { int e = -1, m = 0; for (int j = 0; j < b.w * b.h; j++) if (b.t[j] == DOOR && r.i(++m) == 0) e = j; int j = b.next(e, r.i(4)); if (!rim(b, j) && b.t[j] == WALL) { b.t[j] = DOOR; b.ch[j] = b.ch[e]; b.t[e] = WALL; b.ch[e] = 0; } } else if (k == 9) c.s.p = (uint8_t)i; else if (k < 12) c.s.c[r.i(c.s.n)] = (uint8_t)i; else if (q.need & (F_OFF | F_AWAY)) { int e = -1, m = 0; for (int j = 0; j < b.w * b.h; j++) if (b.mark[j] && r.i(++m) == 0) e = j; if (!b.mark[i]) { b.mark[e] = 0; b.mark[i] = 1; } } }
}
static void wsearch(const WS& q) {
    Best top; Clock ck; crowd([&](R r) { Solver S, T; while (!ck.over()) {
        WC c; wrandom(c, q, r); weval(c, q, S, T); WC best = c; int stuck = 0; for (int i = 0; i < 1500 && stuck < 380 && !ck.over(); i++) { WC n = c; wmutate(n, q, r); weval(n, q, S, T); float t = 5.f * (1 - i / 1500.f) + .05f; if (n.score >= c.score || r.f() < expf((n.score - c.score) / t)) c = n; if (c.score > best.score + .01f) { best = c; stuck = 0; } else stuck++; } if (best.score < 60) continue;
        if (q.need & (F_OFF | F_AWAY)) for (int i = 0; i < best.b.w * best.b.h; i++) if (!rim(best.b, i) && best.b.t[i] == WALL) { WC n = best; n.b.t[i] = FLOOR; weval(n, q, S, T); if (n.score >= best.score) best = n; }
        std::string need; for (int f = 0; f < 12; f++) if (T.run(best.b, best.s, 1 << f, 60000) < 0 && !T.full) need += std::string(need.empty() ? "" : ", ") + FLAG[f]; Tally t = tally(best); char h[200]; snprintf(h, sizeof h, "%d steps, %d pushes, %d changes of crate: ", (int)best.p.size(), t.push, t.sw); top.add(best.score, pathText(best.p), h + pathText(best.p) + "\nneeds: " + need + "\n" + text(best.b, best.s)); } }); top.print(q.name);
}

// ---------------------------------------------------------------- gas
struct GS { const char* name; int w, h, leaks, houses, rules, lo, hi; };   // leaks: pairs with the pair rule. lo..hi: how many times something has to be tried out
static const GS GK[] = { { "g0 pairs, small", 5, 5, 3, 2, 1, 0, 1 }, { "g1 pairs", 6, 6, 5, 2, 1, 1, 3 }, { "g2 pairs, larger", 7, 6, 6, 3, 1, 2, 5 }, { "g3 sight, small", 5, 5, 6, 3, 2, 0, 1 }, { "g4 sight", 6, 6, 9, 5, 2, 1, 3 }, { "g5 sight, larger", 7, 6, 11, 7, 2, 2, 5 }, { "g6 both, small", 6, 5, 4, 4, 3, 1, 2 }, { "g7 both", 6, 6, 5, 5, 3, 2, 4 }, { "g8 both, larger", 7, 7, 7, 7, 3, 2, 6 } };
static void gsearch(const GS& q) {
    Best top; Clock ck; crowd([&](R r) { while (!ck.over()) {
        gas::Board b; b.w = q.w; b.h = q.h; b.rules = q.rules; const int N = q.w * q.h; b.index(); gas::Set all = b.open, leak = 0, used = 0; int n = 0; for (int t = 0; t < 200 && n < q.leaks; t++) { int i = r.i(N); gas::Set s = 1ull << i; if (q.rules & 1) { gas::Set m = b.side[i]; int k = r.i(gas::count(m)); while (k--) m &= m - 1; int j = gas::first(m); s |= 1ull << j; if (s & used) continue; used |= s | b.touch[i] | b.touch[j]; } else if (s & leak) continue; leak |= s; n++; } if (n < q.leaks) continue;
        for (int k = 0, t = 0; k < q.houses && t < 100; t++) { int i = r.i(N); if (leak >> i & 1 || b.t[i]) continue; b.t[i] = gas::HOUSE; k++; } for (int i = 0; i < N; i++) if (!b.t[i] && !(leak >> i & 1)) b.t[i] = gas::GAUGE; b.index(); auto fill = [&](gas::Board& x) { for (int i = 0; i < N; i++) x.num[i] = x.t[i] == gas::GAUGE ? (uint8_t)gas::count(x.sees[i] & leak) : 0; }; fill(b); (void)all;
        gas::Logic L; L.keep = false; gas::Marks m; if (!L.solve(b, m, 3)) continue; std::vector<int> o; for (int i = 0; i < N; i++) if (b.t[i]) o.push_back(i); for (size_t i = o.size(); i > 1; i--) std::swap(o[i - 1], o[r.i((int)i)]);
        for (int i : o) { gas::Board x = b; x.t[i] = gas::OPEN; x.num[i] = 0; x.index(); fill(x); gas::Marks y; if (L.solve(x, y, 3) && L.deep <= q.hi && y.leak == leak) b = x; } gas::Marks y; L.keep = true; L.solve(b, y, 3); if (L.deep < q.lo) continue; int g = 0, hs = 0, zero = 0; for (int i = 0; i < N; i++) { g += b.t[i] == gas::GAUGE; hs += b.t[i] == gas::HOUSE; zero += b.t[i] == gas::GAUGE && !b.num[i]; } int lv2 = 0; for (auto& k : L.notes) lv2 += k.level == 2;
        gas::Board nop = b; nop.rules &= ~1; nop.index(); gas::Logic L2; int an = (q.rules & 1) ? L2.answers(nop, gas::Marks(), 50) : 0; if ((q.rules & 1) && an < 2) continue; float sc = 100 - g * 2.f - zero * 2.f + std::min(lv2, 6) * 1.2f + L.deep * 1.5f + ((q.rules & 2) ? hs * 1.2f : -hs * .5f); std::string s = gas::text(b, leak); char h[200]; snprintf(h, sizeof h, "%d gauges, tried out %d times, %d by two gauges, answers without the pair rule: %d\n", g, L.deep, lv2, an); std::string ns; for (auto& k : L.notes) if (k.level > 1) { char t[60]; snprintf(t, sizeof t, "[%d] %d,%d %s  ", k.level, k.cell % q.w, k.cell / q.w, k.what == gas::LEAK ? "leak" : "clear"); ns += t; } top.add(sc, s, h + s + ns + "\n"); } }); top.print(q.name);
}

// ---------------------------------------------------------------- cable
struct CS { const char* name; int w, h, np, gone, rules, areas; };
static const CS CK[] = { { "c0 lines, small", 5, 5, 3, 3, 0, 0 }, { "c1 lines", 6, 6, 4, 5, 0, 0 }, { "c2 lines, larger", 7, 6, 4, 6, 0, 0 }, { "c3 areas, small", 4, 4, 1, 0, 1, 2 }, { "c4 areas", 5, 5, 1, 0, 1, 3 }, { "c5 areas, larger", 6, 5, 1, 0, 1, 4 }, { "c6 both, small", 5, 4, 2, 0, 1, 3 }, { "c7 both", 5, 5, 2, 0, 1, 4 }, { "c8 both, larger", 6, 5, 2, 1, 1, 4 }, { "c9 both, three cables", 5, 5, 3, 0, 1, 4 } };
static int detour(const cable::Board& b, const cable::Lines& l) { int d = 0; for (int k = 0; k < b.np; k++) d += (int)l.p[k].size() - 1 - abs(b.a[k] % b.w - b.b[k] % b.w) - abs(b.a[k] / b.w - b.b[k] / b.w); return d; }
static void csearch(const CS& q) {
    Best top; Clock ck; crowd([&](R r) { while (!ck.over()) {
        cable::Board b; b.w = q.w; b.h = q.h; b.rules = q.rules; b.np = q.np; const int V = q.w * q.h, B = b.blocks(); auto start = [&]() { b.post = (1ull << V) - 1; for (int k = 0; k < q.gone; k++) b.post &= ~(1ull << r.i(V)); cable::Set u = 0; for (int k = 0; k < q.np * 2; k++) for (;;) { int v = r.i(V); bool edge = !(v % q.w) || !(v / q.w) || v % q.w == q.w - 1 || v / q.w == q.h - 1; if (!(b.post >> v & 1) || (u >> v & 1) || (q.rules && q.np == 1 && !edge) || (q.rules && !edge && r.i(3))) continue; u |= 1ull << v; (k & 1 ? b.b : b.a)[k / 2] = v; break; } }; start();
        if (!q.rules) {
            auto eval = [&](cable::Lines& l) { cable::Walker w; int n = 0; bool ok = w.run(b, true, 300000, [&](const cable::Lines& x) { if (!n++) l = x; return n < 40; }); if (!ok || !n) return -1000.f; int near2 = 0; for (int k = 0; k < b.np; k++) near2 += abs(b.a[k] % b.w - b.b[k] % b.w) + abs(b.a[k] / b.w - b.b[k] / b.w) < 3; int gone = V - gas::count(b.post); return -n * 4.f + (n == 1 ? 100 : 0) + detour(b, l) * 2.5f - near2 * 4 - gone * 1.0f; };
            cable::Lines l; float s = eval(l); for (int i = 0, st = 0; i < 1200 && st < 300 && !ck.over(); i++) { cable::Board o = b; cable::Lines l2; int k = r.i(q.np), v = r.i(V); if (r.i(3)) { if (!(b.post >> v & 1) || b.endOf(v) >= 0) continue; (r.i(2) ? b.a : b.b)[k] = v; } else if (b.endOf(v) < 0) b.post ^= 1ull << v; float n = eval(l2); if (n >= s || r.f() < expf((n - s) / (4.f * (1 - i / 1200.f) + .05f))) { if (n > s + .01f) st = 0; else st++; s = n; l = l2; } else { b = o; st++; } }
            if (s < 60) continue; char h[100]; snprintf(h, sizeof h, "only way, %d posts longer than the straight ways\n", detour(b, l)); top.add(s, cable::text(b), h + cable::text(b) + "\n" + cable::text(b, &l)); continue;
        }
        // every way to cut the board with these ends, each kind of cut once
        struct Way { std::string id; int n; cable::Lines l; int len; }; std::unordered_map<std::string, int> seen; std::vector<Way> ways; cable::Walker w; bool ok = w.run(b, false, 6000000, [&](const cable::Lines& l) { uint8_t id[cable::MAXV]; int n = cable::areas(b, cable::cutOf(b, l), id); std::string s((char*)id, B); int len = 0; for (int k = 0; k < b.np; k++) len += (int)l.p[k].size(); auto it = seen.find(s); if (it == seen.end()) { seen[s] = (int)ways.size(); ways.push_back({ s, n, l, len }); } else if (len < ways[it->second].len) { ways[it->second].l = l; ways[it->second].len = len; } return ways.size() < 400000; }); if (!ok || ways.size() < 20) continue;
        for (int t = 0; t < 400 && !ck.over(); t++) {
            const Way& y = ways[r.i((int)ways.size())]; if (y.n < q.areas || y.n > q.areas + 1) continue; std::vector<int> in[cable::MAXV]; for (int i = 0; i < B; i++) in[(int)y.id[i]].push_back(i); memset(b.block, 0, sizeof b.block); bool fit = true; int ones = 0; for (int a = 0; a < y.n; a++) { if (in[a].size() < 2) { if (++ones > 1) fit = false; continue; } for (size_t i = in[a].size(); i > 1; i--) std::swap(in[a][i - 1], in[a][r.i((int)i)]); int h = 1 + r.i(std::min(4, (int)in[a].size() - 1)); b.block[in[a][0]] = (uint8_t)(cable::EXCH + h); for (int i = 1; i <= h; i++) b.block[in[a][i]] = cable::HOME; } if (!fit) continue;
            auto good = [&]() { int n = 0; for (const Way& z : ways) if (!cable::judge(b, (const uint8_t*)z.id.data(), z.n) && ++n > 1) return false; return n == 1; }; if (!good()) continue;
            if (r.i(4) == 0) for (int i = 0; i < B; i++) if (b.block[i] == cable::HOME) { int a = y.id[i], e = -1; for (int j : in[a]) if (b.block[j] > cable::EXCH + 1) e = j; if (e < 0) continue; b.block[i] = 0; b.block[e]--; if (!good()) { b.block[i] = cable::HOME; b.block[e]++; } }   // fewer homes, if it still has one answer
            int things = 0, big = 0, sizes = 0; for (int i = 0; i < B; i++) { things += b.block[i] > 0; if (b.block[i] >= cable::EXCH) { sizes |= 1 << (b.block[i] - cable::EXCH); if (b.block[i] == cable::EXCH + 1) big -= 5; else big += 2; } } big += 7 * gas::count(sizes); int plain = 0; for (int k = 0; k < b.np; k++) for (uint8_t v : y.l.p[k]) plain += !(v % q.w) || !(v / q.w) || v % q.w == q.w - 1 || v / q.w == q.h - 1; float sc = 100 - things * 2.f + y.n * 5 + big * 1.0f - fabsf((float)y.len - V * .62f) * 1.2f - plain * .4f; char h[120]; snprintf(h, sizeof h, "%d ways to cut it, one right, %d areas, %d posts used\n", (int)ways.size(), y.n, y.len); top.add(sc, cable::text(b), h + cable::text(b) + "\n" + cable::text(b, &y.l));
        } } }); top.print(q.name);
}
int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); out = fopen("obj/gen.txt", "w"); if (!out) return 1; secs = argc > 1 ? (float)atof(argv[1]) : 20;
    for (int a = 2; a < argc; a++) { char k = argv[a][0]; int n = argv[a][1] ? atoi(argv[a] + 1) : -1; if (k == 'w') { for (int i = 0; i < (int)(sizeof WK / sizeof *WK); i++) if (n < 0 || i == n) wsearch(WK[i]); } if (k == 'g') { for (int i = 0; i < (int)(sizeof GK / sizeof *GK); i++) if (n < 0 || i == n) gsearch(GK[i]); } if (k == 'c') { for (int i = 0; i < (int)(sizeof CK / sizeof *CK); i++) if (n < 0 || i == n) csearch(CK[i]); } }
    fclose(out); return 0;
}
