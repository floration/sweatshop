// area69_dates.exe --test: solves every puzzle, checks that the texts fit, plays one through with the mouse and takes pictures.
// With a file obj\tune holding seconds and puzzle numbers (from 0) it looks for card numbers for those instead: exactly one winning order.
#pragma once
static FILE* TF; static int fails = 0;
static void bad(const std::string& s) { fails++; fprintf(TF, "BAD %s\n", s.c_str()); }
#include "ruletest.h"
static std::string spell(const Puzzle& p, unsigned long long x) { std::string o; for (; x; x >>= 4) { int t = (int)(x & 15) - 1, h = (int)p.hand.size(); if (t == 14) o += "/ "; else { const Put& c = t < h ? p.hand[t] : p.pile[t - h]; o += std::string(CARD[c.card].name) + " " + std::to_string(c.str) + " "; } } return o; }
static void trace(const Puzzle& p, bool steps) {
  Rules r; r.begin(p); std::vector<Step> L; r.log = &L; while (!r.s.over) { Solver v; v.limit = 4000000; Move m; if (!v.next(r, m)) { fprintf(TF, "   no way on\n"); return; } size_t a = L.size(); if (m.hand >= 0) fprintf(TF, "   [%s row %d slot %d pick %s]\n", CARD[r.s.hand[m.hand].def].name, m.row, m.pos, m.pick >= 100 ? "row" : m.pick >= 60 ? CARD[p.pile[m.pick - 60].card].name : m.pick >= 0 && r.find(m.pick) ? CARD[r.find(m.pick)->def].name : "-"); r.play(m); if (steps) for (; a < L.size(); a++) fprintf(TF, "      %s\n", L[a].say.c_str()); }
}
// with a file obj\guide: every move of every solution with what exactly it is pointed at, for tools/guide.py
static bool guide() {
  FILE* t = fopen("obj\\guide", "r"); if (!t) return false; fclose(t); FILE* f = fopen("obj\\guide.txt", "w"); if (!f) return true;
  for (int i = 0; i < (int)PUZZLES.size(); i++) {
    const Puzzle& p = PUZZLES[i]; Rules r; r.begin(p); fprintf(f, "D|%d|%s\n", i + 1, p.title); std::vector<Step> L; r.log = &L;
    while (!r.s.over) {
      Solver v; v.limit = 4000000; Move m; if (!v.next(r, m)) { fprintf(f, "X\n"); break; } size_t a = L.size();
      if (m.hand < 0) fprintf(f, "R|%d\n", r.s.round);
      else {
        const Unit c = r.s.hand[m.hand]; fprintf(f, "M|%d|%s|%d|%d|%d|%d|", r.s.round, CARD[c.def].name, c.str, m.row, m.pos, m.row >= 0 ? r.s.n[m.row] : 0); int R, J;
        if (m.pick >= 100) fprintf(f, "ROW|%d\n", m.pick - 100); else if (m.pick >= 60 && Rules::puller(c.def)) fprintf(f, "PILE|%s\n", CARD[p.pile[m.pick - 60].card].name); else if (Unit* u = m.pick >= 0 ? r.find(m.pick, &R, &J) : 0) fprintf(f, "CARD|%s|%d|%d|%d|%d\n", CARD[u->def].name, u->str, R, J, r.s.n[R]); else fprintf(f, "-\n");
      }
      r.play(m); for (; a < L.size(); a++) fprintf(f, "E|%s\n", L[a].say.c_str());
    }
  }
  fclose(f); return true;
}
struct Rate { size_t orders; int cards, firsts, all; };
static Rate rate(const Puzzle& p, long limit, bool every, unsigned long long* one = 0) {
  Solver v; v.limit = limit; v.everySlot = every; Rules r; r.begin(p); auto o = v.orders(r); if (v.gaveUp) return {9999, 0, 0, 0}; Rate q = {o.size(), 0, 0, 0}; if (o.empty()) return q; for (auto x = o[0]; x; x >>= 4) q.cards += (x & 15) != 15; if (one) *one = o[0];
  std::vector<Move> mv; r.moves(mv, every); for (auto& m : mv) { if (m.hand < 0) continue; Rules n = r; if (!n.play(m)) continue; q.all++; q.firsts += n.s.over > 0 || (n.s.over == 0 && !v.orders(n).empty()); } return q;
}
static bool slow(int def) { return CARD[def].clock.rounds || Rules::has(def, END) || Rules::has(def, START); }      // it delays something or does something every round
static double hardness(const Puzzle& p, long limit = 4000000) { Solver v; v.limit = limit; v.everySlot = true; Rules r; r.begin(p); double o = v.odds(r); return v.gaveUp ? 9 : o > 0 ? -log10(o) : 99; }      // 2 = one in a hundred who play blindly win, 4 = one in ten thousand, 9 = too many ways to play it to say
// looks for the numbers of a date: a 0 is any number, others change a little, and a row of -1 is any of their two rows. The numbers
// of their cards then go up until only one order is left. What it finds is written as card:number:row, the card being its place in cards.h
#include <mutex>
#include <thread>
static std::mutex TM;
static void tune(int i, int secs) {
  u32 r = 4711 + i * 9176 + GetTickCount(); auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (int)(r % (u32)n); }; const DWORD t0 = GetTickCount(); const Puzzle& Z = PUZZLES[i]; const int tier = i % 3; const float want = tier == 0 ? 6.f : tier == 1 ? 3.2f : 1.7f;
  long tries = 0, giv = 0, one = 0, nodes = 0; struct Hit { float sc; std::string s; }; std::vector<Hit> best; bool puller = false; for (auto* v : {&Z.hand, &Z.pile}) for (auto& c : *v) puller |= Rules::puller(c.card); const int all = puller ? Z.rounds * Z.plays + (tier ? 0 : 1) : (int)(Z.hand.size() + Z.pile.size());      // with cards that pull there are more than anybody can play
 
  while (GetTickCount() - t0 < (DWORD)secs * 1000) {
    Puzzle p = Z; auto num = [&](std::vector<Put>& v, int top) { for (auto& c : v) if (!numbered(CARD[c.card])) c.str = 1; else c.str = c.str ? std::max(1, c.str + rnd(5) - 2) : 1 + rnd(top); };
    num(p.table, 6); num(p.hand, 5); num(p.pile, 5); for (auto& t : p.table) if (t.row < 0) t.row = rnd(3) ? SMALL_T : DEEP_T; for (size_t k = p.table.size(); k > 1; k--) std::swap(p.table[k - 1], p.table[rnd((int)k)]); for (auto& g : p.goals) if (g.what == G_TOTAL) g.k = 6; tries++;
    std::vector<int> foe; for (int k = 0; k < (int)p.table.size(); k++) if (p.table[k].row < 2) foe.push_back(k); bool ok = false, slots = tier != 0, have = false; Puzzle save = p; int back = 0;
    auto count = [&](bool every) { Solver v; v.limit = tier ? 60000 : 150000; v.most = 2; v.everySlot = every; Rules b; b.begin(p); size_t n = v.orders(b).size(); nodes += v.nodes; if (v.gaveUp) { giv++; return -1; } return (int)n; };
    for (int up = 0; up < 70 && GetTickCount() - t0 < (DWORD)secs * 1000; up++) {      // too easy: make it harder. Too hard: back to where it was too easy, and harder in some other way
      int n = count(slots); if (n == 1 && !slots) { slots = true; n = count(true); } if (n == 1) { ok = true; break; }
      if (n <= 0) { if (!have || ++back > 14) break; p = save; } else { save = p; have = true; }
      int by = back ? 1 : 1 + rnd(3); if (p.goals[0].what == G_TOTAL) p.goals[0].k += by; else { std::vector<Put>& h = p.pile.size() && rnd(2) ? p.pile : p.hand; Put& c = h[rnd((int)h.size())]; if (!rnd(4) && numbered(CARD[c.card]) && c.str > 1) c.str--; else p.table[foe[rnd((int)foe.size())]].str += by; }
    }
    if (!ok) continue; one++; unsigned long long o = 0; Rate q = rate(p, 600000, true, &o); if (q.orders != 1 || q.cards < all - (tier ? 0 : 2)) continue;
    float D = 5.5f; { Solver h; h.limit = 400000; Rules b; b.begin(p); double od = h.odds(b); if (!h.gaveUp) D = (float)-log10(std::max(od, 1e-9)); } std::vector<Step> L; std::vector<char> act(100); Rules g; g.begin(p); g.log = &L; int dl[100]; for (auto& t : dl) t = -1; for (int k = 0; k < (int)p.table.size(); k++) dl[k + 1] = p.table[k].card; for (int k = 0; k < (int)p.hand.size(); k++) dl[k + 40] = p.hand[k].card; for (int k = 0; k < (int)p.pile.size(); k++) dl[k + 60] = p.pile[k].card;
    while (!g.s.over) { Solver v; v.limit = 600000; Move m; if (!v.next(g, m)) break; g.play(m); } if (!tier && g.s.round < Z.rounds - 1) continue; int acts = 0, late = 0, got = 0; for (auto& s : L) got += s.say.find(" pulls ") != std::string::npos; if (puller && !got) continue; for (auto& s : L) if (s.src >= 0 && s.src < 100 && (s.snd == 1 || s.snd == 3 || s.snd == 4) && !act[s.src]) { act[s.src] = 1; acts++; late += dl[s.src] >= 0 && slow(dl[s.src]); }
    float sc = acts * .35f + q.cards * .5f + late * .6f - fabsf(D - want) * 1.2f - (float)q.firsts / std::max(1, q.all); for (auto& t : p.table) sc -= t.str > 15 ? .4f : 0; if (best.size() >= 4 && sc <= best.back().sc) continue;
    std::string s; char t[96]; sprintf(t, "HIT %d D %.2f cards %d acts %d late %d first %d/%d |", i, D, q.cards, acts, late, q.firsts, q.all); s = t; for (auto* v : {&p.table, &p.hand, &p.pile}) { for (auto& c : *v) { sprintf(t, " %d:%d:%d", c.card, c.str, c.row); s += t; } s += " |"; } sprintf(t, " %d | ", p.goals[0].k); s += t + spell(p, o); best.push_back({sc, s}); std::sort(best.begin(), best.end(), [](const Hit& a, const Hit& b) { return a.sc > b.sc; }); if (best.size() > 4) best.pop_back();
  }
  std::lock_guard<std::mutex> l(TM); fprintf(TF, "TUNE %d %s, %s: tries %ld one %ld gave up %ld nodes %ld\n", i, Z.who, Z.title, tries, one, giv, nodes); for (auto& b : best) fprintf(TF, "%s\n", b.s.c_str()); fflush(TF);
}
static void tuneAll(const std::vector<int>& which, int secs) { std::atomic<int> k{0}; std::vector<std::thread> T; for (int t = 0; t < 8; t++) T.emplace_back([&] { int i; while ((i = k++) < (int)which.size()) tune(which[i], secs); }); for (auto& t : T) t.join(); }

