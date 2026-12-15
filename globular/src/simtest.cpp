// Headless balance test: a bot plays GLOBULAR for a few simulated hours using the real game logic and prints a
// timeline. build.bat compiles and runs it only when obj\do_sim exists (it is a development tool, not the game).
#include "sim.h"
#include <chrono>

static void line(const Game& g, const char* what) {
  char a[32], b[32], c[32], t[32];
  fmtNum(g.gloss, a, 32); fmtNum(g.rate, b, 32); fmtNum(g.pearls, c, 32); fmtTime(g.playTime, t, 32);
  printf("%9s  gloss %8s  rate %8s/s  pearls %6s  ess %4.0f/%4.0f  d%d  pip %2d sq %d pig %2d ten %d fat %d sw %d heat %2d crit %2d echo %d  ag %d lu %d ac %d gw %d  globs %3d  core %.3g/%.3g %s\n",
         t, a, b, c, g.essence, g.essenceTotal, g.distills, g.ap[A_PIPETTE], g.ap[A_SQUEEZE], g.ap[A_PIGMENT], g.ap[A_TENSION],
         g.ap[A_FAT], g.ap[A_SWIRL], g.ap[A_HEAT], g.ap[A_CRIT], g.ap[A_ECHO], g.ap[A_SILVER], g.ap[A_GLOW], g.ap[A_ACIDP], g.ap[A_GRAV],
         (int)g.globs.size(), g.coreMass, g.coreGoal, what);
}

int main(int argc, char** argv) {
  setvbuf(stdout, 0, _IONBF, 0);
  double hours = argc > 1 ? atof(argv[1]) : 4.0;
  int maxStars = argc > 2 ? atoi(argv[2]) : 1;   // clusters to gather before stopping
  bool trials = argc > 3 && atoi(argv[3]) != 0;  // also play through the trials
  double flashes = 0, flashGloss = 0, etches = 0, amalgams = 0;
  Game g;
  g.rng.s = argc > 4 ? (uint32_t)atoi(argv[4]) : 12345;
  const float dt = 1.0f / 30.0f;
  Input in;
  double nextLog = 0, nextBuy = 0;
  int maxGlobs = 0;
  double sumGlobs = 0; long long frames = 0;
  bool ended = false;
  auto t0 = std::chrono::steady_clock::now();
  bool held = false;
  while (g.playTime < hours * 3600) {
    // bot input: an active player for the first minutes of each run, then a mostly idle one that still
    // catches motes and feeds the biggest drop now and then
    in = Input();
    bool active = g.runTime < 240 || fmod(g.playTime, 120.0) < 15;
    if (active && !g.ending) {
      float bx = 0, by = 0, bs = -1;
      for (auto& b : g.globs) if (b.kind == K_INK && b.s > bs && b.bloom < 0) { bs = b.s; bx = b.x; by = b.y; }
      if (bs < 0) { bx = 0; by = 200; }
      in.inDish = true; in.mx = bx; in.my = by; in.lmb = true; in.lmbPressed = !held;
      held = true;
    } else held = false;
    if (g.mote.on && g.mote.t > 2.0f) {
      in.inDish = true; in.mx = g.mote.x; in.my = g.mote.y; in.lmb = true; in.lmbPressed = true; held = false;
    }
    step(g, in, dt);
    frames++; sumGlobs += g.globs.size();
    if ((int)g.globs.size() > maxGlobs) maxGlobs = (int)g.globs.size();
    for (auto& e : g.ev) {
      if (e.type == EV_DISTILL) { char s[64]; snprintf(s, 64, "<< DISTILL +%.0f", e.val); line(g, s); }
      if (e.type == EV_ENDING) { line(g, "<< ENDING"); }
      if (e.type == EV_FLASH) { flashes++; flashGloss += e.val; }
      if (e.type == EV_ETCH) etches++;
      if (e.type == EV_AMALGAM) amalgams++;
    }
    if (g.ending && g.endingT > 20) { finishEnding(g); ended = true; line(g, "<< cluster gathered"); if (g.stars >= maxStars) break; }
    for (auto& b : g.globs) if (!(b.x == b.x) || !(b.s == b.s)) { printf("NaN glob!\n"); return 1; }
    if (!(g.gloss == g.gloss)) { printf("NaN gloss!\n"); return 1; }

    if (g.playTime >= nextBuy) {
      nextBuy = g.playTime + 0.5;
      // apparatus: cheapest affordable first
      for (int guard = 0; guard < 50; guard++) {
        int best = -1; double bc = 1e300;
        for (int i = 0; i < A_N; i++) {
          if (!apUnlocked(g, i) || g.ap[i] >= AP[i].max) continue;
          double c = apCost(g, i);
          if (c < bc) { bc = c; best = i; }
        }
        if (best < 0 || !buyAp(g, best)) break;
      }
      for (int i = 0; i < C_N; i++) buyCat(g, i);
      // formulae: reagents and memory first, then the core, ferment with the rest
      static const int pri[] = {F_MERC, F_STEADY, F_MEMORY, F_LUCI, F_SEED, F_ACID, F_INHERIT, F_CORE};
      for (int k : pri) {
        if (g.fo[k] >= FO[k].max || !foUnlocked(g, k)) continue;
        if (!buyFo(g, k)) { if (k == F_CORE || k == F_ACID || k == F_LUCI) break; }
      }
      bool saving = foUnlocked(g, F_CORE) && !g.fo[F_CORE];
      if (!saving || g.essence > foCost(g, F_CORE) * 4) while (buyFo(g, F_FERMENT)) {}
      // the constellation: cheapest first
      for (int guard = 0; guard < 20; guard++) {
        int best = -1; double bc = 1e300;
        for (int i = 0; i < N_N; i++) if (g.con[i] < CON[i].max && conCost(g, i) < bc) { bc = conCost(g, i); best = i; }
        if (best < 0 || !buyCon(g, best)) break;
        char s[64]; snprintf(s, 64, "<< star %s %d", CON[best].name, g.con[best]); line(g, s);
      }
      double e = essenceGain(g);
      bool trialOk = g.trial < 0 || g.runGloss >= g.trialGoal;
      if (trialOk && ((e >= std::max(1.0, g.essenceTotal * 0.3) && g.runTime > 240) || (e >= 1 && g.runTime > 1500))) {
        double rt = g.runTime;
        int was = g.trial, next = -1;
        if (trials && g.trial < 0 && trialsVisible(g))
          for (int t = 0; t < T_N && next < 0; t++) if (!trialDone(g, t)) next = t;
        if (next >= 0) startTrial(g, next); else distill(g);
        char s[120];
        snprintf(s, 120, "<< DISTILL +%.0f after %.0f min%s%s%s", e, rt / 60, was >= 0 ? " (trial done: " : "",
                 was >= 0 ? TRIAL[was].name : "", was >= 0 ? ")" : "");
        line(g, s);
        if (next >= 0) { snprintf(s, 120, "<< enter trial %s", TRIAL[next].name); line(g, s); }
      }
      if (g.trial >= 0 && g.runTime > 3600) {
        char s[80]; snprintf(s, 80, "<< gave up on trial %s", TRIAL[g.trial].name); line(g, s);
        abandonTrial(g);
      }
      for (auto& ev : g.ev) {
        if (ev.type == EV_BUY && ev.kind == TAB_FO && ev.a != F_FERMENT) { char s[64]; snprintf(s, 64, "<< formula %s %d", FO[ev.a].name, g.fo[ev.a]); line(g, s); }
        if (ev.type == EV_BUY && ev.kind == TAB_CAT) { char s[64]; snprintf(s, 64, "<< catalyst %s", CAT[ev.a].name); line(g, s); }
      }
      g.ev.clear();
    }
    if (g.playTime >= nextLog) { nextLog += g.playTime < 1200 ? 60 : 300; line(g, ""); }
  }
  auto t1 = std::chrono::steady_clock::now();
  line(g, ended ? "END (finished)" : "END (time limit)");
  printf("reactions: %.0f flashpoints (%.3g gloss), %.0f etchings, %.0f amalgams; stars %d (pts %d), trials 0x%x\n",
         flashes, flashGloss, etches, amalgams, g.stars, g.starPts, g.trialsDone);
  printf("avg globs %.0f, max %d, merges %.0f, blooms %.0f, motes %.0f, twins %.0f, golds %.0f, wall %.1fs\n",
         sumGlobs / frames, maxGlobs, g.merges, g.blooms, g.motes, g.twins, g.golds,
         std::chrono::duration<double>(t1 - t0).count());
  return 0;
}
