// The rules engine: one Run is one universe. Fully deterministic from (seed, found endings, list of actions),
// so a saved run is just that list replayed, and previews are "copy the run and play the card on the copy".
#pragma once
#include "cards.h"

static const int GATE_LIFE = 5, GATE_MIND = 6;
static const int LOW_END = 1, HIGH_END = 9;  // Heat and Order kill at or past these
static const int STRIFE_END = 9;
static const int ACT_LOOK = 9;

struct Effect { std::string who; int d[NSTAT]; bool combo; std::string text; };
struct Push { std::string who; int stat, d; };

struct Run {
  uint32_t seed = 1, found = 0;
  Rng rng;
  int st[NSTAT] = {5, 5, 0, 0, 0, 0};
  int age = 0, qi = 0;
  std::vector<int> qs, hand, picked, rules, acts;
  uint32_t flags = 0, comboDone = 0;
  int looks = 3;
  bool looked = false, ageDone = false;
  int ending = -1;
  int cutKind = 0;  // for Cut Short: 0 hot, 1 cold, 2 too loose, 3 too rigid
  std::string world, folk;
  std::vector<Push> pushes;
};

static std::string makeName(Rng& r, bool folk) {
  static const char* a[] = {"Oo", "Ma", "Te", "Vi", "Ka", "Lu", "No", "Sha", "Pe", "Ru", "Hal", "Ze", "Bo", "Ili", "Tho", "Wen", "Dro", "Yu"};
  static const char* b[] = {"lu", "ri", "mba", "ren", "sso", "ta", "vel", "no", "ki", "dda", "mi", "rra", "phe", "lo", "nu", "zi"};
  static const char* c[] = {"", "", "", "n", "s", "th", "ra", "mo", "l"};
  std::string s;
  s += a[r.i(18)]; s += b[r.i(16)];
  if (!folk) s += c[r.i(9)];
  return s;
}

static std::string expand(const Run& r, const char* t) {
  std::string o;
  for (const char* p = t; *p; p++) {
    if (*p == '$' && p[1]) {
      p++;
      if (*p == 'W') o += r.world;
      else if (*p == 'S') o += r.folk;
      else if (*p == 'B') o += (r.flags & F_ARMS) ? "many-armed" : (r.flags & F_WINGS) ? "winged" : (r.flags & F_SHELL) ? "shelled" : "rooted";
    } else o += *p;
  }
  return o;
}

static void bump(Run& r, int stat, int d, const std::string& who) {
  if (!d) return;
  int n = std::max(0, std::min(10, r.st[stat] + d));
  if (n != r.st[stat]) r.pushes.push_back({who, stat, n - r.st[stat]});
  r.st[stat] = n;
}

// What a destiny card in the last age needs before it's offered.
static bool finalOpen(const Run& r, const Card& c) {
  const int* s = r.st;
  if (!strcmp(c.name, "Build a Better Mind")) return s[CRAFT] >= 6;
  if (!strcmp(c.name, "Open a Door")) return s[CRAFT] >= 9 && s[MIND] >= 9;
  if (!strcmp(c.name, "Look for You")) return s[MIND] >= 8;
  if (!strcmp(c.name, "Become One")) return s[ORDER] >= 7;
  if (!strcmp(c.name, "Go Inside")) return s[CRAFT] >= 5;
  if (!strcmp(c.name, "Sail Out")) return s[CRAFT] >= 7;
  if (!strcmp(c.name, "Settle It")) return s[STRIFE] >= 4;
  return true;
}
static int resolveFinal(const Run& r, const Card& c) {
  const int* s = r.st;
  if (!strcmp(c.name, "Build a Better Mind")) return s[STRIFE] >= 6 ? E_TIDY : (s[CRAFT] >= 9 && s[MIND] >= 7) ? E_EXIT : E_AHEAD;
  if (!strcmp(c.name, "Open a Door")) return E_NEW;
  if (!strcmp(c.name, "Look for You")) return E_KNOCK;
  if (!strcmp(c.name, "Become One")) return E_ONE;
  if (!strcmp(c.name, "Go Inside")) return E_ROOM;
  if (!strcmp(c.name, "Sail Out")) return s[STRIFE] >= 5 ? E_ASH : E_TABLE;
  if (!strcmp(c.name, "Settle It")) return E_ASH;
  if (!strcmp(c.name, "Tend the Garden")) return s[LIFE] >= 6 && s[STRIFE] <= 5 ? E_KEEP : E_RECEIPT;
  return E_RECEIPT;
}

static void shuffle(Rng& g, std::vector<int>& v) { for (int i = (int)v.size() - 1; i > 0; i--) std::swap(v[i], v[g.i(i + 1)]); }

static void deal(Run& r) {
  r.hand.clear(); r.looked = false;
  int q = r.qs[r.qi];
  std::vector<int> pool;
  for (int i = 0; i < NCARD; i++) if (CARDS[i].q == q && (q != Q_FINAL || finalOpen(r, CARDS[i]))) pool.push_back(i);
  shuffle(r.rng, pool);
  size_t n = 3;
  if (q == Q_FINAL) {  // endings you haven't seen come first
    std::stable_sort(pool.begin(), pool.end(), [&](int a, int b) {
      return ((r.found >> resolveFinal(r, CARDS[a])) & 1) < ((r.found >> resolveFinal(r, CARDS[b])) & 1);
    });
    n = 5;
  }
  if (pool.size() > n) pool.resize(n);
  r.hand = pool;
}

static void openAge(Run& r) {
  r.qs.clear(); r.qi = 0; r.ageDone = false;
  std::vector<int> opt;
  int need = r.age == NAGE - 1 ? 1 : 3;
  for (int i = 0; i < NQ; i++) if (QUESTIONS[i].age == r.age) { if (QUESTIONS[i].always) r.qs.push_back(i); else opt.push_back(i); }
  shuffle(r.rng, opt);
  for (int o : opt) if ((int)r.qs.size() < need) r.qs.push_back(o);
  std::sort(r.qs.begin(), r.qs.end());
  deal(r);
}

static void startRun(Run& r, uint32_t seed, uint32_t found) {
  r = Run();
  r.seed = seed; r.found = found; r.rng.seed(seed);
  r.world = makeName(r.rng, false);
  r.folk = makeName(r.rng, true);
  openAge(r);
}

static bool canLook(const Run& r) { return r.looks > 0 && !r.looked && !r.ageDone && r.ending < 0 && r.qs[r.qi] != Q_FINAL; }
static void look(Run& r) {  // lay out every card for this question
  if (!canLook(r)) return;
  r.looks--; r.looked = true; r.acts.push_back(ACT_LOOK);
  for (int i = 0; i < NCARD; i++)
    if (CARDS[i].q == r.qs[r.qi] && std::find(r.hand.begin(), r.hand.end(), i) == r.hand.end()) r.hand.push_back(i);
}

static bool hasCard(const Run& r, const char* n) { for (int c : r.picked) if (!strcmp(CARDS[c].name, n)) return true; return false; }

// Plays a card from the hand. fx gets every rule and pair that reacted.
static void play(Run& r, int slot, std::string& story, std::vector<Effect>& fx) {
  int ci = r.hand[slot];
  const Card& c = CARDS[ci];
  r.acts.push_back(slot);
  r.picked.push_back(ci);
  r.flags |= c.flag;
  story = expand(r, c.story);
  if (c.q == Q_FINAL) { r.ending = resolveFinal(r, c); r.ageDone = true; return; }
  for (int s = 0; s < NSTAT; s++) bump(r, s, c.d[s], c.name);
  for (int ri : r.rules) {
    const Card& k = CARDS[ri];
    if (k.rk == RK_TAG && k.rt == c.tag) {
      Effect e; e.who = k.name; e.combo = false; memcpy(e.d, k.r, sizeof e.d); fx.push_back(e);
      for (int s = 0; s < NSTAT; s++) bump(r, s, k.r[s], k.name);
    } else if (k.rk == RK_ECHO && r.qi == 0) {
      Effect e; e.who = k.name; e.combo = false; memcpy(e.d, c.d, sizeof e.d); fx.push_back(e);
      for (int s = 0; s < NSTAT; s++) bump(r, s, c.d[s], k.name);
    }
  }
  if (c.rk != RK_NONE) r.rules.push_back(ci);
  for (int i = 0; i < NCOMBO; i++) {
    const Combo& k = COMBOS[i];
    if ((r.comboDone >> i) & 1) continue;
    if (!hasCard(r, k.a) || !hasCard(r, k.b)) continue;
    r.comboDone |= 1u << i;
    Effect e; e.who = std::string(k.a) + " + " + k.b; e.combo = true; memcpy(e.d, k.d, sizeof e.d); e.text = expand(r, k.text); fx.push_back(e);
    for (int s = 0; s < NSTAT; s++) bump(r, s, k.d[s], e.who);
  }
  if (++r.qi >= (int)r.qs.size()) r.ageDone = true; else deal(r);
}

static std::string ageText(const Run& r) {
  const int* s = r.st;
  std::string t;
  switch (r.age) {
    case 0:
      t = s[HEAT] >= 7 ? "Your rules hold. Everything goes off at once, much hotter than you meant, and keeps going." :
          s[HEAT] <= 3 ? "Your rules hold. There's a flash, but a modest one, and it's already fading." :
          "Your rules hold. There's a flash, and then there's somewhere for the flash to have been.";
      t += s[ORDER] >= 7 ? " Matter falls into rows without being asked." : s[ORDER] <= 3 ? " Matter goes everywhere, apologizing to no one." : " Matter spreads out and starts to clump.";
      t += "\nIn the thickest clumps, something is getting ready to light.";
      break;
    case 1:
      t = (r.flags & F_TWIN) ? "The stars are lit, two by two." : (r.flags & F_DWARF) ? "The stars are lit, small and red and steady." : "The stars are lit.";
      t += (r.flags & F_HOLE) ? " One of them has already become a hole, and the rest give it room." : " A few have already burned out and left their ashes to the next ones.";
      t += s[LIFE] >= 4 ? "\nThe ashes are full of useful things. Around a few of the stars they're gathering into balls." : "\nAround a few of the stars the ashes gather into balls of bare rock. They'll need some help.";
      break;
    case 2:
      t = "On " + r.world + ", in " + ((r.flags & F_OCEAN) ? "a warm shallow at the edge of the sea" : (r.flags & F_DESERT) ? "the one damp crack in a desert" : (r.flags & F_CLOSE) ? "a puddle just short of boiling" : "a pool with a striped sky in it") +
          ", a chain of molecules makes a copy of itself. It makes a small mistake, and the mistake works better.";
      t += s[LIFE] >= 8 ? "\nA million years later you can't find a rock without something living on it." : "\nIt isn't much. But it wasn't there before, and it seems to want to stay.";
      break;
    case 3:
      t = std::string("One of the ") + ((r.flags & F_ARMS) ? "many-armed" : (r.flags & F_WINGS) ? "winged" : (r.flags & F_SHELL) ? "shelled" : "rooted") + " ones looks at its reflection and, for the first time on " + r.world + ", knows who it is.";
      t += "\nThey call themselves the " + r.folk + ". It means \"us.\"";
      t += s[STRIFE] >= 5 ? " They already have a word for everybody else, too." : s[LIFE] >= 8 ? " In their language it's the same word as \"forest.\"" : "";
      break;
    case 4:
      t = s[STRIFE] >= 6 ? "The " + r.folk + " have cities now, and most of the cities have been burned down at least once." :
          s[MIND] >= 9 ? "The " + r.folk + " have cities now, and in the middle of every city there's a library with its lamps lit." :
          "The " + r.folk + " have cities now, with drains, gossip and festivals.";
      t += s[CRAFT] >= 7 ? "\nSomeone has built a little engine that turns a wheel. Nobody knows what it's for yet." : "\nSomeone has noticed that steam pushes. Nobody has done anything about it yet.";
      break;
    case 5:
      t = s[STRIFE] >= 6 ? "From above, the night side of " + r.world + " glitters. Some of the glitter is cities. Some of it is fires." :
          "From above, the night side of " + r.world + " glitters like somewhere people live.";
      t += s[LIFE] <= 3 ? " There isn't much green left on the day side." : "";
      t += "\nThis is as much as you can do. They're about to choose something for themselves, and all you can do is nudge them toward it.";
      break;
  }
  return t;
}

// The end of an age: rules that tick, then the checks, then either an ending or the next age.
static void turnAge(Run& r, std::string& text, std::vector<Effect>& fx) {
  if (r.ending >= 0) return;
  for (int ri : r.rules) {
    const Card& k = CARDS[ri];
    if (k.rk != RK_AGE && k.rk != RK_STEADY) continue;
    Effect e; e.who = k.name; e.combo = false; memset(e.d, 0, sizeof e.d);
    if (k.rk == RK_AGE) memcpy(e.d, k.r, sizeof e.d);
    else for (int s : {HEAT, ORDER}) e.d[s] = r.st[s] < 5 ? 1 : r.st[s] > 5 ? -1 : 0;
    bool any = false;
    for (int s = 0; s < NSTAT; s++) if (e.d[s]) { any = true; bump(r, s, e.d[s], k.name); }
    if (any) fx.push_back(e);
  }
  const int* s = r.st;
  int e = -1;
  bool hot = s[HEAT] >= HIGH_END, cold = s[HEAT] <= LOW_END, rigid = s[ORDER] >= HIGH_END, loose = s[ORDER] <= LOW_END;
  if (r.age <= 1) {
    if (hot) e = (r.flags & F_HEAVY) ? E_CRUNCH : E_FLASH;
    else if (cold) e = E_COLD;
    else if (rigid) e = E_CRYSTAL;
    else if (loose) e = E_NOISE;
  } else if (r.age == 2) {
    if (s[LIFE] < GATE_LIFE) e = E_EMPTY;
  }
  if (e < 0 && r.age >= 2) {
    if (r.age >= 4 && s[STRIFE] >= STRIFE_END) e = E_ASH;
    else if (r.age == 5 && (hot || s[LIFE] <= 1)) e = E_RECEIPT;
    else if (r.age >= 4 && rigid) e = E_ONE;
    else if (hot || cold || rigid || loose) { e = E_CUT; r.cutKind = hot ? 0 : cold ? 1 : loose ? 2 : 3; }
    else if (r.age == 3 && s[MIND] < GATE_MIND) e = s[LIFE] >= 10 && s[ORDER] >= 5 ? E_WAKES : E_GREEN;  // alive all over, and it hangs together
  }
  if (e >= 0) { r.ending = e; text = ""; return; }
  text = ageText(r);
  r.age++;
  openAge(r);
}

static std::string endingText(const Run& r) {
  if (r.ending != E_CUT) return expand(r, ENDINGS[r.ending].text);
  bool folk = r.age >= 4;
  std::string t;
  switch (r.cutKind) {
    case 0: t = folk ? "The $S have a word for summer, and then they need a bigger one. The seas of $W go up as steam, politely, a little each year, and then not politely at all." :
                       "Life on $W has only just learned to climb out of the water when the water leaves. The seas go up as steam and don't come down."; break;
    case 1: t = folk ? "The winters on $W get longer until there's only one. The $S burn the furniture, then the doors, then the books, saving the good ones for last." :
                       "Life on $W has only just learned to climb out of the water when the water shuts behind it. The ice meets itself at the equator."; break;
    case 2: t = folk ? "One morning on $W two and two make something else. Bridges forget how to be bridges. The $S hold on to each other, and then holding stops working." :
                       "The rules of the place come loose. On $W a wing grows where a heart should be, then a heart where the sky should be, and then nothing knows how to be anything."; break;
    default: t = folk ? "Everything on $W settles into its proper place, and stays there." :
                        "Life on $W gets more and more regular. The same leaf, then the same leaf, then the same leaf, until it's a pattern and not alive at all.";
  }
  t += "\nYou had plans for them. You find one small thing that was theirs and keep it in your pocket.";
  return expand(r, t.c_str());
}

static std::string signedNum(int d) { char b[16]; snprintf(b, 16, "%+d", d); return b; }

// "Heat reached 9. What pushed it most: More Explosions +3, Iron Grip +2."
static std::string endingWhy(const Run& r) {
  int stat = -1, dir = 1;
  const int* s = r.st;
  switch (r.ending) {
    case E_COLD: stat = HEAT; dir = -1; break;
    case E_CRUNCH: case E_FLASH: stat = HEAT; break;
    case E_NOISE: stat = ORDER; dir = -1; break;
    case E_CRYSTAL: case E_ONE: stat = ORDER; break;
    case E_EMPTY: stat = LIFE; dir = -1; break;
    case E_CUT: stat = r.cutKind < 2 ? HEAT : ORDER; dir = (r.cutKind == 0 || r.cutKind == 3) ? 1 : -1; break;
    case E_GREEN: stat = MIND; dir = -1; break;
    case E_WAKES: case E_KEEP: stat = LIFE; break;
    case E_ASH: case E_TIDY: stat = STRIFE; break;
    case E_RECEIPT: if (s[HEAT] >= HIGH_END) stat = HEAT; else { stat = LIFE; dir = -1; if (s[LIFE] >= 6 && s[STRIFE] > 5) { stat = STRIFE; dir = 1; } } break;
    case E_AHEAD: stat = s[CRAFT] < 9 ? CRAFT : MIND; break;
    case E_KNOCK: stat = MIND; break;
    default: stat = CRAFT; break;
  }
  char b[200];
  if (r.ending == E_EMPTY) snprintf(b, 200, "Life got to %d. It needed %d.", s[LIFE], GATE_LIFE);
  else if (r.ending == E_GREEN || r.ending == E_WAKES) snprintf(b, 200, "Mind got to %d. It needed %d.", s[MIND], GATE_MIND);
  else if (r.ending == E_AHEAD) snprintf(b, 200, "To follow it they needed Craft 9 and Mind 7. They had %d and %d.", s[CRAFT], s[MIND]);
  else if (r.ending == E_RECEIPT && s[HEAT] < HIGH_END && s[LIFE] > 1) snprintf(b, 200, "They had Life %d and Strife %d.", s[LIFE], s[STRIFE]);
  else snprintf(b, 200, "%s %s %d.", STAT_NAME[stat], dir > 0 ? "reached" : "fell to", s[stat]);
  std::string out = b;
  std::vector<std::pair<int, std::string>> sum;
  for (auto& p : r.pushes) if (p.stat == stat) {
    bool hit = false;
    for (auto& q : sum) if (q.second == p.who) { q.first += p.d; hit = true; }
    if (!hit) sum.push_back({p.d, p.who});
  }
  std::stable_sort(sum.begin(), sum.end(), [&](const std::pair<int, std::string>& a, const std::pair<int, std::string>& c) { return a.first * dir > c.first * dir; });
  std::string list;
  int n = 0;
  for (auto& q : sum) if (q.first * dir > 0 && n < 3) { list += (n ? ", " : "") + q.second + " " + signedNum(q.first); n++; }
  if (n) out += std::string(" Biggest pushes ") + (dir > 0 ? "up" : "down") + " on " + STAT_NAME[stat] + ": " + list + ".";
  return out;
}

static std::string ruleText(const Card& k) {
  if (k.rk == RK_NONE) return "";
  if (k.rk == RK_ECHO) return "The first card you play each age counts twice.";
  if (k.rk == RK_STEADY) return "Each age: Heat and Order move 1 toward the middle.";
  std::string t = k.rk == RK_AGE ? "Each age: " : std::string("Every ") + TAG_NAME[k.rt] + " card: ";
  bool f = true;
  for (int s = 0; s < NSTAT; s++) if (k.r[s]) { t += (f ? "" : ", ") + signedNum(k.r[s]) + " " + STAT_NAME[s]; f = false; }
  return t + ".";
}
