// The ride: speed along the track from gravity, drag, chain lifts, boosters and your own boost/brake; felt g-forces
// from the heartline curvature (derail sideways, get thrown over a crest, stall upside down); free flight over gaps
// with a landing test against the ramp; forks; scoring; cameras; and everything that gets drawn.
#pragma once
#include "chunks.h"
#include "font.h"
#include "audio.h"

enum { ST_TITLE, ST_RIDE, ST_CRASH };
static float g_W = 1600, g_H = 900;
static const float CARGAP = 3.0f;
static const int NCARS = 4;

struct Pose { V3 p, f, u; };
struct Debris { V3 p, v, w, ax, ay, az; uint32_t col; };
struct Particle { V3 p, v; float life, max, size; V3 col; int kind; };  // 0 glow, 1 smoke, 2 speed streak
struct Banner { char t[40]; char sub[40]; float age; V3 col; };

struct Game {
  int state = ST_TITLE; float stateT = 0;
  double s = 8; float v = 0;
  bool air = false; V3 ap, av, aF, aU; int landFrom = 0; float airClock = 0; int trackOkFrom = 0;
  float boost = 1; bool boosting = false, braking = false; int lean = 0;
  float score = 0, combo = 1, dist = 0, best = 0; int coins = 0; float topSpeed = 0; int stunts = 0; float totalAir = 0;
  float airT = 0;
  float gN = 1, gLat = 0, latT = 0, ejT = 0, latFrac = 0, gPeak = 1;
  uint32_t lastPiece = 0; uint8_t lastKind = 0; bool pieceBraked = false;
  int camMode = 0; V3 camP = {0, 10, 0}, camF = {0, 0, 1}, camU = {0, 1, 0}; float fov = 1.35f;
  float lookYaw = 0, lookPitch = 0, lookIdle = 9;
  V3 chaseP = {0, 0, 0}; V3 cineP = {0, 0, 0}; float cineT = 99;
  Pose cars[NCARS]; V3 carVel = {0, 0, 0};
  std::vector<Pose> trail;
  char crashMsg[48] = "";
  float slowmo = 1, shake = 0, time = 0, armsUp = 0;
  uint32_t seed = 1;
  float bw[NB] = {1}; int curBiome = -1; float biomeToast = 0;
  int lastTie = 0; float screamCD = 0; bool newBest = false;
  std::vector<Debris> debris; std::vector<Particle> parts; std::vector<Banner> banners;
  float flash = 0, coinFlash = 0;
  // HUD lookahead
  float aheadVmax = 99, aheadVmaxD = 0, jumpA = 0, jumpB = 0, jumpD = -1, forkD = -1;
  bool demo = false;
};
static Game g;
static Rng g_fx;

// ---------- helpers ----------
static Pose frameAt(double s) {
  if (s < 0) s = 0;
  int i = (int)floor(s);
  float t = (float)(s - i);
  const TP& A = S(i);
  const TP& B = (A.flags & F_LAUNCH) ? A : S(i + 1);
  Pose p;
  p.p = lerp(A.p, B.p, t);
  p.f = norm(lerp(A.f, B.f, t));
  V3 u = lerp(A.u, B.u, t);
  p.u = norm(u - p.f * dot(u, p.f));
  return p;
}
static Pose trailAt(float back) {
  int n = (int)g.trail.size();
  if (n < 2) return frameAt(g.s - back);
  float acc = 0;
  for (int i = n - 1; i > 0; i--) {
    float d = len(g.trail[i].p - g.trail[i - 1].p);
    if (acc + d >= back) {
      float t = d > 1e-5f ? (back - acc) / d : 0;
      Pose p;
      p.p = lerp(g.trail[i].p, g.trail[i - 1].p, t);
      p.f = norm(lerp(g.trail[i].f, g.trail[i - 1].f, t));
      V3 u = lerp(g.trail[i].u, g.trail[i - 1].u, t);
      p.u = norm(u - p.f * dot(u, p.f));
      return p;
    }
    acc += d;
  }
  return g.trail[0];
}
static void spawn(V3 p, V3 v, float life, float size, V3 col, int kind) {
  if (g.parts.size() > 4000) return;
  g.parts.push_back({p, v, life, life, size, col, kind});
}
static void banner(const char* t, const char* sub, V3 col) {
  Banner b = {};
  snprintf(b.t, sizeof b.t, "%s", t); snprintf(b.sub, sizeof b.sub, "%s", sub);
  b.age = 0; b.col = col;
  g.banners.push_back(b);
  if (g.banners.size() > 4) g.banners.erase(g.banners.begin());
}
static void award(const char* name, float pts, V3 col, float comboAdd = 0.5f) {
  if (g.demo) return;
  float p = pts * g.combo;
  g.score += p;
  char sub[40]; snprintf(sub, sizeof sub, "+%d", (int)p);
  banner(name, sub, col);
  g.combo = fminf(g.combo + comboAdd, 10);
  g.stunts++;
  float base = 72 + (g.stunts % 3) * 2;
  for (int k = 0; k < 3; k++) sfx(midiHz(base + k * 4), midiHz(base + k * 4), 0.25f + k * 0.05f, 0.12f, W_SQUARE, 0.002f + k * 0.06f);
}
static void scream(float vol) {
  if (g.screamCD > 0) return;
  g.screamCD = 5;
  for (int k = 0; k < 3; k++) {
    float b = g_fx.r(480, 760);
    sfx(b, b * g_fx.r(1.15f, 1.5f), g_fx.r(1.0f, 1.6f), vol * 0.09f, W_VOX, 0.08f);
  }
}
static void loadBest() {
  FILE* f = fopen("coastr_best.txt", "r");
  if (f) { if (fscanf(f, "%f", &g.best) != 1) g.best = 0; fclose(f); }
}
static void saveBest() {
  FILE* f = fopen("coastr_best.txt", "w");
  if (f) { fprintf(f, "%.0f\n", g.best); fclose(f); }
}

// ---------- run setup ----------
static void newRun(uint32_t seed, bool demo) {
  vkDeviceWaitIdle(R.dev);
  g_seed = seed;
  clearTrackMeshes();
  clearChunks();
  g_thash.clear(); g_touched.clear();
  genReset(seed);
  genMore(1500);
  g_forkChoice = 0;
  float best = g.best; int cam = g.camMode;
  g = Game();
  g.best = best; g.camMode = cam; g.seed = seed; g.demo = demo;
  g.state = demo ? ST_TITLE : ST_RIDE;
  g.s = 8; g.v = 0;
  buildPendingTrack();
  Pose p = frameAt(g.s);
  g.camP = p.p + UPV * 2; g.chaseP = p.p - p.f * 12 + UPV * 4;
  biomeW(g.camP.x, g.camP.z, g.bw);
  chunkUpdate(g.camP, 70);
  for (int k = 0; k < NCARS; k++) g.cars[k] = frameAt(g.s - k * CARGAP);
}

static void crash(const char* why, V3 push) {
  if (g.demo) { newRun(g.seed * 7 + 3, true); return; }
  g.state = ST_CRASH; g.stateT = 0;
  snprintf(g.crashMsg, sizeof g.crashMsg, "%s", why);
  g.slowmo = 0.25f; g.flash = 1; g.shake = 1.2f;
  V3 base = g.carVel;
  for (int k = 0; k < NCARS; k++) {
    Pose c = g.cars[k];
    V3 R = cross(c.f, c.u);
    Debris d;
    d.p = c.p + c.u * 0.6f; d.v = base * g_fx.r(0.5f, 0.9f) + push * g_fx.r(0.6f, 1.4f) + UPV * g_fx.r(3, 9);
    d.w = v3(g_fx.r(-1, 1), g_fx.r(-1, 1), g_fx.r(-1, 1)) * g_fx.r(2, 6);
    d.ax = R * 0.78f; d.ay = c.u * 0.45f; d.az = c.f * 1.3f;
    const Biome& B = g_bio[S((int)g.s).biome];
    d.col = rgba(B.car);
    g.debris.push_back(d);
    for (int r = 0; r < 2; r++) {
      Debris q;
      q.p = c.p + c.u * 1.4f + R * (r ? 0.36f : -0.36f);
      q.v = base * g_fx.r(0.4f, 1.0f) + push * g_fx.r(0.5f, 1.5f) + UPV * g_fx.r(5, 12) + R * g_fx.r(-4, 4);
      q.w = v3(g_fx.r(-1, 1), g_fx.r(-1, 1), g_fx.r(-1, 1)) * g_fx.r(4, 10);
      q.ax = R * 0.18f; q.ay = c.u * 0.32f; q.az = c.f * 0.13f;
      static const uint32_t sh[5] = {0x2f7fe0, 0xe0402f, 0x2fbf5a, 0xf0c02a, 0x9a4fe0};
      q.col = rgba(hexc(sh[(k * 2 + r) % 5]));
      g.debris.push_back(q);
    }
  }
  V3 at = g.cars[0].p;
  for (int i = 0; i < 90; i++)
    spawn(at, base * 0.3f + v3(g_fx.r(-1, 1), g_fx.r(-0.3f, 1), g_fx.r(-1, 1)) * g_fx.r(5, 22), g_fx.r(0.4f, 1.4f), g_fx.r(0.08f, 0.2f),
          lerp(hexc(0xffd27a), hexc(0xff6a1a), g_fx.f()), 0);
  for (int i = 0; i < 30; i++)
    spawn(at + v3(g_fx.r(-2, 2), g_fx.r(0, 2), g_fx.r(-2, 2)), v3(g_fx.r(-2, 2), g_fx.r(1, 4), g_fx.r(-2, 2)), g_fx.r(1.5f, 3.5f),
          g_fx.r(1.0f, 2.2f), hexc(0x55504c), 1);
  sfx(120, 30, 1.4f, 0.9f, W_NOISE, 0.001f);
  sfx(90, 35, 0.9f, 0.6f, W_SINE, 0.001f);
  for (int i = 0; i < 6; i++) sfx(g_fx.r(300, 900), g_fx.r(150, 400), g_fx.r(0.2f, 0.6f), 0.15f, W_SAW, 0.001f);
  if (g.score > g.best) { g.best = g.score; g.newBest = true; saveBest(); }
}

static void endAirtime() {
  if (g.airT > 0.6f && !g.air) {
    char t[40]; snprintf(t, sizeof t, "AIRTIME %.1fs", g.airT);
    award(t, 120 * g.airT * g.airT + 60, hexc(0x6ad7ff), 0.25f + 0.25f * fminf(g.airT, 2.0f));
    g.totalAir += g.airT;
  }
  g.airT = 0;
}
static void pieceDone(uint8_t kind, bool braked) {
  float clean = braked ? 1.0f : 1.5f;
  switch (kind) {
    case K_LOOP: award(braked ? "LOOP" : "CLEAN LOOP", 500 * clean, hexc(0xff5ad7)); break;
    case K_ROLL: award(braked ? "CORKSCREW" : "CLEAN CORKSCREW", 450 * clean, hexc(0xffb31a)); break;
    case K_HELIX: award("HELIX", 350 * clean, hexc(0x7dff8a)); break;
    case K_TOPHAT: award("TOP HAT", 600 * clean, hexc(0xff6a4a)); break;
    case K_DROP: award("BIG DROP", 200, hexc(0xffffff), 0.25f); break;
    case K_FLAT: if (!braked) award("NO BRAKES!", 400, hexc(0xff3a3a)); break;
  }
}
static void launch(int k, float over) {
  const TP& q = S(k);
  g.air = true;
  g.ap = q.p + q.f * over; g.av = q.f * g.v; g.aF = q.f; g.aU = q.u;
  g.landFrom = k + 1; g.airClock = 0;
  sfx(300, 900, 0.5f, 0.18f, W_NOISE, 0.01f);
  scream(1.0f);
}

// ---------- physics ----------
static void physStep(float dt, bool wantBoost, bool wantBrake) {
  g.boosting = g.braking = false;
  bool inv = g.demo;
  if (!g.air) {
    int i = (int)floor(g.s);
    const TP& c = S(i);
    Pose fr = frameAt(g.s);
    float a = -G * fr.f.y - (0.08f + 0.00032f * g.v * g.v) * (g.v >= 0 ? 1.0f : -1.0f);
    bool chain = (c.flags & F_CHAIN) != 0;
    if (chain) a = (CHAIN_V - g.v) * 2.5f;  // the chain holds its own speed
    if ((c.flags & F_BOOST) && g.v < BOOST_TOP) { a += 14; g.boosting = true; }
    if ((c.flags & F_STATION) && g.v < 4) a = (4 - g.v) * 2;
    if (wantBoost && g.boost > 0 && !chain) { a += 9; g.boost = fmaxf(0, g.boost - dt * 0.2f); g.boosting = true; }
    if (wantBrake && fabsf(g.v) > 0.3f) { a -= 13 * sgn(g.v); g.braking = true; }
    g.v += a * dt;
    double ns = g.s + g.v * dt / DS;
    if (g.v > 0) {
      for (int k = i; k <= (int)floor(ns); k++)
        if ((S(k).flags & F_LAUNCH) && ns > k) { launch(k, (float)(ns - k) * DS); return; }
      int L = trackLen();
      if (ns > L - 3) ns = L - 3;
    } else {
      for (int k = i; k >= (int)floor(ns) && k >= 0; k--)
        if ((S(k).flags & F_LANDING) && ns < k) {
          const TP& q = S(k);
          g.air = true; g.ap = q.p; g.av = q.f * g.v; g.aF = q.f; g.aU = q.u; g.landFrom = k; g.airClock = 0;
          return;
        }
      if (ns < 0) { ns = 0; g.v = 0; }
    }
    g.s = ns;
    if (g_forkPending && g.s >= (double)g_main.size() - 1) {
      commitFork(g_forkChoice);
      if (!g.demo) sfx(600, 600, 0.08f, 0.15f, W_SQUARE);
    }
    Pose p2 = frameAt(g.s);
    int j = (int)floor(g.s);
    float t = (float)(g.s - j);
    V3 k = lerp(S(j).k, S(j + 1).k, t);
    V3 felt = k * (g.v * g.v) + UPV * G;
    V3 Rr = cross(p2.f, p2.u);
    float gn = dot(felt, p2.u) / G, gl = dot(felt, Rr) / G;
    float sm = fminf(1.0f, dt * 14);
    g.gN += (gn - g.gN) * sm; g.gLat += (gl - g.gLat) * sm;
    g.gPeak = fmaxf(g.gPeak, g.gN);
    bool leanOk = g.lean != 0 && g.lean == -(int)sgn(g.gLat);
    float lim = LATG + (leanOk ? LEANG : 0);
    g.latFrac = fabsf(g.gLat) / lim;
    if (!inv && g.stateT > 1.0f) {
      if (g.latFrac > 1) { g.latT += dt; if (g.latT > 0.12f) { crash("DERAILED IN A TURN", Rr * (sgn(g.gLat) * 9)); return; } }
      else g.latT = 0;
      if (g.gN < -EJECT) { g.ejT += dt; if (g.ejT > 0.1f) { crash("THROWN OFF A CREST", p2.u * 9); return; } }
      else g.ejT = 0;
      if (p2.u.y < -0.2f && fabsf(g.v) < 2.5f) { crash("STALLED UPSIDE DOWN", p2.u * -3); return; }
    }
    if (g.gN < 0.25f) { if (g.airT == 0 && g.v > 12) scream(0.7f); g.airT += dt; }
    else endAirtime();
    g.carVel = p2.f * g.v;
    if (g.v > 0) { g.dist += g.v * dt; if (!g.demo) g.score += g.v * dt * g.combo; }
    const TP& cur = S((int)floor(g.s));
    if (cur.piece != g.lastPiece) {
      if (g.v > 0 && !g.demo) pieceDone(g.lastKind, g.pieceBraked);
      g.lastPiece = cur.piece; g.lastKind = cur.kind; g.pieceBraked = false;
    }
    if (g.braking) { g.pieceBraked = true; g.combo = fmaxf(1, g.combo - dt * 0.6f); }
    int tie = (int)floor(g.s / 2);
    if (tie != g.lastTie) {
      g.lastTie = tie;
      if (cur.flags & F_CHAIN) { sfx(170, 130, 0.05f, 0.22f, W_SQUARE, 0.001f); sfx(2600, 1800, 0.02f, 0.06f, W_NOISE, 0.001f); }
    }
    if (p2.f.y < -0.55f && g.v > 14) scream(1.0f);
  } else {
    g.av.y -= G * dt;
    V3 side = norm(cross(g.av, UPV));
    g.av += side * ((float)g.lean * 5.0f * dt);
    g.ap += g.av * dt;
    g.aF = norm(g.av);
    V3 u = lerp(g.aU, UPV, dt * 0.5f);
    g.aU = norm(u - g.aF * dot(u, g.aF));
    g.airClock += dt; g.airT += dt;
    g.carVel = g.av;
    g.gN += (0 - g.gN) * fminf(1.0f, dt * 10); g.gLat *= 0.9f; g.latFrac = 0;
    int L = trackLen();
    for (int jj = g.landFrom; jj < g.landFrom + 140 && jj < L - 1; jj++) {
      const TP& q = S(jj);
      if (jj > g.landFrom && (q.flags & F_LANDING)) break;
      V3 d = g.ap - q.p;
      float al = dot(d, q.f);
      if (al < -0.05f || al > DS * 1.05f) continue;
      float h = dot(d, q.u), lat = dot(d, cross(q.f, q.u));
      if (fabsf(lat) < 2.4f && h < 0.45f && h > -LAND_BELOW) {
        float vp = -dot(g.av, q.u), vpar = dot(g.av, q.f);
        if (!inv && (vp > HARDLAND || vpar < 2)) { crash(vp > HARDLAND ? "LANDED TOO HARD" : "WRONG WAY", UPV * 4 + q.f * 4); return; }
        g.air = false; g.s = jj + al / DS; g.v = fmaxf(vpar, 2); g.trackOkFrom = jj;
        g.shake = fminf(1.0f, vp / 12); g.gN = 1 + vp * 0.25f;
        sfx(140, 50, 0.35f, 0.5f, W_SINE, 0.001f); sfx(900, 300, 0.25f, 0.25f, W_NOISE, 0.001f);
        for (int n = 0; n < 24; n++)
          spawn(q.p + v3(g_fx.r(-1, 1), 0.2f, g_fx.r(-1, 1)), v3(g_fx.r(-4, 4), g_fx.r(1, 5), g_fx.r(-4, 4)), g_fx.r(0.3f, 0.8f), 0.12f,
                hexc(0xffd27a), 0);
        if (!g.demo) {
          float at = g.airT; g.airT = 0;
          char t[40];
          if (vp < 4.5f) snprintf(t, sizeof t, "BUTTER LANDING %.1fs", at);
          else snprintf(t, sizeof t, "JUMP %.1fs", at);
          award(t, (vp < 4.5f ? 1100 : 700) + at * 150, vp < 4.5f ? hexc(0x7dffb0) : hexc(0x6ad7ff), vp < 4.5f ? 1.0f : 0.5f);
          g.totalAir += at;
        }
        g.airT = 0;
        return;
      }
    }
    float gh = groundH(g.ap.x, g.ap.z);
    if (g.ap.y < fmaxf(gh, WATER_Y) + 0.4f || g.airClock > 7) {
      crash(gh < WATER_Y && g.ap.y < WATER_Y + 1 ? "SPLASHDOWN" : "MISSED THE LANDING", g.av * 0.2f);
      return;
    }
  }
  // the trail the rear cars follow while flying
  Pose fp = g.air ? Pose{g.ap, g.aF, g.aU} : frameAt(g.s);
  if (g.trail.empty() || len(fp.p - g.trail.back().p) > 0.2f) {
    g.trail.push_back(fp);
    if (g.trail.size() > 500) g.trail.erase(g.trail.begin(), g.trail.begin() + 100);
  }
}

static void autopilot(bool& b, bool& br) {
  b = br = false;
  if (g.air) return;
  int i = (int)floor(g.s);
  float minv = 99, ja = 0, jb = 0;
  bool jump = false;
  for (int k = i; k < i + 90; k++) {
    const TP& q = S(k);
    if (q.vmax < minv) minv = q.vmax;
    if (!jump && (q.flags & F_APPROACH)) { jump = true; ja = q.ja; jb = q.jb; }
    if (q.flags & F_LAUNCH) break;
  }
  if (jump) { float mid = (ja + jb) * 0.5f; if (g.v < fminf(ja + 1.0f, mid)) b = true; else if (g.v > mid + 1) br = true; }
  if (g.v > minv * 0.9f) { br = true; b = false; }
  if (g_forkPending && g.s > g_main.size() - 120.0 && g.s < g_main.size() - 100.0) g_forkChoice = (int)(g.seed + g_main.size()) & 1;
}

static void lookahead() {
  g.aheadVmax = 99; g.aheadVmaxD = 0; g.jumpD = -1; g.forkD = -1;
  if (g.air) return;
  int i = (int)floor(g.s);
  for (int k = i; k < i + 160; k++) {
    const TP& q = S(k);
    if (q.vmax < g.aheadVmax) { g.aheadVmax = q.vmax; g.aheadVmaxD = (float)(k - g.s); }
    if (g.jumpD < 0 && (q.flags & F_APPROACH) && k < i + 140) {
      g.jumpA = q.ja; g.jumpB = q.jb;
      int e = k;
      while (e < k + 80 && !(S(e).flags & F_LAUNCH)) e++;
      g.jumpD = (float)(e - g.s);
    }
    if (q.flags & F_LAUNCH) break;
  }
  if (g_forkPending) g.forkD = (float)(g_main.size() - 1 - g.s);
}

static void updateCars(float dt) {
  for (int k = 0; k < NCARS; k++) {
    double sk = g.s - k * CARGAP;
    if (!g.air && sk >= g.trackOkFrom) g.cars[k] = frameAt(sk);
    else if (g.air && k == 0) g.cars[0] = {g.ap, g.aF, g.aU};
    else g.cars[k] = trailAt(k * CARGAP);
  }
  float up = (g.air || g.gN < 0.45f) ? 1.0f : 0.0f;
  g.armsUp += (up - g.armsUp) * fminf(1.0f, dt * 6);
}

static void stepDebris(float dt) {
  for (auto& d : g.debris) {
    d.v.y -= G * dt;
    d.p += d.v * dt;
    float gh = fmaxf(groundH(d.p.x, d.p.z), WATER_Y) + 0.4f;
    if (d.p.y < gh) {
      d.p.y = gh;
      if (d.v.y < -3) { d.v.y = -d.v.y * 0.3f; for (int n = 0; n < 4; n++) spawn(d.p, v3(g_fx.r(-2, 2), g_fx.r(0.5f, 2), g_fx.r(-2, 2)), 1.5f, 0.8f, hexc(0x6a625a), 1); }
      else d.v.y = 0;
      d.v.x *= 0.6f; d.v.z *= 0.6f; d.w *= 0.6f;
    }
    float wl = len(d.w);
    if (wl > 1e-4f) {
      V3 ax = d.w * (1 / wl);
      float an = wl * dt, c = cosf(an), s = sinf(an);
      auto rot = [&](V3 v) { return v * c + cross(ax, v) * s + ax * (dot(ax, v) * (1 - c)); };
      d.ax = rot(d.ax); d.ay = rot(d.ay); d.az = rot(d.az);
    }
  }
}

// ---------- per frame ----------
static void cameraUpdate(float dt, float mx, float my, bool mouseMoved) {
  if (mouseMoved) g.lookIdle = 0; else g.lookIdle += dt;
  float ty = 0, tp = 0;
  if (g.lookIdle < 2.5f && g.state == ST_RIDE) { ty = -clampf(mx, -1, 1) * 1.4f; tp = -clampf(my, -1, 1) * 0.7f; }
  g.lookYaw += (ty - g.lookYaw) * fminf(1.0f, dt * 6);
  g.lookPitch += (tp - g.lookPitch) * fminf(1.0f, dt * 6);
  Pose fc = g.cars[0];
  V3 R = cross(fc.f, fc.u);
  float k = 1 - expf(-dt * 4);
  int mode = g.state == ST_TITLE ? 2 : g.camMode;
  if (g.state == ST_CRASH) {
    V3 c = {0, 0, 0};
    for (auto& d : g.debris) c += d.p;
    if (!g.debris.empty()) c = c * (1.0f / g.debris.size());
    float a = g.stateT * 0.25f + 0.6f;
    V3 want = c + v3(cosf(a) * 16, 7, sinf(a) * 16);
    float gh = groundH(want.x, want.z);
    if (want.y < gh + 2) want.y = gh + 2;
    g.chaseP = lerp(g.chaseP, want, 1 - expf(-dt * 2));
    g.camP = g.chaseP; g.camF = norm(c - g.camP); g.camU = UPV; g.fov = 1.15f;
    return;
  }
  if (mode == 0) {
    V3 eye = fc.p + fc.u * 1.62f - R * 0.36f - fc.f * 0.15f;
    V3 f = fc.f * cosf(g.lookYaw) - R * sinf(g.lookYaw);
    f = norm(f * cosf(g.lookPitch) + fc.u * sinf(g.lookPitch));
    g.camU = norm(lerp(g.camU, fc.u, 1 - expf(-dt * 22)));
    g.camP = eye; g.camF = f;
    float want = 1.32f + clampf((fabsf(g.v) - 15) * 0.011f, 0, 0.38f);
    g.fov += (want - g.fov) * k;
  } else if (mode == 1) {
    Pose lc = g.cars[NCARS - 1];
    V3 bk = norm(v3(lc.f.x, 0, lc.f.z));
    if (hlen(lc.f) < 0.2f) bk = norm(g.cars[0].p - lc.p);
    V3 want = lc.p - bk * 9 + UPV * 4.2f;
    float gh = groundH(want.x, want.z);
    if (want.y < gh + 1.5f) want.y = gh + 1.5f;
    g.chaseP = lerp(g.chaseP, want, 1 - expf(-dt * 5));
    g.camP = g.chaseP; g.camF = norm(fc.p + UPV * 0.8f - g.camP); g.camU = UPV;
    g.fov += (1.25f - g.fov) * k;
  } else {
    g.cineT += dt;
    bool passed = dot(g.cineP - fc.p, g.carVel) < -40 * fmaxf(len(g.carVel), 1);
    if (g.cineT > 7 || passed || len(g.cineP - fc.p) > 260) {
      g.cineT = 0;
      int idx = (int)g.s + (int)g_fx.r(60, 110);
      if (idx > trackLen() - 2) idx = trackLen() - 2;
      const TP& q = S(idx);
      V3 sd = norm(cross(q.f, UPV));
      if (len(cross(q.f, UPV)) < 0.1f) sd = v3(1, 0, 0);
      g.cineP = q.p + sd * (g_fx.chance(0.5f) ? 1.0f : -1.0f) * g_fx.r(9, 22) + UPV * g_fx.r(1, 9);
      float gh = fmaxf(groundH(g.cineP.x, g.cineP.z), WATER_Y);
      if (g.cineP.y < gh + 1.6f) g.cineP.y = gh + 1.6f;
    }
    g.camP = g.cineP; g.camF = norm(g.cars[1].p - g.camP); g.camU = UPV;
    g.fov += (0.95f - g.fov) * k;
  }
  if (g.shake > 0.01f) {
    float s = g.shake * 0.12f;
    g.camP += v3(g_fx.r(-s, s), g_fx.r(-s, s), g_fx.r(-s, s));
  }
}

static void update(float rdt, bool boostKey, bool brakeKey, int lean, float mx, float my, bool mouseMoved) {
  g.time += rdt;
  float dt = rdt * g.slowmo;
  g.stateT += rdt;
  g.lean = lean;
  if (g.screamCD > 0) g.screamCD -= rdt;
  g.shake = fmaxf(0, g.shake - rdt * 2);
  g.flash = fmaxf(0, g.flash - rdt * 1.5f);
  g.coinFlash = fmaxf(0, g.coinFlash - rdt * 3);
  if (g.state == ST_CRASH) g.slowmo = fminf(1.0f, g.slowmo + rdt * 0.25f);
  if (g.state != ST_CRASH) {
    bool b = boostKey, br = brakeKey;
    if (g.demo) autopilot(b, br);
    static float acc = 0;
    acc += dt;
    const float step = 1 / 120.0f;
    int n = 0;
    while (acc >= step && n < 12 && g.state != ST_CRASH) {
      physStep(step, b, br);
      acc -= step; n++;
    }
    if (n >= 12) acc = 0;
    if (g.state != ST_CRASH) {
      updateCars(dt);
      g.topSpeed = fmaxf(g.topSpeed, g.v);
      // coins
      Pose fc = g.cars[0];
      V3 head = fc.p + fc.u * 1.4f;
      for (auto& c : g_coins) {
        if (c.taken) continue;
        V3 d = c.p - head;
        if (fabsf(d.x) > 4 || fabsf(d.y) > 4 || fabsf(d.z) > 4) continue;
        if (dot(d, d) < 2.6f * 2.6f) {
          c.taken = true;
          if (g.demo) continue;
          g.coins++; g.score += 50 * g.combo; g.boost = fminf(1, g.boost + 0.1f); g.coinFlash = 1;
          sfx(1320, 1320, 0.08f, 0.16f, W_SQUARE, 0.001f); sfx(1760, 1760, 0.25f, 0.14f, W_SQUARE, 0.06f);
          for (int k = 0; k < 10; k++) spawn(c.p, g.carVel * 0.5f + v3(g_fx.r(-3, 3), g_fx.r(-3, 3), g_fx.r(-3, 3)), 0.5f, 0.1f, hexc(0xffd84a), 0);
        }
      }
    }
  } else {
    stepDebris(dt);
  }
  // generation + streaming
  if (!g_forkPending && g_main.size() < g.s + 1500) genMore((size_t)(g.s + 1700));
  buildPendingTrack();
  lookahead();
  if (g.demo) {
    // keep the camera's view of the track alive
  }
  // particles
  Pose fc = g.cars[0];
  V3 R = cross(fc.f, fc.u);
  if (g.state != ST_CRASH) {
    if (g.braking && fabsf(g.v) > 4)
      for (int k = 0; k < 3; k++) {
        int car = g_fx.i(NCARS);
        Pose c = g.cars[car];
        V3 Rc = cross(c.f, c.u);
        spawn(c.p + Rc * (g_fx.chance(0.5f) ? 0.62f : -0.62f), c.f * (g.v * 0.6f) + v3(g_fx.r(-2, 2), g_fx.r(0, 3), g_fx.r(-2, 2)),
              g_fx.r(0.15f, 0.4f), 0.06f, hexc(0xffb347), 0);
      }
    if (g.boosting && !g.air) {
      Pose c = g.cars[NCARS - 1];
      for (int k = 0; k < 3; k++)
        spawn(c.p - c.f * 1.6f + c.u * 0.4f + v3(g_fx.r(-0.3f, 0.3f), g_fx.r(-0.3f, 0.3f), g_fx.r(-0.3f, 0.3f)),
              c.f * (g.v * 0.5f) + v3(g_fx.r(-1, 1), g_fx.r(-1, 1), g_fx.r(-1, 1)), g_fx.r(0.2f, 0.45f), 0.14f, hexc(0x4ad8ff), 0);
    }
    float sp = len(g.carVel);
    if (sp > 20 && (g.camMode == 0 || g.state == ST_TITLE)) {
      int n = (int)((sp - 20) * 0.25f) + 1;
      for (int k = 0; k < n; k++) {
        V3 cr = norm(cross(g.camF, g.camU)), cu = cross(cr, g.camF);
        float a = g_fx.r(0, TAU), rr = g_fx.r(3, 9);
        spawn(g.camP + g.camF * g_fx.r(18, 40) + cr * cosf(a) * rr + cu * sinf(a) * rr * 0.7f, v3(0, 0, 0), 0.5f, 0.02f, v3(1, 1, 1), 2);
      }
    }
  }
  for (size_t i = 0; i < g.parts.size();) {
    Particle& p = g.parts[i];
    p.life -= dt;
    if (p.life <= 0) { p = g.parts.back(); g.parts.pop_back(); continue; }
    if (p.kind == 0) p.v.y -= G * 0.5f * dt;
    if (p.kind == 1) { p.v *= 1 - dt * 0.8f; p.size += dt * 0.8f; }
    p.p += p.v * dt;
    i++;
  }
  for (size_t i = 0; i < g.banners.size();) {
    g.banners[i].age += rdt;
    if (g.banners[i].age > 2.4f) g.banners.erase(g.banners.begin() + i); else i++;
  }
  // biome + sky blend
  float w[NB]; biomeW(g.camP.x, g.camP.z, w);
  float kb = fminf(1.0f, rdt * 1.2f);
  int top = 0;
  for (int i = 0; i < NB; i++) { g.bw[i] += (w[i] - g.bw[i]) * kb; if (w[i] > w[top]) top = i; }
  if (top != g.curBiome) {
    if (g.curBiome >= 0 && g.state == ST_RIDE) g.biomeToast = 3.5f;
    g.curBiome = top;
    static const int keys[NB] = {0, 2, -3, 5, -5, 7};
    g_aKey = keys[top];
    g_aMinor = (top == B_NEON || top == B_VOLCANO) ? 1 : 0;
  }
  g.biomeToast = fmaxf(0, g.biomeToast - rdt);
  cameraUpdate(rdt, mx, my, mouseMoved);
  chunkUpdate(g.camP, 4);
  // free far track meshes + coins
  for (size_t i = 0; i < g_tmesh.size();) {
    V3 d = g_tmesh[i].c - g.camP;
    if (dot(d, d) > 1700.0f * 1700.0f) { freeMesh(g_tmesh[i].gm); g_tmesh[i] = g_tmesh.back(); g_tmesh.pop_back(); }
    else i++;
  }
  static float coinClean = 0;
  coinClean += rdt;
  if (coinClean > 3) {
    coinClean = 0;
    for (size_t i = 0; i < g_coins.size();) {
      V3 d = g_coins[i].p - g.camP;
      if (g_coins[i].taken || dot(d, d) > 2000.0f * 2000.0f) { g_coins[i] = g_coins.back(); g_coins.pop_back(); }
      else i++;
    }
  }
  // audio
  float sp = len(g.carVel);
  bool riding = g.state != ST_CRASH;
  g_aWind = riding ? clampf(sp / 42, 0, 1.3f) * clampf(sp / 42, 0, 1.3f) * (g.camMode == 0 || g.demo ? 0.75f : 0.4f) : 0;
  g_aRumble = riding && !g.air ? clampf(sp / 35, 0, 1) * 0.55f : 0;
  g_aScreech = riding && !g.air ? clampf((g.latFrac - 0.65f) / 0.35f, 0, 1) + (g.braking && fabsf(g.v) > 3 ? 0.5f : 0) : 0;
  g_aBoost = g.boosting && riding ? 1.0f : 0.0f;
  g_aInt = clampf(sp / 40, 0, 1);
}

// ---------- drawing ----------
static V3 g_camR, g_camUp;

static void drawCar(Mesh& o, const Pose& c, int idx, bool pov) {
  V3 R = cross(c.f, c.u), U = c.u, F = c.f;
  const Biome& B = g_bio[S((int)g.s).biome];
  uint32_t body = rgba(B.car), dark = rgba(hexc(0x1c1c22)), seat = rgba(hexc(0x2a2a33)), trim = rgba(hexc(0xeeeeee));
  V3 base = c.p + U * 0.55f;
  box(o, base, R * 0.78f, U * 0.36f, F * 1.3f, body);
  box(o, base + U * 0.37f, R * 0.8f, U * 0.03f, F * 1.32f, trim);
  box(o, base + U * 0.55f - F * 1.2f, R * 0.78f, U * 0.25f, F * 0.1f, body);
  if (idx == 0) {
    box(o, base + F * 1.55f - U * 0.08f, R * 0.7f, U * 0.26f, F * 0.28f, body);
    box(o, base + F * 1.84f - U * 0.05f, R * 0.12f, U * 0.08f, F * 0.02f, rgba(hexc(0xfff2b0)), true);
  }
  for (int sx = -1; sx <= 1; sx += 2)
    for (int fz = -1; fz <= 1; fz += 2) box(o, c.p + R * (0.62f * sx) + F * (0.9f * fz) + U * 0.06f, R * 0.08f, U * 0.15f, F * 0.2f, dark);
  box(o, base + U * 0.6f + F * 0.25f, R * 0.7f, U * 0.035f, F * 0.035f, dark);  // lap bar
  static const uint32_t shirts[6] = {0x2f7fe0, 0xe0402f, 0x2fbf5a, 0xf0c02a, 0x9a4fe0, 0xf07ab0};
  static const uint32_t skins[4] = {0xf1c7a5, 0xc68b5e, 0x8d5a3b, 0xe8b38f};
  for (int sx = -1; sx <= 1; sx += 2) {
    uint32_t hsh = hash3(idx, sx, g.seed);
    uint32_t shirt = rgba(hexc(shirts[hsh % 6])), skin = rgba(hexc(skins[(hsh >> 4) % 4])), hair = rgba(hexc((hsh >> 8) & 1 ? 0x2a1a10 : 0xd8a040));
    V3 sp = base + R * (0.36f * sx) - F * 0.3f + U * 0.15f;
    box(o, sp + U * 0.05f, R * 0.3f, U * 0.08f, F * 0.32f, seat);
    bool me = pov && idx == 0 && sx == -1;
    if (!me) {
      box(o, sp + U * 0.48f, R * 0.17f, U * 0.3f, F * 0.12f, shirt);
      box(o, sp + U * 0.95f, R * 0.13f, U * 0.15f, F * 0.14f, skin);
      box(o, sp + U * 1.11f - F * 0.02f, R * 0.14f, U * 0.05f, F * 0.15f, hair);
    }
    float brave = ((hsh >> 12) & 3) == 0 ? 1.0f : g.armsUp;
    for (int as = -1; as <= 1; as += 2) {
      V3 sh = sp + U * 0.72f + R * (0.2f * as);
      V3 down = sp + U * 0.6f + F * 0.55f + R * (0.12f * as);
      V3 up = me ? sh + U * 0.45f + F * 1.0f + R * (0.12f * as) : sh + U * 0.72f + F * 0.3f + R * (0.16f * as);
      V3 hand = lerp(down, up, brave);
      beam(o, sh, hand, 0.05f, 0.05f, F, me ? skin : shirt);
      box(o, hand, R * 0.06f, U * 0.06f, F * 0.06f, skin);
    }
  }
}

static void drawCoin(Mesh& op, Mesh& ob, V3 c) {
  float a = g.time * 3 + c.x * 0.1f;
  V3 r = v3(cosf(a), 0, sinf(a)) * 0.55f, u = UPV * 0.55f, n = cross(r, u) * (0.12f / 0.3025f);
  uint32_t gold = rgba(hexc(0xffcf3a)), rim = rgba(hexc(0xc88a1a));
  for (int k = 0; k < 8; k++) {
    float a0 = TAU * k / 8, a1 = TAU * (k + 1) / 8;
    V3 p0 = r * cosf(a0) + u * sinf(a0), p1 = r * cosf(a1) + u * sinf(a1);
    triE(op, c + n, c + n + p0, c + n + p1, gold);
    triE(op, c - n, c - n + p0, c - n + p1, gold);
    quadE(op, c + n + p0, c - n + p0, c - n + p1, c + n + p1, rim);
  }
  bill(ob, c, g_camR, g_camUp, 1.3f, rgba(hexc(0x5a4210), 0));
}

static void gradRect(Mesh& o, float x, float y, float w, float h, uint32_t c0, uint32_t c1, bool vertical) {
  V3 a = v3(x, y, 0), b = v3(x + w, y, 0), c = v3(x + w, y + h, 0), d = v3(x, y + h, 0), z = {0, 0, 0};
  uint32_t ca = c0, cb = vertical ? c0 : c1, cc = c1, cd = vertical ? c1 : c0;
  vput(o, a, z, ca); vput(o, b, z, cb); vput(o, c, z, cc);
  vput(o, a, z, ca); vput(o, c, z, cc); vput(o, d, z, cd);
}

static void drawWorld() {
  DO.clear(); DB.clear();
  g_statics.clear();
  g_camR = norm(cross(g.camF, g.camU)); g_camUp = cross(g_camR, g.camF);
  float farD = CRAD * CHUNK + 60;
  for (auto& kv : g_chunks) {
    const Chunk& c = kv.second;
    if (!c.gm.n) continue;
    V3 d = c.c - g.camP; d.y = 0;
    float dd = len(d);
    if (dd > farD) continue;
    if (dd > CHUNK * 1.6f && dot(d, g.camF) < -CHUNK * 0.75f) continue;
    g_statics.push_back(&c.gm);
  }
  for (auto& t : g_tmesh) {
    V3 d = t.c - g.camP;
    float dd = len(d);
    if (dd > 1300) continue;
    if (dd > 80 && dot(d, g.camF) < -60) continue;
    g_statics.push_back(&t.gm);
  }
  // water
  V3 wc = {0, 0, 0}; float glowW = 0;
  for (int i = 0; i < NB; i++) { wc += g_bio[i].water * g.bw[i]; if (g_bio[i].glowWater) glowW += g.bw[i]; }
  {
    const float T = 260;
    float cx = floorf(g.camP.x / T) * T, cz = floorf(g.camP.z / T) * T;
    uint32_t col = rgba(wc);
    for (int j = -5; j <= 5; j++)
      for (int i = -5; i <= 5; i++) {
        V3 a = v3(cx + i * T, WATER_Y, cz + j * T), b = a + v3(T, 0, 0), c = a + v3(T, 0, T), d = a + v3(0, 0, T);
        if (glowW > 0.5f) quadE(DO, a, b, c, d, col);
        else { V3 n = UPV; vput(DO, a, n, col); vput(DO, b, n, col); vput(DO, c, n, col); vput(DO, a, n, col); vput(DO, c, n, col); vput(DO, d, n, col); }
      }
  }
  // train
  if (g.state != ST_CRASH) {
    bool pov = g.camMode == 0 && g.state == ST_RIDE;
    for (int k = 0; k < NCARS; k++) drawCar(DO, g.cars[k], k, pov);
  } else {
    for (auto& d : g.debris) box(DO, d.p, d.ax, d.ay, d.az, d.col);
  }
  // coins
  for (auto& c : g_coins) {
    if (c.taken) continue;
    V3 d = c.p - g.camP;
    if (fabsf(d.x) > 450 || fabsf(d.z) > 450) continue;
    if (dot(d, g.camF) < -5) continue;
    drawCoin(DO, DB, c.p);
  }
  // particles
  for (auto& p : g.parts) {
    float a = p.life / p.max;
    if (p.kind == 0) bill(DB, p.p, g_camR, g_camUp, p.size * (0.5f + a), rgba(p.col * a, 0));
    else if (p.kind == 1) bill(DB, p.p, g_camR, g_camUp, p.size, pm(p.col, a * 0.5f));
    else {
      V3 tail = p.p - g.carVel * 0.05f;
      streak(DB, p.p, tail, g.camP, 0.015f, rgba(v3(1, 1, 1) * (0.35f * a), 0));
    }
  }
}

static void drawHud() {
  DU.clear();
  float u = g_H / 900.0f, W = g_W, H = g_H;
  char b[96];
  uint32_t white = pm(v3(1, 1, 1), 1), dim = pm(v3(1, 1, 1), 0.65f), yel = pm(hexc(0xffd84a), 1), red = pm(hexc(0xff4a3a), 1),
           grn = pm(hexc(0x7dffb0), 1), cyan = pm(hexc(0x6ad7ff), 1);
  // g-force vignette: grey-out above 4 g, red-out below -1
  float grey = clampf((g.gN - 3.6f) / 2.0f, 0, 0.85f), redo = clampf((-g.gN - 0.6f) / 1.0f, 0, 0.6f);
  if (g.state == ST_RIDE && (grey > 0 || redo > 0)) {
    V3 vc = grey > redo ? v3(0, 0, 0) : v3(0.5f, 0, 0);
    float a = fmaxf(grey, redo);
    uint32_t c0 = pm(vc, a), c1 = pm(vc, 0);
    float e = W * 0.28f;
    gradRect(DU, 0, 0, e, H, c0, c1, false);
    gradRect(DU, W - e, 0, e, H, c1, c0, false);
    gradRect(DU, 0, 0, W, H * 0.3f, c0, c1, true);
    gradRect(DU, 0, H * 0.7f, W, H * 0.3f, c1, c0, true);
  }
  if (g.flash > 0) rect2(DU, 0, 0, W, H, pm(v3(1, 1, 1), g.flash * 0.6f));

  if (g.state == ST_TITLE) {
    rect2(DU, 0, 0, W, H, pm(v3(0, 0, 0), 0.18f));
    const char* name = "COASTR";
    static const uint32_t lc[6] = {0xff4a5a, 0xffb31a, 0xffe14a, 0x7dff8a, 0x4ad8ff, 0xb07aff};
    float sz = 150 * u, x = W * 0.5f - textW(name, sz) * 0.5f;
    for (int i = 0; name[i]; i++) {
      char ch[2] = {name[i], 0};
      float y = H * 0.2f + sinf(g.time * 2.2f + i * 0.7f) * 10 * u;
      textS(DU, x, y, sz, ch, pm(hexc(lc[i]), 1));
      x += textW(ch, sz);
    }
    textS(DU, W * 0.5f, H * 0.2f + 165 * u, 28 * u, "AN ENDLESS PROCEDURAL ROLLERCOASTER", white, 1);
    float y = H * 0.56f;
    const char* lines[] = {"W / UP  boost          S / DOWN  brake", "A D  lean into turns, steer in the air, pick forks",
                           "C  camera      M  music      F11  fullscreen"};
    for (auto l : lines) { textS(DU, W * 0.5f, y, 22 * u, l, dim, 1); y += 32 * u; }
    if (fmodf(g.time, 1.0f) < 0.7f) textS(DU, W * 0.5f, H * 0.8f, 40 * u, "PRESS SPACE TO RIDE", yel, 1);
    if (g.best > 0) { snprintf(b, sizeof b, "BEST  %d", (int)g.best); textS(DU, W * 0.5f, H * 0.88f, 24 * u, b, dim, 1); }
    return;
  }
  // score
  snprintf(b, sizeof b, "%d", (int)g.score);
  textS(DU, 28 * u, 22 * u, 52 * u, b, white);
  snprintf(b, sizeof b, "x%.1f", g.combo);
  textS(DU, 30 * u, 82 * u, 30 * u, b, g.combo >= 3 ? yel : white);
  snprintf(b, sizeof b, "%.2f km   %d coins", g.dist / 1000, g.coins);
  textS(DU, 30 * u, 120 * u, 20 * u, b, g.coinFlash > 0 ? yel : dim);
  // speed
  float kmh = fabsf(g.v) * 3.6f;
  if (g.air) kmh = len(g.av) * 3.6f;
  snprintf(b, sizeof b, "%d", (int)kmh);
  textS(DU, W * 0.5f, H - 138 * u, 70 * u, b, white, 1);
  textS(DU, W * 0.5f, H - 66 * u, 16 * u, "KM/H", dim, 1);
  float bx = W * 0.5f - 280 * u, bw = 560 * u, by = H - 40 * u, bh = 12 * u;
  const float VMAXBAR = 50;
  rect2(DU, bx - 2 * u, by - 2 * u, bw + 4 * u, bh + 4 * u, pm(v3(0, 0, 0), 0.5f));
  if (g.jumpD >= 0) rect2(DU, bx + bw * clampf(g.jumpA / VMAXBAR, 0, 1), by - 6 * u, bw * clampf((g.jumpB - g.jumpA) / VMAXBAR, 0, 1), bh + 12 * u, pm(hexc(0x3dff8a), 0.45f));
  float sf = clampf(fabsf(g.v) / VMAXBAR, 0, 1);
  V3 sc = lerp(hexc(0x4ad8ff), hexc(0xff4a8a), sf);
  rect2(DU, bx, by, bw * sf, bh, pm(sc, 1));
  if (g.aheadVmax < VMAXBAR) rect2(DU, bx + bw * g.aheadVmax / VMAXBAR - 2 * u, by - 8 * u, 4 * u, bh + 16 * u, red);
  // g meter
  snprintf(b, sizeof b, "%.1f G", g.gN);
  textS(DU, W * 0.5f + 300 * u, H - 54 * u, 26 * u, b, g.gN < 0 ? cyan : g.gN > 4 ? red : white);
  // lateral meter
  {
    float lw = 200 * u, lx = W * 0.5f - lw * 0.5f, ly = H - 160 * u;
    rect2(DU, lx, ly, lw, 6 * u, pm(v3(0, 0, 0), 0.45f));
    float f = clampf(g.gLat / LATG, -1.2f, 1.2f);
    V3 lc = g.latFrac > 0.8f ? hexc(0xff4a3a) : g.latFrac > 0.55f ? hexc(0xffb31a) : hexc(0xffffff);
    if (f > 0) rect2(DU, lx + lw * 0.5f, ly, lw * 0.5f * f, 6 * u, pm(lc, 1));
    else rect2(DU, lx + lw * 0.5f + lw * 0.5f * f, ly, -lw * 0.5f * f, 6 * u, pm(lc, 1));
    rect2(DU, lx + lw * 0.5f - 1 * u, ly - 4 * u, 2 * u, 14 * u, dim);
    if (g.latFrac > 0.6f && !g.air) {
      bool wantLeft = g.gLat > 0;
      textS(DU, W * 0.5f, ly - 34 * u, 24 * u, wantLeft ? "<<  LEAN" : "LEAN  >>", (fmodf(g.time, 0.3f) < 0.18f) ? red : white, 1);
    }
  }
  // boost
  {
    float x = 30 * u, y = H - 60 * u, w = 220 * u;
    textS(DU, x, y - 30 * u, 18 * u, "BOOST  [W]", dim);
    rect2(DU, x, y, w, 12 * u, pm(v3(0, 0, 0), 0.5f));
    rect2(DU, x, y, w * g.boost, 12 * u, pm(g.boosting ? hexc(0x9af0ff) : hexc(0x4ad8ff), 1));
  }
  // warnings
  float wy = 165 * u;
  bool flashOn = fmodf(g.time, 0.4f) < 0.25f;
  if (!g.air && g.state == ST_RIDE) {
    if (g.forkD >= 0 && g.forkD < 360) {
      snprintf(b, sizeof b, "FORK IN %d m", (int)g.forkD);
      textS(DU, W * 0.5f, wy, 30 * u, b, white, 1);
      for (int s = 0; s < 2; s++) {
        bool on = g_forkChoice == s;
        snprintf(b, sizeof b, s == 0 ? "[A]  %s" : "%s  [D]", g_brLabel[s]);
        float x = W * 0.5f + (s == 0 ? -40 * u : 40 * u);
        float tw = textW(b, 22 * u);
        if (on) rect2(DU, s == 0 ? x - tw - 12 * u : x - 12 * u, wy + 40 * u, tw + 24 * u, 34 * u, pm(hexc(0x3dff8a), 0.3f));
        textS(DU, x, wy + 44 * u, 22 * u, b, on ? grn : dim, s == 0 ? 2 : 0);
      }
      wy += 90 * u;
    }
    if (g.jumpD >= 0) {
      snprintf(b, sizeof b, "JUMP %d m   %d-%d KM/H", (int)g.jumpD, (int)(g.jumpA * 3.6f), (int)(g.jumpB * 3.6f));
      bool inW = g.v >= g.jumpA && g.v <= g.jumpB;
      textS(DU, W * 0.5f, wy, 30 * u, b, inW ? grn : yel, 1);
      const char* hint = inW ? "HOLD IT" : g.v < g.jumpA ? "BOOST!" : "BRAKE!";
      textS(DU, W * 0.5f, wy + 36 * u, 26 * u, hint, inW ? grn : (flashOn ? red : white), 1);
      wy += 80 * u;
    }
    if (g.aheadVmax < 99) {
      float mk = g.aheadVmax * 3.6f;
      if (g.v > g.aheadVmax - 1.0f) {
        snprintf(b, sizeof b, "TOO FAST!  MAX %d KM/H", (int)mk);
        textS(DU, W * 0.5f, wy, 34 * u, b, flashOn ? red : white, 1);
        textS(DU, W * 0.5f, wy + 40 * u, 20 * u, "brake [S]  or lean into it [A/D]", dim, 1);
      } else if (g.v > g.aheadVmax - 5) {
        snprintf(b, sizeof b, "CAREFUL  MAX %d KM/H", (int)mk);
        textS(DU, W * 0.5f, wy, 26 * u, b, yel, 1);
      }
    }
  }
  // banners
  float by2 = H * 0.36f;
  for (int i = (int)g.banners.size() - 1; i >= 0; i--) {
    Banner& bn = g.banners[i];
    float t = bn.age;
    float pop = t < 0.15f ? 0.6f + t / 0.15f * 0.5f : t < 0.3f ? 1.1f - (t - 0.15f) / 0.15f * 0.1f : 1.0f;
    float a = t > 1.8f ? 1 - (t - 1.8f) / 0.6f : 1;
    float y = by2 - t * 20 * u;
    textS(DU, W * 0.5f, y, 44 * u * pop, bn.t, pm(bn.col, a), 1, a);
    textS(DU, W * 0.5f, y + 50 * u * pop, 26 * u, bn.sub, pm(v3(1, 1, 1), a * 0.9f), 1, a);
    by2 += 90 * u;
  }
  if (g.biomeToast > 0 && g.curBiome >= 0) {
    float a = fminf(1.0f, g.biomeToast) * fminf(1.0f, (3.5f - g.biomeToast) * 3);
    textS(DU, W * 0.5f, H * 0.12f - 30 * u, 18 * u, "NOW ENTERING", pm(v3(1, 1, 1), a * 0.7f), 1, a);
    textS(DU, W * 0.5f, H * 0.12f, 46 * u, g_bio[g.curBiome].name, pm(v3(1, 1, 1), a), 1, a);
  }
  textS(DU, W - 24 * u, 24 * u, 16 * u, g.camMode == 0 ? "C: RIDER CAM" : g.camMode == 1 ? "C: CHASE CAM" : "C: TRACKSIDE CAM", dim, 2);
  if (g.state == ST_CRASH && g.stateT > 0.8f) {
    float a = clampf((g.stateT - 0.8f) * 2, 0, 1);
    rect2(DU, 0, 0, W, H, pm(v3(0, 0, 0), 0.45f * a));
    textS(DU, W * 0.5f, H * 0.22f, 110 * u, "WRECKED", pm(hexc(0xff4a3a), a), 1, a);
    textS(DU, W * 0.5f, H * 0.22f + 120 * u, 30 * u, g.crashMsg, pm(v3(1, 1, 1), a), 1, a);
    float y = H * 0.48f;
    snprintf(b, sizeof b, "SCORE  %d%s", (int)g.score, g.newBest ? "   NEW BEST!" : "");
    textS(DU, W * 0.5f, y, 40 * u, b, pm(g.newBest ? hexc(0xffd84a) : v3(1, 1, 1), a), 1, a); y += 56 * u;
    snprintf(b, sizeof b, "%.2f km   top %d km/h   %d coins   %d stunts   %.1fs air   peak %.1f G", g.dist / 1000, (int)(g.topSpeed * 3.6f),
             g.coins, g.stunts, g.totalAir, g.gPeak);
    textS(DU, W * 0.5f, y, 22 * u, b, pm(v3(1, 1, 1), a * 0.8f), 1, a); y += 40 * u;
    snprintf(b, sizeof b, "BEST  %d     TRACK #%u", (int)g.best, g.seed);
    textS(DU, W * 0.5f, y, 22 * u, b, pm(v3(1, 1, 1), a * 0.7f), 1, a);
    if (g.stateT > 1.6f) textS(DU, W * 0.5f, H * 0.8f, 30 * u, "SPACE  new track        R  ride this one again", pm(hexc(0xffd84a), a), 1, a);
  }
}

static void buildPCs(PC& sky, PC& p3, PC& ui) {
  float aspect = g_W / g_H;
  V3 top = {0, 0, 0}, hor = {0, 0, 0}, sun = {0, 0, 0};
  float sunI = 0, fog = 0, stars = 0, clouds = 0;
  for (int i = 0; i < NB; i++) {
    float w = g.bw[i];
    top += g_bio[i].skyTop * w; hor += g_bio[i].skyHor * w; sun += g_bio[i].sunDir * w;
    sunI += g_bio[i].sunI * w; fog += g_bio[i].fog * w; clouds += g_bio[i].clouds * w;
    if (g_bio[i].stars) stars += w;
  }
  sun = norm(sun);
  fog *= 1.55f;
  V3 amb = lerp(hor, top, 0.45f) * 0.85f + v3(0.12f, 0.12f, 0.12f);
  V3 f = g.camF, r = g_camR, up = g_camUp;
  float th = tanf(g.fov * 0.5f);
  memset(&sky, 0, sizeof sky);
  V3 rs = r * (th * aspect), us = up * th;
  float* s = sky.vp;
  s[0] = rs.x; s[1] = rs.y; s[2] = rs.z;
  s[4] = us.x; s[5] = us.y; s[6] = us.z;
  s[8] = f.x; s[9] = f.y; s[10] = f.z;
  s[12] = g.time; s[13] = stars; s[14] = clouds;
  sky.a[0] = sun.x; sky.a[1] = sun.y; sky.a[2] = sun.z; sky.a[3] = sunI;
  sky.b[0] = top.x; sky.b[1] = top.y; sky.b[2] = top.z;
  sky.c[0] = hor.x; sky.c[1] = hor.y; sky.c[2] = hor.z;
  M4 proj = perspRevInf(g.fov, aspect, 0.08f);
  M4 view = lookDir(g.camP, g.camF, g.camU);
  M4 vp = mmul(proj, view);
  memcpy(p3.vp, vp.m, 64);
  p3.a[0] = g.camP.x; p3.a[1] = g.camP.y; p3.a[2] = g.camP.z; p3.a[3] = fog;
  p3.b[0] = sun.x; p3.b[1] = sun.y; p3.b[2] = sun.z; p3.b[3] = sunI;
  p3.c[0] = hor.x; p3.c[1] = hor.y; p3.c[2] = hor.z; p3.c[3] = g.time;
  p3.d[0] = amb.x; p3.d[1] = amb.y; p3.d[2] = amb.z; p3.d[3] = 0;
  M4 o = ortho2d(g_W, g_H);
  memset(&ui, 0, sizeof ui);
  memcpy(ui.vp, o.m, 64);
}
