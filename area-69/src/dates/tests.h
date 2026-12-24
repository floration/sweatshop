// area69_dates.exe --test: solves every puzzle, checks that the texts fit, plays one through with the mouse and takes pictures.
// With a file obj\tune holding seconds and puzzle numbers (from 0) it looks for card numbers for those instead: exactly one winning order.
#pragma once
static FILE* TF; static int fails = 0;
static void bad(const std::string& s) { fails++; fprintf(TF, "BAD %s\n", s.c_str()); }
#include "ruletest.h"
static std::string spell(const Puzzle& p, unsigned long long x) { std::string o; for (; x; x >>= 4) { int t = (int)(x & 15) - 1, h = (int)p.hand.size(); if (t == 14) o += "/ "; else { const Put& c = t < h ? p.hand[t] : p.pile[t - h]; o += std::string(CARD[c.card].name) + " " + std::to_string(c.str) + " "; } } return o; }
static void trace(const Puzzle& p, bool steps) {
  Rules r; r.begin(p); std::vector<Step> L; r.log = &L; while (!r.s.over) { Solver v; v.limit = 4000000; Move m; if (!v.next(r, m)) { fprintf(TF, "   no way on\n"); return; } size_t a = L.size(); if (m.hand >= 0) fprintf(TF, "   [%s row %d slot %d pick %s]\n", CARD[r.s.hand[m.hand].def].name, m.row, m.pos, m.pick >= 100 ? "row" : m.pick >= 0 ? CARD[r.find(m.pick)->def].name : "-"); r.play(m); if (steps) for (; a < L.size(); a++) fprintf(TF, "      %s\n", L[a].say.c_str()); }
}
struct Rate { size_t orders; int cards, firsts, all; };
static Rate rate(const Puzzle& p, long limit, bool every, unsigned long long* one = 0) {
  Solver v; v.limit = limit; v.everySlot = every; Rules r; r.begin(p); auto o = v.orders(r); if (v.gaveUp) return {9999, 0, 0, 0}; Rate q = {o.size(), 0, 0, 0}; if (o.empty()) return q; for (auto x = o[0]; x; x >>= 4) q.cards += (x & 15) != 15; if (one) *one = o[0];
  std::vector<Move> mv; r.moves(mv, every); for (auto& m : mv) { if (m.hand < 0) continue; Rules n = r; if (!n.play(m)) continue; q.all++; q.firsts += n.s.over > 0 || (n.s.over == 0 && !v.orders(n).empty()); } return q;
}
static double hardness(const Puzzle& p) { Solver v; v.limit = 4000000; v.everySlot = true; Rules r; r.begin(p); double o = v.odds(r); return v.gaveUp ? 9 : o > 0 ? -log10(o) : 99; }      // 2 = one in a hundred who play blindly win, 4 = one in ten thousand
// looks for the numbers of a date: a 0 is any number, others change a little, and a row of -1 is any of their two rows. The numbers
// of their cards then go up until only one order is left. What it finds is written as card:number:row, the card being its place in cards.h
#include <mutex>
#include <thread>
static std::mutex TM;
static void tune(int i, int secs) {
  u32 r = 4711 + i * 9176 + GetTickCount(); auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (int)(r % (u32)n); }; const DWORD t0 = GetTickCount(); const Puzzle& Z = PUZZLES[i]; const int tier = i % 3; const float want = tier == 0 ? 6.f : tier == 1 ? 3.2f : 1.7f;
  long tries = 0, giv = 0, one = 0; struct Hit { float sc; std::string s; }; std::vector<Hit> best; const int all = (int)(Z.hand.size() + Z.pile.size());
  while (GetTickCount() - t0 < (DWORD)secs * 1000) {
    Puzzle p = Z; auto num = [&](std::vector<Put>& v, int top) { for (auto& c : v) if (!numbered(CARD[c.card])) c.str = 1; else c.str = c.str ? std::max(1, c.str + rnd(5) - 2) : 1 + rnd(top); };
    num(p.table, 6); num(p.hand, 5); num(p.pile, 5); for (auto& t : p.table) if (t.row < 0) t.row = rnd(3) ? SMALL_T : DEEP_T; for (size_t k = p.table.size(); k > 1; k--) std::swap(p.table[k - 1], p.table[rnd((int)k)]); for (auto& g : p.goals) if (g.what == G_TOTAL) g.k = 6; tries++;
    std::vector<int> foe; for (int k = 0; k < (int)p.table.size(); k++) if (p.table[k].row < 2) foe.push_back(k); bool ok = false;
    for (int up = 0; up < 40 && GetTickCount() - t0 < (DWORD)secs * 1000; up++) {
      Solver v; v.limit = 60000; v.most = 2; v.everySlot = up > 6 || tier; Rules b; b.begin(p); size_t n = v.orders(b).size(); if (v.gaveUp) { giv++; break; } if (!n) break; if (n == 1) { if (!v.everySlot) { up = 6; Solver w; w.limit = 200000; w.most = 2; Rules c; c.begin(p); n = w.orders(c).size(); if (w.gaveUp) { giv++; break; } } if (n == 1) { ok = true; break; } }
      if (p.goals[0].what == G_TOTAL) p.goals[0].k++; else p.table[foe[rnd((int)foe.size())]].str++;
    }
    if (!ok) continue; one++; unsigned long long o = 0; Rate q = rate(p, 400000, true, &o); if (q.orders != 1 || q.cards < all - (tier == 0)) continue;
    Solver h; h.limit = 400000; Rules b; b.begin(p); double od = h.odds(b); float D = h.gaveUp ? 5.5f : (float)-log10(std::max(od, 1e-9)); std::vector<Step> L; std::vector<char> act(100); Rules g; g.begin(p); g.log = &L; while (!g.s.over) { Solver v; v.limit = 400000; Move m; if (!v.next(g, m)) break; g.play(m); } int acts = 0; for (auto& s : L) if (s.src >= 0 && s.snd != 7 && s.snd != 5 && !act[s.src]) { act[s.src] = 1; acts++; }
    float sc = acts * .35f + q.cards * .5f - fabsf(D - want) * (tier ? 1.2f : .8f) - (float)q.firsts / std::max(1, q.all); for (auto& t : p.table) sc -= t.str > 11 ? .3f : 0; if (best.size() >= 4 && sc <= best.back().sc) continue;
    std::string s; char t[96]; sprintf(t, "HIT %d D %.2f cards %d acts %d first %d/%d |", i, D, q.cards, acts, q.firsts, q.all); s = t; for (auto* v : {&p.table, &p.hand, &p.pile}) { for (auto& c : *v) { sprintf(t, " %d:%d:%d", c.card, c.str, c.row); s += t; } s += " |"; } sprintf(t, " %d | ", p.goals[0].k); s += t + spell(p, o); best.push_back({sc, s}); std::sort(best.begin(), best.end(), [](const Hit& a, const Hit& b) { return a.sc > b.sc; }); if (best.size() > 4) best.pop_back();
  }
  std::lock_guard<std::mutex> l(TM); fprintf(TF, "TUNE %d %s, %s: tries %ld one %ld gave up %ld\n", i, Z.who, Z.title, tries, one, giv); for (auto& b : best) fprintf(TF, "%s\n", b.s.c_str()); fflush(TF);
}
static void tuneAll(const std::vector<int>& which, int secs) { std::atomic<int> k{0}; std::vector<std::thread> T; for (int t = 0; t < 8; t++) T.emplace_back([&] { int i; while ((i = k++) < (int)which.size()) tune(which[i], secs); }); for (auto& t : T) t.join(); }

