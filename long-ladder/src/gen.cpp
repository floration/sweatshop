// gen.cpp - searches for levels. Climbs from random boards toward ones that need their trick, are short, and keep changing what you do.
// gen.req: seconds, then the numbers of the kinds to look for (see SPECS); "check" only measures the maps in obj\try.txt. Results: obj\gen.txt
#include <string>
#include <algorithm>
#include <thread>
#include <mutex>
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include "sim.h"
#include <windows.h>

struct Spec { const char* name; int w, h, crates, water, fences, walls, need, lo, hi, grip, want; };   // water: how many strips. grip: -1 any. want: steps
static const Spec SPECS[] = {
    { "0 turn in the open", 9, 8, 0, 0, 0, 5, R_NOTURN, 5, 12, 0, 8 },
    { "1 turn at the middle", 9, 7, 0, 0, 0, 7, R_NOTURN, 6, 14, 2, 9 },
    { "2 shift to fit", 9, 8, 0, 0, 0, 9, R_NOTURN | R_NOREGRIP, 7, 18, -1, 11 },
    { "3 shift to push", 9, 7, 1, 0, 1, 6, R_NOSHIFTPUSH, 6, 18, -1, 10 },
    { "4 push over water", 9, 7, 1, 2, 0, 5, R_NOPUSH | R_NOACROSS, 7, 18, -1, 12 },
    { "5 bridge", 10, 7, 0, 1, 0, 5, R_NOBRIDGE, 7, 18, -1, 11 },
    { "6 bridge, other end", 9, 8, 0, 1, 0, 8, R_NOBRIDGE | R_SAMEGRIP | R_NOTURN, 10, 24, -1, 15 },
    { "7 mix: shift push turn", 9, 8, 1, 0, 1, 7, R_NOSHIFTPUSH | R_NOTURN, 11, 26, -1, 17 },
    { "8 mix: bridge and push", 10, 8, 1, 1, 0, 6, R_NOBRIDGE | R_NOPUSH | R_NOTURN, 13, 30, -1, 20 },
    { "9 mix: let go to fit", 9, 8, 1, 0, 1, 8, R_NODROP | R_NOTURN, 11, 28, -1, 17 },
    { "10 mix: all", 10, 8, 2, 1, 0, 6, R_NOBRIDGE | R_NOSHIFTPUSH | R_NOTURN | R_SAMEGRIP, 16, 32, -1, 24 },
    { "11 mix: all, fewer pieces", 9, 8, 1, 1, 0, 6, R_NOBRIDGE | R_NOSHIFTPUSH | R_NOTURN, 14, 32, -1, 22 },
};
static const int NSPEC = sizeof SPECS / sizeof *SPECS;
struct R { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } int i(int n) { return n <= 0 ? 0 : (int)(u() % (uint32_t)n); } float f() { return (u() >> 8) / 16777216.f; } };
struct Cand { Board b; St s; int gl = -1, gax = 0; float score = -1e9f; std::vector<int> p; };

static int kindOf(int m) { return m < 4 ? 0 : m < 6 ? 1 : m < 8 ? 2 : 3; }
static bool sane(const Board& b, const St& s) { if (b.t[s.p] != T_FLOOR) return false; for (int k = 0; k < LEN; k++) { int i = s.tile(b, k); if (b.t[i] == T_WALL || s.crate(i) >= 0) return false; } for (int i = 0; i < s.n; i++) { if (b.t[s.c[i]] != T_FLOOR) return false; for (int j = 0; j < i; j++) if (s.c[i] == s.c[j]) return false; } return true; }
static void eval(Cand& c, const Spec& q, Solver& S, R& r) {
    c.score = -1e9f; c.gl = -1; if (!sane(c.b, c.s)) return; const size_t cap = 60000; S.run(c.b, c.s, 0, -1, 0, cap); if (S.full) return; static thread_local Solver T; bool ok[2][MAXT]; int any = 0; float best = -1e9f; const Board& b = c.b;
    for (int a = 0; a < 2; a++) for (int i = 0; i < b.w * b.h; i++) { int k = S.best[a][i]; ok[a][i] = k >= 0 && S.dist[k] >= q.lo && S.dist[k] <= q.hi; if (ok[a][i]) for (int j = 0; j < LEN; j++) if (b.t[i + j * (a ? b.w : 1)] != T_FLOOR) ok[a][i] = false; any += ok[a][i]; } if (!any) { int most = 0; for (int a = 0; a < 2; a++) for (int i = 0; i < b.w * b.h; i++) if (S.best[a][i] >= 0) most = std::max(most, S.dist[S.best[a][i]]); c.score = -300.f + most; return; }
    int flags = 0, had = 0; for (int f = 1; f <= 512; f <<= 1) if (q.need & f) { flags++; T.run(b, c.s, f, -1, 0, cap); bool left = false; if (T.full) return; bool k2[2][MAXT]; for (int a = 0; a < 2; a++) for (int i = 0; i < b.w * b.h; i++) { k2[a][i] = ok[a][i] && T.best[a][i] < 0; left |= k2[a][i]; } if (left) { memcpy(ok, k2, sizeof ok); had++; } } if (had < flags) { c.score = -200.f + had * 20; return; }
    // how messy the board looks: every separate piece costs, pieces that shape the edge of the room cost little
    float mess = c.s.n * 2.2f; { bool seen[MAXT] = {}; std::vector<int> z; for (int i = 0; i < b.w * b.h; i++) { bool edge = !b.x(i) || !b.y(i) || b.x(i) == b.w - 1 || b.y(i) == b.h - 1; if (edge || seen[i] || b.t[i] == T_FLOOR) continue; bool touch = false; int n = 0; z.assign(1, i); seen[i] = true; while (!z.empty()) { int k = z.back(); z.pop_back(); n++; for (int d = 0; d < 4; d++) { int j = nextTile(b, k, DX[d], DY[d]); bool e2 = !b.x(j) || !b.y(j) || b.x(j) == b.w - 1 || b.y(j) == b.h - 1; if (e2) { touch = true; continue; } if (!seen[j] && b.t[j] == b.t[i]) { seen[j] = true; z.push_back(j); } } } mess += (touch ? 1.6f : 2.8f) + n * .22f; } }
    for (int a = 0; a < 2; a++) for (int i = 0; i < b.w * b.h; i++) if (ok[a][i]) {
        std::vector<int> p = S.path(S.best[a][i]); int sw = 0, push = 0; St s = c.s; int run = 0; float bore = 0; for (size_t k = 0; k < p.size(); k++) { St o; Info I; stepSim(b, s, p[k], o, &I); push += I.npush; if (k && kindOf(p[k]) != kindOf(p[k - 1])) sw++; run = k && p[k] == p[k - 1] ? run + 1 : 0; if (run >= 2) bore += .6f; s = o; }
        int turns = 0, x = 0; for (int m : p) { turns += kindOf(m) == 2; x += kindOf(m) == 3; } float v = 100 + std::min(sw, 9) * 2.2f + std::min(push, 4) * 1.0f - bore - fabsf((float)p.size() - q.want) * 1.1f - mess - (x > 4 ? (x - 4) * 2.f : 0) - (turns > 3 ? (turns - 3) * 1.5f : 0); if (v > best) { best = v; c.gl = i; c.gax = a; c.p = p; }
    }
    c.score = best;
}
static void random(Cand& c, const Spec& q, R& r) {
    Board& b = c.b; St& s = c.s; b = Board(); s = St(); b.w = q.w; b.h = q.h; for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) b.t[y * b.w + x] = !x || !y || x == b.w - 1 || y == b.h - 1 ? T_WALL : T_FLOOR; auto at = [&](int x, int y) -> uint8_t& { return b.t[y * b.w + x]; }; auto in = [&](int x, int y) { return x > 0 && y > 0 && x < b.w - 1 && y < b.h - 1; };
    for (int k = 0; k < q.walls;) { int x = 1 + r.i(b.w - 2), y = 1 + r.i(b.h - 2), d = r.i(2), n = 1 + r.i(3); for (int i = 0; i < n; i++) if (in(x + d * i, y + !d * i)) at(x + d * i, y + !d * i) = T_WALL; k += n; }
    for (int k = 0; k < q.water; k++) { if (r.i(2)) { int x = 2 + r.i(b.w - 4), n = 1 + r.i(2); for (int y = 1; y < b.h - 1; y++) for (int i = 0; i < n; i++) if (in(x + i, y) && r.i(9)) at(x + i, y) = T_WATER; } else { int y = 2 + r.i(b.h - 4); for (int x = 1; x < b.w - 1; x++) if (r.i(9)) at(x, y) = T_WATER; } }
    for (int k = 0; k < q.fences; k++) { int x = 1 + r.i(b.w - 2), y = 1 + r.i(b.h - 2), d = r.i(2); for (int i = 0; i < 2 + r.i(3); i++) if (in(x + d * i, y + !d * i)) at(x + d * i, y + !d * i) = T_FENCE; }
    s.n = (uint8_t)q.crates; for (int t = 0; t < 400; t++) { s.ax = (uint8_t)r.i(2); int x = 1 + r.i(b.w - 2 - (s.ax ? 0 : LEN - 1)), y = 1 + r.i(b.h - 2 - (s.ax ? LEN - 1 : 0)); s.l = (uint8_t)(y * b.w + x); s.p = (uint8_t)s.tile(b, q.grip >= 0 ? q.grip : r.i(LEN)); for (int i = 0; i < s.n; i++) s.c[i] = (uint8_t)((1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2)); if (sane(b, s)) return; }
}
static void mutate(Cand& c, const Spec& q, R& r) {
    Board& b = c.b; St& s = c.s; for (int n = 1 + r.i(3); n > 0; n--) { int i = (1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2), k = r.i(12);
        if (k < 6) { int o = r.i(10); b.t[i] = o < 4 ? T_FLOOR : o < 7 ? T_WALL : o < 9 && q.water ? T_WATER : q.fences ? T_FENCE : T_FLOOR; } else if (k < 8 && s.n) s.c[r.i(s.n)] = (uint8_t)i; else if (k == 8 && q.grip < 0) s.p = (uint8_t)s.tile(b, r.i(LEN)); else if (k == 9) { int d = r.i(4), l = nextTile(b, s.l, DX[d], DY[d]), p = nextTile(b, s.p, DX[d], DY[d]); if (l >= 0 && p >= 0) { s.l = (uint8_t)l; s.p = (uint8_t)p; } } else if (k == 10) { int j = nextTile(b, i, DX[r.i(2)], DY[1 - r.i(2)]); if (j > 0 && b.x(j) > 0 && b.y(j) > 0 && b.x(j) < b.w - 1 && b.y(j) < b.h - 1) std::swap(b.t[i], b.t[j]); } else { St o; if (stepSim(b, s, r.i(8), o)) s = o; } }
}
static std::string show(const Cand& c) {
    const Board& b = c.b; std::string o; for (int y = 0; y < b.h; y++) { std::string a, g; for (int x = 0; x < b.w; x++) { int i = y * b.w + x, k = c.s.on(b, i); char f = "#.~="[b.t[i] == T_WALL ? 0 : b.t[i] == T_FLOOR ? 1 : b.t[i] == T_WATER ? 2 : 3], ch = c.s.crate(i) >= 0 ? 'o' : f; if (k >= 0) { bool red = k == (c.s.red ? LEN - 1 : 0), me = i == c.s.p; ch = me && red ? 'Z' : me ? '@' : b.t[i] == T_WATER ? 'h' : b.t[i] == T_FENCE ? 'f' : red ? 'R' : 'H'; } a += ch; bool G = false; for (int j = 0; j < LEN; j++) G |= i == c.gl + j * (c.gax ? b.w : 1); g += G ? 'G' : f; } o += "  " + a + "    " + g + "\n"; } return o;
}
static std::string report(const Cand& c, int need) { char h[200]; snprintf(h, sizeof h, "score %.1f  %d steps  goal %d,%d %c  ", c.score, (int)c.p.size(), c.b.x(c.gl), c.b.y(c.gl), c.gax ? 'v' : 'h'); return h + pathText(c.p) + "\n" + show(c); }

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); FILE* out = fopen("obj/gen.txt", "w"); if (!out) return 1; float secs = argc > 1 ? (float)atof(argv[1]) : 20; std::vector<int> todo; for (int i = 2; i < argc; i++) todo.push_back(atoi(argv[i])); if (todo.empty()) for (int i = 0; i < NSPEC; i++) todo.push_back(i);
    for (int id : todo) {
        if (id < 0 || id >= NSPEC) continue; const Spec& q = SPECS[id]; std::vector<Cand> top; std::mutex mx; auto t0 = std::chrono::steady_clock::now(); auto over = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() > secs; }; std::vector<std::thread> th; int tries = 0;
        for (int t = 0; t < 7; t++) th.emplace_back([&, t]() {
            R r; r.s = (uint32_t)(t * 7919 + id * 104729 + 17 + GetTickCount()) | 1; Solver S;
            while (!over()) {
                Cand c; random(c, q, r); eval(c, q, S, r); float T = 4; int stuck = 0; Cand best = c;
                for (int i = 0; i < 1600 && stuck < 420 && !over(); i++) { Cand n = c; mutate(n, q, r); eval(n, q, S, r); T = 4.f * (1 - i / 1600.f) + .05f; if (n.score >= c.score || r.f() < expf((n.score - c.score) / T)) c = n; if (c.score > best.score + .01f) { best = c; stuck = 0; } else stuck++; if (i == 220 && best.score < 0) break; }
                if (best.score < 0) continue;
                for (int pass = 0; pass < 2; pass++) for (int i = 0; i < best.b.w * best.b.h; i++) { int x = best.b.x(i), y = best.b.y(i); if (!x || !y || x == best.b.w - 1 || y == best.b.h - 1 || best.b.t[i] == T_FLOOR) continue; Cand n = best; n.b.t[i] = T_FLOOR; eval(n, q, S, r); if (n.score >= best.score) best = n; }   // take out what isn't needed
                std::lock_guard<std::mutex> g(mx); tries++; bool dup = false; for (Cand& k : top) if (k.p == best.p && k.gl == best.gl) dup = true; if (!dup) { top.push_back(best); std::sort(top.begin(), top.end(), [](const Cand& a, const Cand& b2) { return a.score > b2.score; }); if (top.size() > 6) top.pop_back(); }
            } });
        for (auto& x : th) x.join(); fprintf(out, "==== %s (%d climbs)\n", q.name, tries); for (Cand& c : top) fprintf(out, "%s\n", report(c, q.need).c_str()); fflush(out);
    }
    fclose(out); return 0;
}
