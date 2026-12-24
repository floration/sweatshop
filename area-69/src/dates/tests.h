// area69_dates.exe --test: solves every puzzle, checks that the texts fit, plays one through with the mouse and takes pictures.
// With a file obj\tune holding puzzle numbers it instead looks for better card numbers for those: exactly one winning order.
#pragma once
static FILE* TF; static int fails = 0;
static void bad(const std::string& s) { fails++; fprintf(TF, "BAD %s\n", s.c_str()); }
#include "ruletest.h"
static std::string spell(unsigned long long x) { std::string o; for (; x; x >>= 6) { int t = x & 63; o += t == 63 ? "/ " : std::string(CARD[t].name) + " "; } return o; }
static std::string tell(const Puzzle& p) { std::string o; auto l = [&](const char* n, const std::vector<Put>& v) { o += n; for (auto& c : v) o += std::string(" ") + CARD[c.card].name + " " + std::to_string(c.str) + (n[0] == 't' ? c.row == 0 ? "(d)" : c.row == 1 ? "(s)" : c.row == 2 ? "(ys)" : "(yd)" : "") + ","; o += "  "; }; l("table", p.table); l("hand", p.hand); l("pile", p.pile); for (auto& g : p.goals) if (g.k) o += "goal " + std::to_string(g.k); return o; }
static void trace(const Puzzle& p, bool steps) {
  Rules r; r.begin(p); std::vector<Step> L; r.log = &L; while (!r.s.over) { Solver v; v.limit = 4000000; Move m; if (!v.next(r, m)) { fprintf(TF, "   no way on\n"); return; } size_t a = L.size(); if (m.hand >= 0) fprintf(TF, "   [%s row %d slot %d pick %s]\n", CARD[r.s.hand[m.hand].def].name, m.row, m.pos, m.pick >= 100 ? "row" : m.pick >= 0 ? CARD[r.find(m.pick)->def].name : "-"); r.play(m); if (steps) for (; a < L.size(); a++) fprintf(TF, "      %s\n", L[a].say.c_str()); }
}
struct Rate { size_t orders; int cards, firsts, all; };
static Rate rate(const Puzzle& p, long limit, bool every, unsigned long long* one = 0) {
  Solver v; v.limit = limit; v.everySlot = every; Rules r; r.begin(p); auto o = v.orders(r); if (v.gaveUp) return {9999, 0, 0, 0}; Rate q = {o.size(), 0, 0, 0}; if (o.empty()) return q; for (auto x = o[0]; x; x >>= 6) q.cards += (x & 63) != 63; if (one) *one = o[0];
  std::vector<Move> mv; r.moves(mv, every); for (auto& m : mv) { if (m.hand < 0) continue; Rules n = r; if (!n.play(m)) continue; q.all++; q.firsts += n.s.over > 0 || (n.s.over == 0 && !v.orders(n).empty()); } return q;
}
static void tune(int i, int secs) {
  u32 r = 4711 + i * 97; auto rnd = [&]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }; DWORD t0 = GetTickCount(); long tries = 0, won = 0, giv = 0; int kept = 0, almost = 0; float best = 1e9f; fprintf(TF, "TUNE %d %s\n", i + 1, PUZZLES[i].title);
  while (GetTickCount() - t0 < (DWORD)secs * 1000 && kept < 8) {
    Puzzle p = PUZZLES[i]; auto j = [&](std::vector<Put>& v) { for (auto& c : v) c.str = std::max(1 + (int)(c.str > 1), c.str + (int)(rnd() % 7) - 3); }; if (tries) { j(p.table); j(p.hand); j(p.pile); for (auto& g : p.goals) if (g.k) g.k += (int)(rnd() % 13) - (g.what == G_EXACT ? 6 : 4); } tries++;
    Rate q = rate(p, 120000, false); for (int up = 0; up < 40 && q.orders > 1 && q.orders < 9999; up++) { if (up && q.orders < 4 && almost < 6) { almost++; Solver v; v.limit = 600000; Rules t; t.begin(p); fprintf(TF, " near: %s\n", tell(p).c_str()); for (auto o : v.orders(t)) fprintf(TF, "      ~ %s\n", spell(o).c_str()); } if (p.goals[0].what == G_TOTAL) p.goals[0].k++; else p.table[0].str++; q = rate(p, 600000, true); } giv += q.orders == 9999; won += q.orders > 0 && q.orders < 9999; if (q.orders != 1) continue; float sc = (float)q.firsts / std::max(1, q.all) - q.cards * .35f; if (sc > best + .02f) continue; unsigned long long one = 0; q = rate(p, 2000000, true, &one); if (q.orders != 1) continue; best = std::min(best, sc); kept++; fprintf(TF, " %.2f cards %d first %d/%d  %s\n    %s\n", sc, q.cards, q.firsts, q.all, spell(one).c_str(), tell(p).c_str()); if (kept < 4 || sc < best + .001f) trace(p, true); fflush(TF);
  }
  fprintf(TF, " tries %ld won %ld gave up %ld\n", tries, won, giv); fflush(TF);
}
