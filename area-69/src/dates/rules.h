// The rules of a date, and nothing else: no drawing, no sound, no luck. A State can be copied, played on and thrown away,
// which is what undo, the previews and the solver live on. Rows are numbered from the top of the sheet to the bottom.
#pragma once
enum { DEEP_T, SMALL_T, SMALL_Y, DEEP_Y };                 // theirs, theirs, yours, yours
enum Kind { TALK, ARG, JOKE };
enum Topic { NONE, SWEET, HEATED, PERSONAL, DULL };        // what a talking point is about. Arguments and jokes have none
// WITNESS = another card, anywhere, died. HURT, RAISED = another card was damaged, boosted. PLAYED = you played another card.
// ECHO_ = a card next to it was boosted. ZERO = its countdown ran out
enum When { NEVER, DEPLOY, DEATH, START, END, WITNESS, HURT, RAISED, PLAYED, ECHO_, ZERO };
// REPLAY = run the picked card's death effect without it dying. SLIDE = to an end of its row: k -1 left, 1 right, 0 the far one.
// WIND = change its countdown. PULL = take a card out of the draw pile, whichever comes up first of its kind, and boost it by k
// MATH = k in small talk and `deep` in deep talk, plus is a boost, minus is damage. Whose row counts: the card's own, or with `its` that of whoever gets it
enum Do { HIT, LIFT, KILL, MOVE, REPLAY, SLIDE, WIND, PULL, MATH };
enum Who { SELF, PICK, PICKNEXT, PICKROW, ROWMATES, NEXTTO, FACING, TOPFOE, HAND, EVERYONE, PASSEDBY, NEXTTALK, NEXTARG, NEXTJOKE, BOTTOM, ANYPILE };      // PASSEDBY = whoever the last SLIDE went past. The last five are cards in the draw pile, ANYPILE = the player says which
// GONE = the card's own number + every card that has died. PASSED = how many the last SLIDE went past. NEXTSUM = the numbers next to it
enum Num { FLAT, POWER, INROW, INFACING, GONE, PICKED, TALLY, PASSED, POWERPASSED, NEXTSUM };
enum Side { FOE, OWN, ANY };
struct Ability { When when = NEVER; Do act = HIT; Who who = SELF; Num num = FLAT; int k = 0; Topic twice = NONE, half = NONE, flip = NONE; int deep = 0; bool its = false; };      // flip = boosts these instead
static const int TWOFOLD = 1000;
struct Clock { int rounds = 0, tally = 0; When on = NEVER; int by = 0; };      // on, by: what changes the tally, and how
struct Def { const char* name; Kind kind; Topic topic; const char* text; Ability a[2]; Side side = FOE; bool wall = false; Clock clock; int guard = 0; };      // guard = taken off every hit on its neighbors
#include "cards.h"

static const int CAP = 9, HMAX = 7;                         // cards in a row, cards in the hand
struct Unit { u8 def = 0; signed char str = 0; u8 uid = 0; u8 t = 0; signed char tal = 0; };      // t = rounds left on its clock, 0 = none
struct Goal { int what; int card; int k; };                // see goalMet
enum { G_CLEAR, G_KEEP, G_TOTAL, G_EXACT };
struct Put { int card, str, row; };
struct Puzzle { const char* who; const char* title; const char* brief; int rounds, plays, draw; std::vector<Put> table, hand, pile; std::vector<Goal> goals; };
struct State { Unit row[4][CAP]; u8 n[4] = {}; Unit hand[HMAX]; u8 nh = 0; unsigned short out = 0; u8 round = 1, plays = 0, gone = 0; signed char over = 0; };      // out = which cards have left the draw pile, a bit each
struct Move { int hand = -1, row = -1, pos = 0, pick = -1; };      // hand -1 = end the round. pick: a uid (60 and up: in the draw pile), or 100 + a row
struct Hurt { int uid, by; };
struct Step { State s; std::string say; int src = -1; std::vector<Hurt> hurt; int snd = 0; };

struct Rules {
  const Puzzle* P = 0; State s; std::vector<Step>* log = 0;
  u8 same[32] = {};      // which cards of the hand and the pile are the same card, by uid - 40: only the order of different ones counts
  int token(int uid) const { return uid >= 40 && uid < 72 ? same[uid - 40] : 14; }
  struct Late { Unit u; int row, pos; When w; }; std::vector<Late> Q; size_t q0 = 0;
  static int facing(int r) { return 3 - r; }
  static bool mine(int r) { return r >= 2; }
  static Unit make(const Put& c, int id) { Unit u; u.def = (u8)c.card; u.str = (signed char)c.str; u.uid = (u8)id; u.t = (u8)CARD[c.card].clock.rounds; u.tal = (signed char)CARD[c.card].clock.tally; return u; }
  void note(const std::string& t, int src, const std::vector<Hurt>& h = {}, int snd = 0) { if (log) log->push_back({s, t, src, h, snd}); }
  Unit* find(int uid, int* r = 0, int* p = 0) { for (int i = 0; i < 4; i++) for (int j = 0; j < s.n[i]; j++) if (s.row[i][j].uid == uid) { if (r) *r = i; if (p) *p = j; return &s.row[i][j]; } return 0; }
  static const Ability* need(int def) { for (auto& a : CARD[def].a) if (a.when == DEPLOY && (a.who == PICK || a.who == PICKNEXT || a.who == PICKROW || a.who == ANYPILE)) return &a; return 0; }
  // the draw pile: the place in it of the k-th card that is still there, or -1, and which one a PULL would take
  int inPile(int k) const { for (int i = 0; i < (int)P->pile.size(); i++) if (!(s.out >> i & 1) && !k--) return i; return -1; }
  int left() const { int c = 0; for (int i = 0; i < (int)P->pile.size(); i++) c += !(s.out >> i & 1); return c; }
  int pulls(Who w) const { int f = -1; for (int i = 0; i < (int)P->pile.size(); i++) { if (s.out >> i & 1) continue; Kind k = CARD[P->pile[i].card].kind; if (w == BOTTOM) f = i; else if ((w == NEXTTALK && k == TALK) || (w == NEXTARG && k == ARG) || (w == NEXTJOKE && k == JOKE)) return i; } return f; }
  static bool puller(int def) { return CARD[def].a[0].act == PULL && CARD[def].a[0].when; }
  bool walled(int r, int uid) { for (int j = 0; j < s.n[r]; j++) if (CARD[s.row[r][j].def].wall && s.row[r][j].uid != uid) return !CARD[find(uid)->def].wall; return false; }
  void picks(int def, std::vector<int>& o) {               // everything this card may be pointed at
    o.clear(); const Ability* a = need(def); if (!a) return; if (a->who == ANYPILE) { if (s.nh <= HMAX) for (int k = 0, n = left(); k < n; k++) o.push_back(60 + inPile(k)); return; } Side w = CARD[def].side;
    for (int r = 0; r < 4; r++) { if ((w == FOE && mine(r)) || (w == OWN && !mine(r)) || !s.n[r]) continue; if (a->who == PICKROW) { o.push_back(100 + r); continue; }
      for (int j = 0; j < s.n[r]; j++) { if (!mine(r) && walled(r, s.row[r][j].uid)) continue; if (a->act == MOVE && s.n[r ^ 1] >= CAP) continue; if (a->act == WIND && !s.row[r][j].t) continue; o.push_back(s.row[r][j].uid); } }
  }
  void take(int r, int p) { for (int j = p; j + 1 < s.n[r]; j++) s.row[r][j] = s.row[r][j + 1]; s.row[r][--s.n[r]] = Unit(); }
  void put(int r, int p, Unit u) { for (int j = s.n[r]; j > p; j--) s.row[r][j] = s.row[r][j - 1]; s.row[r][p] = u; s.n[r]++; }
  // cards at 0 or less leave together. Their own death effects queue up in reading order, then those who watched.
  void sweep() {
    std::vector<Late> d; for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r];) if (s.row[r][j].str <= 0) { d.push_back({s.row[r][j], r, j, DEATH}); take(r, j); } else j++;
    if (d.empty()) return; s.gone += (u8)d.size(); std::string t; for (size_t i = 0; i < d.size(); i++) { Q.push_back(d[i]); int c = 0; bool first = true; for (size_t j = 0; j < d.size(); j++) if (d[j].u.def == d[i].u.def) { c++; first &= j >= i; } if (first) t += (t.empty() ? "" : ", ") + std::string(CARD[d[i].u.def].name) + (c > 1 ? " x" + std::to_string(c) : ""); } note(t + (d.size() > 1 ? " die." : " dies."), -1, {}, 2); std::vector<int> ids; for (auto& x : d) ids.push_back(x.u.uid); stir(WITNESS, ids);
    for (size_t k = 0; k < d.size(); k++) for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (has(s.row[r][j].def, WITNESS)) Q.push_back({s.row[r][j], r, j, WITNESS});
  }
  static bool has(int def, When w) { return CARD[def].a[0].when == w || CARD[def].a[1].when == w; }
  // something happened to these cards: every tally that listens for it changes
  void stir(When w, const std::vector<int>& who) {
    for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) { Unit& x = s.row[r][j]; const Clock& c = CARD[x.def].clock; if (c.on != w || !x.t || x.str <= 0) continue; int was = x.tal; for (int id : who) if (id != x.uid) x.tal = (signed char)std::max(0, std::min(99, c.by == TWOFOLD ? x.tal * 2 : x.tal + c.by)); if (x.tal != was) note(std::string(CARD[x.def].name) + ": the tally goes to " + std::to_string(x.tal) + ".", x.uid, {}, 8); }
  }
  // cards were boosted: tallies hear of it, and whoever is in sync with a neighbor goes along, but nobody echoes an echo
  void lifted(const std::vector<Hurt>& up) {
    std::vector<int> ids; for (auto& h : up) ids.push_back(h.uid); if (ids.empty()) return; stir(RAISED, ids); std::vector<Hurt> e;
    for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (has(s.row[r][j].def, ECHO_) && s.row[r][j].str > 0) { int v = 0; for (int k : {j - 1, j + 1}) if (k >= 0 && k < s.n[r]) for (auto& h : up) if (h.uid == s.row[r][k].uid) v += h.by; if (v) e.push_back({s.row[r][j].uid, v}); }
    for (auto& h : e) { Unit* x = find(h.uid); x->str = (signed char)std::min(99, x->str + h.by); note(std::string(CARD[x->def].name) + " goes along: +" + std::to_string(h.by) + ".", x->uid, {h}, 3); stir(RAISED, {h.uid}); }
  }
  int guard(int uid) { int r, p, g = 0; if (find(uid, &r, &p)) for (int k : {p - 1, p + 1}) if (k >= 0 && k < s.n[r]) g += CARD[s.row[r][k].def].guard; return g; }
  static bool deep(int r) { return r == DEEP_T || r == DEEP_Y; }
  int sum(const Ability& a, int uid, int r) { int R = r; if (a.its) find(uid, &R); int d = deep(R) ? a.deep : a.k; return d < 0 ? std::min(0, d + guard(uid)) : d; }
  static int worth(const Ability& a, const Unit& t, int v) { Topic q = CARD[t.def].topic; return q == NONE ? v : q == a.twice ? v * 2 : q == a.half ? v / 2 : v; }
  // a countdown is over: once, and then it is a card like any other
  void ring(int uid) { int r, p; Unit* x = find(uid, &r, &p); if (!x || x->t) return; Unit u = *x; note(std::string(CARD[u.def].name) + ": time is up.", uid, {}, 9); fire(u, r, p, ZERO, -1); if ((x = find(uid))) x->tal = 0; }
  void tick() {      // all clocks go down together, then whoever is at 0 goes off in reading order, if it is still there
    std::vector<int> z; int any = 0; for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (s.row[r][j].t) { any++; if (!--s.row[r][j].t) z.push_back(s.row[r][j].uid); } if (any) note(any > 1 ? "The countdowns go on." : "The countdown goes on.", -1, {}, 8); for (int id : z) { ring(id); settle(); }
  }
  void settle() { while (q0 < Q.size()) { Late l = Q[q0++]; if (l.w == ZERO) { ring(l.u.uid); continue; } if (l.w == WITNESS) { Unit* u = find(l.u.uid, &l.row, &l.pos); if (!u) continue; l.u = *u; } fire(l.u, l.row, l.pos, l.w, -1); } Q.clear(); q0 = 0; }
  // u is a copy: a card can act while dying, and arguments and jokes are never on the table (r = -1)
  void fire(Unit u, int r, int p, When w, int pick) {
    std::vector<int> passed; for (auto& a : CARD[u.def].a) {
      if (a.when != w) continue; int pr = -1, pp = 0; Unit* pk = pick >= 0 && pick < 100 ? find(pick, &pr, &pp) : 0;
      if (Unit* me = find(u.uid, &r, &p)) u = *me; int here = r >= 0 && find(u.uid) ? 1 : 0;
      int v = a.num == FLAT ? a.k : a.num == POWER ? u.str : a.num == INROW ? (r >= 0 ? s.n[r] : 0) : a.num == INFACING ? (r >= 0 ? s.n[facing(r)] : 0) : a.num == GONE ? u.str + s.gone : a.num == TALLY ? u.tal : a.num == PASSED ? (int)passed.size() : a.num == POWERPASSED ? u.str + (int)passed.size() : a.num == NEXTSUM ? 0 : pk ? pk->str : 0; if (a.num == NEXTSUM && r >= 0) for (int k : {p - 1, here ? p + 1 : p}) if (k >= 0 && k < s.n[r]) v += s.row[r][k].str;
      if (a.act == PULL) {
        int i = a.who == ANYPILE ? pick - 60 : pulls(a.who); std::string nm = CARD[u.def].name; if (i < 0 || i >= (int)P->pile.size() || (s.out >> i & 1)) { note(nm + ": nothing like that is left in the draw pile.", u.uid, {}, 7); continue; } if (s.nh >= HMAX) { note(nm + ": your hand is full.", u.uid, {}, 7); continue; }
        s.out |= 1 << i; Unit x = make(P->pile[i], 60 + i); x.str = (signed char)std::min(99, x.str + a.k); s.hand[s.nh++] = x; std::vector<Hurt> h; if (a.k) h.push_back({x.uid, a.k}); note(nm + " pulls " + CARD[x.def].name + " out of the draw pile" + (a.k ? " and boosts it by " + std::to_string(a.k) : "") + ".", u.uid, h, 4); continue;
      }
      std::vector<Unit*> T; auto add = [&](int R, int J) { if (R >= 0 && J >= 0 && J < s.n[R]) T.push_back(&s.row[R][J]); };
      if (a.who == SELF) { if (Unit* me = find(u.uid)) T.push_back(me); } else if (a.who == PICK) { if (pk) T.push_back(pk); } else if (a.who == PICKNEXT) { if (pk) { add(pr, pp - 1); add(pr, pp); add(pr, pp + 1); } }
      else if (a.who == PICKROW) { if (pick >= 100) for (int j = 0; j < s.n[pick - 100]; j++) add(pick - 100, j); } else if (a.who == ROWMATES) { if (r >= 0) for (int j = 0; j < s.n[r]; j++) if (s.row[r][j].uid != u.uid) add(r, j); }
      else if (a.who == PASSEDBY) { for (int id : passed) if (Unit* x = find(id)) T.push_back(x); } else if (a.who == NEXTTO) { add(r, p - 1); add(r, here ? p + 1 : p); } else if (a.who == FACING) { if (r >= 0) for (int j = 0; j < s.n[facing(r)]; j++) add(facing(r), j); }
      else if (a.who == TOPFOE) { bool m = r < 0 || mine(r); Unit* b = 0; for (int R = m ? 0 : 2; R < (m ? 2 : 4); R++) for (int j = 0; j < s.n[R]; j++) if (!b || s.row[R][j].str > b->str) b = &s.row[R][j]; if (b) T.push_back(b); }
      else if (a.who == EVERYONE) { for (int R = 0; R < 4; R++) for (int j = 0; j < s.n[R]; j++) add(R, j); }
      else if (a.who == HAND) { if (!s.nh) continue; for (int j = 0; j < s.nh; j++) s.hand[j].str += (signed char)v; std::vector<Hurt> h; for (int j = 0; j < s.nh; j++) h.push_back({s.hand[j].uid, v}); note(std::string(CARD[u.def].name) + ": your hand gets +" + std::to_string(v) + ".", u.uid, h, 3); continue; }
      if (T.empty()) continue; std::string nm = CARD[u.def].name, tn = T.size() == 1 ? std::string(CARD[T[0]->def].name) : std::to_string(T.size()) + " cards"; if (T.size() == 1 && T[0]->uid == u.uid) tn = "itself";
      if (a.act == MOVE) { Unit x = *pk; if (s.n[pr ^ 1] >= CAP) continue; take(pr, pp); put(pr ^ 1, s.n[pr ^ 1], x); note(nm + ": " + tn + " goes to " + ((pr ^ 1) == DEEP_T || (pr ^ 1) == DEEP_Y ? "deep talk." : "small talk."), u.uid, {}, 4); continue; }
      if (a.act == SLIDE) { int R = 0, J = 0; Unit x = *T[0]; find(x.uid, &R, &J); int e = s.n[R] - 1, to = a.k < 0 ? 0 : a.k > 0 ? e : J > e - J ? 0 : e; for (int j = std::min(J, to); j <= std::max(J, to); j++) if (j != J) passed.push_back(s.row[R][j].uid); if (x.uid == u.uid && passed.empty()) continue; take(R, J); put(R, to, x); note(nm + (x.uid == u.uid ? " walks" : ": " + tn + " goes") + " past " + std::to_string(passed.size()) + (passed.size() == 1 ? " card." : " cards."), u.uid, {}, 4); continue; }
      if (a.act == WIND) { Unit* x = T[0]; x->t = (u8)std::max(0, std::min(9, x->t + a.k)); note(nm + ": " + tn + (x->t ? " has " + std::to_string(x->t) + (x->t == 1 ? " round left." : " rounds left.") : " goes off now."), u.uid, {}, 4); if (!x->t) Q.push_back({*x, 0, 0, ZERO}); continue; }
      if (a.act == REPLAY) { Unit x = *pk; note(nm + ": " + tn + " acts as if it died.", u.uid, {}, 4); fire(x, pr, pp, DEATH, -1); continue; }
      if (a.act == KILL) v = 99; if (a.act == MATH) v = a.its ? 1 : abs(deep(r) ? a.deep : a.k); if (v <= 0) continue; std::vector<Hurt> h, up; std::vector<int> hurt;
      for (auto t : T) { int d = worth(a, *t, v); if (a.act == MATH) d = sum(a, t->uid, r); else if (a.act == KILL) d = -t->str; else if (a.act == HIT && !(a.flip && CARD[t->def].topic == a.flip)) d = -std::max(0, d - guard(t->uid)); h.push_back({t->uid, d}); if (d > 0) up.push_back(h.back()); if (d < 0 && a.act != KILL) hurt.push_back(t->uid); }
      bool same = true; for (size_t i = 0; i < T.size(); i++) { T[i]->str = (signed char)std::max(-99, std::min(99, T[i]->str + h[i].by)); same &= h[i].by == h[0].by; } bool rose = a.act == LIFT || (same && h[0].by > 0);
      note(!same && a.act == MATH ? nm + " changes " + tn + "." : nm + (rose ? " boosts " : a.act == KILL ? " ends " : " hits ") + tn + (a.act == KILL || !same ? "." : (rose ? " by " : " for ") + std::to_string(abs(h[0].by)) + "."), u.uid, h, rose ? 3 : 1); if (!hurt.empty()) stir(HURT, hurt); lifted(up); if (a.act != LIFT) sweep();
    }
  }
  int total() const { int t = 0; for (int r = 2; r < 4; r++) for (int j = 0; j < s.n[r]; j++) t += s.row[r][j].str; return t; }
  int strOf(int card) const { for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (s.row[r][j].def == card) return s.row[r][j].str; return 0; }
  int kept(int card) const { int c = 0; for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) c += s.row[r][j].def == card && s.row[r][j].uid < 40; return c; }      // those that were there from the start
  static int had(const Puzzle& p, int card) { int c = 0; for (auto& t : p.table) c += t.card == card; return c; }
  bool cleared() const { for (int r = 0; r < 2; r++) for (int j = 0; j < s.n[r]; j++) { bool spare = false; for (auto& g : P->goals) spare |= g.what == G_KEEP && g.card == s.row[r][j].def; if (!spare) return false; } return true; }
  bool goalMet(const Goal& g) const { return g.what == G_CLEAR ? cleared() : g.what == G_KEEP ? kept(g.card) == had(*P, g.card) : g.what == G_TOTAL ? total() >= g.k : strOf(g.card) == g.k; }
  void lostYet() { for (auto& g : P->goals) if (g.what == G_KEEP && s.over == 0 && kept(g.card) < had(*P, g.card)) s.over = -1; else if (g.what == G_EXACT && s.over == 0 && !strOf(g.card)) { bool onTable = false; for (auto& t : P->table) onTable |= t.card == g.card; if (onTable) s.over = -1; } }
  void all(When w) { std::vector<int> ids; for (int r = 0; r < 4; r++) for (int j = 0; j < s.n[r]; j++) if (has(s.row[r][j].def, w)) ids.push_back(s.row[r][j].uid); for (int id : ids) { int r, p; if (Unit* u = find(id, &r, &p)) { fire(*u, r, p, w, -1); settle(); } } }
  void draw() { for (int k = 0; k < P->draw && s.nh < HMAX; k++) { int i = inPile(0); if (i < 0) return; Unit u = make(P->pile[i], 60 + i); s.hand[s.nh++] = u; s.out |= 1 << i; note(std::string("You draw ") + CARD[u.def].name + ".", u.uid, {}, 5); } }
  void begin(const Puzzle& p) {
    P = &p; s = State(); u8 id = 1; for (auto& t : p.table) s.row[t.row][s.n[t.row]++] = make(t, id++); id = 40; for (auto& t : p.hand) s.hand[s.nh++] = make(t, id++); s.plays = (u8)p.plays;
    bool warm = false; for (auto* v : {&p.table, &p.hand, &p.pile}) for (auto& c : *v) for (auto& a : CARD[c.card].a) warm |= a.when && a.who == HAND;      // then a card that waits in the pile is not the same as one that waits in the hand
    int nh = (int)p.hand.size(), all = nh + (int)p.pile.size(); auto at = [&](int i) -> const Put& { return i < nh ? p.hand[i] : p.pile[i - nh]; }; auto slot = [&](int i) { return i < nh ? i : i - nh + 20; };
    for (int i = 0; i < all && i < 13; i++) { int k = i; for (int j = 0; j < i; j++) if (at(j).card == at(i).card && at(j).str == at(i).str && (!warm || i < nh)) { k = j; break; } same[slot(i)] = (u8)(k + 1); }
  }
  bool play(const Move& m) {
    if (s.over) return false;
    if (m.hand < 0) {
      all(END); tick(); lostYet(); bool ok = s.over == 0; for (auto& g : P->goals) ok = ok && goalMet(g); if (ok) s.over = 1; else if (s.round >= P->rounds) s.over = -1;
      if (s.over) return true; s.round++; s.plays = (u8)P->plays; note("Round " + std::to_string(s.round) + ".", -1, {}, 6); all(START); lostYet(); if (!s.over) draw(); return true;
    }
    if (!s.plays || m.hand >= s.nh) return false; Unit u = s.hand[m.hand]; const Def& d = CARD[u.def]; if (d.kind == TALK && (m.row < 2 || m.row > 3 || s.n[m.row] >= CAP || m.pos < 0 || m.pos > s.n[m.row])) return false;
    std::vector<int> o; picks(u.def, o); if (m.pick >= 0 ? std::find(o.begin(), o.end(), m.pick) == o.end() : (!o.empty() || (d.kind != TALK && need(u.def)))) return false;
    for (int j = m.hand; j + 1 < s.nh; j++) s.hand[j] = s.hand[j + 1]; s.hand[--s.nh] = Unit(); s.plays--;
    if (d.kind == TALK) put(m.row, m.pos, u); note(std::string("You play ") + d.name + ".", u.uid, {}, 7); stir(PLAYED, {(int)u.uid}); fire(u, d.kind == TALK ? m.row : -1, m.pos, DEPLOY, m.pick); settle(); lostYet(); return true;
  }
  void moves(std::vector<Move>& o, bool everySlot) {
    o.clear(); std::vector<int> pk; if (s.plays) for (int h = 0; h < s.nh; h++) {
      bool twin = false; for (int k = 0; k < h; k++) twin |= s.hand[k].def == s.hand[h].def && s.hand[k].str == s.hand[h].str && token(s.hand[k].uid) == token(s.hand[h].uid); if (twin) continue; picks(s.hand[h].def, pk); bool talk = CARD[s.hand[h].def].kind == TALK; if (pk.empty()) { if (!talk && need(s.hand[h].def)) continue; pk.push_back(-1); }
      if (!talk) { for (int p : pk) o.push_back({h, -1, 0, p}); continue; } for (int r = 2; r < 4; r++) if (s.n[r] < CAP) for (int j = everySlot ? 0 : s.n[r]; j <= s.n[r]; j++) for (int p : pk) o.push_back({h, r, j, p});
    }
    o.push_back(Move());
  }
  unsigned long long key() const { unsigned long long h = 1469598103934665603ull; auto f = [&](int v) { h = (h ^ (unsigned)(v & 0xFFFF)) * 1099511628211ull; h ^= h >> 29; }; for (int r = 0; r < 4; r++) { f(300 + s.n[r]); for (int j = 0; j < s.n[r]; j++) { f(s.row[r][j].def); f(s.row[r][j].str); f(s.row[r][j].t << 8 | s.row[r][j].tal); } } unsigned long long hh = 0; for (int j = 0; j < s.nh; j++) { unsigned long long x = (s.hand[j].def * 256ull + (u8)s.hand[j].str + 1 + token(s.hand[j].uid) * 65536ull) * 0x9E3779B97F4A7C15ull; hh += x ^ x >> 31; } f((int)hh); f((int)(hh >> 16)); f(s.out); f(s.round); f(s.plays); f(s.gone); return h; }
};

// ---------------------------------------------------------------- the solver: every game that can be played from here
struct Solver {
  std::unordered_map<unsigned long long, std::vector<unsigned long long>> seen; long nodes = 0, limit = 0; bool gaveUp = false, everySlot = true; size_t most = 200;      // most = stop counting here; 2 is enough to know if there is one
  // all orders of cards (4 bits each, see token(), 15 = end the round) that win from here, up to `most` of them
  const std::vector<unsigned long long>& orders(const Rules& r) {
    unsigned long long k = r.key(); auto f = seen.find(k); if (f != seen.end()) return f->second; std::vector<unsigned long long> out; if (++nodes > limit) { gaveUp = true; static std::vector<unsigned long long> none; return none; }
    if (r.s.over == 0) { std::vector<Move> mv; Rules t = r; t.log = 0; t.moves(mv, everySlot); for (auto& m : mv) { Rules n = r; n.log = 0; if (!n.play(m)) continue; unsigned long long tok = m.hand < 0 ? 15 : r.token(r.s.hand[m.hand].uid); if (n.s.over > 0) out.push_back(tok | 0); else if (n.s.over == 0) for (auto x : orders(n)) if (out.size() < 4000) out.push_back(tok | x << 4); if (gaveUp) break; if (out.size() > (most < 9 ? 1 : 400)) { std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end()); if (out.size() >= most) break; } } std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end()); }
    return seen[k] = out;
  }
  std::unordered_map<unsigned long long, char> dead;
  bool next(const Rules& r, Move& best) {      // one winning move, if there is any
    if (r.s.over || dead.count(r.key())) return false; if (++nodes > limit) { gaveUp = true; return false; } std::vector<Move> mv; Rules t = r; t.log = 0; t.moves(mv, true); for (auto& m : mv) { Rules n = r; n.log = 0; if (!n.play(m)) continue; Move z; if (n.s.over > 0 || (n.s.over == 0 && next(n, z))) { best = m; return true; } if (gaveUp) return false; } dead[r.key()] = 1; return false;
  }
  // how likely somebody wins who plays anything anywhere. That is how hard a date is
  std::unordered_map<unsigned long long, double> luck;
  double odds(const Rules& r) {
    if (r.s.over) return r.s.over > 0; unsigned long long k = r.key(); auto f = luck.find(k); if (f != luck.end()) return f->second; if (++nodes > limit) { gaveUp = true; return 0; }
    std::vector<Move> mv; Rules t = r; t.log = 0; t.moves(mv, everySlot); double sum = 0; int n = 0; for (auto& m : mv) { Rules x = r; x.log = 0; if (!x.play(m)) continue; n++; sum += odds(x); if (gaveUp) return 0; } return luck[k] = n ? sum / n : 0;
  }
};
