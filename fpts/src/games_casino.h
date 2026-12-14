// CASINO games: Picture Poker, Blackjack, Slots, High or Low. They share one coin purse (saved).
#pragma once

static void casinoBG(unsigned a, unsigned b) {
  gradRect(0, 0, LW, LH, hexc(a), hexc(b));
  for (int i = 0; i < 14; i++) for (int j = 0; j < 10; j++) if ((i + j) % 2 == 0) diamond(i * 72 + 36, j * 76 + 38, 6, 9, withA(WHITE, 0.05f));
}
static void coinIcon(float x, float y, float r) { disc(x, y, r, hexc(0xB8860B)); disc(x, y - 1, r * 0.85f, hexc(0xFFD43B)); text(x, y - r * 0.75f, "$", r * 1.3f, hexc(0xB8860B), 1, 0.1f); }
static void coinHud(const char* name, Col c) {
  hud(name, 0, 0, c);
  coinIcon(LW - 40, 32, 16);
  textS(LW - 64, 14, fmt("%d", g_save.coins), 32, hexc(0xFFE066), 2);
}
// bet chooser; returns true when the player presses the main button
static void ensureCoins() { if (g_save.coins <= 0) { addCoins(50); popText(LW / 2, 300, "THE HOUSE SPOTS YOU 50", hexc(0xFFE066)); } }
static int betPicker(float cx, float y, int& bet, int maxBet) {
  maxBet = std::min(maxBet, g_save.coins);
  if (bet > maxBet) bet = std::max(1, maxBet);
  if (bet < 1) bet = 1;
  rbox(cx - 160, y, 320, 70, 16, withA(BLACK, 0.35f));
  textS(cx, y + 6, fmt("BET %d", bet), 40, WHITE, 1);
  int r = 0;
  if (button(cx - 230, y + 8, 60, 54, "-", hexc(0x8D99AE), bet > 1)) { bet = std::max(1, bet - 1); r = 1; }
  if (button(cx + 170, y + 8, 60, 54, "+", hexc(0x8D99AE), bet < maxBet)) { bet = std::min(maxBet, bet + 1); r = 1; }
  return r;
}

// ============================== PICTURE POKER ==============================
namespace ppoker {
static int deck[30], dp, P[5], D[5], phase, bet = 3, pr, dr, outcome; static bool hold[5]; static float t, flipT[5], dflip;
static const char* HAND[7] = {"NOTHING", "ONE PAIR", "TWO PAIR", "THREE OF A KIND", "FULL HOUSE", "FOUR OF A KIND", "FIVE OF A KIND"};
static const int MULT[7] = {0, 2, 3, 4, 6, 8, 16};
// value = rank * 100 + main symbol * 10 + second symbol, so higher is better
static int eval(const int* h, int* rankOut) {
  int cnt[6] = {}; for (int i = 0; i < 5; i++) cnt[h[i]]++;
  int a = -1, b = -1;
  for (int s = 5; s >= 0; s--) { if (a < 0 || cnt[s] > cnt[a]) { b = a; a = s; } else if (b < 0 || cnt[s] > cnt[b]) b = s; }
  // re-pick b as the best symbol other than a
  b = -1; for (int s = 5; s >= 0; s--) if (s != a && (b < 0 || cnt[s] > cnt[b])) b = s;
  int ca = cnt[a], cb = cnt[b], r = 0;
  if (ca == 5) r = 6; else if (ca == 4) r = 5; else if (ca == 3 && cb == 2) r = 4; else if (ca == 3) r = 3; else if (ca == 2 && cb == 2) r = 2; else if (ca == 2) r = 1;
  if (rankOut) *rankOut = r;
  return r * 100 + (ca >= 2 ? a : 0) * 10 + (cb >= 2 ? b : 0);
}
static int draw1() { return deck[dp++ % 30]; }
static void deal() {
  for (int i = 0; i < 30; i++) deck[i] = i / 5;
  shuffleV(deck, 30); dp = 0;
  for (int i = 0; i < 5; i++) { P[i] = draw1(); D[i] = draw1(); hold[i] = false; flipT[i] = -i * 0.07f; }
  std::sort(D, D + 5);
  phase = 1; dflip = 0; sFlip();
}
static void start(int) { phase = 0; ensureCoins(); }
static void tick(float dt) {
  t += dt; for (auto& f : flipT) f += dt;
  casinoBG(0x0B6E4F, 0x073B2A);
  rbox(80, 92, 800, 560, 120, hexc(0x0E8A60)); rbox(80, 92, 800, 560, 120, hexc(0x6B4226), true);
  float cw = 120, ch = 168, gx = 18, ox = (LW - (5 * cw + 4 * gx)) / 2;
  // dealer row
  textS(LW / 2, 104, "DEALER", 24, withA(WHITE, 0.7f), 1);
  for (int i = 0; i < 5; i++) {
    float x = ox + i * (cw + gx), y = 136;
    if (phase == 0) { rbox(x, y, cw, ch, 12, withA(BLACK, 0.15f)); continue; }
    bool up = phase == 2 && dflip > i * 0.1f;
    rbox(x + 3, y + 5, cw, ch, 12, withA(BLACK, 0.3f));
    if (up) { rbox(x, y, cw, ch, 12, WHITE); drawSym(D[i], x + cw / 2, y + ch / 2, 42); }
    else { rbox(x, y, cw, ch, 12, WHITE); rbox(x + 6, y + 6, cw - 12, ch - 12, 9, hexc(0xC0392B)); star(x + cw / 2, y + ch / 2, 30, hexc(0xE8645A)); }
  }
  // player row
  for (int i = 0; i < 5; i++) {
    float x = ox + i * (cw + gx), y = 400 - (hold[i] ? 18 : 0);
    if (phase == 0) { rbox(x, 400, cw, ch, 12, withA(BLACK, 0.15f)); continue; }
    float k = clampf(flipT[i] / 0.2f, 0, 1), w = cw * k;
    if (w < 2) continue;
    rbox(x + (cw - w) / 2 + 3, y + 5, w, ch, 12, withA(BLACK, 0.3f));
    rbox(x + (cw - w) / 2, y, w, ch, 12, WHITE);
    if (k > 0.5f) drawSym(P[i], x + cw / 2, y + ch / 2, 42 * k);
    if (hold[i]) { rbox(x + 10, y + ch - 34, cw - 20, 26, 8, hexc(0xFFD43B)); text(x + cw / 2, y + ch - 33, "HOLD", 22, INK, 1, 0.1f); }
    if (phase == 1 && dt > 0 && M.pressed && inRect(M.x, M.y, x, y, cw, ch)) { hold[i] = !hold[i]; sClick(); }
  }
  if (phase == 0) {
    textS(LW / 2, 280, "PICTURE POKER", 54, WHITE, 1);
    textS(LW / 2, 340, "Pair 2x  Two pair 3x  Three 4x  Full house 6x  Four 8x  Five 16x", 22, withA(WHITE, 0.8f), 1);
    betPicker(LW / 2, 580, bet, 5);
    if (button(LW / 2 - 100, 660, 200, 54, "DEAL", hexc(0xE0A21C)) && dt > 0) { addCoins(-bet); deal(); }
  } else if (phase == 1) {
    int r; eval(P, &r);
    textS(LW / 2, 342, HAND[r], 30, hexc(0xFFE066), 1);
    textS(LW / 2, 590, "Click cards to hold them, then draw.", 24, withA(WHITE, 0.8f), 1);
    if (button(LW / 2 - 100, 640, 200, 60, "DRAW", hexc(0xE0A21C)) && dt > 0) {
      for (int i = 0; i < 5; i++) if (!hold[i]) { P[i] = draw1(); flipT[i] = -i * 0.07f; }
      // dealer keeps any matched symbols, otherwise its best single card
      int cnt[6] = {}; for (int i = 0; i < 5; i++) cnt[D[i]]++;
      bool any = false; for (int i = 0; i < 6; i++) any |= cnt[i] >= 2;
      for (int i = 0; i < 5; i++) {
        bool keep = any ? cnt[D[i]] >= 2 : i == 4;
        if (!keep) D[i] = draw1();
      }
      std::sort(D, D + 5);
      int pv = eval(P, &pr), dv = eval(D, &dr);
      outcome = pv > dv ? 1 : pv < dv ? -1 : 0;
      for (auto& h : hold) h = false;
      phase = 2; dflip = 0; t = 0; sFlip();
    }
  } else {
    dflip += dt;
    textS(LW / 2, 312, fmt("DEALER: %s", HAND[dr]), 26, withA(WHITE, 0.85f), 1);
    textS(LW / 2, 342, fmt("YOU: %s", HAND[pr]), 30, hexc(0xFFE066), 1);
    if (dflip > 0.6f) {
      if (dflip - dt <= 0.6f) {
        if (outcome > 0) { int win = bet * std::max(2, MULT[pr]); addCoins(win); sCoin(); jWin(); popText(LW / 2, 600, fmt("+%d", win), hexc(0xFFE066)); burst(LW / 2, 480, hexc(0xFFD43B), 40, 500, 6, 1); }
        else if (outcome == 0) { addCoins(bet); sClick(); }
        else jLose();
      }
      textS(LW / 2, 590, outcome > 0 ? "YOU WIN!" : outcome < 0 ? "DEALER WINS" : "DRAW - BET RETURNED", 40, outcome > 0 ? hexc(0xFFE066) : WHITE, 1);
      if (button(LW / 2 - 100, 650, 200, 54, "AGAIN", hexc(0xE0A21C)) && dt > 0) { phase = 0; ensureCoins(); }
    }
  }
  coinHud("PICTURE POKER", hexc(0x0B6E4F));
}
static void icon(float x, float y, float s) {
  for (int i = 0; i < 3; i++) { float xx = x + (i - 1) * s * 0.45f, yy = y + fabsf(i - 1.f) * s * 0.1f; rbox(xx - s * 0.3f, yy - s * 0.42f, s * 0.6f, s * 0.84f, 5, WHITE); drawSym(i == 1 ? 5 : 2, xx, yy, s * 0.22f); }
}
static int id = REG({"PICTURE POKER", "Bet up to 5 coins. Hold the cards you like and draw new ones for the rest. Beat the dealer's hand to win your bet times the hand's payout.", CAT_CASINO, B_COINS, U_PTS, 0, 0x0B6E4F, start, tick, icon});
}

// ============================== BLACKJACK ==============================
namespace bj {
struct Card { int r, s; };
static std::vector<Card> deck, P, D;
static int phase, bet = 5, res; static float t; static bool doubled;  // phase 0 bet, 1 player, 2 dealer, 3 result
static Card take() { if (deck.empty()) { for (int s = 0; s < 4; s++) for (int r = 1; r <= 13; r++) deck.push_back({r, s}); shuffleV(deck.data(), (int)deck.size()); } Card c = deck.back(); deck.pop_back(); return c; }
static int value(const std::vector<Card>& h) { int v = 0, aces = 0; for (auto& c : h) { v += c.r == 1 ? 11 : std::min(c.r, 10); aces += c.r == 1; } while (v > 21 && aces) { v -= 10; aces--; } return v; }
static void settle(int r) {  // r: 2 blackjack, 1 win, 0 push, -1 lose
  res = r; phase = 3; t = 0;
  int b = bet * (doubled ? 2 : 1);
  if (r == 2) { addCoins(b + b * 3 / 2); jWin(); popText(LW / 2, 360, fmt("+%d", b * 3 / 2), hexc(0xFFE066)); }
  else if (r == 1) { addCoins(b * 2); sCoin(); popText(LW / 2, 360, fmt("+%d", b), hexc(0xFFE066)); }
  else if (r == 0) addCoins(b);
  else jLose();
}
static void start(int) { phase = 0; deck.clear(); ensureCoins(); }
static void tick(float dt) {
  t += dt;
  if (phase == 2 && dt > 0 && t > 0.55f) {
    t = 0;
    int dv = value(D);
    if (dv < 17) { D.push_back(take()); sFlip(); }
    else { int pv = value(P); settle(dv > 21 || pv > dv ? 1 : pv == dv ? 0 : -1); }
  }
  casinoBG(0x1B4D89, 0x0E2A4D);
  rbox(60, 92, 840, 520, 60, hexc(0x235FA6)); rbox(60, 92, 840, 520, 60, hexc(0x0E2A4D), true);
  textS(LW / 2, 330, "DEALER STANDS ON 17  -  BLACKJACK PAYS 3 TO 2", 20, withA(WHITE, 0.5f), 1);
  float cw = 104, ch = 150;
  auto row = [&](std::vector<Card>& h, float y, bool hideSecond) {
    float w = h.size() * (cw * 0.62f) + cw * 0.38f, x0 = LW / 2 - w / 2;
    for (size_t i = 0; i < h.size(); i++) drawCard(x0 + i * cw * 0.62f, y, cw, ch, h[i].r, h[i].s, !(hideSecond && i == 1));
  };
  if (phase > 0) {
    row(D, 140, phase == 1);
    row(P, 380, false);
    textS(LW / 2, 106, phase == 1 ? "DEALER" : fmt("DEALER %d", value(D)), 26, WHITE, 1);
    textS(LW / 2, 540, fmt("YOU %d", value(P)), 30, hexc(0xFFE066), 1);
  }
  if (phase == 0) {
    textS(LW / 2, 230, "BLACKJACK", 64, WHITE, 1);
    betPicker(LW / 2, 560, bet, 20);
    if (button(LW / 2 - 100, 645, 200, 56, "DEAL", hexc(0xE0A21C)) && dt > 0) {
      addCoins(-bet); doubled = false; P.clear(); D.clear();
      P.push_back(take()); D.push_back(take()); P.push_back(take()); D.push_back(take()); sFlip();
      phase = 1;
      if (value(P) == 21) { phase = 2; if (value(D) == 21) settle(0); else settle(2); }
    }
  } else if (phase == 1) {
    if (button(LW / 2 - 320, 630, 190, 60, "HIT", hexc(0x2E9E4F)) && dt > 0) { P.push_back(take()); sFlip(); if (value(P) > 21) settle(-1); else if (value(P) == 21) { phase = 2; t = 0; } }
    if (phase == 1 && button(LW / 2 - 95, 630, 190, 60, "STAND", hexc(0xC0392B)) && dt > 0) { phase = 2; t = 0; }
    if (phase == 1 && button(LW / 2 + 130, 630, 190, 60, "DOUBLE", hexc(0x8E44AD), P.size() == 2 && g_save.coins >= bet) && dt > 0) {
      addCoins(-bet); doubled = true; P.push_back(take()); sFlip(); if (value(P) > 21) settle(-1); else { phase = 2; t = 0; }
    }
  } else if (phase == 3) {
    const char* m = res == 2 ? "BLACKJACK!" : res == 1 ? (value(D) > 21 ? "DEALER BUSTS - YOU WIN" : "YOU WIN") : res == 0 ? "PUSH" : (value(P) > 21 ? "BUST" : "DEALER WINS");
    textS(LW / 2, 290, m, 44, res > 0 ? hexc(0xFFE066) : WHITE, 1);
    if (button(LW / 2 - 100, 640, 200, 56, "AGAIN", hexc(0xE0A21C)) && dt > 0) { phase = 0; ensureCoins(); }
  }
  coinHud("BLACKJACK", hexc(0x1B4D89));
}
static void icon(float x, float y, float s) { drawCard(x - s * 0.65f, y - s * 0.55f, s * 0.8f, s * 1.1f, 1, 0, true); drawCard(x - s * 0.15f, y - s * 0.45f, s * 0.8f, s * 1.1f, 13, 1, true); }
static int id = REG({"BLACKJACK", "Get closer to 21 than the dealer without going over. Hit for another card, stand to stop, double to double your bet for exactly one more card.", CAT_CASINO, B_COINS, U_PTS, 0, 0x1B4D89, start, tick, icon});
}

// ============================== SLOTS ==============================
namespace slots {
static const int STRIP = 22;
static int strip[3][STRIP], bet = 2, stopped, result[3], win; static float pos[3], vel[3], target[3], t; static bool spinning[3], anySpin, paid;
static const int PAY[7] = {4, 6, 8, 12, 20, 30, 100};
static void start(int) {
  static const int weights[7] = {6, 5, 4, 3, 2, 1, 1};
  for (int r = 0; r < 3; r++) { int k = 0; for (int s = 0; s < 7; s++) for (int w = 0; w < weights[s]; w++) strip[r][k++] = s; shuffleV(strip[r], STRIP); pos[r] = (float)irand(STRIP); }
  anySpin = false; stopped = 3; paid = true; win = 0; ensureCoins();
}
static void tick(float dt) {
  t += dt;
  if (dt > 0) {
    for (int r = 0; r < 3; r++) {
      if (spinning[r]) { pos[r] += 14 * dt; }
      else if (anySpin && pos[r] != target[r]) {
        float d = target[r] - pos[r];
        pos[r] += d * fminf(1, dt * 14);
        if (fabsf(d) < 0.01f) pos[r] = target[r];
      }
      if (pos[r] >= STRIP) { pos[r] -= STRIP; target[r] -= STRIP; }
    }
    if (anySpin && stopped < 3 && (M.pressed || t > 1.4f + stopped * 0.8f + 2.0f)) {
      int r = stopped++;
      spinning[r] = false; target[r] = ceilf(pos[r]) + 1; result[r] = strip[r][((int)target[r]) % STRIP];
      sfx(300, 150, 0.08f, 0.3f, W_SQUARE);
      if (stopped == 3) { paid = false; t = 0; }
    }
    if (stopped == 3 && !paid && t > 0.35f) {
      paid = true;
      win = 0;
      if (result[0] == result[1] && result[1] == result[2]) win = bet * PAY[result[0]];
      else if (result[0] == result[1]) win = bet;
      if (win) { addCoins(win); if (win > bet) { jWin(); burst(LW / 2, 360, hexc(0xFFD43B), 60, 600, 7, 1); } else sCoin(); popText(LW / 2, 520, fmt("+%d", win), hexc(0xFFE066)); }
      anySpin = false;
    }
  }
  casinoBG(0x6A0F49, 0x2D0620);
  rbox(170, 120, 620, 400, 40, hexc(0xB5179E)); rbox(170, 120, 620, 400, 40, hexc(0xFFD43B), true);
  for (int i = 0; i < 14; i++) { bool on = fmodf(g_time * 6 + i, 4) < 2; disc(200 + i * 43, 140, 7, on ? hexc(0xFFF3B0) : hexc(0x8A5A00)); disc(200 + i * 43, 500, 7, !on ? hexc(0xFFF3B0) : hexc(0x8A5A00)); }
  for (int r = 0; r < 3; r++) {
    float rx = 215 + r * 180, ry = 170, rw = 170, rh = 300;
    rbox(rx, ry, rw, rh, 16, WHITE);
    clipOn(rx, ry + 4, rw, rh - 8);
    for (int k = -2; k <= 2; k++) {
      int idx = (int)floorf(pos[r]) + k;
      float frac = pos[r] - floorf(pos[r]);
      float y = ry + rh / 2 + (k - frac) * 110 + 110;
      int s = strip[r][((idx % STRIP) + STRIP) % STRIP];
      drawSym(s, rx + rw / 2, y - 110, 42);
    }
    gradRect(rx, ry, rw, 60, rgba(0, 0, 0, 0.35f), rgba(0, 0, 0, 0));
    gradRect(rx, ry + rh - 60, rw, 60, rgba(0, 0, 0, 0), rgba(0, 0, 0, 0.35f));
    clipOff();
  }
  line(200, 320, 760, 320, 4, withA(hexc(0xFF3B3B), 0.6f));
  if (!anySpin) {
    betPicker(LW / 2, 548, bet, 10);
    if (button(LW / 2 - 110, 640, 220, 62, "SPIN", hexc(0xE0A21C)) && dt > 0 && g_save.coins >= bet) {
      addCoins(-bet); anySpin = true; stopped = 0; t = 0; win = 0;
      for (int r = 0; r < 3; r++) spinning[r] = true;
      sfx(200, 800, 0.3f, 0.2f, W_SQUARE);
    }
    textS(70, 548, "3 of a kind:", 20, withA(WHITE, 0.7f), 0);
    for (int s = 6; s >= 0; s--) { int i = 6 - s; float x = 40 + (i / 4) * 80, y = 590 + (i % 4) * 30; drawSym(s, x, y + 10, 11); text(x + 16, y, fmt("x%d", PAY[s]), 18, WHITE); }
    textS(LW - 40, 560, "first two match:", 20, withA(WHITE, 0.7f), 2);
    textS(LW - 40, 586, "bet back", 20, withA(WHITE, 0.7f), 2);
  } else textS(LW / 2, 580, stopped < 3 ? "CLICK TO STOP!" : "", 40, withA(WHITE, 0.6f + 0.4f * sinf(g_time * 8)), 1);
  coinHud("SLOTS", hexc(0x6A0F49));
}
static void icon(float x, float y, float s) {
  rbox(x - s * 0.8f, y - s * 0.5f, s * 1.6f, s * 1.0f, 8, hexc(0xB5179E));
  for (int i = 0; i < 3; i++) { rbox(x - s * 0.72f + i * s * 0.5f, y - s * 0.35f, s * 0.44f, s * 0.7f, 4, WHITE); drawSym(6, x - s * 0.5f + i * s * 0.5f, y, s * 0.2f); }
}
static int id = REG({"SLOTS", "Pick a bet and spin. Click to stop the reels one at a time. Three of a kind on the line pays big; matching the first two gives your bet back.", CAT_CASINO, B_COINS, U_PTS, 0, 0x6A0F49, start, tick, icon});
}

// ============================== HIGH OR LOW ==============================
namespace hilo {
static int cur, cs, nxt, ns, phase, bet = 5, pot, streak; static float t;  // phase 0 bet, 1 guess, 2 reveal, 3 lost
static void start(int) { phase = 0; ensureCoins(); }
static float multFor(bool higher) {
  int fav = higher ? 13 - cur : cur - 1;
  if (fav <= 0) return 0;
  return fmaxf(1.1f, 0.94f * 12.0f / fav);
}
static void guess(bool higher) {
  nxt = 1 + irand(13); ns = irand(4); t = 0; sFlip();
  if (nxt == cur) { phase = 2; popText(LW / 2, 360, "SAME - PUSH", WHITE); return; }
  bool ok = higher ? nxt > cur : nxt < cur;
  if (ok) { pot = (int)floorf(pot * multFor(higher) + 0.5f); streak++; phase = 2; sGood(); popText(LW / 2 + 140, 260, fmt("%d", pot), hexc(0xFFE066)); }
  else { phase = 3; jLose(); }
}
static void tick(float dt) {
  t += dt;
  casinoBG(0x5A3E1B, 0x2C1E0D);
  rbox(120, 100, 720, 470, 50, hexc(0x8B5E34)); rbox(120, 100, 720, 470, 50, hexc(0x3D2A12), true);
  float cw = 150, ch = 214;
  if (phase == 0) {
    textS(LW / 2, 200, "HIGH OR LOW", 64, WHITE, 1);
    textS(LW / 2, 290, "Guess if the next card is higher or lower. Aces are low.", 24, withA(WHITE, 0.8f), 1);
    textS(LW / 2, 322, "Each right guess grows the pot. Cash out any time.", 24, withA(WHITE, 0.8f), 1);
    betPicker(LW / 2, 560, bet, 20);
    if (button(LW / 2 - 100, 645, 200, 56, "DEAL", hexc(0xE0A21C)) && dt > 0) { addCoins(-bet); pot = bet; streak = 0; cur = 1 + irand(13); cs = irand(4); phase = 1; sFlip(); }
  } else {
    float k = phase >= 2 ? clampf(t / 0.25f, 0, 1) : 0;
    drawCard(LW / 2 - cw - 30, 150, cw, ch, cur, cs, true);
    if (phase >= 2) { float w = cw * k; if (w > 2) drawCard(LW / 2 + 30 + (cw - w) / 2, 150, w, ch, nxt, ns, k > 0.5f); }
    else drawCard(LW / 2 + 30, 150, cw, ch, 1, 0, false);
    textS(LW / 2, 400, fmt("POT  %d", pot), 44, hexc(0xFFE066), 1);
    if (streak) textS(LW / 2, 452, fmt("streak %d", streak), 24, withA(WHITE, 0.7f), 1);
    if (phase == 1) {
      float mh = multFor(true), ml = multFor(false);
      if (button(LW / 2 - 330, 610, 200, 62, "HIGHER", hexc(0x2E9E4F), mh > 0) && dt > 0) guess(true);
      else if (button(LW / 2 - 100, 610, 200, 62, "LOWER", hexc(0xC0392B), ml > 0) && dt > 0) guess(false);
      else if (button(LW / 2 + 130, 610, 200, 62, "CASH OUT", hexc(0xE0A21C), streak > 0) && dt > 0) { addCoins(pot); sCoin(); jWin(); popText(LW / 2, 360, fmt("+%d", pot), hexc(0xFFE066)); phase = 0; ensureCoins(); }
      if (mh > 0) text(LW / 2 - 230, 580, fmt("x%.1f", mh), 22, WHITE, 1);
      if (ml > 0) text(LW / 2, 580, fmt("x%.1f", ml), 22, WHITE, 1);
    } else if (phase == 2 && t > 0.7f) { cur = nxt; cs = ns; phase = 1; }
    else if (phase == 3) {
      textS(LW / 2, 500, "WRONG - POT LOST", 36, hexc(0xFF8080), 1);
      if (t > 0.6f && button(LW / 2 - 100, 610, 200, 60, "AGAIN", hexc(0xE0A21C)) && dt > 0) { phase = 0; ensureCoins(); }
    }
  }
  coinHud("HIGH OR LOW", hexc(0x5A3E1B));
}
static void icon(float x, float y, float s) {
  drawCard(x - s * 0.5f, y - s * 0.5f, s * 0.75f, s * 1.05f, 7, 2, true);
  tri(x + s * 0.55f, y - s * 0.7f, x + s * 0.3f, y - s * 0.3f, x + s * 0.8f, y - s * 0.3f, hexc(0x2E9E4F));
  tri(x + s * 0.55f, y + s * 0.7f, x + s * 0.3f, y + s * 0.3f, x + s * 0.8f, y + s * 0.3f, hexc(0xC0392B));
}
static int id = REG({"HIGH OR LOW", "Guess whether the next card is higher or lower. Each right guess multiplies the pot (riskier guesses pay more). One wrong guess loses it all, so cash out in time.", CAT_CASINO, B_COINS, U_PTS, 0, 0x5A3E1B, start, tick, icon});
}
