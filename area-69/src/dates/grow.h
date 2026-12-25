// Makes dates harder without losing what they are about: takes a date from puzzles.h, gives it one more round, a card or two more and
// sometimes one that is never needed, and looks for numbers until exactly one order of cards wins. A file obj\grow starts it: seconds
// for each date (200 or more: it may also swap a talking point for something else, and give a hard date a seventh round), then lines of "date-from-0 lowest highest" (hardness, see tests.h). A date whose numbers are all 0 keeps its cards. What it finds goes to obj\grow.txt, tools/grow.py
// writes the best of it to puzzles.h.
#pragma once
// two people who do think a little. greedy: always plays what does the most right now. sense: mostly does, but not always
struct Thinker {
  static float worth(const Rules& r) { float foe = 0; for (int i = 0; i < 2; i++) for (int j = 0; j < r.s.n[i]; j++) foe += r.s.row[i][j].str + 1; return r.P->goals[0].what == G_TOTAL ? (float)r.total() : r.total() * .3f - foe; }
  std::unordered_map<unsigned long long, double> a, b; long nodes = 0, limit = 400000;
  static void look(const Rules& r, std::vector<std::pair<float, Rules>>& o) { std::vector<Move> mv; Rules t = r; t.log = 0; t.moves(mv, true); const float w = worth(r); for (auto& m : mv) { Rules x = r; x.log = 0; if (x.play(m)) o.push_back({m.hand < 0 ? -.5f : worth(x) - w, x}); } }
  bool greedy(const Rules& r) {
    if (r.s.over) return r.s.over > 0; auto k = r.key(); auto f = a.find(k); if (f != a.end()) return f->second > 0; if (++nodes > limit) return false; std::vector<std::pair<float, Rules>> o; look(r, o); float top = -999; for (auto& x : o) top = std::max(top, x.first);
    bool w = false; for (auto& x : o) if (!w && x.first > top - .05f) w = greedy(x.second); a[k] = w; return w;
  }
  double sense(const Rules& r) {
    if (r.s.over) return r.s.over > 0; auto k = r.key(); auto f = b.find(k); if (f != b.end()) return f->second; if (++nodes > limit) return 0; std::vector<std::pair<float, Rules>> o; look(r, o); double s = 0, n = 0; for (auto& x : o) { double w = exp(std::max(-6.f, std::min(12.f, x.first)) * .4); n += w; s += w * sense(x.second); } return b[k] = n ? s / n : 0;
  }
};
struct Want { int i; float lo, hi; };
static void growOne(Want W, int secs) {
  static const int MINE[] = {C_FOLLOW, C_COMPLIMENT, C_HOTTAKE, C_NAMEDROP, C_OVERSHARE, C_HONEST, C_GOSSIP, C_ACTUALLY, C_AGREE, C_CLOSING, C_DAD, C_PUNCHLINE, C_CHANGE, C_CALLBACK, C_EXCUSE, C_SWEEPING, C_SLOWBURN, C_CUT, C_SCORE, C_WHITELIE, C_CHEMISTRY, C_TRIANGLE, C_PEEVE, C_THERAPY, C_CHEESY, C_CRUSH, C_GRUDGE, C_INSIDE, C_ICE, C_EYES, C_MIXED, C_BIGQ, C_HUMBLE, C_CENTS, C_LOWBLOW, C_LIGHT, C_REAL, C_BACKHAND};
  static const int FOES[] = {C_WEATHER, C_WEATHER, C_BAGGAGE, C_EX, C_PHONE, C_PHONE, C_SILENCE, C_WALLS, C_LOADED, C_NEEDY, C_WINGMAN, C_HUMBLE, C_EYES, C_MIXED, C_CRUSH, C_COLDFEET, C_ELEPHANT};
  static std::atomic<int> no{0}; const int i = W.i, tier = i % 3; const Puzzle& Z = PUZZLES[i]; const bool fresh = !Z.table[0].str; u32 r = 991 + i * 7919 + GetTickCount() + 104729 * ++no; auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (int)(r % (u32)n); }; const DWORD t0 = GetTickCount(); auto late = [&] { return GetTickCount() - t0 > (DWORD)secs * 1000; };
  struct Hit { float sc; std::string s, shape; }; std::vector<Hit> best; long tries = 0, one = 0, easy = 0, off = 0; bool puller = false; for (auto* v : {&Z.hand, &Z.pile}) for (auto& c : *v) puller |= Rules::puller(c.card);
  auto has = [](const std::vector<Put>& v, int c) { for (auto& x : v) if (x.card == c) return true; return false; }; Puzzle S = Z; std::string shape; bool spare = false;
  while (!late()) {
    if (tries++ % 5 == 0) {      // another shape
      S = Z; shape.clear(); spare = false; int gone = 0;
      if (secs >= 200 && !fresh) { std::vector<std::pair<int, int>> k; for (int v = 0; v < 2; v++) { auto& L = v ? S.pile : S.hand; for (int j = 0; j < (int)L.size(); j++) if (CARD[L[j].card].kind == TALK && !Rules::puller(L[j].card)) k.push_back({v, j}); } if (tier && k.size() > 1 && rnd(5)) { auto x = k[rnd((int)k.size())]; auto& L = x.first ? S.pile : S.hand; shape += "-" + std::to_string(L[x.second].card) + " "; L.erase(L.begin() + x.second); gone = 1; } }
      if (!fresh && (tier || secs >= 200)) {
        S.rounds = tier == 2 ? 4 : tier ? 5 : 7; int more = std::max(1, S.rounds - Z.rounds) + (tier && rnd(5) < 2 ? 1 : 0) + gone; spare = more > S.rounds - Z.rounds + gone; if (!S.draw && rnd(tier == 1 ? 5 : 2)) S.draw = 1; const bool lean = tier < 2 && (gone || !tier || rnd(6));      // lean: only arguments and jokes come in, they have fewer ways to be played
        for (int k = 0; k < more; k++) { int c; do c = MINE[rnd(sizeof MINE / sizeof *MINE)]; while (has(S.hand, c) || has(S.pile, c) || (lean && CARD[c].kind == TALK)); shape += std::to_string(c) + " "; Put p = {c, 0, 0}; if (S.draw && (int)S.pile.size() < S.rounds - 1 && (lean || rnd(3) || S.hand.size() > 3)) S.pile.insert(S.pile.begin() + rnd((int)S.pile.size() + 1), p); else S.hand.push_back(p); }
        int foes = 0; for (auto& t : S.table) foes += t.row < 2; int add = foes < 3 ? 1 + rnd(2) : foes < 5 ? rnd(2) : 0; for (int k = 0; k < add; k++) { int c; do c = FOES[rnd(sizeof FOES / sizeof *FOES)]; while (c != C_WEATHER && has(S.table, c)); shape += "f" + std::to_string(c) + " "; S.table.push_back({c, 0, -1}); }
      }
    }
    Puzzle p = S; auto num = [&](std::vector<Put>& v, int top) { for (auto& c : v) if (!numbered(CARD[c.card])) c.str = 1; else c.str = c.str ? std::max(1, c.str + rnd(5) - 2) : 1 + rnd(top); };
    num(p.table, 6); num(p.hand, 5); num(p.pile, 5); for (auto& t : p.table) if (t.row < 0) t.row = rnd(3) ? SMALL_T : DEEP_T; for (size_t k = p.table.size(); k > 1; k--) std::swap(p.table[k - 1], p.table[rnd((int)k)]); if (p.goals[0].what == G_TOTAL) p.goals[0].k = 8;
    std::vector<int> foe; for (int k = 0; k < (int)p.table.size(); k++) if (p.table[k].row < 2) foe.push_back(k); bool ok = false, slots = tier != 0, have = false; Puzzle save = p; int back = 0;
    auto count = [&](bool every) { Solver v; v.limit = tier == 2 ? 40000 : 90000; v.most = 2; v.everySlot = every; Rules b; b.begin(p); size_t n = v.orders(b).size(); return v.gaveUp ? -1 : (int)n; };
    for (int up = 0; up < 60 && !late(); up++) {      // as in tune
      int n = count(slots); if (n == 1 && !slots) { slots = true; n = count(true); } if (n == 1) { ok = true; break; } if (n <= 0) { if (!have || ++back > 12) break; p = save; } else { save = p; have = true; }
      int by = back ? 1 : 1 + rnd(3); if (p.goals[0].what == G_TOTAL) p.goals[0].k += by; else { std::vector<Put>& h = p.pile.size() && rnd(2) ? p.pile : p.hand; Put& c = h[rnd((int)h.size())]; if (!rnd(4) && numbered(CARD[c.card]) && c.str > 1) c.str--; else p.table[foe[rnd((int)foe.size())]].str += by; }
    }
    if (!ok) continue; one++; std::stable_sort(p.table.begin(), p.table.end(), [](const Put& a, const Put& b) { return a.row < b.row; }); Rules b; b.begin(p); Thinker th; if (th.greedy(b)) { easy++; continue; }
    unsigned long long o = 0; Rate q = rate(p, 400000, true, &o); if (q.orders != 1 || q.cards < p.rounds * p.plays - (tier ? 0 : 1)) continue; Solver h; h.limit = 500000; double od = h.odds(b); if (h.gaveUp || od <= 0) continue; const float D = (float)-log10(od); if (D < W.lo || D > W.hi) { off++; continue; }
    std::vector<Step> L; std::vector<char> act(100); Rules g; g.begin(p); g.log = &L; while (!g.s.over) { Solver v; v.limit = 600000; Move m; if (!v.next(g, m)) break; g.play(m); } if (g.s.over <= 0) continue; int acts = 0, got = 0; for (auto& s : L) { got += s.say.find(" pulls ") != std::string::npos; if (s.src >= 0 && s.src < 100 && (s.snd == 1 || s.snd == 3 || s.snd == 4) && !act[s.src]) { act[s.src] = 1; acts++; } } if (puller && !got) continue;
    double sn = th.sense(b); const float N = sn > 0 ? (float)-log10(sn) : 6; float sc = N * .9f + acts * .25f - fabsf(D - (W.lo + W.hi) / 2) * .8f - (float)q.firsts / std::max(1, q.all) + spare * .3f; int talk = 0; for (auto* v : {&p.hand, &p.pile}) for (auto& c : *v) talk += CARD[c.card].kind == TALK; sc += std::min(talk, 3) * .15f; for (auto& t : p.table) sc -= t.str > 13 ? .4f : 0;
    std::string s; char t[128]; sprintf(t, "HIT|%d|%.2f|%.2f|%d %d %d|", i, D, N, p.rounds, p.plays, p.draw); s = t; for (auto* v : {&p.table, &p.hand, &p.pile}) { for (auto& c : *v) { sprintf(t, "%d:%d:%d ", c.card, c.str, c.row); s += t; } s += "|"; } sprintf(t, "%d|%.2f|", p.goals[0].what == G_TOTAL ? p.goals[0].k : 0, sc); s += t + spell(p, o);
    bool twin = false; for (auto& x : best) if (x.shape == shape) { twin = true; if (sc > x.sc) { x.sc = sc; x.s = s; } } if (!twin) best.push_back({sc, s, shape}); std::sort(best.begin(), best.end(), [](const Hit& a, const Hit& b) { return a.sc > b.sc; }); if (best.size() > 5) best.pop_back();
  }
  std::lock_guard<std::mutex> l(TM); fprintf(TF, "GROW %d %s, %s: tries %ld one %ld greedy %ld off %ld hits %d\n", i, Z.who, Z.title, tries, one, easy, off, (int)best.size()); for (auto& b : best) fprintf(TF, "%s\n", b.s.c_str()); fflush(TF);
}
static bool growing() {
  FILE* f = fopen("obj\\grow", "r"); if (!f) return false; int secs = 60; std::vector<Want> w; Want x; if (fscanf(f, "%d", &secs) == 1) while (fscanf(f, "%d %f %f", &x.i, &x.lo, &x.hi) == 3) w.push_back(x); fclose(f); TF = fopen("obj\\grow.txt", "w"); if (!TF) return true;
  int won[3] = {}; double sum[3] = {}; for (int i = 0; i < (int)PUZZLES.size(); i++) if (i % 3) { Rules r; r.begin(PUZZLES[i]); Thinker t; t.limit = 150000; bool g = t.greedy(r); double s = t.sense(r); won[i % 3] += g; sum[i % 3] += s > 0 ? -log10(s) : 6; } fprintf(TF, "NOW taking the biggest hit every round wins %d medium and %d easy dates, sense %.2f and %.2f\n", won[1], won[2], sum[1] / NBE, sum[2] / NBE); fflush(TF);
  std::atomic<int> k{0}; std::vector<std::thread> T; for (int t = 0; t < 10; t++) T.emplace_back([&] { int i; while ((i = k++) < (int)w.size()) growOne(w[i], secs); }); for (auto& t : T) t.join(); fprintf(TF, "GROW DONE\n"); fclose(TF); return true;
}
