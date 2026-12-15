// GLOBULAR game logic: the dish simulation and the whole economy. Pure C++ (no Windows, no rendering), so the
// headless balance test can run it too. Distances are in dish units: the dish has radius 1000.
#pragma once
#include "base.h"
#include <time.h>

enum Kind { K_INK, K_MERC, K_LUCI, K_ACID, K_N };

static const float DISH = 1000.0f;   // dish radius
static const float R1 = 13.0f;       // radius of a size-1 drop
static const float MERGE_K = 0.72f;  // drops merge when closer than (ra+rb)*MERGE_K

struct Glob {
  float x, y, vx, vy;
  float s, r;     // size in drip units, radius in dish units
  int kind;
  bool gold, dead;
  float lit;      // seconds of luciferin glow left (ink that swallowed glow)
  float age;
  float bloom;    // <0: not blooming, else seconds into the bloom
  float wob;
};

// ---------------------------------------------------------------- upgrade tables
enum { A_PIPETTE, A_SQUEEZE, A_PIGMENT, A_TENSION, A_FAT, A_SWIRL, A_HEAT, A_CRIT, A_ECHO, A_SILVER, A_GLOW, A_ACIDP, A_GRAV, A_N };
enum { C_GILD, C_TWIN, C_MAGNET, C_PRESS, C_ROD, C_FLASK, C_LURE, C_OVERFLOW, C_CHAIN, C_SHEEN, C_PRISM, C_DELUGE, C_NACRE, C_N };
enum { F_FERMENT, F_STEADY, F_SEED, F_MERC, F_MEMORY, F_LUCI, F_INHERIT, F_ACID, F_CORE, F_N };
enum { N_LODESTAR, N_ARCHIVE, N_STARLIT, N_COMET, N_DEEP, N_SUPERNOVA, N_N };
enum { T_DRY, T_STILL, T_SMALL, T_DARK, T_N };
enum { TAB_AP, TAB_CAT, TAB_FO, TAB_NOTES, TAB_STAR, TAB_N };
static const int PIP_SLOTS = 24;  // pipette timers are kept per kind, so buying one kind never reshuffles another's

struct Def { const char* name; double base, grow; int max; };
static const Def AP[A_N] = {
  {"Pipette", 15, 1.55, 20},
  {"Squeeze Bulbs", 250, 3.6, 8},
  {"Pigment", 60, 3.0, 999},
  {"Surface Tension", 400, 4, 8},
  {"Fat Drops", 4000, 30, 4},
  {"Swirl", 2000, 5, 6},
  {"Heat Lamp", 1e4, 6, 10},
  {"Critical Mass", 2e4, 7, 10},
  {"Echo", 1e5, 8, 6},
  {"Silver Pipette", 1e6, 4, 6},
  {"Glow Pipette", 1e8, 4, 6},
  {"Acid Pipette", 1e10, 5, 4},
  {"Gravity Well", 1e13, 10, 8},
};
static const Def CAT[C_N] = {
  {"Gilded Drops", 15, 1, 1},  {"Twin Lens", 30, 1, 1},     {"Magnet Hand", 50, 1, 1},  {"Pearl Press", 100, 1, 1},
  {"Stirring Bead", 175, 1, 1}, {"Sealed Flask", 250, 1, 1}, {"Mote Lure", 375, 1, 1},   {"Overflow Rim", 550, 1, 1},
  {"Chain Bloom", 800, 1, 1},  {"Pearl Sheen", 1200, 1, 1}, {"Prism", 1800, 1, 1},      {"Deluge", 2500, 1, 1},
  {"Nacre", 4000, 1.6, 999},
};
static const Def FO[F_N] = {
  {"Ferment", 2, 2.0, 60},       {"Steady Hands", 2, 3, 4}, {"Seed Pearls", 3, 3, 3},
  {"Quicksilver", 3, 1, 1},      {"Pearl Memory", 10, 1, 1}, {"Luciferin", 15, 1, 1},
  {"Inheritance", 30, 3, 3},     {"Acid", 45, 1, 1},        {"Ignite the Core", 200, 1, 1},
};
// the constellation: bought with star points, earned by gathering clusters. Survives everything.
static const Def CON[N_N] = {
  {"Lodestar", 2, 2, 3}, {"Archive", 3, 2, 2}, {"Starlit Ink", 2, 1, 1},
  {"Comet", 1, 1, 1},    {"Deep Dish", 2, 2, 2}, {"Supernova", 4, 1, 1},
};
static const int STARS_PER_CLUSTER = 3;
// trials: a run with a twist, entered by distilling into it. Distill again from inside it for a reward that lasts.
struct TrialDef { const char* name; const char* rule; const char* reward; };
static const TrialDef TRIAL[T_N] = {
  {"Dry Hands", "You cannot drip by hand. Only pipettes.", "Every pipette drips 15% faster"},
  {"Still Water", "No stirring, no Swirl, no stirring bead.", "Twin merges pay one multiple more"},
  {"Shallow Dish", "The dish holds only 120 drops.", "The dish holds 250 more drops"},
  {"Lights Out", "No motes drift through.", "Motes come 25% more often; frenzy lasts 45s"},
};
static const double TRIAL_UNLOCK_DISTILLS = 3;
static const double TRIAL_GOAL_MUL = 100;  // a trial is won by earning 100x the gloss of the run it replaced

enum {
  O_MERGE, O_TWIN, O_BLOOM, O_GARDEN, O_COMBO, O_G3, O_G6, O_G9, O_G12, O_G15, O_DISTILL, O_DISTILL5, O_MOTES,
  O_PALETTE, O_CORE, O_GLOBULAR, O_MIDAS, O_HANDFED, O_FLASH, O_ETCH, O_TRIAL, O_N
};
static const char* OBS_NAME[O_N] = {
  "First Contact", "Twins", "First Bloom", "Garden", "Resonance", "Puddle", "Pond", "Lake", "Sea", "Ocean",
  "Distiller", "Alchemist", "Mote Catcher", "Full Palette", "Event Horizon", "Globular", "Midas", "Hand-fed",
  "Flashpoint", "Etching", "Trial by Fire"};
static const char* OBS_DESC[O_N] = {
  "Two drops became one", "Merge two drops of equal size", "Grow a drop to critical mass", "100 blooms",
  "Reach a chain of 30", "1,000 gloss earned", "1M gloss earned", "1B gloss earned", "1T gloss earned",
  "1Qa gloss earned", "Distill once", "Distill five times", "Catch 10 motes", "Unlock every reagent",
  "Ignite the core", "Gather the cluster", "100 gilded merges", "Drip 1,000 drops by hand",
  "Let acid touch something glowing", "Let acid split quicksilver", "Complete a trial"};

enum { EV_DRIP, EV_MERGE, EV_BLOOM, EV_ACID, EV_ABSORB, EV_MOTE_ON, EV_MOTE, EV_BUY, EV_DISTILL, EV_OBS, EV_FULL,
       EV_ENDING, EV_TOAST, EV_FLASH, EV_AMALGAM, EV_ETCH, EV_TRIAL };
enum { MO_FRENZY, MO_DOWNPOUR, MO_WINDFALL, MO_PEARLS, MO_BLOOMS };
struct Ev { int type; float x, y; double val; float s; int kind, a, b; };

struct Input {
  bool inDish = false;           // cursor over the dish (not the panel)
  float mx = 0, my = 0;          // cursor in dish units
  float mvx = 0, mvy = 0;        // cursor velocity, dish units / s
  bool lmb = false, lmbPressed = false, rmb = false;
};

struct Mote { bool on; float x, y, vx, vy, t, life; };

struct Game {
  // persistent
  double gloss = 0, pearls = 0, essence = 0, essenceTotal = 0;
  double runGloss = 0, lifeGloss = 0, runPearls = 0;
  int ap[A_N] = {}, cat[C_N] = {}, fo[F_N] = {};
  int distills = 0, stars = 0;
  int starPts = 0, con[N_N] = {};
  int trial = -1; uint32_t trialsDone = 0; double trialGoal = 0;  // a trial is won by matching the run it replaced
  double blooms = 0, merges = 0, twins = 0, golds = 0, manualDrips = 0, motes = 0, totalDrips = 0;
  int bestCombo = 0;
  uint32_t obs = 0;
  double playTime = 0, runTime = 0;
  double coreMass = 0, coreGoal = 6e5;
  int tut = 0;
  double rate = 0;      // gloss per second, 10 s average
  double baseRate = 0;  // the same without frenzy (offline gains and windfalls use this)
  long long savedAt = 0;  // newest save timestamp seen, so moving the clock back and forth can't farm offline gains
  // dish
  std::vector<Glob> globs;
  float pipT[K_N * PIP_SLOTS] = {}, pipFlash[K_N * PIP_SLOTS] = {};
  float manualAcc = 0;
  int combo = 0; double lastMergeT = -10;
  float frenzyT = 0, downpourT = 0;
  Mote mote = {};
  float moteTimer = 90;
  bool ending = false; float endingT = 0;
  double bucket[10] = {}, bucketB[10] = {}; int bi = 0, bucketN = 0; float bucketT = 0; double acc = 0, accB = 0;
  float tutT = 0, stirTotal = 0;
  float rodX = 0, rodY = 0, rodVX = 0, rodVY = 0; double rodPhase = 0;
  bool full = false; float fullT = 0;
  double t = 0;
  Rng rng;
  std::vector<Ev> ev;
  double offlineGain = 0; double offlineSecs = 0;
};

// ---------------------------------------------------------------- derived numbers
static double costOf(const Def& d, int lvl) { return d.base * pow(d.grow, lvl); }
static int pipettes(const Game& g, int kind) {
  switch (kind) {
    case K_INK: return g.ap[A_PIPETTE];
    case K_MERC: return g.fo[F_MERC] ? g.ap[A_SILVER] : 0;
    case K_LUCI: return g.fo[F_LUCI] ? g.ap[A_GLOW] : 0;
    default: return g.fo[F_ACID] ? g.ap[A_ACIDP] : 0;
  }
}
static int pipetteTotal(const Game& g) { int n = 0; for (int k = 0; k < K_N; k++) n += pipettes(g, k); return n; }
static float pipInterval(const Game& g, int kind) {
  static const float base[K_N] = {2.4f, 4.0f, 4.5f, 5.5f};
  return base[kind] * powf(0.85f, (float)g.ap[A_SQUEEZE]) * (((g.trialsDone >> T_DRY) & 1) ? 0.85f : 1.0f);
}
static bool trialDone(const Game& g, int t) { return (g.trialsDone >> t) & 1; }
static bool inTrial(const Game& g, int t) { return g.trial == t; }
static int dripSize(const Game& g) { return 1 + g.ap[A_FAT]; }
static int manualSize(const Game& g) { return dripSize(g) + (g.cat[C_DELUGE] ? 1 : 0); }
static float manualRate(const Game& g) { return g.cat[C_DELUGE] ? 16.0f : 7.0f; }
static float tensionFac(const Game& g) { return 0.35f + 0.22f * g.ap[A_TENSION]; }
static float tensionStr(const Game& g) { return 25.0f + 50.0f * g.ap[A_TENSION]; }
static float swirlAcc(const Game& g) { return inTrial(g, T_STILL) ? 0.0f : 22.0f * g.ap[A_SWIRL]; }
static float heatSigma(const Game& g) { return 55.0f + 35.0f * g.ap[A_HEAT]; }
static int critSize(const Game& g) { return 24 + 12 * g.ap[A_CRIT]; }
static float comboWindow(const Game& g) { return 0.6f + 0.15f * g.ap[A_ECHO]; }
static int comboCap(const Game& g) { return 25 + 15 * g.ap[A_ECHO]; }
static float comboMul(const Game& g) { return 1.0f + 0.02f * (float)std::min(g.combo, comboCap(g)); }
static double twinMul(const Game& g) { return (g.cat[C_TWIN] ? 3.0 : 2.0) + (trialDone(g, T_STILL) ? 1.0 : 0.0); }
static int globCap(const Game& g) {
  if (inTrial(g, T_SMALL)) return 120;
  return (g.cat[C_OVERFLOW] ? 900 : 500) + 300 * g.con[N_DEEP] + (trialDone(g, T_SMALL) ? 250 : 0);
}
static float frenzyDur(const Game& g) { return trialDone(g, T_DARK) ? 45.0f : 30.0f; }
static double pigmentBase(const Game& g) { return g.cat[C_PRISM] ? 1.6 : 1.5; }
static int obsCount(const Game& g) { int n = 0; for (int i = 0; i < O_N; i++) n += (g.obs >> i) & 1; return n; }
static double kindValue(int k) { static const double v[K_N] = {1.0, 8.0, 1.5, 1.0}; return v[k]; }
static double kindPearls(int k) { static const double v[K_N] = {1.0, 3.0, 1.0, 0.0}; return v[k]; }
static double kindCore(int k) { static const double v[K_N] = {1.0, 6.0, 2.0, 0.5}; return v[k]; }
static float moteLife(const Game& g) { return g.cat[C_LURE] ? 20.0f : 12.0f; }

// everything that multiplies gloss, except per-merge bonuses
static double valueMult(const Game& g, bool withFrenzy = true) {
  double m = pow(pigmentBase(g), g.ap[A_PIGMENT]);
  m *= 1.0 + 0.15 * g.ap[A_HEAT];
  m *= 1.0 + 0.10 * g.essenceTotal;
  m *= pow(2.0, g.fo[F_FERMENT]);
  m *= 1.0 + 0.03 * obsCount(g);
  if (g.cat[C_SHEEN]) m *= 1.0 + 0.01 * std::min(g.pearls, 1000.0);
  m *= pow(1.25, g.cat[C_NACRE]);
  m *= pow(5.0, g.stars);
  if (withFrenzy && g.frenzyT > 0) m *= 7.0;
  return m;
}
// Essence grows with the square of the run's order of magnitude, so it can never run away: 1e10 gloss -> 3,
// 1e12 -> 19, 1e15 -> 66, 1e20 -> 203.
static double essenceFor(double runGloss) {
  if (runGloss < 1e10) return 0;
  double L = log10(runGloss) - 9.0;
  return floor(1.5 * L * L + 2.0 * L + 1e-9);
}
static double nextEssenceAt(double runGloss) {
  double e = std::max(3.0, essenceFor(runGloss) + 1);
  return pow(10.0, 9.0 + (-2.0 + sqrt(4.0 + 6.0 * e)) / 3.0);
}
// what distilling right now would pay (Lodestar adds half again per level)
static double essenceGain(const Game& g) {
  double e = essenceFor(g.runGloss);
  return e < 1 ? 0 : floor(e * (1.0 + 0.5 * g.con[N_LODESTAR]) + 1e-9);
}
static bool coreOn(const Game& g) { return g.fo[F_CORE] > 0; }
static float coreRadius(const Game& g) {
  double k = log10(1 + g.coreMass) / log10(1 + g.coreGoal);
  return 55.0f + 75.0f * (float)clampd(k, 0, 1);
}
static int reagentsOwned(const Game& g) { return 1 + (g.fo[F_MERC] > 0) + (g.fo[F_LUCI] > 0) + (g.fo[F_ACID] > 0); }

// ---------------------------------------------------------------- availability / visibility
static bool apUnlocked(const Game& g, int i) {
  if (i == A_SILVER) return g.fo[F_MERC] > 0;
  if (i == A_GLOW) return g.fo[F_LUCI] > 0;
  if (i == A_ACIDP) return g.fo[F_ACID] > 0;
  if (i == A_GRAV) return g.fo[F_CORE] > 0;
  return true;
}
// every cluster gathered makes the next core hungrier: it counts what it eats x(1 + clusters)
static double coreWeightMul(const Game& g) { return (1.0 + 0.5 * g.ap[A_GRAV]) * (1.0 + g.stars); }
static bool apVisible(const Game& g, int i) {
  if (!apUnlocked(g, i)) return false;
  if (g.ap[i] > 0 || i == A_PIPETTE) return true;
  return g.runGloss >= AP[i].base * 0.3 || g.gloss >= AP[i].base * 0.3;
}
static bool catTabVisible(const Game& g) { return g.blooms > 0 || g.pearls > 0 || g.distills > 0; }
static bool foTabVisible(const Game& g) { return g.distills > 0 || g.lifeGloss >= 2e5; }
static bool foUnlocked(const Game& g, int i) {
  if (i == F_LUCI) return g.fo[F_MERC] > 0;
  if (i == F_ACID) return g.fo[F_LUCI] > 0;
  if (i == F_CORE) return g.fo[F_ACID] > 0;
  return true;
}
static double apCost(const Game& g, int i) { return costOf(AP[i], g.ap[i]); }
static double catCost(const Game& g, int i) { return costOf(CAT[i], g.cat[i]); }
static double foCost(const Game& g, int i) { return costOf(FO[i], g.fo[i]); }
static double conCost(const Game& g, int i) { return costOf(CON[i], g.con[i]); }
static bool starTabVisible(const Game& g) { return g.stars > 0 || g.starPts > 0; }
static bool trialsVisible(const Game& g) { return g.distills >= TRIAL_UNLOCK_DISTILLS || g.trialsDone || g.trial >= 0; }

static void emit(Game& g, int type, float x = 0, float y = 0, double val = 0, float s = 0, int kind = 0, int a = 0, int b = 0) {
  if (g.ev.size() < 4000) g.ev.push_back({type, x, y, val, s, kind, a, b});
}

// countRate: false for lump sums (windfalls, offline gains) so they never feed the income average they are based on
static void earn(Game& g, double v, bool countRate = true) {
  if (!(v > 0) || !(v < 1e300)) return;  // also rejects NaN and inf
  if (v > 1e290) v = 1e290;
  g.gloss = std::min(g.gloss + v, 1e300); g.runGloss = std::min(g.runGloss + v, 1e300); g.lifeGloss = std::min(g.lifeGloss + v, 1e300);
  if (countRate) { g.acc += v; g.accB += g.frenzyT > 0 ? v / 7.0 : v; }
}
static void earnPearls(Game& g, double p) {
  if (!(p > 0)) return;
  g.pearls += p; g.runPearls += p;
}

// ---------------------------------------------------------------- dish
static Glob makeGlob(Game& g, float x, float y, float s, int kind) {
  Glob b = {};
  b.x = x; b.y = y; b.s = s; b.r = R1 * sqrtf(s); b.kind = kind;
  b.vx = g.rng.n() * 20; b.vy = g.rng.n() * 20;
  b.bloom = -1; b.wob = g.rng.f() * TAU;
  float d = sqrtf(x * x + y * y), lim = DISH - 15 - b.r;
  if (d > lim) { b.x = x / d * lim; b.y = y / d * lim; }
  return b;
}

static bool drip(Game& g, float x, float y, float s, int kind, bool manual) {
  if ((int)g.globs.size() >= globCap(g)) {
    if (!g.full) emit(g, EV_FULL);
    g.full = true; g.fullT = 1.0f;
    return false;
  }
  Glob b = makeGlob(g, x, y, s, kind);
  if (kind == K_INK && g.cat[C_GILD] && g.rng.f() < 0.03f) b.gold = true;
  g.globs.push_back(b);
  g.totalDrips += 1;
  if (manual) g.manualDrips += 1;
  emit(g, EV_DRIP, b.x, b.y, 0, s, kind, manual ? 1 : 0);
  return true;
}

// where pipette i sits (angle) and what it drips
struct Pip { float ang; int kind, slot; };  // slot: index among pipettes of the same kind (keys its timer)
static int pipetteLayout(const Game& g, Pip* out, int maxN) {
  int counts[K_N], n = 0;
  for (int k = 0; k < K_N; k++) counts[k] = pipettes(g, k);
  int total = 0; for (int k = 0; k < K_N; k++) total += counts[k];
  if (total > maxN) total = maxN;
  // interleave kinds round the rim so reagents are spread out
  int used[K_N] = {};
  for (int i = 0; i < total; i++) {
    int best = K_INK; float bestFrac = 2;
    for (int k = 0; k < K_N; k++) {
      if (used[k] >= counts[k]) continue;
      float frac = (used[k] + 0.5f) / counts[k];
      if (frac < bestFrac) { bestFrac = frac; best = k; }
    }
    out[n].slot = std::min(used[best], PIP_SLOTS - 1);
    used[best]++;
    out[n].ang = -PI * 0.5f + TAU * i / (float)total + 0.35f;
    out[n].kind = best;
    n++;
  }
  return n;
}

static void checkObs(Game& g, int o) {
  if (g.obs & (1u << o)) return;
  g.obs |= 1u << o;
  emit(g, EV_OBS, 0, 0, 0, 0, 0, o);
}

static void mergeInto(Game& g, Glob& A, Glob& B) {  // B joins A
  Glob& big = A.s >= B.s ? A : B;
  Glob& small = A.s >= B.s ? B : A;
  double sSmall = small.s, sBig = big.s;
  int kind = big.kind;
  bool twin = sSmall / sBig >= 0.75;
  bool gold = A.gold || B.gold;
  double V = valueMult(g);
  double gain = V * sSmall * kindValue(kind);
  if (twin) gain *= twinMul(g);
  if (gold) gain *= 10.0;
  if (g.t - g.lastMergeT < comboWindow(g)) g.combo++; else g.combo = 1;
  g.lastMergeT = g.t;
  if (g.combo > g.bestCombo) g.bestCombo = g.combo;
  gain *= comboMul(g);
  earn(g, gain);
  g.merges += 1;
  if (twin) g.twins += 1;
  if (gold) g.golds += 1;
  // luciferin: ink that swallows glow lights up; glow that swallows ink stays glow
  float lit = std::max(A.lit, B.lit);
  if (kind == K_INK && small.kind == K_LUCI) lit += 5.0f + 4.0f * sqrtf((float)sSmall);
  float ns = (float)(sSmall + sBig);
  float nx = (A.x * A.s + B.x * B.s) / ns, ny = (A.y * A.s + B.y * B.s) / ns;
  float nvx = (A.vx * A.s + B.vx * B.s) / ns, nvy = (A.vy * A.s + B.vy * B.s) / ns;
  float bloom = std::max(A.bloom, B.bloom);
  Glob& keep = A;
  keep.x = nx; keep.y = ny; keep.vx = nvx; keep.vy = nvy; keep.s = ns; keep.r = R1 * sqrtf(ns);
  keep.kind = kind; keep.gold = false; keep.lit = std::min(lit, 40.0f); keep.bloom = bloom;
  keep.age = std::max(keep.age, 0.2f);
  B.dead = true;
  emit(g, EV_MERGE, nx, ny, gain, ns, kind, twin ? 1 : 0, gold ? 1 : 0);
}

static double acidValue(Game& g, const Glob& t) {
  double s = t.s;
  return valueMult(g) * s * (log2(std::max(s, 1.0)) + 1.0) * 2.0 * kindValue(t.kind) * (t.gold ? 10.0 : 1.0);
}

static void dissolve(Game& g, Glob& acid, Glob& t) {
  double s = t.s;
  double gain = acidValue(g, t);
  earn(g, gain);
  emit(g, EV_ACID, t.x, t.y, gain, t.s, t.kind);
  t.dead = true;
  acid.s -= (float)(s * 0.5);
  if (acid.s < 0.6f) acid.dead = true; else acid.r = R1 * sqrtf(acid.s);
}

static void burst(Game& g, Glob& b) {
  double p = (1.0 + std::max(0.0, b.s - 24.0) / 60.0) * kindPearls(b.kind) * (g.cat[C_PRESS] ? 2.0 : 1.0) * (g.con[N_SUPERNOVA] ? 3.0 : 1.0);
  earnPearls(g, p);
  double gain = valueMult(g) * b.s * 2.0 * kindValue(b.kind);
  if (b.kind != K_ACID) earn(g, gain);
  g.blooms += 1;
  emit(g, EV_BLOOM, b.x, b.y, p, b.s, b.kind, 0, 0);
  b.dead = true;
  // shockwave
  float R = b.r * 3.5f;
  for (auto& o : g.globs) {
    if (o.dead || &o == &b) continue;
    float dx = o.x - b.x, dy = o.y - b.y, d = sqrtf(dx * dx + dy * dy);
    if (d < R && d > 1e-3f) { float k = 420.0f * (1 - d / R); o.vx += dx / d * k; o.vy += dy / d * k; }
  }
  // daughters
  int n = g.cat[C_CHAIN] ? 9 : 6;
  float ds = g.cat[C_CHAIN] ? 2.0f : 1.0f;
  float x = b.x, y = b.y, r = b.r;
  int kind = b.kind;
  for (int i = 0; i < n; i++) {
    float a = TAU * i / n + g.rng.f() * 0.5f;
    Glob d = makeGlob(g, x + cosf(a) * r * 0.6f, y + sinf(a) * r * 0.6f, ds, kind);
    d.vx = cosf(a) * 260; d.vy = sinf(a) * 260; d.age = 0.3f;
    if (i == 0 && g.con[N_SUPERNOVA] && kind == K_INK) d.gold = true;
    g.globs.push_back(d);
  }
}

static void moteEffect(Game& g) {
  float roll = g.rng.f();
  int e = roll < 0.35f ? MO_FRENZY : roll < 0.60f ? MO_DOWNPOUR : roll < 0.80f ? MO_WINDFALL : roll < 0.90f ? MO_PEARLS : MO_BLOOMS;
  double val = 0;
  switch (e) {
    case MO_FRENZY: g.frenzyT = frenzyDur(g); break;
    case MO_DOWNPOUR: g.downpourT = 20; break;
    case MO_WINDFALL:
      val = std::max(g.baseRate * 60.0, valueMult(g, false) * 60.0) * (g.con[N_COMET] ? 3.0 : 1.0);
      earn(g, val, false);
      break;
    case MO_PEARLS: val = std::max(3.0, floor(g.runPearls * 0.15)); earnPearls(g, val); break;
    case MO_BLOOMS: {
      int c = critSize(g);
      for (auto& b : g.globs) if (!b.dead && b.kind != K_ACID && b.s >= c * 0.35f && b.bloom < 0) b.bloom = 0;
    } break;
  }
  g.motes += 1;
  emit(g, EV_MOTE, g.mote.x, g.mote.y, val, 0, 0, e);
  g.mote.on = false;
}

// ---------------------------------------------------------------- reagent reactions
// Flashpoint: acid touching something that glows (luciferin, or ink lit by it) detonates and eats everything
// soluble nearby at once.
static void flashpoint(Game& g, Glob& acid, Glob& t) {
  float cx = t.x, cy = t.y;
  float R = std::max(140.0f, t.r * 4.5f);
  double total = 0; int n = 0;
  for (auto& o : g.globs) {
    if (o.dead || o.kind == K_MERC || &o == &acid) continue;
    float dx = o.x - cx, dy = o.y - cy;
    if (dx * dx + dy * dy > R * R) continue;
    total += acidValue(g, o);
    o.dead = true; n++;
  }
  acid.dead = true;
  earn(g, total);
  emit(g, EV_FLASH, cx, cy, total, R, K_LUCI, n);
  checkObs(g, O_FLASH);
}
// Amalgam: quicksilver brushing a gilded ink drop takes the gilding (and its x10) for itself.
static void amalgam(Game& g, Glob& merc, Glob& ink) {
  merc.gold = true; ink.gold = false;
  emit(g, EV_AMALGAM, merc.x, merc.y, 0, merc.s, K_MERC);
}
// Etching: acid touching a big quicksilver drop is spent splitting it into twins (which pay x8 when they rejoin).
struct Split { int idx; };
static std::vector<Split> s_splits;

static bool miscible(int a, int b) {
  if (a == b) return true;
  return (a == K_INK && b == K_LUCI) || (a == K_LUCI && b == K_INK);
}

static void finishEnding(Game& g) {
  g.ending = false; g.endingT = 0;
  g.stars++;
  g.starPts += STARS_PER_CLUSTER;
  g.coreMass = 0; g.coreGoal *= 3;
  g.globs.clear();
}

static std::vector<int> s_order;
static std::vector<float> s_lo;

// one sweep-and-prune pass over all pairs; returns whether anything merged. mergesOnly: no forces or reactions.
static bool pairPass(Game& g, float dt, bool mergesOnly) {
  int n = (int)g.globs.size();
  bool merged = false;
  float tf = tensionFac(g), ts = tensionStr(g);
  if ((int)s_lo.size() < n) s_lo.resize(n);
  s_order.resize(n);
  for (int i = 0; i < n; i++) {
    s_order[i] = i;
    const Glob& b = g.globs[i];
    s_lo[i] = b.x - b.r * (1.3f + tf) - 4;
  }
  std::sort(s_order.begin(), s_order.end(), [](int a, int b) { return s_lo[a] < s_lo[b]; });
  for (int ii = 0; ii < n; ii++) {
    int i = s_order[ii];
    Glob* A = &g.globs[i];
    if (A->dead) continue;
    float hiA = A->x + A->r * (1.3f + tf) + 4;
    for (int jj = ii + 1; jj < n; jj++) {
      int j = s_order[jj];
      if (s_lo[j] > hiA) break;
      Glob* B = &g.globs[j];
      if (B->dead || A->dead) continue;
      float dx = B->x - A->x, dy = B->y - A->y;
      float sum = A->r + B->r;
      float reach = sum * (1.3f + tf) + 8;
      if (fabsf(dy) > reach) continue;
      float d2 = dx * dx + dy * dy;
      if (d2 > reach * reach) continue;
      float d = sqrtf(d2) + 1e-4f;
      bool acidA = A->kind == K_ACID, acidB = B->kind == K_ACID;
      if (miscible(A->kind, B->kind)) {
        if (d < sum * MERGE_K) {
          mergeInto(g, *A, *B);
          merged = true;
          hiA = A->x + A->r * (1.3f + tf) + 4;
          continue;
        }
        float R = sum * (1.0f + tf);
        if (d < R && !mergesOnly) {
          float w = 1.0f - (d - sum * MERGE_K) / (R - sum * MERGE_K);
          float F = ts * clampf(w, 0, 1) * dt;
          float ka = B->s / (A->s + B->s), kb = 1 - ka;
          A->vx += dx / d * F * ka * 2; A->vy += dy / d * F * ka * 2;
          B->vx -= dx / d * F * kb * 2; B->vy -= dy / d * F * kb * 2;
        }
      } else if (mergesOnly) {
        continue;
      } else if ((acidA != acidB) && A->kind != K_MERC && B->kind != K_MERC) {
        if (d < sum * MERGE_K) {
          Glob* acid = acidA ? A : B; Glob* t = acidA ? B : A;
          if (t->kind == K_LUCI || t->lit > 0) flashpoint(g, *acid, *t);
          else dissolve(g, *acid, *t);
        }
      } else {
        bool mercA = A->kind == K_MERC, mercB = B->kind == K_MERC;
        if (mercA != mercB && d < sum) {
          Glob* m = mercA ? A : B; Glob* o = mercA ? B : A;
          if (o->kind == K_INK && o->gold && !m->gold) amalgam(g, *m, *o);
          else if (o->kind == K_ACID && m->s >= 4.0f && m->bloom < 0) {
            int mi = (int)(m - g.globs.data());
            bool queued = false;
            for (auto& sp : s_splits) queued |= sp.idx == mi;
            if (!queued) { o->dead = true; s_splits.push_back({mi}); }
          }
        }
        if (A->dead || B->dead) continue;
        float R = sum * 1.22f;
        if (d < R) {
          float ov = R - d;
          float ka = B->s / (A->s + B->s), kb = 1 - ka;
          float nx = dx / d, ny = dy / d;
          A->x -= nx * ov * ka * 0.5f; A->y -= ny * ov * ka * 0.5f;
          B->x += nx * ov * kb * 0.5f; B->y += ny * ov * kb * 0.5f;
          float rv = (B->vx - A->vx) * nx + (B->vy - A->vy) * ny;
          if (rv < 0) { A->vx += nx * rv * ka; A->vy += ny * rv * ka; B->vx -= nx * rv * kb; B->vy -= ny * rv * kb; }
        }
      }
    }
  }

  return merged;
}

static void physics(Game& g, const Input& in, float dt) {
  float sig = heatSigma(g) * sqrtf(dt) * 3.0f;
  float swirl = swirlAcc(g);
  float drag = expf(-1.6f * dt);
  bool core = coreOn(g);
  float coreR = coreRadius(g);
  float coreG = g.ending ? 900.0f : 70.0f * (1.0f + 0.35f * g.ap[A_GRAV]);
  // stirring: right mouse drags drops along with the cursor
  bool stir = in.rmb && in.inDish && !inTrial(g, T_STILL);
  float spd = sqrtf(in.mvx * in.mvx + in.mvy * in.mvy);
  if (stir && spd > 30) g.stirTotal += dt;
  for (auto& b : g.globs) {
    if (b.dead) continue;
    float inv = 1.0f / sqrtf(b.s);
    float heavy = b.kind == K_MERC ? 0.55f : 1.0f;
    b.vx += g.rng.n() * sig * inv * heavy;
    b.vy += g.rng.n() * sig * inv * heavy;
    float d = sqrtf(b.x * b.x + b.y * b.y) + 1e-3f;
    if (swirl > 0) { float k = swirl * (d / DISH) * heavy * dt; b.vx += -b.y / d * k; b.vy += b.x / d * k; }
    if (core) {
      float k = coreG * 220.0f / (d + 220.0f) * dt;
      b.vx -= b.x / d * k; b.vy -= b.y / d * k;
      if (g.ending) { b.vx += -b.y / d * k * 0.6f; b.vy += b.x / d * k * 0.6f; }
    }
    if (stir) {
      float dx = b.x - in.mx, dy = b.y - in.my, dd = sqrtf(dx * dx + dy * dy);
      const float SR = 170;
      if (dd < SR) { float w = (1 - dd / SR) * 6.0f * dt; w = std::min(w, 0.5f); b.vx += (in.mvx - b.vx) * w; b.vy += (in.mvy - b.vy) * w; }
    } else if (g.cat[C_MAGNET] && in.inDish) {
      float dx = in.mx - b.x, dy = in.my - b.y, dd = sqrtf(dx * dx + dy * dy) + 1e-3f;
      const float MR = 190;
      if (dd < MR && dd > 8) { float k = 260.0f * (1 - dd / MR) * dt; b.vx += dx / dd * k; b.vy += dy / dd * k; }
    }
    if (g.cat[C_ROD] && !inTrial(g, T_STILL)) {
      float dx = b.x - g.rodX, dy = b.y - g.rodY, dd = sqrtf(dx * dx + dy * dy);
      const float SR = 150;
      if (dd < SR) { float w = std::min((1 - dd / SR) * 4.0f * dt, 0.4f); b.vx += (g.rodVX - b.vx) * w; b.vy += (g.rodVY - b.vy) * w; }
    }
    b.vx *= drag; b.vy *= drag;
    float vmax = 1400;
    float v2 = b.vx * b.vx + b.vy * b.vy;
    if (v2 > vmax * vmax) { float k = vmax / sqrtf(v2); b.vx *= k; b.vy *= k; }
    b.x += b.vx * dt; b.y += b.vy * dt;
    d = sqrtf(b.x * b.x + b.y * b.y) + 1e-3f;
    float lim = DISH - 12 - b.r * 0.92f;
    if (lim < 50) lim = 50;
    if (d > lim) {
      float nx = b.x / d, ny = b.y / d;
      b.x = nx * lim; b.y = ny * lim;
      float vr = b.vx * nx + b.vy * ny;
      if (vr > 0) { b.vx -= vr * nx * 1.3f; b.vy -= vr * ny * 1.3f; }
    }
    b.age += dt;
    if (b.lit > 0) b.lit -= dt;
    b.wob += dt * (2.0f + 3.0f * inv);
  }

  // pair interactions. A drop that grows in a merge can reach new neighbours it was not sorted next to, so a
  // second, merge-only sweep runs whenever the first one merged anything.
  if (pairPass(g, dt, false)) pairPass(g, dt, true);
  // etched quicksilver splits in two (after the sweeps: adding drops would move the vector under them)
  for (auto& sp : s_splits) {
    if (sp.idx < 0 || sp.idx >= (int)g.globs.size()) continue;
    Glob& m = g.globs[sp.idx];
    if (m.dead || m.kind != K_MERC) continue;
    float half = m.s * 0.5f;
    float a = g.rng.f() * TAU, off = R1 * sqrtf(half) * 1.4f;
    m.s = half; m.r = R1 * sqrtf(half);
    float mx = m.x, my = m.y, mvx = m.vx, mvy = m.vy;
    bool gold = m.gold;
    m.x = mx + cosf(a) * off; m.y = my + sinf(a) * off; m.vx = mvx + cosf(a) * 90; m.vy = mvy + sinf(a) * 90;
    Glob t = makeGlob(g, mx - cosf(a) * off, my - sinf(a) * off, half, K_MERC);
    t.vx = mvx - cosf(a) * 90; t.vy = mvy - sinf(a) * 90; t.age = 0.3f; t.gold = gold;
    g.globs.push_back(t);
    emit(g, EV_ETCH, mx, my, 0, half * 2, K_MERC);
    checkObs(g, O_ETCH);
  }
  s_splits.clear();

  // blooms, core
  int crit = critSize(g);
  double V = -1;
  size_t count = g.globs.size();
  for (size_t i = 0; i < count; i++) {
    Glob& b = g.globs[i];
    if (b.dead) continue;
    if (core) {
      float d = sqrtf(b.x * b.x + b.y * b.y);
      if (d < coreR + b.r * 0.3f) {
        if (V < 0) V = valueMult(g);
        double w = b.s * kindCore(b.kind) * (b.gold ? 10.0 : 1.0) * coreWeightMul(g);
        if (!g.ending) {
          g.coreMass += w;
          earn(g, V * b.s * kindValue(b.kind) * 3.0);
        }
        emit(g, EV_ABSORB, b.x, b.y, w, b.s, b.kind);
        b.dead = true;
        continue;
      }
    }
    if (g.ending) continue;
    if ((b.s >= crit || b.bloom >= 0) && b.kind != K_ACID) {
      if (b.bloom < 0) b.bloom = 0;
      b.bloom += dt;
      if (b.bloom >= 0.7f) { burst(g, g.globs[i]); }
    }
  }
  // compact
  size_t w = 0;
  for (size_t i = 0; i < g.globs.size(); i++) if (!g.globs[i].dead) g.globs[w++] = g.globs[i];
  g.globs.resize(w);
}

static void checkProgress(Game& g) {
  if (g.merges >= 1) checkObs(g, O_MERGE);
  if (g.twins >= 1) checkObs(g, O_TWIN);
  if (g.blooms >= 1) checkObs(g, O_BLOOM);
  if (g.blooms >= 100) checkObs(g, O_GARDEN);
  if (g.bestCombo >= 30) checkObs(g, O_COMBO);
  if (g.lifeGloss >= 1e3) checkObs(g, O_G3);
  if (g.lifeGloss >= 1e6) checkObs(g, O_G6);
  if (g.lifeGloss >= 1e9) checkObs(g, O_G9);
  if (g.lifeGloss >= 1e12) checkObs(g, O_G12);
  if (g.lifeGloss >= 1e15) checkObs(g, O_G15);
  if (g.distills >= 1) checkObs(g, O_DISTILL);
  if (g.distills >= 5) checkObs(g, O_DISTILL5);
  if (g.motes >= 10) checkObs(g, O_MOTES);
  if (reagentsOwned(g) >= 4) checkObs(g, O_PALETTE);
  if (g.fo[F_CORE]) checkObs(g, O_CORE);
  if (g.stars >= 1) checkObs(g, O_GLOBULAR);
  if (g.golds >= 100) checkObs(g, O_MIDAS);
  if (g.manualDrips >= 1000) checkObs(g, O_HANDFED);
  if (g.trialsDone) checkObs(g, O_TRIAL);
  // tutorial
  switch (g.tut) {
    case 0: if (g.totalDrips >= 6) g.tut++; break;
    case 1: if (g.gloss >= 10 || g.ap[A_PIPETTE] > 0) g.tut++; break;
    case 2: if (g.ap[A_PIPETTE] > 0) g.tut++; break;
    case 3: if (g.stirTotal > 1.5f || g.blooms > 0) g.tut++; break;
    case 4: if (g.blooms > 0) g.tut++; break;
    case 5: { bool any = false; for (int i = 0; i < C_N; i++) any |= g.cat[i] > 0; if (any || g.tutT > 40) g.tut++; } break;
    case 6: if (essenceGain(g) >= 1 || g.distills > 0) g.tut++; break;
    case 7: if (g.distills > 0) g.tut++; break;
  }
}

static void step(Game& g, const Input& in, float dt) {
  g.ev.clear();
  if (g.ending) {
    g.endingT += dt;
    g.t += dt;
    g.playTime += dt;
    physics(g, Input(), dt);
    return;
  }
  g.t += dt; g.playTime += dt; g.runTime += dt; g.tutT += dt;
  if (g.frenzyT > 0) g.frenzyT -= dt;
  if (g.downpourT > 0) g.downpourT -= dt;
  if (g.fullT > 0) { g.fullT -= dt; if (g.fullT <= 0) g.full = false; }
  int prevTut = g.tut;

  // pipettes
  Pip pips[64];
  int np = pipetteLayout(g, pips, 64);
  float speed = g.downpourT > 0 ? 4.0f : 1.0f;
  for (int i = 0; i < np; i++) {
    int key = pips[i].kind * PIP_SLOTS + pips[i].slot;
    float& pt = g.pipT[key];
    pt += dt * speed;
    if (g.pipFlash[key] > 0) g.pipFlash[key] -= dt;
    float iv = pipInterval(g, pips[i].kind);
    if (pt >= iv) {
      pt -= iv;
      if (pt > iv) pt = 0;
      float a = pips[i].ang + g.rng.r(-0.02f, 0.02f);
      float rr = 905 + g.rng.r(-15, 10);
      float sz = pips[i].kind == K_ACID ? 2.0f : (float)dripSize(g);
      if (drip(g, cosf(a) * rr, sinf(a) * rr, sz, pips[i].kind, false)) {
        g.pipFlash[key] = 0.25f;
        if (pips[i].kind == K_INK && g.con[N_STARLIT]) g.globs.back().lit = 6.0f;  // starlit ink is born glowing
      }
    }
  }

  // motes
  if (inTrial(g, T_DARK)) g.mote.on = false;
  else if (g.mote.on) {
    Mote& m = g.mote;
    m.t += dt;
    m.x += m.vx * dt; m.y += m.vy * dt;
    float d = sqrtf(m.x * m.x + m.y * m.y);
    if (d > 760) { m.vx -= m.x / d * 120 * dt * 4; m.vy -= m.y / d * 120 * dt * 4; }
    if (m.t > m.life) m.on = false;
  } else {
    g.moteTimer -= dt;
    if (g.moteTimer <= 0) {
      Mote& m = g.mote;
      float a = g.rng.f() * TAU, r = sqrtf(g.rng.f()) * 650;
      m.on = true; m.x = cosf(a) * r; m.y = sinf(a) * r;
      float va = g.rng.f() * TAU;
      m.vx = cosf(va) * 55; m.vy = sinf(va) * 55; m.t = 0; m.life = moteLife(g);
      g.moteTimer = g.rng.r(70, 130) * (g.cat[C_LURE] ? 0.5f : 1.0f) * (g.con[N_COMET] ? 0.5f : 1.0f) *
                    (trialDone(g, T_DARK) ? 0.75f : 1.0f);
      emit(g, EV_MOTE_ON, m.x, m.y);
    }
  }

  // hand dripping (a click on a mote catches it instead)
  bool caught = false;
  if (in.lmbPressed && in.inDish && g.mote.on) {
    float dx = in.mx - g.mote.x, dy = in.my - g.mote.y;
    if (dx * dx + dy * dy < 75 * 75) { moteEffect(g); caught = true; }
  }
  if (in.lmb && in.inDish && !caught && !inTrial(g, T_DRY)) {
    float r = sqrtf(in.mx * in.mx + in.my * in.my);
    if (r < DISH - 20) {
      if (in.lmbPressed) { g.manualAcc = 1.0f; }
      else g.manualAcc += dt * manualRate(g) * (g.downpourT > 0 ? 2.0f : 1.0f);
      while (g.manualAcc >= 1.0f) {
        g.manualAcc -= 1.0f;
        float a = g.rng.f() * TAU, j = g.rng.f() * 7;
        drip(g, in.mx + cosf(a) * j, in.my + sinf(a) * j, (float)manualSize(g), K_INK, true);
      }
    }
  } else g.manualAcc = 0;

  // stirring bead
  if (g.cat[C_ROD] && !inTrial(g, T_STILL)) {
    g.rodPhase += dt;
    double t = g.rodPhase;
    float nx = (float)(sin(t * 0.31) * 620 + sin(t * 0.83) * 120), ny = (float)(sin(t * 0.47 + 1.3) * 560 + cos(t * 0.71) * 110);
    g.rodVX = (nx - g.rodX) / dt; g.rodVY = (ny - g.rodY) / dt;
    if (fabsf(g.rodVX) > 2000 || fabsf(g.rodVY) > 2000) { g.rodVX = g.rodVY = 0; }
    g.rodX = nx; g.rodY = ny;
  }

  physics(g, in, dt);

  // passive glow (luciferin drops and lit ink shimmer gloss)
  double glowUnits = 0;
  for (auto& b : g.globs) {
    if (b.kind == K_LUCI) glowUnits += b.s;
    else if (b.lit > 0) glowUnits += b.s * 0.6;
  }
  if (glowUnits > 0) earn(g, valueMult(g) * glowUnits * 0.35 * dt);

  if (coreOn(g) && g.coreMass >= g.coreGoal && !g.ending) {
    g.ending = true; g.endingT = 0;
    g.mote.on = false;
    emit(g, EV_ENDING);
  }

  // income average
  g.bucketT += dt;
  if (g.bucketT >= 1.0f) {
    g.bucketT -= 1.0f;
    g.bucket[g.bi] = g.acc; g.acc = 0;
    g.bucketB[g.bi] = g.accB; g.accB = 0;
    g.bi = (g.bi + 1) % 10;
    if (g.bucketN < 10) g.bucketN++;
    double s = 0, sb = 0; for (int i = 0; i < g.bucketN; i++) { s += g.bucket[i]; sb += g.bucketB[i]; }
    g.rate = s / g.bucketN;
    g.baseRate = sb / g.bucketN;
  }
  checkProgress(g);
  if (g.tut != prevTut) g.tutT = 0;
}

// ---------------------------------------------------------------- shopping
static bool buyAp(Game& g, int i) {
  if (!apUnlocked(g, i) || g.ap[i] >= AP[i].max) return false;
  double c = apCost(g, i);
  if (g.gloss < c) return false;
  g.gloss -= c; g.ap[i]++;
  emit(g, EV_BUY, 0, 0, c, 0, TAB_AP, i);
  return true;
}
static bool buyCat(Game& g, int i) {
  if (g.cat[i] >= CAT[i].max) return false;
  double c = catCost(g, i);
  if (g.pearls < c) return false;
  g.pearls -= c; g.cat[i]++;
  emit(g, EV_BUY, 0, 0, c, 0, TAB_CAT, i);
  return true;
}
static bool buyFo(Game& g, int i) {
  if (!foUnlocked(g, i) || g.fo[i] >= FO[i].max) return false;
  double c = foCost(g, i);
  if (g.essence < c) return false;
  g.essence -= c; g.fo[i]++;
  if (i == F_STEADY) g.ap[A_PIPETTE] = std::max(g.ap[A_PIPETTE], 4 * g.fo[F_STEADY]);
  emit(g, EV_BUY, 0, 0, c, 0, TAB_FO, i);
  return true;
}

static bool buyCon(Game& g, int i) {
  if (g.con[i] >= CON[i].max) return false;
  double c = conCost(g, i);
  if (g.starPts < c) return false;
  g.starPts -= (int)c; g.con[i]++;
  emit(g, EV_BUY, 0, 0, c, 0, TAB_STAR, i);
  return true;
}

static void resetRun(Game& g) {
  int old[A_N];
  for (int i = 0; i < A_N; i++) { old[i] = g.ap[i]; g.ap[i] = 0; }
  // Archive keeps a quarter of every apparatus per level; Steady Hands and Inheritance can only raise that
  double keep = 0.25 * g.con[N_ARCHIVE];
  for (int i = 0; i < A_N; i++) g.ap[i] = (int)floor(old[i] * keep + 1e-9);
  g.ap[A_PIPETTE] = std::max(g.ap[A_PIPETTE], 4 * g.fo[F_STEADY]);
  g.ap[A_PIGMENT] = std::max(g.ap[A_PIGMENT], (int)floor(old[A_PIGMENT] * 0.1 * g.fo[F_INHERIT]));
  if (!g.fo[F_MEMORY]) for (int i = 0; i < C_N; i++) g.cat[i] = 0;
  g.gloss = 0; g.runGloss = 0; g.runPearls = 0;
  g.pearls = g.fo[F_SEED] ? 15.0 * pow(4.0, g.fo[F_SEED] - 1) : 0;
  g.globs.clear();
  g.frenzyT = g.downpourT = 0;
  g.combo = 0; g.mote.on = false; g.moteTimer = 60;
  for (int i = 0; i < K_N * PIP_SLOTS; i++) g.pipT[i] = g.pipFlash[i] = 0;
  g.runTime = 0;
  for (int i = 0; i < 10; i++) g.bucket[i] = g.bucketB[i] = 0;
  g.bucketN = 0; g.bi = 0; g.rate = g.baseRate = 0; g.acc = g.accB = 0;
}

static bool distill(Game& g) {
  double e = essenceGain(g);
  if (e < 1 || g.ending) return false;
  g.essence += e; g.essenceTotal += e;
  g.distills++;
  if (g.trial >= 0) {  // distilling from inside a trial ends it; it counts if the run matched the one it replaced
    bool won = g.runGloss >= g.trialGoal;
    if (won) g.trialsDone |= 1u << g.trial;
    emit(g, EV_TRIAL, 0, 0, 0, 0, 0, g.trial, won ? 1 : 3);
    g.trial = -1;
  }
  resetRun(g);
  emit(g, EV_DISTILL, 0, 0, e);
  return true;
}
// enter a trial: distill now (for the usual essence), and the next run carries the trial's rule
static bool startTrial(Game& g, int t) {
  if (t < 0 || t >= T_N || g.trial >= 0 || trialDone(g, t) || !trialsVisible(g)) return false;
  double goal = g.runGloss;
  if (!distill(g)) return false;
  g.trial = t; g.trialGoal = goal * TRIAL_GOAL_MUL;
  emit(g, EV_TRIAL, 0, 0, 0, 0, 0, t, 0);
  return true;
}
static void abandonTrial(Game& g) {
  if (g.trial < 0) return;
  emit(g, EV_TRIAL, 0, 0, 0, 0, 0, g.trial, 2);
  g.trial = -1;
}

// dynamic description of an upgrade row: what it does now -> after the next level
static void upDesc(const Game& g, int tab, int i, char* o, size_t n) {
  char a[32], b[32];
  if (tab == TAB_AP) {
    int l = g.ap[i];
    switch (i) {
      case A_PIPETTE: snprintf(o, n, "A dropper on the rim. Drips ink every %.2fs", pipInterval(g, K_INK)); break;
      case A_SQUEEZE: snprintf(o, n, "Every pipette drips faster: %.2fs -> %.2fs", pipInterval(g, K_INK), 2.4f * powf(0.85f, (float)l + 1)); break;
      case A_PIGMENT: fmtNum(pow(pigmentBase(g), l), a, 32, true); fmtNum(pow(pigmentBase(g), l + 1), b, 32, true);
        snprintf(o, n, "Richer ink. All gloss x%.1f (now x%s -> x%s)", pigmentBase(g), a, b); break;
      case A_TENSION: snprintf(o, n, "Drops reach for each other from further away (%d%%)", (int)(tensionFac(g) * 100)); break;
      case A_FAT: snprintf(o, n, "Every drip is bigger: size %d -> %d", dripSize(g), dripSize(g) + 1); break;
      case A_SWIRL: snprintf(o, n, "The dish slowly turns, shearing drops together (lv %d)", l); break;
      case A_HEAT: snprintf(o, n, "Drops jiggle harder; gloss +15%% each (now +%d%%)", l * 15); break;
      case A_CRIT: snprintf(o, n, "Drops bloom later and richer: size %d -> %d", critSize(g), critSize(g) + 12); break;
      case A_ECHO: snprintf(o, n, "Chains last longer (%.2fs) and cap higher (x%.1f)", comboWindow(g), 1 + 0.02 * comboCap(g)); break;
      case A_SILVER: snprintf(o, n, "Drips quicksilver: only joins silver, worth x8, blooms 3x pearls"); break;
      case A_GLOW: snprintf(o, n, "Drips luciferin: glowing drops earn gloss while they live"); break;
      case A_ACIDP: snprintf(o, n, "Drips acid: dissolves drops it touches for a big payout"); break;
      case A_GRAV: snprintf(o, n, "The core pulls harder and every drop it eats counts x%.1f -> x%.1f",
                            coreWeightMul(g), coreWeightMul(g) + 0.5); break;
    }
  } else if (tab == TAB_CAT) {
    static const char* d[C_N] = {
      "3% of pipette ink drips gilded. A gilded merge pays x10",
      "Twin merges pay x3 instead of x2",
      "Your cursor pulls nearby drops toward it",
      "Every bloom yields twice the pearls",
      "A glass bead stirs the dish by itself",
      "Earn 60% of your rate while the game is closed (was 20%)",
      "Motes come twice as often and linger longer",
      "The dish holds 900 drops instead of 500",
      "Blooms scatter 9 larger droplets",
      "Each unspent pearl gives +1% gloss (up to 1,000)",
      "Pigment multiplies by x1.6 instead of x1.5",
      "Hand dripping is twice as fast and drops are bigger",
      "",
    };
    if (i == C_NACRE) { fmtNum(pow(1.25, g.cat[i]), a, 32, true); snprintf(o, n, "Layer pearl into everything: gloss x1.25 each (now x%s)", a); }
    else snprintf(o, n, "%s", d[i]);
  } else if (tab == TAB_STAR) {
    int l = g.con[i];
    switch (i) {
      case N_LODESTAR: snprintf(o, n, "Every distillation yields +50%% essence (now +%d%%)", l * 50); break;
      case N_ARCHIVE: snprintf(o, n, "Keep %d%% of every apparatus level when you distill", (l + 1) * 25); break;
      case N_STARLIT: snprintf(o, n, "Pipette ink is born glowing and earns gloss while it shines"); break;
      case N_COMET: snprintf(o, n, "Motes come twice as often and windfalls pay x3"); break;
      case N_DEEP: snprintf(o, n, "The dish holds 300 more drops (now %d)", globCap(g)); break;
      case N_SUPERNOVA: snprintf(o, n, "Blooms yield x3 pearls, and one daughter of every ink bloom is gilded"); break;
    }
  } else {
    int l = g.fo[i];
    switch (i) {
      case F_FERMENT: fmtNum(pow(2.0, l), a, 32); snprintf(o, n, "All gloss x2, forever (now x%s)", a); break;
      case F_STEADY: snprintf(o, n, "Start every run with %d pipettes", 4 * (l + 1)); break;
      case F_SEED: snprintf(o, n, "Start every run with %d pearls", (int)(15 * pow(4.0, l))); break;
      case F_MERC: snprintf(o, n, "Reagent: quicksilver. Unlocks Silver Pipettes"); break;
      case F_MEMORY: snprintf(o, n, "Catalysts survive distilling"); break;
      case F_LUCI: snprintf(o, n, "Reagent: luciferin. Unlocks Glow Pipettes"); break;
      case F_INHERIT: snprintf(o, n, "Keep %d%% of your Pigment levels when you distill", (l + 1) * 10); break;
      case F_ACID: snprintf(o, n, "Reagent: acid. Unlocks Acid Pipettes"); break;
      case F_CORE: snprintf(o, n, "A singularity opens in the dish. Feed it."); break;
    }
  }
}

// ---------------------------------------------------------------- save / load (plain text, key value)
static void saveGame(Game& g, const char* path) {
  char tmp[600];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE* f = fopen(tmp, "w");
  if (!f) return;
  fprintf(f, "globular 1\n");
  fprintf(f, "gloss %.17g\npearls %.17g\nessence %.17g\nessenceTotal %.17g\n", g.gloss, g.pearls, g.essence, g.essenceTotal);
  fprintf(f, "runGloss %.17g\nlifeGloss %.17g\nrunPearls %.17g\n", g.runGloss, g.lifeGloss, g.runPearls);
  for (int i = 0; i < A_N; i++) fprintf(f, "ap%d %d\n", i, g.ap[i]);
  for (int i = 0; i < C_N; i++) fprintf(f, "cat%d %d\n", i, g.cat[i]);
  for (int i = 0; i < F_N; i++) fprintf(f, "fo%d %d\n", i, g.fo[i]);
  fprintf(f, "distills %d\nstars %d\nblooms %.17g\nmerges %.17g\ntwins %.17g\ngolds %.17g\n", g.distills, g.stars, g.blooms, g.merges, g.twins, g.golds);
  fprintf(f, "manual %.17g\nmotes %.17g\ndrips %.17g\nbestCombo %d\nobs %u\n", g.manualDrips, g.motes, g.totalDrips, g.bestCombo, g.obs);
  fprintf(f, "playTime %.17g\nrunTime %.17g\ncoreMass %.17g\ncoreGoal %.17g\ntut %d\nrate %.17g\nbaseRate %.17g\n", g.playTime, g.runTime, g.coreMass, g.coreGoal, g.tut, g.rate, g.baseRate);
  fprintf(f, "frenzy %.6g\ndownpour %.6g\n", g.frenzyT, g.downpourT);
  fprintf(f, "starPts %d\ntrial %d\ntrialsDone %u\ntrialGoal %.17g\n", g.starPts, g.trial, g.trialsDone, g.trialGoal);
  for (int i = 0; i < N_N; i++) fprintf(f, "con%d %d\n", i, g.con[i]);
  g.savedAt = std::max(g.savedAt, (long long)time(0));
  fprintf(f, "saved %lld\n", g.savedAt);
  for (auto& b : g.globs)
    fprintf(f, "glob %.2f %.2f %.2f %.2f %.4f %d %d %.3f\n", b.x, b.y, b.vx, b.vy, b.s, b.kind, b.gold ? 1 : 0, b.lit);
  fprintf(f, "end\n");  // a save without this line was cut short and is not trusted
  bool bad = ferror(f) != 0;
  if (fclose(f) != 0) bad = true;
  if (bad) { remove(tmp); return; }
  // the old save stays until the new one is complete; if the swap fails half way, load falls back to the .tmp
  if (rename(tmp, path) != 0) { remove(path); rename(tmp, path); }
}

// gloss for time the dish spent unattended (closed, or the PC asleep with the game open), at the frenzy-free rate
static double grantOffline(Game& g, double secs) {
  if (!(secs > 0) || g.ending) return 0;
  secs = std::min(secs, 12.0 * 3600.0);
  double frac = g.cat[C_FLASK] ? 0.6 : 0.2;
  double gain = g.baseRate * secs * frac;
  if (gain > 0) { earn(g, gain, false); g.offlineGain = gain; g.offlineSecs = secs; }
  return gain;
}

static bool finiteD(double v) { return v == v && v < 1e300 && v > -1e300; }

static bool finiteF(float v) { return v == v && v < 1e30f && v > -1e30f; }

// reads into a copy and only commits a complete save (header and "end" line both present)
static bool loadGameFile(Game& out, const char* path) {
  FILE* f = fopen(path, "r");
  if (!f) return false;
  Game g = out;
  g.globs.clear();
  char key[64];
  char line[512];
  long long saved = 0;
  bool ok = false, ended = false;
  bool haveBase = false;
  while (fgets(line, sizeof line, f)) {
    if (sscanf(line, "%63s", key) != 1) continue;
    const char* v = strstr(line, key) + strlen(key);
    double d = 0;
    if (!strcmp(key, "globular")) { ok = true; continue; }
    if (!strcmp(key, "end")) { ended = true; continue; }
    if (!strcmp(key, "glob")) {
      Glob b = {};
      int kind = 0, gold = 0;
      if (sscanf(v, "%f %f %f %f %f %d %d %f", &b.x, &b.y, &b.vx, &b.vy, &b.s, &kind, &gold, &b.lit) == 8 &&
          kind >= 0 && kind < K_N && b.s >= 0.5f && b.s < 1e5f && finiteF(b.x) && finiteF(b.y) && fabsf(b.x) < 2000 && fabsf(b.y) < 2000 &&
          (int)g.globs.size() < 1200) {
        b.kind = kind; b.gold = gold != 0; b.r = R1 * sqrtf(b.s); b.bloom = -1; b.age = 1; b.wob = g.rng.f() * TAU;
        if (!finiteF(b.vx) || !finiteF(b.vy)) b.vx = b.vy = 0;
        b.vx = clampf(b.vx, -3000, 3000); b.vy = clampf(b.vy, -3000, 3000);
        if (!finiteF(b.lit)) b.lit = 0;
        b.lit = clampf(b.lit, 0, 100);
        g.globs.push_back(b);
      }
      continue;
    }
    if (sscanf(v, "%lf", &d) != 1 || !finiteD(d)) continue;
    int iv = (int)clampd(d, -1e9, 1e9);
    int idx;
    if (sscanf(key, "ap%d", &idx) == 1 && idx >= 0 && idx < A_N) g.ap[idx] = std::max(0, std::min(iv, AP[idx].max));
    else if (sscanf(key, "cat%d", &idx) == 1 && idx >= 0 && idx < C_N) g.cat[idx] = std::max(0, std::min(iv, CAT[idx].max));
    else if (sscanf(key, "con%d", &idx) == 1 && idx >= 0 && idx < N_N) g.con[idx] = std::max(0, std::min(iv, CON[idx].max));
    else if (!strcmp(key, "trialGoal")) g.trialGoal = std::max(0.0, d);
    else if (!strcmp(key, "starPts")) g.starPts = std::max(0, std::min(iv, 100000));
    else if (!strcmp(key, "trial")) g.trial = iv >= 0 && iv < T_N ? iv : -1;
    else if (!strcmp(key, "trialsDone")) g.trialsDone = (uint32_t)strtoul(v, 0, 10) & ((1u << T_N) - 1);
    else if (sscanf(key, "fo%d", &idx) == 1 && idx >= 0 && idx < F_N) g.fo[idx] = std::max(0, std::min(iv, FO[idx].max));
    else if (!strcmp(key, "gloss")) g.gloss = std::max(0.0, d);
    else if (!strcmp(key, "pearls")) g.pearls = std::max(0.0, d);
    else if (!strcmp(key, "essence")) g.essence = std::max(0.0, d);
    else if (!strcmp(key, "essenceTotal")) g.essenceTotal = std::max(0.0, d);
    else if (!strcmp(key, "runGloss")) g.runGloss = std::max(0.0, d);
    else if (!strcmp(key, "lifeGloss")) g.lifeGloss = std::max(0.0, d);
    else if (!strcmp(key, "runPearls")) g.runPearls = std::max(0.0, d);
    else if (!strcmp(key, "distills")) g.distills = std::max(0, iv);
    else if (!strcmp(key, "stars")) g.stars = std::max(0, std::min(iv, 50));
    else if (!strcmp(key, "blooms")) g.blooms = d;
    else if (!strcmp(key, "merges")) g.merges = d;
    else if (!strcmp(key, "twins")) g.twins = d;
    else if (!strcmp(key, "golds")) g.golds = d;
    else if (!strcmp(key, "manual")) g.manualDrips = d;
    else if (!strcmp(key, "motes")) g.motes = d;
    else if (!strcmp(key, "drips")) g.totalDrips = d;
    else if (!strcmp(key, "bestCombo")) g.bestCombo = std::max(0, iv);
    else if (!strcmp(key, "obs")) g.obs = (uint32_t)strtoul(v, 0, 10) & ((1u << O_N) - 1);
    else if (!strcmp(key, "playTime")) g.playTime = std::max(0.0, d);
    else if (!strcmp(key, "runTime")) g.runTime = std::max(0.0, d);
    else if (!strcmp(key, "coreMass")) g.coreMass = std::max(0.0, d);
    else if (!strcmp(key, "coreGoal")) g.coreGoal = std::max(1e3, d);
    else if (!strcmp(key, "tut")) g.tut = std::max(0, std::min(iv, 8));
    else if (!strcmp(key, "rate")) g.rate = std::max(0.0, std::min(d, 1e290));
    else if (!strcmp(key, "frenzy")) g.frenzyT = (float)clampd(d, 0, 30);
    else if (!strcmp(key, "downpour")) g.downpourT = (float)clampd(d, 0, 20);
    else if (!strcmp(key, "baseRate")) { g.baseRate = std::max(0.0, std::min(d, 1e290)); haveBase = true; }
    else if (!strcmp(key, "saved")) saved = (long long)clampd(d, 0, 1e15);
  }
  fclose(f);
  if (!ok || !ended) return false;
  if (!haveBase) g.baseRate = g.rate;
  g.savedAt = saved;
  if (g.coreMass >= g.coreGoal && coreOn(g)) g.coreMass = g.coreGoal * 0.999;
  // offline progress (at the frenzy-free rate)
  long long now = (long long)time(0);
  if (saved > 0 && now > saved + 60) grantOffline(g, (double)(now - saved));
  g.savedAt = std::max(saved, now);
  out = g;
  return true;
}

static bool loadGame(Game& g, const char* path) {
  if (loadGameFile(g, path)) return true;
  char tmp[600];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  return loadGameFile(g, tmp);  // a save that was interrupted between writing and swapping
}
