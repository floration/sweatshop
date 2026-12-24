// The cards one by one, then all of them with all of them: thousands of random tables on which nothing may go wrong. See check.h
#pragma once
struct Lab {      // table cards get the uids 1, 2, 3... in the order given, the hand 40, 41, 42...
  Puzzle p; Rules r; Lab(std::vector<Put> table, std::vector<Put> hand, int plays = 9) { p.who = p.title = p.brief = ""; p.rounds = 30; p.plays = plays; p.draw = 0; p.table = table; p.hand = hand; p.goals = {{G_TOTAL, 0, 9999}}; r.begin(p); }
  void end(int n = 1) { while (n--) if (!r.play(Move())) bad("lab: the round did not end"); }
  void play(int card, int row = -1, int pos = 0, int pick = -1) { for (int i = 0; i < r.s.nh; i++) if (r.s.hand[i].def == card) { Move m; m.hand = i; m.row = row; m.pos = pos; m.pick = pick; if (!r.play(m)) bad(std::string("lab: could not play ") + CARD[card].name); return; } bad("lab: no such card"); }
  std::string row(int k) { std::string o; for (int j = 0; j < r.s.n[k]; j++) o += (j ? " " : "") + std::to_string(r.s.row[k][j].str); return o; }
  void is(const char* what, int k, const char* want) { if (row(k) != want) bad(std::string(what) + ": row is [" + row(k) + "] and should be [" + want + "]"); }
  void tally(const char* what, int uid, int want) { Unit* u = r.find(uid); if (!u || u->tal != want) bad(std::string(what) + ": tally is " + (u ? std::to_string(u->tal) : "gone") + " and should be " + std::to_string(want)); }
};
static void labTests() {
  const int W = C_WEATHER, ST = SMALL_T, SY = SMALL_Y, DT = DEEP_T;
  { Lab l({{W, 5, ST}, {W, 6, ST}, {W, 7, ST}, {W, 9, ST}}, {{C_EXCUSE, 1, 0}, {C_SWEEPING, 2, 0}, {C_EXCUSE, 1, 0}}); l.play(C_EXCUSE, -1, 0, 4); l.is("Excuse Me past 3", ST, "9 2 3 4"); l.play(C_SWEEPING, -1, 0, 4); l.is("Sweeping past 3", ST, "2 3 4 4"); l.play(C_EXCUSE, -1, 0, 1); l.is("Excuse Me past nobody", ST, "2 3 4 4"); }
  { Lab l({{C_ELEPHANT, 9, ST}, {W, 4, ST}, {W, 5, ST}, {C_BAGGAGE, 2, ST}}, {}); l.end(); l.is("Elephant tramples baggage", ST, "7"); l.end(); l.is("Elephant alone", ST, "7"); }
  { Lab l({{W, 9, SY}, {C_ELEPHANT, 3, SY}, {W, 9, SY}}, {}); l.end(); l.is("Elephant to the right", SY, "9 8 3"); l.end(); l.is("Elephant and back", SY, "3 7 6"); }
  { Lab l({{W, 9, ST}, {W, 9, DT}}, {{C_SLOWBURN, 3, 0}}); l.play(C_SLOWBURN, SY); l.end(); l.is("Slow Burn waits", ST, "9"); l.end(); l.is("Slow Burn", ST, "5"); l.is("Slow Burn is opposite only", DT, "9"); l.end(2); l.is("Slow Burn only once", ST, "5"); }
  { Lab l({{W, 9, ST}}, {{C_SLOWBURN, 3, 0}, {C_CUT, 1, 0}, {C_CUT, 1, 0}}); l.play(C_SLOWBURN, SY); l.play(C_CUT, -1, 0, 40); l.is("Cut once", ST, "9"); l.play(C_CUT, -1, 0, 40); l.is("Cut twice", ST, "5"); std::vector<int> o; l.r.picks(C_CUT, o); if (!o.empty()) bad("a clock that went off can still be wound"); }
  { Lab l({{W, 9, ST}}, {{C_SLOWBURN, 3, 0}, {C_HOLD, 1, 0}, {C_PUNCHLINE, 1, 0}}); l.play(C_SLOWBURN, SY); l.play(C_HOLD, -1, 0, 40); l.end(2); l.is("Hold waits", ST, "9"); l.play(C_PUNCHLINE, -1, 0, 40); l.is("Punchline", ST, "6"); l.end(2); l.is("a dead clock stays silent", ST, "6"); }
  { Lab l({{W, 2, SY}, {W, 2, SY}}, {{C_SAVEDATE, 1, 0}}); l.play(C_SAVEDATE, SY, 1); l.end(2); l.is("Save the Date", SY, "5 1 5"); }
  { Lab l({{W, 9, DT}, {W, 3, ST}, {W, 3, ST}}, {{C_SCORE, 3, 0}, {C_DAD, 1, 0}, {C_COMPLIMENT, 1, 0}}); l.play(C_SCORE, SY); l.play(C_DAD, -1, 0, 100 + ST); l.tally("Keeping Score", 40, 2); l.play(C_COMPLIMENT, SY, 0, 1); l.tally("Keeping Score and a boost", 40, 2); l.end(2); l.is("Keeping Score", DT, "9"); }
  { Lab l({{W, 2, SY}, {W, 1, ST}, {W, 1, ST}}, {{C_BUTTERFLIES, 2, 0}, {C_DAD, 1, 0}}); l.play(C_BUTTERFLIES, SY, 1); l.play(C_DAD, -1, 0, 100 + ST); l.tally("Butterflies", 40, 3); l.end(2); l.is("Butterflies", SY, "5 2"); }
  { Lab l({{W, 30, ST}}, {{C_WHITELIE, 2, 0}, {W, 1, 0}, {W, 1, 0}, {C_CUT, 1, 0}}); l.play(C_WHITELIE, SY); l.tally("White Lie", 40, 1); l.play(W, SY); l.play(W, SY); l.tally("White Lie", 40, 4); l.play(C_CUT, -1, 0, 40); l.tally("White Lie and a joke", 40, 8); l.end(2); l.is("White Lie", ST, "22"); }
  { Lab l({{C_COLDFEET, 5, ST}, {W, 9, SY}}, {{C_COMPLIMENT, 2, 0}, {C_CHEMISTRY, 2, 0}}); l.play(C_COMPLIMENT, SY, 1, 2); l.tally("Cold Feet", 1, 4); l.play(C_CHEMISTRY, SY, 1); l.is("Chemistry", SY, "13 2 6") ; l.tally("Cold Feet and Chemistry", 1, 0); l.end(2); l.is("Cold Feet got warm", SY, "13 2 6"); }
  { Lab l({{W, 3, SY}, {C_DOG, 3, SY}}, {{C_CHEMISTRY, 1, 0}}); l.play(C_CHEMISTRY, SY, 1); l.is("Chemistry likes them sweet", SY, "5 1 7"); }
  { Lab l({{W, 3, SY}, {C_INSYNC, 3, SY}, {C_INSYNC, 4, SY}}, {{C_COMPLIMENT, 1, 0}, {C_COMPLIMENT, 1, 0}}); l.play(C_COMPLIMENT, DEEP_Y, 0, 1); l.is("In Sync goes along, no echo of an echo", SY, "5 5 4"); l.play(C_COMPLIMENT, DEEP_Y, 0, 2); l.is("In Sync next to In Sync", SY, "5 7 6"); }
  { Lab l({{W, 5, ST}, {C_WINGMAN, 5, ST}, {W, 5, ST}, {W, 5, ST}}, {{C_DAD, 2, 0}, {C_DAD, 1, 0}, {C_SCORE, 1, 0}}); l.play(C_SCORE, SY); l.play(C_DAD, -1, 0, 100 + ST); l.is("Wingman", ST, "4 3 4 3"); l.tally("Wingman", 42, 4); l.play(C_DAD, -1, 0, 100 + ST); l.is("Wingman takes all of it", ST, "4 2 4 2"); l.tally("a hit for nothing is no hit", 42, 6); }
  { Lab l({{W, 3, SY}, {W, 4, SY}, {W, 9, ST}}, {{C_TRIANGLE, 1, 0}}); l.play(C_TRIANGLE, SY, 1, 3); l.is("Love Triangle", ST, "2"); }
  { Lab l({{W, 9, ST}, {C_DOG, 9, ST}}, {{C_PEEVE, 1, 0}, {C_PEEVE, 1, 0}}); l.play(C_PEEVE, SY, 0, 1); l.play(C_PEEVE, SY, 0, 2); l.is("Pet Peeve", ST, "5 7"); }
  { Lab l({{C_WALLS, 9, ST}, {C_NEEDY, 9, DT}, {W, 9, DT}}, {{C_THERAPY, 3, 0}, {C_THERAPY, 3, 0}, {C_THERAPY, 3, 0}}); l.play(C_THERAPY, -1, 0, 1); l.play(C_THERAPY, -1, 0, 2); l.play(C_THERAPY, -1, 0, 3); l.is("Therapy, personal", ST, "3"); l.is("Therapy, heated and dull", DT, "8 6"); }
  { Lab l({{C_CRUSH, 1, SY}, {W, 3, ST}}, {{C_INSIDE, 1, 0}, {C_INSIDE, 1, 0}}); l.end(3); l.is("Little Crush", SY, "8"); l.play(C_INSIDE, -1, 0, 1); l.is("Inside Joke", SY, "16"); l.play(C_INSIDE, -1, 0, 2); l.is("Inside Joke on them", ST, "6"); l.end(4); l.is("Little Crush stops at 99", SY, "99"); }
  { Lab l({{W, 9, ST}, {W, 8, DT}}, {{C_GRUDGE, 2, 0}}); l.play(C_GRUDGE, SY); l.end(); l.is("Old Grudge", ST, "7"); l.is("Old Grudge grows", SY, "3"); l.end(); l.is("Old Grudge looks for the strongest", DT, "5"); l.is("Old Grudge grows on", SY, "4"); }
  { Lab l({{W, 9, ST}, {W, 20, ST}, {W, 9, DT}}, {{C_LONGGAME, 3, 0}, {C_COMPLIMENT, 1, 0}, {C_INSIDE, 1, 0}}); l.play(C_LONGGAME, SY); l.end(2); l.play(C_COMPLIMENT, DEEP_Y, 0, 40); l.play(C_INSIDE, -1, 0, 40); l.is("The Long Game waits", ST, "9 20"); l.end(); l.is("The Long Game", ST, "10"); l.is("The Long Game is opposite only", DT, "9"); }
  { Lab l({{C_DOG, 2, ST}, {W, 2, ST}, {C_INSYNC, 2, ST}}, {{C_CHEESY, 2, 0}}); l.play(C_CHEESY, -1, 0, 100 + ST); l.is("Cheesy Line", ST, "4 4"); }
}
// every card with every other: random tables, random moves, and the rules must hold after each of them
static void mixTests() {
  u32 q = 99; auto rnd = [&](int n) { q ^= q << 13; q ^= q >> 17; q ^= q << 5; return (int)(q % (u32)n); }; std::vector<char> met(C_COUNT * C_COUNT), used(C_COUNT); long plays = 0, steps = 0; DWORD t0 = GetTickCount(); static const int N = 12000; const int before = fails;
  for (int g = 0; g < N && fails < before + 20; g++) {
    std::vector<Put> tb, hd; auto any = [&](bool talk) { int c; do c = rnd(C_COUNT); while (talk && CARD[c].kind != TALK); return c; }; for (int r = 0; r < 4; r++) for (int j = rnd(5); j > 0; j--) tb.push_back({any(true), 1 + rnd(9), r}); for (int j = 0; j < HMAX; j++) hd.push_back({any(false), 1 + rnd(6), 0});
    Lab l(tb, hd, 3); std::vector<Step> log; l.r.log = &log; for (int k = 0; k < 14 && !l.r.s.over; k++) {
      std::vector<Move> mv; l.r.moves(mv, true); Move m = mv[rnd((int)mv.size())]; int def = m.hand < 0 ? -1 : l.r.s.hand[m.hand].def; log.clear(); if (!l.r.play(m)) { bad("mix: a listed move was refused"); break; } plays++; steps += (long)log.size(); if (log.size() > 400) bad("mix: it does not stop");
      if (def >= 0) { used[def] = 1; for (int r = 0; r < 4; r++) for (int j = 0; j < l.r.s.n[r]; j++) met[def * C_COUNT + l.r.s.row[r][j].def] = 1; }
      std::vector<int> ids; for (int r = 0; r < 4; r++) { if (l.r.s.n[r] > CAP) bad("mix: too many in a row"); for (int j = 0; j < l.r.s.n[r]; j++) { const Unit& u = l.r.s.row[r][j]; ids.push_back(u.uid); if (u.str <= 0) bad(std::string("mix: undead ") + CARD[u.def].name); if (u.t > 9 || u.tal < 0 || (!u.t && u.tal)) bad(std::string("mix: a broken clock on ") + CARD[u.def].name); } } std::sort(ids.begin(), ids.end()); if (std::unique(ids.begin(), ids.end()) != ids.end()) bad("mix: a card is there twice"); if (l.r.s.gone + ids.size() + l.r.s.nh > tb.size() + hd.size()) bad("mix: cards out of nowhere");
    }
  }
  int pairs = 0, all = 0; for (int a = 0; a < C_COUNT; a++) { if (!used[a]) bad(std::string("mix: never played ") + CARD[a].name); for (int b = 0; b < C_COUNT; b++) if (CARD[b].kind == TALK) { all++; pairs += met[a * C_COUNT + b]; } } if (pairs < all) bad("mix: some cards never met"); fprintf(TF, "%d cards: %d random tables, %ld moves, %ld effects, %d of %d pairs met, %lu ms\n", C_COUNT, N, plays, steps, pairs, all, GetTickCount() - t0); fflush(TF);
}
