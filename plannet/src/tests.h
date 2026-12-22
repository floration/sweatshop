// Self tests, run by build.bat when obj\autotest exists. No window is shown and nothing touches the mouse or the screen:
// pictures are drawn offscreen into test_results\. Each line of obj\autotest is one part, and the parts run side by side:
//   sim    plays 84,000 universes with fourteen kinds of player and prints how they end
//   panel  makes sure the longest story panels fit      sound  renders a minute of audio and checks its level
//   cards  draws every card     pics  draws one universe from start to finish     ends  draws every ending
#pragma once
#include <atomic>
#include <mutex>
#include <thread>
#include "ui.h"

static FILE* g_log;
static int g_bad = 0;
static std::mutex g_logLock;
#define CHECK(ok, ...) do { if (!(ok)) { std::lock_guard<std::mutex> lk(g_logLock); if (++g_bad <= 40) { fprintf(g_log, "BAD: " __VA_ARGS__); fprintf(g_log, "\n"); } } } while (0)

static void checkText(const char* what, const std::string& s) {
  for (char c : s) if (c != '\n') CHECK((unsigned char)c < 128 && g_fontHas[(int)(unsigned char)c], "no letter for '%c' (%d) in %s", c, (unsigned char)c, what);
}

// style 0: any card at all. 1: avoids red marks like a person would. 2 and up: also leans toward one number
static int botPick(const Run& r, Rng& g, int style) {
  int n = (int)r.hand.size();
  if (style == 0 || r.qs[r.qi] == Q_FINAL) return g.i(n);
  int best = 0; float bs = -1e9f;
  for (int i = 0; i < n; i++) {
    Run c = r; std::string s; std::vector<Effect> f;
    play(c, i, s, f);
    float v = g.f() * 3;
    for (int k : {HEAT, ORDER}) { int d = abs(c.st[k] - 5); if (d >= 3) v -= (d - 2) * 2.5f; }
    if (style >= 2) v += (c.st[(style - 2) % 6] - r.st[(style - 2) % 6]) * (style >= 8 ? -1.6f : 1.6f);
    if (v > bs) { bs = v; best = i; }
  }
  return best;
}
static int botRun(Run& r, uint32_t seed, int style, bool randLook) {
  startRun(r, seed, 0);
  Rng g; g.seed(seed ^ 0xABCDEF);
  std::string s; std::vector<Effect> f;
  while (r.ending < 0) {
    if (randLook && canLook(r) && g.i(5) == 0) look(r);
    play(r, botPick(r, g, style), s, f);
    if (r.ageDone && r.ending < 0) turnAge(r, s, f);
    f.clear();
  }
  return r.ending;
}

static void shot(const char* name, int w, int h, float secs, Input in = Input()) {
  if (R.ext.width != (uint32_t)w || R.ext.height != (uint32_t)h) { vkDeviceWaitIdle(R.dev); makeFrameImage(w, h); }
  CosmosPC pc;
  int n = std::max(1, (int)(secs * 30));
  for (int i = 0; i < n; i++) { I = in; I.click = false; frame(1 / 30.0f, (float)w, (float)h, pc); }
  CHECK(VO.size() < MAXV, "too many vertices on %s: %d", name, (int)VO.size());
  if (!name[0]) return;
  char p[MAX_PATH]; snprintf(p, MAX_PATH, "test_results\\%s.png", name);
  renderFrame(pc, p);
}

static void testWriting() {  // every letter exists, every card fits its frame, every pair names real cards
  Run dummy; dummy.world = "Shaddara"; dummy.folk = "Halmba"; dummy.flags = F_ARMS;
  X = {1, 0, 0, 1};
  for (int i = 0; i < NCARD; i++) {
    const Card& c = CARDS[i];
    checkText(c.name, c.name); checkText(c.name, c.desc); checkText(c.name, expand(dummy, c.story));
    float h = drawCard(i, 0, 0, false, false);
    CHECK(h <= CH - 10, "card text too tall (%.0f): %s", h, c.name);
    if (c.q != Q_FINAL) CHECK(strlen(c.story) > 20, "no story: %s", c.name);
  }
  for (auto& k : COMBOS) {
    int f = 0;
    for (auto& c : CARDS) f += !strcmp(c.name, k.a) + !strcmp(c.name, k.b);
    CHECK(f == 2, "pair doesn't match two cards: %s + %s", k.a, k.b);
    checkText(k.a, expand(dummy, k.text));
  }
  int per[NQ] = {}; for (auto& c : CARDS) per[c.q]++;
  for (int i = 0; i < NQ; i++) {
    checkText("question", QUESTIONS[i].text);
    CHECK(textW(QUESTIONS[i].text, 35) < 1100, "question too wide: %s", QUESTIONS[i].text);
    CHECK(per[i] >= 3, "question %d has %d cards", i, per[i]);
  }
  for (int i = 0; i < NEND; i++) {
    for (int k = 0; k < (i == E_CUT ? 8 : 1); k++) {
      Run r = dummy; r.ending = i; r.cutKind = k & 3; r.age = k >= 4 ? 5 : 3;
      std::string t = endingText(r);
      checkText(ENDINGS[i].name, t);
      float h = para(0, 0, t, 26, 1010, PAPER, 0, 1.4f, 1 << 30, false);
      CHECK(h < 300, "ending text too tall (%.0f): %s", h, ENDINGS[i].name);
    }
    checkText("ending", ENDINGS[i].name); checkText("ending", ENDINGS[i].brief); checkText("ending", ENDINGS[i].hint);
  }
  for (int a = 0; a < NAGE; a++) { checkText("age", AGES[a].name); checkText("age", AGES[a].when); }
}

static void testSim() {
  static const char* sname[] = {"any card", "careful", "hot", "orderly", "lively", "clever", "violent", "crafty", "cold", "loose", "lifeless", "dull", "peaceful", "simple"};
  const int N = 6000, NS = 14;
  static int cnt[NS][NEND];
  std::atomic<int> next{0}, nfinal{0}, few{0};
  auto work = [&]() {
    for (int st; (st = next++) < NS;) for (int i = 0; i < N; i++) {
      Run r; cnt[st][botRun(r, 1000 + i * 7 + st * 100003, st, true)]++;
      if (CARDS[r.picked.back()].q == Q_FINAL) { nfinal++; if (r.hand.size() < 3) few++; }
      if (i >= 300) continue;
      checkText("why", endingWhy(r));
      Run b; replay(b, r.seed, 0, r.acts);
      CHECK(b.ending == r.ending && !memcmp(b.st, r.st, sizeof b.st), "replay differs for seed %u", r.seed);
      std::vector<int> cut(r.acts.begin(), r.acts.begin() + r.acts.size() / 2);
      CHECK(replay(b, r.seed, 0, cut), "half a run doesn't load, seed %u", r.seed);
    }
  };
  std::vector<std::thread> th;
  for (int i = 0; i < 4; i++) th.emplace_back(work);
  for (auto& t : th) t.join();
  fprintf(g_log, "How universes end (percent)\n%-10s", "");
  for (int e = 0; e < NEND; e++) fprintf(g_log, " %6.6s", ENDINGS[e].name + (strncmp(ENDINGS[e].name, "The ", 4) ? 0 : 4));
  fprintf(g_log, "\n");
  for (int st = 0; st < NS; st++) {
    fprintf(g_log, "%-10s", sname[st]);
    for (int e = 0; e < NEND; e++) fprintf(g_log, " %6.1f", cnt[st][e] * 100.0f / N);
    fprintf(g_log, "\n");
  }
  for (int e = 0; e < NEND; e++) { int t = 0; for (auto& c : cnt) t += c[e]; CHECK(t >= 60, "hard to reach: %s (%d of 84000)", ENDINGS[e].name, t); }
  fprintf(g_log, "last hands: %d, with fewer than 3 cards: %d\n", (int)nfinal, (int)few);
}

static void testPanel() {
  float tallest = 0;
  for (int i = 0; i < 20000; i++) {
    Run r; startRun(r, 5000000 + i, 0); Rng g; g.seed(i + 1);
    std::string s; std::vector<Effect> f;
    auto measure = [&](float base, float size, float lh) {
      tallest = std::max(tallest, drawEffects(f, 430, base + para(0, 0, s, size, 1060, PAPER, 0, lh, 1 << 30, false) + 18, 1060, 0, false));
    };
    while (r.ending < 0) {
      f.clear(); play(r, g.i((int)r.hand.size()), s, f);
      if (r.ending < 0) measure(678, 28, 1.4f);
      if (r.ageDone && r.ending < 0) { f.clear(); turnAge(r, s, f); if (r.ending < 0) { checkText("age text", s); measure(698, 27, 1.38f); } }
    }
  }
  fprintf(g_log, "tallest story panel ends at y = %.0f\n", tallest);
  CHECK(tallest <= 1000, "a story panel runs into the button");
}

static void testSound() {
  g_play = 1; g_life = 0.7f; g_strife = 0.3f; g_audioUp = true;
  static short buf[4410 * 2]; double sum = 0; int peak = 0, nn = 0;
  for (int i = 0; i < 600; i++) {
    if (i % 40 == 0) sndPlay(i / 40 % 6);
    if (i == 300) sndEnd(true);
    if (i == 400) g_strife = 0.8f;
    mixAudio(buf, 4410);
    for (short v : buf) { sum += (double)v * v; peak = std::max(peak, abs((int)v)); nn++; }
  }
  g_audioUp = false;
  fprintf(g_log, "sound: rms %.0f, peak %d of 32767\n", sqrt(sum / nn), peak);
  CHECK(peak > 3000 && peak < 28900, "sound level is off");
}

static void drawSheets() {
  makeFrameImage(1920, 1080);
  for (int p = 0; p * 12 < NCARD; p++) {
    VO.clear();
    for (int i = 0; i < 12 && p * 12 + i < NCARD; i++) drawCard(p * 12 + i, 20 + (i % 6) * 316.0f, 60 + (i / 6) * 500.0f, false);
    CosmosPC pc = {}; pc.a[0] = 1920; pc.a[1] = 1080; pc.b[0] = 960; pc.b[1] = 540; pc.b[2] = 400; pc.e[2] = 99; pc.g[0] = 1;
    char n[64]; snprintf(n, 64, "test_results\\cards%d.png", p); renderFrame(pc, n);
  }
}

static void drawRun() {
  shot("01_title", 1920, 1080, 3);
  newRun(77); shot("02_first", 1920, 1080, 2);
  { Input h; h.x = 960; h.y = 800; shot("03_hover", 1920, 1080, 1, h); }
  choose(1); shot("04_fly", 1920, 1080, 0.3f); shot("05_story", 1920, 1080, 5);
  Rng g; int pic = 6;
  for (uint32_t seed = 300; seed < 420; seed++) { Run r; if (botRun(r, seed, 5, false) >= E_AHEAD && r.picked.size() >= 19) { newRun(seed); g.seed(seed ^ 0xABCDEF); break; } }
  while (A.hasRun) {
    char nm[64];
    int pick = botPick(A.run, g, 5);
    if (A.run.qi == (int)A.run.qs.size() - 1) { snprintf(nm, 64, "%02d_age%d_hand", pic++, A.run.age); shot(nm, 1920, 1080, 1.5f); }
    choose(pick);
    if (A.scr == S_END) break;
    shot("", 1920, 1080, 1.0f);
    if (A.fx.size() >= 2) { snprintf(nm, 64, "%02d_react", pic++); shot(nm, 1920, 1080, 4.5f); }
    if (A.run.ageDone) { nextFromStory(); if (A.scr == S_END) break; snprintf(nm, 64, "%02d_age%d_turn", pic++, A.run.age); shot(nm, 1920, 1080, 4.5f); }
    go(S_CHOOSE);
  }
  if (A.scr == S_END) shot("30_end", 1920, 1080, 13);
  A.found = 0x5A3C5; go(S_BOOK); shot("31_book", 1920, 1080, 1);
  newRun(1234); look(A.run); shot("32_look", 1280, 720, 2);
  A.pause = true; shot("33_pause", 1280, 720, 1); A.pause = false;
  go(S_TITLE); shot("34_wide", 2560, 1080, 4); shot("35_tall", 1200, 1000, 2);
}
static void drawEnds() {
  for (int e = 0; e < NEND; e++) {
    A.wBang = A.wGal = A.wPlan = 0; A.fxA = 0; A.showEnd = e; A.found = (1u << NEND) - 1; go(S_SHOW);
    char nm[64]; snprintf(nm, 64, "e%02d", e); shot(nm, 1280, 720, 11);
  }
}

static int runTests(const char* arg) {
  while (*arg == ' ' || *arg == '=') arg++;
  std::string part = arg;
  while (!part.empty() && part.back() <= ' ') part.pop_back();
  g_log = fopen(("test_results\\log_" + part + ".txt").c_str(), "w");
  if (!g_log) return 2;
  audioBuffers();
  testWriting();
  X = {1, 0, 0, 1};
  if (part == "sim") testSim();
  if (part == "panel") testPanel();
  if (part == "sound") testSound();
  if (part == "cards") drawSheets();
  if (part == "pics") drawRun();
  if (part == "ends") drawEnds();
  fprintf(g_log, "%s: %s\n", part.c_str(), g_bad ? "PROBLEMS FOUND" : "ok");
  fclose(g_log);
  vkDeviceWaitIdle(R.dev);
  return g_bad ? 3 : 0;
}
