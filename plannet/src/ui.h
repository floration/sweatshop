// Screens, input and everything drawn over the universe. All positions are on a 1920 x 1080 sheet.
#pragma once
#include "story.h"
#include "vk.h"
#include "audio.h"

enum Screen { S_TITLE, S_CHOOSE, S_STORY, S_AGE, S_END, S_BOOK, S_SHOW };
struct Input { float x = -1, y = -1; bool click = false, moved = false, enter = false, esc = false; int dx = 0, dy = 0, num = 0; bool look = false; };

struct App {
  Screen scr = S_TITLE, bookFrom = S_TITLE;
  bool pause = false, quit = false, wantFull = false;
  Run run; bool hasRun = false;
  uint32_t found = 0;
  float t = 0, time = 0;                 // seconds on this screen, seconds in total
  std::string head, sub, body;
  std::vector<Effect> fx; int fxHeard = 0;
  int hover = -1, focus = -1; bool keys = false;
  float lift[8] = {};
  std::vector<int> oldHand; int flySlot = -1; float flyT = 9;   // the card on its way into the universe
  float shown[NSTAT] = {5, 5, 0, 0, 0, 0};
  float wBang = 0, wGal = 0, wPlan = 0, fxA = 0, dim = 0, starsA = 0, cy = 318, side = 0, sea = 0.4f;
  float pulse = 1; int pulseInk = 0; float flash = 0;
  int showEnd = -1; bool newEnd = false;
  int nbtn = 0;
};
static App A;
static Input I;
static char g_savePath[MAX_PATH] = "plannet.sav";
static bool g_saveOn = true;
static float gU = 1, gOx = 0, gOy = 0;

// ---------------------------------------------------------------- saving: found endings, sound, and the run as a list of actions
static void save() {
  if (!g_saveOn) return;
  char tmp[MAX_PATH + 8]; snprintf(tmp, sizeof tmp, "%s.tmp", g_savePath);
  FILE* f = fopen(tmp, "w");
  if (!f) return;
  fprintf(f, "PLANNET 1\nfound %u\nmute %d\n", A.found, g_mute ? 1 : 0);
  if (A.hasRun) { fprintf(f, "run %u %u %d", A.run.seed, A.run.found, (int)A.run.acts.size()); for (int a : A.run.acts) fprintf(f, " %d", a); fprintf(f, "\n"); }
  bool ok = fclose(f) == 0;
  if (ok) MoveFileExA(tmp, g_savePath, MOVEFILE_REPLACE_EXISTING);
}
static bool replay(Run& r, uint32_t seed, uint32_t found, const std::vector<int>& acts) {
  startRun(r, seed, found);
  std::string s; std::vector<Effect> fx;
  for (int a : acts) {
    if (r.ending >= 0) return false;
    if (a == ACT_LOOK) { if (!canLook(r)) return false; look(r); continue; }
    if (a < 0 || a >= (int)r.hand.size()) return false;
    play(r, a, s, fx);
    if (r.ageDone && r.ending < 0) turnAge(r, s, fx);
  }
  return r.ending < 0;
}
static void load() {
  FILE* f = fopen(g_savePath, "r");
  if (!f) return;
  char tag[32]; int ver = 0;
  if (fscanf(f, "%31s %d", tag, &ver) == 2 && !strcmp(tag, "PLANNET") && ver == 1) {
    while (fscanf(f, "%31s", tag) == 1) {
      if (!strcmp(tag, "found")) { if (fscanf(f, "%u", &A.found) != 1) break; A.found &= (1u << NEND) - 1; }
      else if (!strcmp(tag, "mute")) { int m = 0; if (fscanf(f, "%d", &m) != 1) break; g_mute = m != 0; }
      else if (!strcmp(tag, "run")) {
        unsigned seed, fnd; int n;
        if (fscanf(f, "%u %u %d", &seed, &fnd, &n) != 3 || n < 0 || n > 64) break;
        std::vector<int> acts(n); bool ok = true;
        for (int& a : acts) if (fscanf(f, "%d", &a) != 1) ok = false;
        Run r;
        if (ok && replay(r, seed, fnd, acts)) { A.run = r; A.hasRun = true; }
      }
    }
  }
  fclose(f);
}

// ---------------------------------------------------------------- moving between screens
static void go(Screen s) { A.scr = s; A.t = 0; A.focus = -1; A.hover = -1; A.fxHeard = 0; for (float& l : A.lift) l = 0; }
static void newRun(uint32_t seed) {
  startRun(A.run, seed, A.found); A.hasRun = true;
  A.wBang = A.wGal = A.wPlan = 0; A.fxA = 0; A.showEnd = -1; A.flyT = 9; A.flash = 0.8f;
  for (int i = 0; i < NSTAT; i++) A.shown[i] = (float)A.run.st[i];
  go(S_CHOOSE); save();
}
static void toEnding() {
  Run& r = A.run;
  A.newEnd = !((A.found >> r.ending) & 1);
  A.found |= 1u << r.ending;
  A.hasRun = false; A.showEnd = r.ending; A.fxA = 0;
  save();
  sndEnd(r.ending >= E_AHEAD || r.ending == E_WAKES || r.ending == E_GREEN);
  go(S_END);
}
static void choose(int slot) {
  if (slot < 0 || slot >= (int)A.run.hand.size()) return;
  const Card& c = CARDS[A.run.hand[slot]];
  A.oldHand = A.run.hand; A.flySlot = slot; A.flyT = 0;
  A.fx.clear();
  int age = A.run.age;
  play(A.run, slot, A.body, A.fx);
  A.head = c.name; A.pulseInk = c.tag;
  A.sub = "";
  sndPlay(c.tag);
  (void)age;
  if (A.run.ending >= 0) { toEnding(); return; }
  go(S_STORY); save();
}
static void nextFromStory() {
  if (!A.run.ageDone) { go(S_CHOOSE); return; }
  A.fx.clear();
  turnAge(A.run, A.body, A.fx);
  if (A.run.ending >= 0) { toEnding(); return; }
  A.head = AGES[A.run.age].name; A.sub = AGES[A.run.age].when;
  sndAge(); A.pulse = 0; A.pulseInk = 3;
  go(S_AGE);
}

// ---------------------------------------------------------------- widgets
static bool over(float x, float y, float w, float h) { return I.x >= x && I.x < x + w && I.y >= y && I.y < y + h; }
static bool button(float x, float y, float w, float h, const char* label, float size, bool primary = false, float alpha = 1) {
  int id = 100 + A.nbtn++;
  bool in = over(x, y, w, h), hot = (in && !A.keys) || (A.keys && A.focus == id);
  if (in && I.moved) A.keys = false;
  Col fill = primary ? PAPER : INK, ink = primary ? INK : PAPER;
  if (hot) { fill = primary ? GOLD : PAPER; ink = INK; }
  fill.a = alpha * (primary || hot ? 1.0f : 0.55f); ink.a = alpha;
  boxS(x, y, w, h, 6, fill);
  if (!primary && !hot) boxS(x, y, w, h, 6, withA(PAPER, 0.5f * alpha), 1.4f);
  text(x + w / 2, y + h / 2 - size * 0.545f, label, size, ink, 1);
  bool hit = alpha > 0.5f && ((in && I.click) || (hot && A.keys && I.enter));
  if (hit) { I.click = I.enter = false; sndClick(); }
  return hit;
}
// arrow keys move the focus through this frame's buttons (called after they're all drawn)
static void menuKeys(int first = 0) {
  int d = I.dy ? I.dy : I.dx;
  if (d && A.nbtn > 0) { int cur = A.focus >= 100 ? A.focus - 100 : (d > 0 ? first - 1 : first); A.focus = 100 + (cur + d + A.nbtn) % A.nbtn; A.keys = true; }
}

static Col tagCol(int t) { static const Col c[NTAG] = {RED, BLUE, {0.42f, 0.33f, 0.22f, 1}, {0.55f, 0.36f, 0.08f, 1}, {0.52f, 0.10f, 0.12f, 1}, VERD}; return c[t]; }
static void tagMark(int t, float x, float y, float r, Col c) {
  switch (t) {
    case T_FIRE: capS(x, y - r, x - r * .7f, y + r * .8f, 1, c); capS(x, y - r, x + r * .7f, y + r * .8f, 1, c); capS(x - r * .7f, y + r * .8f, x + r * .7f, y + r * .8f, 1, c); break;
    case T_WATER: capS(x, y + r, x - r * .7f, y - r * .8f, 1, c); capS(x, y + r, x + r * .7f, y - r * .8f, 1, c); capS(x - r * .7f, y - r * .8f, x + r * .7f, y - r * .8f, 1, c); break;
    case T_STONE: boxS(x - r * .8f, y - r * .8f, r * 1.6f, r * 1.6f, 1, c, 2); break;
    case T_SONG: ringS(x, y, r * .8f, 1, c); discS(x, y, r * .28f, c); break;
    case T_BLOOD: capS(x - r * .8f, y - r * .8f, x + r * .8f, y + r * .8f, 1.1f, c); capS(x + r * .8f, y - r * .8f, x - r * .8f, y + r * .8f, 1.1f, c); break;
    case T_TOOL: for (int i = 0; i < 3; i++) { float a = i * PI / 3; capS(x - cosf(a) * r, y - sinf(a) * r, x + cosf(a) * r, y + sinf(a) * r, 1, c); } break;
  }
}

static const float CW = 288, CH = 400;
// returns how far down the text reached, so the self test can check that everything fits
static float drawCard(int ci, float x, float y, bool hot, bool drawIt = true) {
  const Card& c = CARDS[ci];
  if (drawIt) {
    boxS(x + 5, y + 8, CW, CH, 10, {0, 0, 0, 0.45f});
    boxS(x, y, CW, CH, 10, hot ? Col{0.975f, 0.93f, 0.82f, 1} : PAPER);
    boxS(x + 7, y + 7, CW - 14, CH - 14, 6, withA(c.rk ? RED : INK, c.rk ? 0.9f : 0.75f), c.rk ? 2.2f : 1.5f);
    drawArt(c.art, x + 26, y + 18, 1.475f);
    capS(x + 20, y + 172, x + CW - 20, y + 172, 0.7f, withA(INK, 0.6f));
    Col tc = tagCol(c.tag);
    tagMark(c.tag, x + 28, y + 189, 7, tc);
    char b[40]; snprintf(b, 40, c.rk ? "%s rule" : "%s", TAG_NAME[c.tag]);
    text(x + 43, y + 179, b, 17, tc);
    float ns = std::min(29.0f, 29.0f * (CW - 40) / textW(c.name, 29));
    text(x + 20, y + 201 + (29 - ns) * 0.4f, c.name, ns, INK, 0, 0.02f);
  }
  float yy = y + 242;
  yy += para(x + 20, yy, c.desc, 20.5f, CW - 38, {0.16f, 0.17f, 0.21f, 1}, 0, 1.24f, 1 << 30, drawIt) + 9;
  float xx = x + 20;
  bool any = false;
  for (int s = 0; s < NSTAT; s++) if (c.d[s]) {
    std::string t = signedNum(c.d[s]) + " " + STAT_NAME[s];
    float w = textW(t.c_str(), 21);
    if (xx + w > x + CW - 16) { xx = x + 20; yy += 27; }
    if (drawIt) text(xx, yy, t.c_str(), 21, c.d[s] > 0 ? INK : RED, 0, 0.025f);
    xx += w + 14; any = true;
  }
  if (any) yy += 31;
  if (c.rk) yy += para(x + 20, yy, ruleText(c), 19, CW - 38, RED, 0, 1.22f, 1 << 30, drawIt);
  return yy - y;
}

static void drawGauges(const int* preview) {
  const Run& r = A.run;
  static const char* tip[NSTAT] = {
    "Ends the universe if it's at a red mark when an age ends.",
    "How well things hold together. Same red marks as Heat.",
    "Needs 5 by the end of The Worlds, or nothing ever lives.",
    "Needs 6 by the end of The Living, or nobody ever thinks.",
    "Quarrels. At 9 they wipe themselves out.",
    "What they can build. The big endings need a lot of it."};
  float x = 64, y = 158;
  int hovered = -1;
  for (int s = 0; s < NSTAT; s++, y += 58) {
    if (over(x - 10, y - 12, 390, 54)) hovered = s;
    int v = r.st[s], pv = preview ? preview[s] : v;
    text(x, y - 3, STAT_NAME[s], 25, PAPER);
    float shown = A.shown[s];
    for (int i = 0; i < 10; i++) {
      float px = x + 98 + i * 23.0f, py = y + 13;
      float fill = sat(shown - i);
      bool bad = ((s == HEAT || s == ORDER) && (i + 1 >= HIGH_END || i + 1 <= LOW_END)) || (s == STRIFE && i + 1 >= STRIFE_END);
      ringS(px, py, 7.5f, 0.7f, withA(bad ? REDL : PAPER, bad ? 0.9f : 0.45f));
      Col c = s == STRIFE ? REDL : s == HEAT ? GOLD : s == LIFE ? Col{0.48f, 0.72f, 0.55f, 1} : s == ORDER ? Col{0.66f, 0.78f, 0.84f, 1} : PAPER;
      if (fill > 0) discS(px, py, 6.6f * fill, (preview && i >= pv) ? withA(c, 0.35f) : c);
      if (preview && i >= v && i < pv) discS(px, py, 4.2f, withA(c, 0.55f + 0.4f * sinf(A.time * 6)));
      if (bad) capS(px - 6, py + 14, px + 6, py + 14, 1.2f, REDL);
    }
    int need = s == LIFE && r.age <= 2 ? GATE_LIFE : s == MIND && r.age <= 3 ? GATE_MIND : 0;
    if (need && !(preview ? false : v >= need)) {  // a small pointer under the pip you have to reach
      float px = x + 98 + (need - 1) * 23.0f, py = y + 26;
      capS(px, py, px - 4, py + 6, 1.1f, GOLD); capS(px, py, px + 4, py + 6, 1.1f, GOLD);
    }
    char b[16];
    if (preview && pv != v) snprintf(b, 16, "%+d", pv - v); else snprintf(b, 16, "%d", v);
    text(x + 98 + 233, y - 1, b, 22, preview && pv != v ? GOLD : withA(PAPER, 0.8f));
  }
  if (hovered >= 0) {
    float yy = 158 + hovered * 58.0f + 44;
    float h = para(0, 0, tip[hovered], 20, 330, PAPER, 0, 1.3f, 1 << 30, false);
    boxS(x - 12, yy, 366, h + 22, 6, {0.08f, 0.11f, 0.18f, 0.97f}); boxS(x - 12, yy, 366, h + 22, 6, withA(PAPER, 0.6f), 1.3f);
    para(x + 4, yy + 10, tip[hovered], 20, 334, PAPER);
  }
}
static void drawRules() {
  const Run& r = A.run;
  if (r.rules.empty()) return;
  float x = 1540, y = 50;
  text(x, y, "Rules you've made", 25, GOLD); y += 46;
  for (int ci : r.rules) {
    const Card& c = CARDS[ci];
    text(x, y, c.name, 23, PAPER); y += 30;
    y += para(x, y, ruleText(c), 19, 320, withA(PAPER, 0.75f)) + 14;
  }
}
static void drawTop() {
  const Run& r = A.run;
  bool turning = A.scr == S_AGE;
  text(64, 44, AGES[r.age].name, 42, PAPER, 0, 0.01f, turning ? (int)(A.t * 30) : 1 << 30);
  std::string sub = AGES[r.age].when;
  if (A.scr == S_CHOOSE && r.qs.size() > 1) { char b[24]; snprintf(b, 24, ", card %d of %d", r.qi + 1, (int)r.qs.size()); sub += b; }
  text(64, 100, sub.c_str(), 21, withA(PAPER, 0.75f));
}
static bool menuButton() { return button(64, 1002, 104, 42, "Menu", 21); }

static std::string effectText(const Effect& e) {
  std::string t;
  for (int s = 0; s < NSTAT; s++) if (e.d[s]) t += (t.empty() ? "" : ", ") + signedNum(e.d[s]) + " " + STAT_NAME[s];
  return t.empty() ? "nothing to repeat" : t;
}
// rule reactions flow along a line, pairs get a sentence each. Returns where it ends (drawIt false only measures)
static float drawEffects(const std::vector<Effect>& fx, float x, float y, float w, float start, bool drawIt = true) {
  float xx = x; bool line = false;
  for (int i = 0; i < (int)fx.size(); i++) {
    const Effect& e = fx[i];
    float a = sat((A.t - start - i * 0.35f) * 4);
    if (drawIt && a > 0 && i >= A.fxHeard) { A.fxHeard = i + 1; if (e.combo) sndCombo(); else sndReact(i); }
    std::string s = e.who + ": " + effectText(e);
    if (e.combo) {
      if (line) { y += 32; xx = x; line = false; }
      y += 6;
      y += para(x, y, e.text, 24, w, withA(GOLD, a), 0, 1.32f, 1 << 30, drawIt);
      if (drawIt) text(x, y, s.c_str(), 20, withA(PAPER, 0.8f * a));
      y += 34;
    } else {
      float tw = textW(s.c_str(), 21) + 20;
      if (line && xx + tw > x + w) { y += 32; xx = x; }
      if (drawIt) { discS(xx + 5, y + 14, 4, withA(REDL, a)); text(xx + 18, y, s.c_str(), 21, withA(PAPER, 0.9f * a)); }
      xx += tw + 28; line = true;
    }
  }
  return line ? y + 32 : y;
}

// ---------------------------------------------------------------- the screens
static uint32_t freshSeed() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return (uint32_t)c.QuadPart ^ GetTickCount(); }
static int countFound() { int n = 0; for (int i = 0; i < NEND; i++) n += (A.found >> i) & 1; return n; }

static void menuList(float y, bool paused) {
  float w = 340, x = 960 - w / 2;
  if (paused) { if (button(x, y, w, 50, "Keep going", 25, true)) A.pause = false; y += 60; }
  else if (A.hasRun) { if (button(x, y, w, 50, "Continue", 25, true)) { for (int i = 0; i < NSTAT; i++) A.shown[i] = (float)A.run.st[i]; go(S_CHOOSE); } y += 60; }
  if (button(x, y, w, 50, "New universe", 25, !paused && !A.hasRun)) { A.pause = false; newRun(freshSeed()); return; }
  y += 60;
  char b[48]; snprintf(b, 48, "Endings: %d of %d", countFound(), (int)NEND);
  if (button(x, y, w, 50, b, 25)) { A.bookFrom = A.scr; A.pause = false; go(S_BOOK); return; }
  y += 60;
  if (button(x, y, w / 2 - 5, 50, g_mute ? "Sound: off" : "Sound: on", 23)) { g_mute = !g_mute; save(); }
  if (button(x + w / 2 + 5, y, w / 2 - 5, 50, "Full screen", 23)) A.wantFull = true;
  y += 60;
  if (paused) { if (button(x, y, w, 50, "Title screen", 25)) { A.pause = false; go(S_TITLE); } }
  else if (button(x, y, w, 50, "Quit", 25)) A.quit = true;
}

static void scrTitle() {
  float a = sat(A.t * 1.2f);
  text(960, 562, "PLANNET", 146, withA(PAPER, a), 1, 0, 1 << 30, 7);
  text(960, 712, "You're the overseer of a new universe. Pick its rules and see who turns up.", 25, withA(PAPER, 0.85f * a), 1);
  menuList(770, false);
  menuKeys();
}

static float cardX(int i, int n) { float gap = 24; return 960 - (n * CW + (n - 1) * gap) / 2 + i * (CW + gap); }
static const float CARD_Y = 654;

static void scrChoose() {
  Run& r = A.run;
  int n = (int)r.hand.size();
  int prev = A.hover;
  if (!A.pause) {
    if (I.dx) { A.focus = A.focus < 0 || A.focus >= 100 ? (I.dx > 0 ? 0 : n - 1) : (A.focus + I.dx + n) % n; A.keys = true; }
    if (I.moved) A.keys = false;
    int h = -1;
    for (int i = 0; i < n; i++) if (over(cardX(i, n) - 8, CARD_Y - 20, CW + 16, CH + 40)) h = i;
    A.hover = A.keys ? (A.focus < 100 ? A.focus : -1) : h;
    if (A.hover != prev && A.hover >= 0) sndHover(A.hover);
  }
  int pv[NSTAT]; bool hasPv = false;
  if (A.hover >= 0 && r.qs[r.qi] != Q_FINAL) {
    Run c = r; std::string s; std::vector<Effect> f;
    play(c, A.hover, s, f);
    memcpy(pv, c.st, sizeof pv); hasPv = true;
  }
  drawTop(); drawGauges(hasPv ? pv : 0); drawRules();
  text(960, 577, QUESTIONS[r.qs[r.qi]].text, 35, withA(PAPER, sat(A.t * 3)), 1);
  if (r.picked.empty()) {
    para(64, 536, "Pick one card. It changes the numbers above. Red marks are the edge: if Heat or Order is on one when an age ends, so is the universe.", 20, 372, withA(GOLD, sat(A.t - 0.6f)));
  } else if (r.picked.size() == 1) {
    para(1540, 200, "Cards with a red border are rules. They stay for good, and react to the cards you play later.", 20, 316, withA(GOLD, sat(A.t - 0.6f)));
  }
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
    if ((i == A.hover) != (pass == 1)) continue;
    float k = easeOut((A.t - 0.05f - i * 0.08f) / 0.4f);
    if (r.looked && i < 3) k = 1;
    Xf keep = X;
    float up = A.lift[i], s = 1 + 0.045f * up;
    float cx = cardX(i, n) + CW / 2, cy = CARD_Y + CH / 2 + (1 - k) * 460 - up * 16;
    X = {keep.s * s, keep.x + keep.s * (cx - cx * s), keep.y + keep.s * (cy - cy * s), keep.a};
    drawCard(r.hand[i], cx - CW / 2, cy - CH / 2, i == A.hover);
    X = keep;
  }
  for (int i = 0; i < n && i < 8; i++) if (!A.pause && A.t > 0.05f + i * 0.08f && A.fxHeard <= i && !(r.looked && i < 3)) { A.fxHeard = i + 1; sndDeal(i); }
  if (A.pause) return;
  if (menuButton()) { A.pause = true; return; }
  if (canLook(r)) {
    char b[40]; snprintf(b, 40, "Look closer (%d left)", r.looks);
    if (button(1580, 1002, 276, 42, b, 21) || I.look) { look(r); save(); A.t = 0; A.fxHeard = 3; sndClick(); return; }
    text(1718, 966, "Shows every card for this question", 18, withA(PAPER, 0.7f), 1);
  }
  if (A.t > 0.3f) {
    if (I.num > 0 && I.num <= n) { choose(I.num - 1); return; }
    if (A.hover >= 0 && ((I.click && !A.keys) || (I.enter && A.keys))) { choose(A.hover); return; }
  }
}

static bool continueButton(const char* label, float doneAt) {
  bool fin = A.t >= doneAt;
  bool b = button(1246, 1002, 244, 46, label, 23, true);
  if (b || ((I.click || I.enter) && !A.pause)) {
    I.click = I.enter = false;
    if (!fin) { A.t = doneAt; return false; }
    return true;
  }
  return false;
}
static void scrStory() {
  drawTop(); drawGauges(0); drawRules();
  if (!A.pause && menuButton()) { A.pause = true; return; }
  float x = 430, w = 1060, y = 612;
  float a = sat((A.t - 0.35f) * 3);
  text(x, y, A.head.c_str(), 42, withA(PAPER, a)); y += 66;
  int rev = (int)((A.t - 0.45f) * 110);
  y += para(x, y, A.body, 28, w, PAPER, 0, 1.4f, std::max(0, rev)) + 18;
  float textEnd = 0.45f + A.body.size() / 110.0f;
  drawEffects(A.fx, x, y, w, textEnd);
  if (A.pause) return;
  if (continueButton("Continue", textEnd + A.fx.size() * 0.35f)) nextFromStory();
}
static void scrAge() {
  drawTop(); drawGauges(0); drawRules();
  if (!A.pause && menuButton()) { A.pause = true; return; }
  float x = 430, w = 1060, y = 606;
  text(x, y, A.head.c_str(), 60, withA(GOLD, sat(A.t * 2))); y += 92;
  int rev = (int)((A.t - 0.5f) * 110);
  y += para(x, y, A.body, 27, w, PAPER, 0, 1.38f, std::max(0, rev)) + 16;
  float textEnd = 0.5f + A.body.size() / 110.0f;
  drawEffects(A.fx, x, y, w, textEnd);
  if (A.pause) return;
  if (continueButton("Go on", textEnd + A.fx.size() * 0.35f)) go(S_CHOOSE);
}

static void endingPage(int e, const std::string& txt, const std::string& why, const char* above, float t) {
  float lx = 190, y = 640;
  text(lx, y, above, 22, withA(GOLD, sat(t - 1.0f))); y += 38;
  for (auto& l : wrap(ENDINGS[e].name, 60, 505)) { text(lx, y, l.c_str(), 60, withA(PAPER, sat(t - 1.0f))); y += 70; }
  y += 8;
  para(lx, y, ENDINGS[e].brief, 26, 460, withA(PAPER, 0.8f * sat(t - 1.6f)));
  float ry = 650;
  ry += para(720, ry, txt, 26, 1010, PAPER, 0, 1.4f, std::max(0, (int)((t - 1.6f) * 80))) + 18;
  if (!why.empty()) para(720, ry, why, 20, 1010, withA(FADED, sat(t - 2.4f)));
}
static void scrEnd() {
  char b[64]; snprintf(b, 64, A.newEnd ? "Ending %d of %d, and it's a new one" : "Ending %d of %d", A.run.ending + 1, (int)NEND);
  endingPage(A.run.ending, endingText(A.run), endingWhy(A.run), b, A.t);
  float a = sat(A.t - 2.0f);
  if (button(190, 1000, 230, 48, "New universe", 24, true, a)) { newRun(freshSeed()); return; }
  snprintf(b, 64, "Endings: %d of %d", countFound(), (int)NEND);
  if (button(434, 1000, 230, 48, b, 23, false, a)) { A.bookFrom = S_TITLE; go(S_BOOK); return; }
  if (I.esc) { go(S_TITLE); return; }
  if ((I.click || (I.enter && !A.keys)) && A.t < 6) A.t = 12;
  menuKeys();
}
static void scrShow() {
  Run r; r.world = "Tevel"; r.folk = "Shalu"; r.ending = A.showEnd; r.age = 5; r.flags = F_ARMS;
  char b[64]; snprintf(b, 64, "Ending %d of %d", A.showEnd + 1, (int)NEND);
  endingPage(A.showEnd, endingText(r), "", b, A.t);
  if (button(190, 1000, 230, 48, "Back", 24, true) || I.esc) { go(S_BOOK); return; }
  if (I.click && A.t < 6) A.t = 12;
  menuKeys();
}
static void scrBook() {
  boxS(-2000, -1000, 6000, 3000, 0, {INK.r, INK.g, INK.b, 0.90f * sat(A.t * 5)});
  char b[64]; snprintf(b, 64, "%d of %d endings found", countFound(), (int)NEND);
  text(110, 56, b, 48, PAPER);
  text(110, 118, "The ones you haven't seen come with a hint. Click one you have to see it again.", 22, withA(PAPER, 0.75f));
  const float gw = 326, gh = 190;
  int clicked = -1;
  for (int i = 0; i < NEND; i++) {
    float x = 110 + (i % 5) * (gw + 18), y = 176 + (i / 5) * (gh + 14);
    bool f = (A.found >> i) & 1;
    bool in = f && over(x, y, gw, gh) && !A.keys;
    if (f) {
      boxS(x, y, gw, gh, 8, in ? Col{0.975f, 0.93f, 0.82f, 1} : PAPER); boxS(x + 6, y + 6, gw - 12, gh - 12, 5, withA(INK, 0.7f), 1.4f);
      snprintf(b, 64, "%d", i + 1); text(x + gw - 22, y + 18, b, 20, withA(INK, 0.7f), 2);
      float yy = y + 44;
      for (auto& l : wrap(ENDINGS[i].name, 31, gw - 50)) { text(x + 22, yy, l.c_str(), 31, INK, 0, 0.01f); yy += 35; }
      para(x + 22, yy + 8, ENDINGS[i].brief, 20, gw - 44, {0.2f, 0.2f, 0.24f, 1});
      if (in && I.click) clicked = i;
    } else {
      boxS(x, y, gw, gh, 8, withA(PAPER, 0.35f), 1.3f);
      snprintf(b, 64, "%d", i + 1); text(x + gw - 22, y + 18, b, 20, withA(PAPER, 0.5f), 2);
      para(x + 22, y + 50, ENDINGS[i].hint, 21, gw - 44, withA(PAPER, 0.72f), 0, 1.34f);
    }
  }
  if (clicked >= 0) { sndClick(); A.showEnd = clicked; A.fxA = 0; go(S_SHOW); return; }
  if (button(110, 1006, 200, 48, "Back", 24, true) || I.esc) { A.showEnd = -1; go(A.bookFrom); return; }
  menuKeys();
}

// the card you chose shrinks into the middle of the universe while the others drop away
static void drawFlying(float dt) {
  if (A.flyT > 0.75f) return;
  float was = A.flyT;
  A.flyT += dt;
  int n = (int)A.oldHand.size();
  for (int i = 0; i < n; i++) {
    float k = sat(A.flyT / 0.6f), e = k * k * (3 - 2 * k);
    float cx = cardX(i, n) + CW / 2, cy = CARD_Y + CH / 2, s = 1, a = 1;
    if (i == A.flySlot) { cx = lerpf(cx, 960, e); cy = lerpf(cy - 22, 318, e); s = lerpf(1.045f, 0.06f, e * e); a = 1 - smooth01((k - 0.8f) / 0.2f); }
    else { cy += 520 * k * k; a = 1 - k; }
    if (a <= 0) continue;
    Xf keep = X;
    X = {keep.s * s, keep.x + keep.s * (cx - cx * s), keep.y + keep.s * (cy - cy * s), keep.a * a};
    drawCard(A.oldHand[i], cx - CW / 2, cy - CH / 2, false);
    X = keep;
  }
  if (was < 0.5f && A.flyT >= 0.5f) { A.pulse = 0; }
}

static void frame(float dt, float W, float H, CosmosPC& pc) {
  VO.clear();
  gU = std::min(W / 1920, H / 1080); gOx = (W - 1920 * gU) / 2; gOy = (H - 1080 * gU) / 2;
  X = {gU, gOx, gOy, 1};
  A.t += dt; A.time += dt; A.nbtn = 0;
  for (int i = 0; i < 8; i++) A.lift[i] += ((A.scr == S_CHOOSE && i == A.hover ? 1.0f : 0.0f) - A.lift[i]) * sat(dt * 14);

  Screen at = A.scr;
  bool playing = at == S_CHOOSE || at == S_STORY || at == S_AGE;
  if (I.esc && playing) { A.pause = !A.pause; I.esc = false; }
  Input saved = I;
  if (A.pause && playing) I = Input();
  switch (at) {
    case S_TITLE: scrTitle(); break;
    case S_CHOOSE: scrChoose(); break;
    case S_STORY: scrStory(); break;
    case S_AGE: scrAge(); break;
    case S_END: scrEnd(); break;
    case S_BOOK: scrBook(); break;
    case S_SHOW: scrShow(); break;
  }
  drawFlying(dt);
  if (A.pause && playing) {
    I = saved; A.nbtn = 0;
    boxS(-2000, -1000, 6000, 3000, 0, {INK.r, INK.g, INK.b, 0.80f});
    text(960, 270, "Paused", 60, PAPER, 1);
    text(960, 346, "This universe is saved. You can come back to it.", 24, withA(PAPER, 0.8f), 1);
    menuList(420, true);
    menuKeys();
  }

  // ---- what the universe should look like right now ----
  const Run& r = A.run;
  bool title = A.scr == S_TITLE || (A.scr == S_BOOK && A.bookFrom == S_TITLE), show = A.scr == S_SHOW, ended = A.scr == S_END;
  int fx = show || ended ? A.showEnd : -1;
  float st[NSTAT];
  for (int i = 0; i < NSTAT; i++) {
    A.shown[i] += ((float)r.st[i] - A.shown[i]) * sat(dt * 5);
    if (fabsf(A.shown[i] - r.st[i]) < 0.02f) A.shown[i] = (float)r.st[i];
    st[i] = A.shown[i];
  }
  int age = r.age; uint32_t fl = r.flags;
  float seed = (r.seed % 997) / 97.0f;
  float tb = 0, tg = 0, tp = 0, ts = 0.9f;
  if (title) { tg = 1; st[HEAT] = 5; st[ORDER] = 6; fl = 0; seed = 3.3f; }
  else if (show) {
    static const float sst[NSTAT] = {5, 5, 7, 8, 3, 8};
    memcpy(st, sst, sizeof st); fl = F_OCEAN | F_MOON; seed = 5.1f;
    if (fx <= E_CRYSTAL) { tb = fx == E_CRUNCH ? 0.0f : 0.7f; tg = fx == E_CRUNCH ? 0.7f : 0.0f; age = 1; if (fx == E_COLD) st[HEAT] = 1; if (fx == E_FLASH) st[HEAT] = 9; if (fx == E_CRYSTAL) st[ORDER] = 9; if (fx == E_NOISE) st[ORDER] = 1; }
    else { tp = 1; age = fx <= E_WAKES ? 3 : 6; if (fx == E_EMPTY) st[LIFE] = 1; if (fx == E_TIDY) st[STRIFE] = 8; }
  } else if (age == 0) { tb = 0.35f + 0.22f * r.qi + (r.ageDone ? 0.1f : 0); ts = 0.12f; }
  else if (age == 1) { tg = 1; ts = 0.6f; }
  else tp = 1;
  if (ended && r.ending <= E_CRYSTAL && age == 0) { tb = 1; }
  if (fx == E_EXIT || fx == E_NEW) tp = A.fxA > 0.45f ? 0.0f : tp;
  if (fx == E_FLASH || fx == E_CRYSTAL || fx == E_NOISE || fx == E_CRUNCH) { tb *= 1 - 0.8f * A.fxA; tg *= 1 - 0.6f * A.fxA; }
  float ease = sat(dt * 1.6f);
  A.wBang += (tb - A.wBang) * ease; A.wGal += (tg - A.wGal) * ease; A.wPlan += (tp - A.wPlan) * ease; A.starsA += (ts - A.starsA) * ease;
  if (fx >= 0) A.fxA = std::min(1.0f, A.fxA + dt / 4.0f); else A.fxA = std::max(0.0f, A.fxA - dt * 2);
  A.dim += ((title ? 0.55f : show || ended ? 0.88f : 0.80f) - A.dim) * sat(dt * 4);
  A.pulse = std::min(1.0f, A.pulse + dt / 1.5f);
  A.flash = std::max(0.0f, A.flash - dt * 0.7f);
  float sea = (fl & F_OCEAN) ? 0.95f : (fl & F_DESERT) ? 0.12f : (fl & F_CLOSE) ? 0.35f : 0.62f;
  A.sea += (sea - A.sea) * sat(dt * 3);
  A.cy += ((title ? 268.0f : 318.0f) - A.cy) * sat(dt * 3);
  A.side += ((A.scr == S_CHOOSE || A.scr == S_STORY || A.scr == S_AGE ? 1.0f : 0.0f) - A.side) * sat(dt * 4);

  memset(&pc, 0, sizeof pc);
  pc.a[0] = W; pc.a[1] = H; pc.a[2] = A.time; pc.a[3] = seed;
  pc.b[0] = gOx + 960 * gU; pc.b[1] = gOy + A.cy * gU; pc.b[2] = 400 * gU; pc.b[3] = A.flash;
  pc.c[0] = A.wBang; pc.c[1] = A.wGal; pc.c[2] = A.wPlan; pc.c[3] = smooth01(A.fxA);
  pc.d[0] = st[HEAT] / 10; pc.d[1] = st[ORDER] / 10; pc.d[2] = st[LIFE] / 10; pc.d[3] = st[MIND] / 10;
  pc.e[0] = st[STRIFE] / 10; pc.e[1] = st[CRAFT] / 10; pc.e[2] = (float)(fx >= 0 ? fx : 99); pc.e[3] = A.sea;
  pc.f[0] = (age <= 1 && (fl & F_HOLE)) ? -1.0f : (fl & F_MOON) ? 1.0f : (fl & F_MOON2) ? 2.0f : 0.0f;
  pc.f[1] = (fl & F_RING) ? 1.0f : 0; pc.f[2] = (fl & F_TWIN) ? 1.0f : 0; pc.f[3] = (fl & F_DWARF) ? 1.0f : 0;
  pc.g[0] = A.pulse; pc.g[1] = (float)A.pulseInk; pc.g[2] = A.starsA; pc.g[3] = A.dim;
  pc.h[0] = (float)(show ? 0 : r.cutKind); pc.h[1] = age >= 4 ? 1.0f : 0.0f; pc.h[2] = A.side;
  g_life = title ? 0.3f : playing || ended ? r.st[LIFE] / 10.0f : 0.4f;
  g_strife = title ? 0.0f : playing || ended ? r.st[STRIFE] / 10.0f : 0.0f;
  g_play = 1;
  I.click = I.enter = I.esc = I.look = I.moved = false; I.dx = I.dy = I.num = 0;
}
