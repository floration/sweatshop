// The rules of a date, and nothing else: no drawing, no sound, no luck. A State can be copied, played on and thrown away,
// which is what undo, the previews and the solver live on. Rows are numbered from the top of the sheet to the bottom.
#pragma once
enum { DEEP_T, SMALL_T, SMALL_Y, DEEP_Y };                 // theirs, theirs, yours, yours
enum Kind { TALK, ARG, JOKE };
enum When { NEVER, DEPLOY, DEATH, START, END, WITNESS };   // WITNESS = another card, anywhere, died
enum Do { HIT, LIFT, KILL, MOVE, REPLAY };                 // REPLAY = run the picked card's death effect without it dying
enum Who { SELF, PICK, PICKNEXT, PICKROW, ROWMATES, NEXTTO, FACING, TOPFOE, HAND };
enum Num { FLAT, POWER, INROW, INFACING, GONE, PICKED };   // GONE = the card's own number + every card that has died
enum Side { FOE, OWN, ANY };
struct Ability { When when = NEVER; Do act = HIT; Who who = SELF; Num num = FLAT; int k = 0; };
struct Def { const char* name; Kind kind; const char* text; Ability a[2]; Side side = FOE; bool wall = false; };
#include "cards.h"

static const int CAP = 9, HMAX = 7;                         // cards in a row, cards in the hand
struct Unit { u8 def = 0; signed char str = 0; u8 uid = 0; };
struct Goal { int what; int card; int k; };                // see goalMet
enum { G_CLEAR, G_KEEP, G_TOTAL, G_EXACT };
struct Put { int card, str, row; };
struct Puzzle { const char* who; const char* title; const char* brief; int rounds, plays, draw; std::vector<Put> table, hand, pile; std::vector<Goal> goals; };
struct State { Unit row[4][CAP]; u8 n[4] = {}; Unit hand[HMAX]; u8 nh = 0, pile = 0, round = 1, plays = 0, gone = 0; signed char over = 0; };
struct Move { int hand = -1, row = -1, pos = 0, pick = -1; };      // hand -1 = end the round. pick: a uid, or 100 + a row
struct Hurt { int uid, by; };
struct Step { State s; std::string say; int src = -1; std::vector<Hurt> hurt; int snd = 0; };

struct Rules {
  const Puzzle* P = 0; State s; std::vector<Step>* log = 0;
  struct Late { Unit u; int row, pos; When w; }; std::vector<Late> Q; size_t q0 = 0;
  static int facing(int r) { return 3 - r; }
  static bool mine(int r) { return r >= 2; }
  void note(const std::string& t, int src, const std::vector<Hurt>& h = {}, int snd = 0) { if (log) log->push_back({s, t, src, h, snd}); }
  Unit* find(int uid, int* r = 0, int* p = 0) { for (int i = 0; i < 4; i++) for (int j = 0; j < s.n[i]; j++) if (s.row[i][j].uid == uid) { if (r) *r = i; if (p) *p = j; return &s.row[i][j]; } return 0; }
  static const Ability* need(int def) { for (auto& a : CARD[def].a) if (a.when == DEPLOY && (a.who == PICK || a.who == PICKNEXT || a.who == PICKROW)) return &a; return 0; }
  bool walled(int r, int uid) { for (int j = 0; j < s.n[r]; j++) if (CARD[s.row[r][j].def].wall && s.row[r][j].uid != uid) return !CARD[find(uid)->def].wall; return false; }
  void picks(int def, std::vector<int>& o) {               // everything this card may be pointed at
    o.clear(); const Ability* a = need(def); if (!a) return; Side w = CARD[def].side;
    for (int r = 0; r < 4; r++) { if ((w == FOE && mine(r)) || (w == OWN && !mine(r)) || !s.n[r]) continue; if (a->who == PICKROW) { o.push_back(100 + r); continue; }
      for (int j = 0; j < s.n[r]; j++) { if (!mine(r) && walled(r, s.row[r][j].uid)) continue; if (a->act == MOVE && s.n[r ^ 1] >= CAP) continue; o.push_back(s.row[r][j].uid); } }
  }
  void take(int r, int p) { for (int j = p; j + 1 < s.n[r]; j++) s.row[r][j] = s.row[r][j + 1]; s.row[r][--s.n[r]] = Unit(); }
  void put(int r, int p, Unit u) { for (int j = s.n[r]; j > p; j--) s.row[r][j] = s.row[r][j - 1]; s.row[r][p] = u; s.n[r]++; }
  // cards at 0 or less leave together. Their own death effects queue up in reading order, then those who watched.
  void sweep() {
    std::vector<Late> d; for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r];) if (s.row[r][j].str <= 0) { d.push_back({s.row[r][j], r, j, DEATH}); take(r, j); } else j++;
    if (d.empty()) return; s.gone += (u8)d.size(); std::string t; for (auto& x : d) { t += (t.empty() ? "" : ", ") + std::string(CARD[x.u.def].name); Q.push_back(x); } note(t + (d.size() > 1 ? " die." : " dies."), -1, {}, 2);
    for (size_t k = 0; k < d.size(); k++) for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (has(s.row[r][j].def, WITNESS)) Q.push_back({s.row[r][j], r, j, WITNESS});
  }
  static bool has(int def, When w) { return CARD[def].a[0].when == w || CARD[def].a[1].when == w; }
  void settle() { while (q0 < Q.size()) { Late l = Q[q0++]; if (l.w == WITNESS) { Unit* u = find(l.u.uid, &l.row, &l.pos); if (!u) continue; l.u = *u; } fire(l.u, l.row, l.pos, l.w, -1); } Q.clear(); q0 = 0; }
  // u is a copy: a card can act while dying, and arguments and jokes are never on the table (r = -1)
  void fire(Unit u, int r, int p, When w, int pick) {
    for (auto& a : CARD[u.def].a) {
      if (a.when != w) continue; int pr = -1, pp = 0; Unit* pk = pick >= 0 && pick < 100 ? find(pick, &pr, &pp) : 0;
      if (Unit* me = find(u.uid, &r, &p)) u = *me; int here = r >= 0 && find(u.uid) ? 1 : 0;
      int v = a.num == FLAT ? a.k : a.num == POWER ? u.str : a.num == INROW ? (r >= 0 ? s.n[r] : 0) : a.num == INFACING ? (r >= 0 ? s.n[facing(r)] : 0) : a.num == GONE ? u.str + s.gone : pk ? pk->str : 0; (void)here;
      std::vector<Unit*> T; auto add = [&](int R, int J) { if (R >= 0 && J >= 0 && J < s.n[R]) T.push_back(&s.row[R][J]); };
      if (a.who == SELF) { if (Unit* me = find(u.uid)) T.push_back(me); } else if (a.who == PICK) { if (pk) T.push_back(pk); } else if (a.who == PICKNEXT) { if (pk) { add(pr, pp - 1); add(pr, pp); add(pr, pp + 1); } }
      else if (a.who == PICKROW) { if (pick >= 100) for (int j = 0; j < s.n[pick - 100]; j++) add(pick - 100, j); } else if (a.who == ROWMATES) { if (r >= 0) for (int j = 0; j < s.n[r]; j++) if (s.row[r][j].uid != u.uid) add(r, j); }
      else if (a.who == NEXTTO) { add(r, p - 1); add(r, here ? p + 1 : p); } else if (a.who == FACING) { if (r >= 0) for (int j = 0; j < s.n[facing(r)]; j++) add(facing(r), j); }
      else if (a.who == TOPFOE) { bool m = r < 0 || mine(r); Unit* b = 0; for (int R = m ? 0 : 2; R < (m ? 2 : 4); R++) for (int j = 0; j < s.n[R]; j++) if (!b || s.row[R][j].str > b->str) b = &s.row[R][j]; if (b) T.push_back(b); }
      else if (a.who == HAND) { if (!s.nh) continue; for (int j = 0; j < s.nh; j++) s.hand[j].str += (signed char)v; std::vector<Hurt> h; for (int j = 0; j < s.nh; j++) h.push_back({s.hand[j].uid, v}); note(std::string(CARD[u.def].name) + ": your hand gets +" + std::to_string(v) + ".", u.uid, h, 3); continue; }
      if (T.empty()) continue; std::string nm = CARD[u.def].name, tn = T.size() == 1 ? std::string(CARD[T[0]->def].name) : std::to_string(T.size()) + " cards"; if (T.size() == 1 && T[0]->uid == u.uid) tn = "itself";
      if (a.act == MOVE) { Unit x = *pk; if (s.n[pr ^ 1] >= CAP) continue; take(pr, pp); put(pr ^ 1, s.n[pr ^ 1], x); note(nm + ": " + tn + " goes to " + ((pr ^ 1) == DEEP_T || (pr ^ 1) == DEEP_Y ? "deep talk." : "small talk."), u.uid, {}, 4); continue; }
      if (a.act == REPLAY) { Unit x = *pk; note(nm + ": " + tn + " acts as if it died.", u.uid, {}, 4); fire(x, pr, pp, DEATH, -1); continue; }
      if (a.act == KILL) v = 99; if (v <= 0) continue; std::vector<Hurt> h; for (auto t : T) { int d = a.act == LIFT ? v : a.act == KILL ? -t->str : -v; t->str = (signed char)std::max(-99, std::min(99, t->str + d)); h.push_back({t->uid, d}); }
      note(nm + (a.act == LIFT ? " boosts " : a.act == KILL ? " ends " : " hits ") + tn + (a.act == KILL ? "." : (a.act == LIFT ? " by " : " for ") + std::to_string(v) + "."), u.uid, h, a.act == LIFT ? 3 : 1); if (a.act != LIFT) sweep();
    }
  }
  int total() const { int t = 0; for (int r = 2; r < 4; r++) for (int j = 0; j < s.n[r]; j++) t += s.row[r][j].str; return t; }
  int strOf(int card) const { for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (s.row[r][j].def == card) return s.row[r][j].str; return 0; }
  bool cleared() const { for (int r = 0; r < 2; r++) for (int j = 0; j < s.n[r]; j++) { bool spare = false; for (auto& g : P->goals) spare |= g.what == G_KEEP && g.card == s.row[r][j].def; if (!spare) return false; } return true; }
  bool goalMet(const Goal& g) const { return g.what == G_CLEAR ? cleared() : g.what == G_KEEP ? strOf(g.card) > 0 : g.what == G_TOTAL ? total() >= g.k : strOf(g.card) == g.k; }
  void lostYet() { for (auto& g : P->goals) if ((g.what == G_KEEP || g.what == G_EXACT) && s.over == 0 && !strOf(g.card)) { bool onTable = false; for (auto& t : P->table) onTable |= t.card == g.card; if (onTable) s.over = -1; } }
  void all(When w) { std::vector<int> ids; for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (has(s.row[r][j].def, w)) ids.push_back(s.row[r][j].uid); for (int id : ids) { int r, p; if (Unit* u = find(id, &r, &p)) { fire(*u, r, p, w, -1); settle(); } } }
  void draw() { for (int k = 0; k < P->draw && s.pile < P->pile.size() && s.nh < HMAX; k++) { const Put& c = P->pile[s.pile]; Unit u; u.def = (u8)c.card; u.str = (signed char)c.str; u.uid = (u8)(60 + s.pile); s.hand[s.nh++] = u; s.pile++; note(std::string("You draw ") + CARD[u.def].name + ".", u.uid, {}, 5); } }
  void begin(const Puzzle& p) {
    P = &p; s = State(); u8 id = 1; for (auto& t : p.table) { Unit u; u.def = (u8)t.card; u.str = (signed char)t.str; u.uid = id++; s.row[t.row][s.n[t.row]++] = u; } id = 40; for (auto& t : p.hand) { Unit u; u.def = (u8)t.card; u.str = (signed char)t.str; u.uid = id++; s.hand[s.nh++] = u; } s.plays = (u8)p.plays;
  }
  bool play(const Move& m) {
    if (s.over) return false;
    if (m.hand < 0) {
      all(END); lostYet(); bool ok = s.over == 0; for (auto& g : P->goals) ok = ok && goalMet(g); if (ok) s.over = 1; else if (s.round >= P->rounds) s.over = -1;
      if (s.over) return true; s.round++; s.plays = (u8)P->plays; note("Round " + std::to_string(s.round) + ".", -1, {}, 6); all(START); lostYet(); if (!s.over) draw(); return true;
    }
    if (!s.plays || m.hand >= s.nh) return false; Unit u = s.hand[m.hand]; const Def& d = CARD[u.def]; if (d.kind == TALK && (m.row < 2 || m.row > 3 || s.n[m.row] >= CAP || m.pos < 0 || m.pos > s.n[m.row])) return false;
    std::vector<int> o; picks(u.def, o); if (m.pick >= 0 ? std::find(o.begin(), o.end(), m.pick) == o.end() : (!o.empty() || (d.kind != TALK && need(u.def)))) return false;
    for (int j = m.hand; j + 1 < s.nh; j++) s.hand[j] = s.hand[j + 1]; s.hand[--s.nh] = Unit(); s.plays--;
    if (d.kind == TALK) put(m.row, m.pos, u); note(std::string("You play ") + d.name + ".", u.uid, {}, 7); fire(u, d.kind == TALK ? m.row : -1, m.pos, DEPLOY, m.pick); settle(); lostYet(); return true;
  }
  void moves(std::vector<Move>& o, bool everySlot) {
    o.clear(); std::vector<int> pk; if (s.plays) for (int h = 0; h < s.nh; h++) {
      bool twin = false; for (int k = 0; k < h; k++) twin |= s.hand[k].def == s.hand[h].def && s.hand[k].str == s.hand[h].str; if (twin) continue; picks(s.hand[h].def, pk); bool talk = CARD[s.hand[h].def].kind == TALK; if (pk.empty()) { if (!talk && need(s.hand[h].def)) continue; pk.push_back(-1); }
      if (!talk) { for (int p : pk) o.push_back({h, -1, 0, p}); continue; } for (int r = 2; r < 4; r++) if (s.n[r] < CAP) for (int j = everySlot ? 0 : s.n[r]; j <= s.n[r]; j++) for (int p : pk) o.push_back({h, r, j, p});
    }
    o.push_back(Move());
  }
  unsigned long long key() const { unsigned long long h = 1469598103934665603ull; auto f = [&](int v) { h = (h ^ (unsigned)(v & 0xFFFF)) * 1099511628211ull; h ^= h >> 29; }; for (int r = 0; r < 4; r++) { f(300 + s.n[r]); for (int j = 0; j < s.n[r]; j++) { f(s.row[r][j].def); f(s.row[r][j].str); } } unsigned long long hh = 0; for (int j = 0; j < s.nh; j++) { unsigned long long x = (s.hand[j].def * 256ull + (u8)s.hand[j].str + 1) * 0x9E3779B97F4A7C15ull; hh += x ^ x >> 31; } f((int)hh); f((int)(hh >> 16)); f(s.pile); f(s.round); f(s.plays); f(s.gone); return h; }
};

// ---------------------------------------------------------------- the solver: every game that can be played from here
struct Solver {
  std::map<unsigned long long, std::vector<unsigned long long>> seen; long nodes = 0, limit = 0; bool gaveUp = false, everySlot = true;
  // all orders of cards (6 bits each, 63 = end the round) that win from here, at most 200 of them
  const std::vector<unsigned long long>& orders(const Rules& r) {
    unsigned long long k = r.key(); auto f = seen.find(k); if (f != seen.end()) return f->second; std::vector<unsigned long long> out; if (++nodes > limit) { gaveUp = true; static std::vector<unsigned long long> none; return none; }
    if (r.s.over == 0) { std::vector<Move> mv; Rules t = r; t.log = 0; t.moves(mv, everySlot); for (auto& m : mv) { Rules n = r; n.log = 0; if (!n.play(m)) continue; unsigned long long tok = m.hand < 0 ? 63 : r.s.hand[m.hand].def; if (n.s.over > 0) out.push_back(tok | 0); else if (n.s.over == 0) for (auto x : orders(n)) if (out.size() < 4000) out.push_back(tok | x << 6); if (gaveUp) break; if (out.size() > 400) { std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end()); if (out.size() > 200) break; } } std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end()); }
    return seen[k] = out;
  }
  std::map<unsigned long long, char> dead;
  bool next(const Rules& r, Move& best) {      // one winning move, if there is any
    if (r.s.over || dead.count(r.key())) return false; if (++nodes > limit) { gaveUp = true; return false; } std::vector<Move> mv; Rules t = r; t.log = 0; t.moves(mv, true); for (auto& m : mv) { Rules n = r; n.log = 0; if (!n.play(m)) continue; Move z; if (n.s.over > 0 || (n.s.over == 0 && next(n, z))) { best = m; return true; } if (gaveUp) return false; } dead[r.key()] = 1; return false;
  }
};
