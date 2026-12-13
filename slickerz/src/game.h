// SLICKERZ - police tower defense / incremental roguelite in an endless procedural downtown.
#pragma once
#include <stdio.h>
#include <algorithm>

// ------------------------------------------------------------------------------------------------ helpers
static bool g_keys[256];
static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rnd() >> 8) * (1.0f / 16777216.0f); }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline uint32_t hash2(int x, int y, uint32_t s) { return hash32((uint32_t)x * 374761393u ^ hash32((uint32_t)y * 668265263u + s)); }
static inline int fdivi(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static inline int ffl(float v) { return (int)floorf(v); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float sgn(float v) { return v < 0 ? -1.0f : 1.0f; }
static bool inRect(float x, float y, float rx, float ry, float rw, float rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }

static void fmtNum(char* o, double v) {
  if (v < 0) v = 0;
  if (v < 10000) sprintf(o, "%d", (int)v);
  else if (v < 1e6) sprintf(o, "%.1fK", v / 1e3);
  else if (v < 1e9) sprintf(o, "%.2fM", v / 1e6);
  else if (v < 1e12) sprintf(o, "%.2fB", v / 1e9);
  else sprintf(o, "%.2fT", v / 1e12);
}

// ------------------------------------------------------------------------------------------------ city layout
// The city is a grid of 60px periods: a 12px road then a 48px block made of 2x2 lots of 24px.
static const float PER = 60, ROAD = 12, LOT = 24;
static inline float ixPos(int i) { return i * PER + ROAD * 0.5f; }
static uint32_t g_seed = 1;

// ------------------------------------------------------------------------------------------------ definitions
struct LmDef { const char* name; int wall, roof, accent, style; float h1, h2, hp; };
static const LmDef LMDEF[] = {
  {"TOWN HALL", C_PALE, C_WHITE, C_YELLOW, 0, 14, 30, 500},
  {"BANK", C_LGRAY, C_PALE, C_YELLOW, 3, 18, 26, 230},
  {"JAIL", C_SLATE2, C_GRAY, C_RED, 2, 14, 22, 280},
  {"HOSPITAL", C_PALE, C_WHITE, C_RED, 1, 18, 34, 230},
  {"TV STATION", C_SLATE, C_SLATE2, C_PINK, 1, 16, 44, 210},
  {"MUSEUM", C_SKIN, C_PYELLOW, C_RUST, 0, 12, 22, 250},
  {"CASINO", C_PLUM, C_PINK, C_YELLOW, 3, 20, 28, 230},
  {"POWER PLANT", C_DTEAL, C_TEAL, C_YELLOW, 2, 12, 36, 270},
  {"COURTHOUSE", C_PALE, C_LGRAY, C_BLUE, 0, 16, 28, 270},
  {"THE MINT", C_GREEN, C_LGREEN, C_YELLOW, 3, 14, 22, 250},
  {"STADIUM", C_GRAY, C_LGRAY, C_LGREEN, 2, 10, 14, 330},
  {"DOCKS", C_BROWN, C_RUST, C_ORANGE, 1, 10, 30, 290},
};
static const int NLMDEF = sizeof(LMDEF) / sizeof(LMDEF[0]);

enum { T_COP, T_SHOT, T_SNIPER, T_GAS, T_CHOPPER, T_COUNT };
struct TDef { const char* name; const char* shortName; float cost, range, dmg, rate; int col; };
static const TDef TD[T_COUNT] = {
  {"BEAT COP", "COP", 40, 44, 3, 2.2f, C_BBLUE},
  {"SHOTGUN SQUAD", "SHOTGN", 100, 36, 8, 1.0f, C_ORANGE},
  {"SWAT SNIPER", "SNIPER", 200, 105, 50, 0.5f, C_PINK},
  {"TEAR GAS", "GAS", 180, 46, 4, 0.55f, C_LIME},
  {"CHOPPER", "HELI", 650, 62, 5, 4.0f, C_YELLOW},
};
static const char* TTAG[T_COUNT] = {"CP", "SG", "SN", "TG", "HL"};

enum { E_THUG, E_RUNNER, E_BRUISER, E_CAR, E_BOSS, E_COUNT };
struct EDef { const char* name; float hp, speed, dps, bounty, xp, w, h; int col, col2; };
static const EDef ED[E_COUNT] = {
  {"THUG", 14, 18, 2.5f, 3, 1, 1.3f, 5, C_RED, C_DPLUM},
  {"RUNNER", 8, 34, 2, 2, 1, 1.1f, 5, C_ORANGE, C_BROWN},
  {"BRUISER", 70, 12, 7, 9, 3, 2.0f, 6.5f, C_PLUM, C_DPLUM},
  {"LOWRIDER", 110, 40, 12, 14, 5, 0, 0, C_PURPLE, C_LAV},
  {"KINGPIN", 1000, 10, 18, 220, 40, 2.4f, 8, C_WHITE, C_PALE},
};

enum { PK_HOLLOW, PK_OVERTIME, PK_BINOC, PK_TAX, PK_FORFEIT, PK_REINF, PK_REPAIR, PK_SURPLUS, PK_CRIT, PK_RICOCHET,
       PK_SPIKES, PK_DONUT, PK_ROOF, PK_FLASH, PK_BUCKSHOT, PK_MARKSMAN, PK_PEPPER, PK_AIR, PK_COUNT };
struct PerkDef { const char* name; const char* l1; const char* l2; int maxS; int need; };
static const PerkDef PK[PK_COUNT] = {
  {"HOLLOW POINTS", "+20% DAMAGE", "FOR ALL UNITS", 8, -1},
  {"OVERTIME", "+20% FIRE RATE", "FOR ALL UNITS", 8, -1},
  {"BINOCULARS", "+15% RANGE", "FOR ALL UNITS", 5, -1},
  {"TAX HIKE", "+30% INCOME", "CITY BUDGET UP", 8, -1},
  {"ASSET SEIZURE", "+40% BOUNTY", "PER ARREST", 6, -1},
  {"REINFORCED", "LANDMARKS +40% HP", "AND FULL REPAIR", 5, -1},
  {"REPAIR CREW", "LANDMARKS HEAL", "+0.6% HP / SEC", 4, -1},
  {"BUDGET CUTS", "UNITS COST", "12% LESS", 4, -1},
  {"CRACK SHOT", "+8% CRIT CHANCE", "CRITS DEAL X3", 5, -1},
  {"RICOCHET", "COP BULLETS", "BOUNCE ONCE MORE", 4, -1},
  {"SPIKE STRIPS", "THE GANG MOVES", "10% SLOWER", 4, -1},
  {"DONUT FUND", "INSTANT CASH:", "45 SEC OF INCOME", 99, -1},
  {"ROOFTOP ACCESS", "BUILDING HEIGHT", "GIVES MORE RANGE", 3, -1},
  {"FLASHBANGS", "10% CHANCE", "TO STUN ON HIT", 4, -1},
  {"BUCKSHOT", "SHOTGUN SPLASH", "+5 RADIUS", 4, T_SHOT},
  {"MARKSMAN", "SNIPER DAMAGE", "+50%", 5, T_SNIPER},
  {"PEPPER SPRAY", "GAS DAMAGE X2", "AND SLOWS MORE", 3, T_GAS},
  {"AIR SUPPORT", "CHOPPER FIRE", "RATE +50%", 4, T_CHOPPER},
};

// ------------------------------------------------------------------------------------------------ state
struct Landmark { int bx, by, kind, num, attackers; float cx, cy, hp, maxhp, r, rTarget, flash, attackT, shootT, lastHit, born; bool alive; };
static const float GRACE = 25;  // seconds a new target is left alone, so there is time to get units there
struct Tower { int lx, ly, type, lvl, kills; float cx, cy, h, cd, spent, ang, ca, flash; };
struct Enemy {
  int type, ix, iy, jx, jy, gx, gy, target;
  float x, y, hp, maxhp, speed, dps, bounty, xp, t, lane, slowT, slowA, stun, flash, anim, wait, ax, ay, prog, shootT;
  bool atk, dead, horiz;
};
struct Gas { float x, y, r, t, dps, slow; };
struct Tracer { float x0, y0, z0, x1, y1, z1, t, life, w; Col c; bool arc; };
struct Particle { float x, y, z, vx, vy, vz, t, life, sz; Col c; bool grav; };
struct FText { float x, y, z, t; char s[24]; Col c; };

static std::vector<Landmark> LM;
static std::vector<Tower> TW;
static std::vector<Enemy> EN;
static std::vector<Gas> GS;
static std::vector<Tracer> TR;
static std::vector<Particle> PT;
static std::vector<FText> FT;

enum { ST_TITLE, ST_PLAY, ST_OVER };
static int g_state = ST_TITLE;
static double g_money, g_earned;
static float g_time, g_spawnAcc, g_raidT, g_lmT, g_bossT, g_overT, g_titleT, g_alarmT, g_shake;
static float g_xp, g_xpNext;
static int g_level, g_kills, g_order, g_budget, g_armory, g_bossKills;
static int g_perk[PK_COUNT], g_pending, g_choice[3];
static bool g_choosing, g_paused, g_unlocked[T_COUNT];
static int g_sel = 0, g_selTower = -1, g_speedIdx = 0, g_camCycle = 0, g_sfxBudget = 0;
static float g_camx, g_camy, g_camTx, g_camTy;
static bool g_camGo;
static char g_msg[80]; static float g_msgT; static Col g_msgC;
static char g_msg2[80]; static float g_msg2T;
static float g_mx, g_my;
static bool g_ld, g_rd, g_ldPrev, g_rdPrev;
static float g_dragX, g_dragY; static bool g_dragging; static float g_dragDist;
static int g_hoverLx, g_hoverLy; static bool g_hoverOk;
static float g_best = 0;
// world zoom: virtual units per world pixel... 2 = default (same view as 320x180, twice the detail), 1 = see 4x the area
static float g_zoom = 2;
static const float ZOOMS[8] = {0.25f, 0.5f, 1, 2, 3, 4, 6, 8};
static int g_zoomIdx = 3;
static void setZoom(int i) {
  g_zoomIdx = i < 0 ? 0 : i > 7 ? 7 : i;
  g_zoom = ZOOMS[g_zoomIdx];
}
// the zoom that shows about the same patch of city as the HUD layout (roughly 320x180 world pixels)
static int homeZoom() { int best = 3; for (int i = 0; i < 8; i++) if (ZOOMS[i] <= g_hs) best = i; return best; }
static bool g_badges = true;
static float g_wx, g_wy;  // mouse in world-virtual space (g_mx/g_my are in HUD space)
// alerts: an attack starting on a target, or a new target to protect, with a "go there" prompt
static int g_alertLm = -1, g_alertKind = 0;  // kind 0 = under attack, 1 = new target
static float g_alertT = 0, g_teleFlash = 0;
static bool g_panel = true;
static int g_panelIdx[24], g_panelRows = 0;
static float g_arrowX[64], g_arrowY[64];
static bool g_arrowOn[64];
static inline float VHW() { return g_rw * 0.5f / g_zoom; }
static inline float VHH() { return g_rh * 0.5f / g_zoom; }
static inline P2 toHud(P2 p) { return {(p.x - SW * 0.5f) * g_zoom / g_hs + SW * 0.5f, (p.y - SH * 0.5f) * g_zoom / g_hs + SH * 0.5f}; }
static inline float TL() { return 1.0f / g_zoom; }  // one real pixel, in world-virtual units

static void say(const char* s, Col c, float t = 3.5f) { strncpy(g_msg, s, 79); g_msg[79] = 0; g_msgT = t; g_msgC = c; }
static void say2(const char* s, float t = 3) { strncpy(g_msg2, s, 79); g_msg2[79] = 0; g_msg2T = t; }

// ------------------------------------------------------------------------------------------------ derived numbers
static float dmgMult() { return (1 + 0.2f * g_perk[PK_HOLLOW]) * (1 + 0.1f * g_armory); }
static float rateMult() { return 1 + 0.2f * g_perk[PK_OVERTIME]; }
static float rangeMult() { return 1 + 0.15f * g_perk[PK_BINOC]; }
static float critCh() { return 0.08f * g_perk[PK_CRIT]; }
// HEAT: the gang escalates on its own while nothing of yours is getting hit, so a flawless defence gets tested.
static float g_heat = 0, g_crowd = 1;
static float hpMult() { return (1 + g_time / 150.0f + powf(g_time / 360.0f, 2.6f)) * (1 + g_heat) * g_crowd; }
static int aliveLandmarks() { int n = 0; for (auto& l : LM) n += l.alive; return n; }
static float incomeRate() {
  return (2.0f + 1.0f * g_budget + 0.8f * aliveLandmarks()) * (1 + 0.25f * g_perk[PK_TAX]) * (1 + g_time / 450.0f);
}
static float towerCost(int t) { return floorf(TD[t].cost * powf(0.88f, (float)g_perk[PK_SURPLUS])); }
static float upCost(const Tower& w) { return floorf(towerCost(w.type) * 0.6f * powf(1.5f, (float)(w.lvl - 1))); }
static float budgetCost() { return floorf(90 * powf(1.42f, (float)g_budget)); }
static float armoryCost() { return floorf(120 * powf(1.36f, (float)g_armory)); }
static float towerDmg(const Tower& w) {
  float d = TD[w.type].dmg * powf(1.5f, (float)(w.lvl - 1)) * dmgMult();
  if (w.type == T_SNIPER) d *= 1 + 0.5f * g_perk[PK_MARKSMAN];
  if (w.type == T_GAS) d *= 1 + g_perk[PK_PEPPER];
  return d;
}
static float towerRange(const Tower& w) {
  float r = TD[w.type].range * (1 + 0.07f * (w.lvl - 1)) * rangeMult();
  if (w.type != T_CHOPPER) r += w.h * 0.45f * (1 + g_perk[PK_ROOF]);
  return r;
}
static float towerRate(const Tower& w) {
  float r = TD[w.type].rate * rateMult() * (1 + 0.06f * (w.lvl - 1));
  if (w.type == T_CHOPPER) r *= 1 + 0.5f * g_perk[PK_AIR];
  return r;
}

// ------------------------------------------------------------------------------------------------ city queries
static int lmAtBlock(int bx, int by) {
  for (int i = 0; i < (int)LM.size(); i++) if (LM[i].bx == bx && LM[i].by == by) return i;
  return -1;
}
static bool blockMerged(int bx, int by) { return (hash2(bx, by, g_seed + 7) % 100) < 18; }
enum { LOT_BUILDING, LOT_PARK, LOT_PARKING, LOT_LANDMARK };
struct LotInfo { int kind; float h; int wall, roof; bool merged; uint32_t hh; };
static void lotRect(int lx, int ly, float& x0, float& y0) {
  int bx = fdivi(lx, 2), by = fdivi(ly, 2);
  x0 = bx * PER + ROAD + (lx - bx * 2) * LOT; y0 = by * PER + ROAD + (ly - by * 2) * LOT;
}
static LotInfo lotInfo(int lx, int ly) {
  LotInfo L = {};
  int bx = fdivi(lx, 2), by = fdivi(ly, 2);
  if (lmAtBlock(bx, by) >= 0) { L.kind = LOT_LANDMARK; return L; }
  bool m = blockMerged(bx, by);
  uint32_t h = m ? hash2(bx, by, g_seed + 11) : hash2(lx, ly, g_seed + 3);
  L.hh = h; L.merged = m;
  int r = h % 100;
  L.kind = (!m && r < 11) ? LOT_PARK : (!m && r < 18) ? LOT_PARKING : LOT_BUILDING;
  float cx = bx * PER + 36, cy = by * PER + 36;
  float dt = expf(-sqrtf(cx * cx + cy * cy) / 650.0f);
  L.h = (m ? 20.0f : 7.0f) + (float)((h >> 8) % 22) + dt * (m ? 34.0f : 22.0f);
  static const int walls[8] = {C_SLATE, C_SLATE2, C_GRAY, C_BROWN, C_DTEAL, C_DPLUM, C_DBLUE, C_DSKIN};
  static const int roofs[8] = {C_SLATE2, C_GRAY, C_LGRAY, C_RUST, C_TEAL, C_PLUM, C_BLUE, C_SKIN};
  int ci = (h >> 16) % 8;
  L.wall = walls[ci]; L.roof = roofs[ci];
  if (L.kind != LOT_BUILDING) L.h = 0;
  return L;
}
static bool inZone(float x, float y) {
  for (auto& l : LM) if (l.alive) { float dx = x - l.cx, dy = y - l.cy; if (dx * dx + dy * dy < l.r * l.r) return true; }
  return false;
}
static int findTower(int lx, int ly) {
  for (int i = 0; i < (int)TW.size(); i++) if (TW[i].lx == lx && TW[i].ly == ly) return i;
  return -1;
}

// ------------------------------------------------------------------------------------------------ effects
static void addTracer(float x0, float y0, float z0, float x1, float y1, float z1, Col c, float life, float w = 1, bool arc = false) {
  if (TR.size() > 1500) return;
  TR.push_back({x0, y0, z0, x1, y1, z1, 0, life, w, c, arc});
}
static void burst(float x, float y, float z, int n, Col c, float spd, float life, float sz = 1, bool grav = true) {
  for (int i = 0; i < n && PT.size() < 4000; i++) {
    float a = frand() * 2 * PI, s = frand() * spd;
    PT.push_back({x, y, z, cosf(a) * s, sinf(a) * s, frange(0.3f, 1.0f) * spd * (grav ? 1.2f : 0.3f), 0, life * frange(0.6f, 1.2f), sz, c, grav});
  }
}
static void ftext(float x, float y, float z, const char* s, Col c) {
  if (FT.size() > 60) return;
  FText f = {x, y, z, 0, "", c}; strncpy(f.s, s, 23); f.s[23] = 0; FT.push_back(f);
}
static void shotSfx(int type) {
  if (g_sfxBudget <= 0) return;
  g_sfxBudget--;
  switch (type) {
    case T_COP: sfx(frange(1500, 2100), 500, 0.05f, 0.09f, W_NOISE); sfx(260, 120, 0.04f, 0.05f, W_SQUARE); break;
    case T_SHOT: sfx(900, 150, 0.16f, 0.22f, W_NOISE); sfx(110, 45, 0.12f, 0.18f, W_SQUARE); break;
    case T_SNIPER: sfx(2600, 300, 0.1f, 0.25f, W_NOISE); sfx(180, 35, 0.3f, 0.28f, W_SQUARE); break;
    case T_GAS: sfx(260, 120, 0.1f, 0.15f, W_SQUARE); sfx(5000, 2500, 0.5f, 0.05f, W_NOISE, 0.15f); break;
    case T_CHOPPER: sfx(1300, 700, 0.03f, 0.05f, W_NOISE); break;
  }
}

// ------------------------------------------------------------------------------------------------ landmarks
static void addLandmark() {
  Landmark L = {};
  int n = (int)LM.size();
  if (n == 0) { L.bx = 0; L.by = 0; L.kind = 0; }
  else {
    L.kind = 1 + (n - 1) % (NLMDEF - 1);
    bool ok = false;
    for (int tries = 0; tries < 400 && !ok; tries++) {
      int k = n < 3 ? n : 3;
      const Landmark& b = LM[n - 1 - (int)(rnd() % k)];
      float a = frand() * 2 * PI, d = (4.2f + frand() * 1.8f) * PER + tries * 0.6f;
      int bx = ffl((b.cx + cosf(a) * d) / PER), by = ffl((b.cy + sinf(a) * d) / PER);
      ok = true;
      for (auto& o : LM) if (abs(o.bx - bx) < 3 && abs(o.by - by) < 3) { ok = false; break; }
      if (ok) { L.bx = bx; L.by = by; }
    }
  }
  L.cx = L.bx * PER + ROAD + LOT; L.cy = L.by * PER + ROAD + LOT;
  L.maxhp = LMDEF[L.kind].hp * powf(1.4f, (float)g_perk[PK_REINF]) * (1 + g_time / 450.0f);
  L.lastHit = -100; L.born = n == 0 ? -GRACE : g_time;
  L.hp = L.maxhp; L.r = n == 0 ? 110 : 0; L.rTarget = 110; L.alive = true; L.num = n;
  // any units standing on the new landmark's block are refunded
  for (int i = (int)TW.size() - 1; i >= 0; i--)
    if (fdivi(TW[i].lx, 2) == L.bx && fdivi(TW[i].ly, 2) == L.by) { g_money += TW[i].spent; TW.erase(TW.begin() + i); }
  g_selTower = -1;
  LM.push_back(L);
}

// ------------------------------------------------------------------------------------------------ enemies
static void setGoal(Enemy& e) {
  const Landmark& L = LM[e.target];
  int best = 1 << 30;
  for (int c = 0; c < 4; c++) {
    int gx = L.bx + (c & 1), gy = L.by + (c >> 1);
    int d = abs(gx - e.ix) + abs(gy - e.iy);
    d = d * 4 + (int)(rnd() % 3);
    if (d < best) { best = d; e.gx = gx; e.gy = gy; }
  }
}
static void nextStep(Enemy& e) {
  int dx = e.gx - e.ix, dy = e.gy - e.iy;
  if (!dx && !dy) {
    e.atk = true; e.jx = e.ix; e.jy = e.iy;
    const Landmark& L = LM[e.target];
    float px = ixPos(e.ix), py = ixPos(e.iy);
    float o = 8 + fabsf(e.lane) * 1.5f + frand() * 4;
    e.ax = px + sgn(L.cx - px) * o + frange(-2, 2); e.ay = py + sgn(L.cy - py) * (8 + frand() * 8);
    if (frand() < 0.5f) { e.ax = px + sgn(L.cx - px) * (8 + frand() * 8); e.ay = py + sgn(L.cy - py) * o; }
    return;
  }
  bool goX = !dy ? true : !dx ? false : frand() * (abs(dx) + abs(dy)) < abs(dx);
  e.jx = e.ix + (goX ? (dx > 0 ? 1 : -1) : 0);
  e.jy = e.iy + (goX ? 0 : (dy > 0 ? 1 : -1));
  e.horiz = goX;
}
static int pickTarget() {
  float tot = 0, w[64]; int n = (int)LM.size(); if (n > 64) n = 64;
  int newest = -1;
  for (int i = 0; i < n; i++) if (LM[i].alive) newest = i;
  for (int i = 0; i < n; i++) {
    w[i] = !LM[i].alive ? 0 : i == newest ? 2.2f : i == 0 ? 1.3f : 1.0f;
    if (g_time - LM[i].born < GRACE) w[i] = 0;  // the gang is still casing a brand new target
    tot += w[i];
  }
  if (tot <= 0) return 0;
  float r = frand() * tot;
  for (int i = 0; i < n; i++) { r -= w[i]; if (r <= 0 && w[i] > 0) return i; }
  return newest < 0 ? 0 : newest;
}
static void spawnPoint(int tgt, int& ix, int& iy) {
  const Landmark& L = LM[tgt];
  for (int tries = 0; tries < 16; tries++) {
    float a = frand() * 2 * PI, d = L.rTarget + 50 + frand() * 70 + tries * 12;
    ix = (int)lroundf((L.cx + cosf(a) * d - ROAD * 0.5f) / PER);
    iy = (int)lroundf((L.cy + sinf(a) * d - ROAD * 0.5f) / PER);
    if (!inZone(ixPos(ix), ixPos(iy))) return;
  }
}
static void spawnEnemy(int type, int tgt, int ix, int iy, float wait) {
  if (EN.size() > 1100) return;
  Enemy e = {};
  const EDef& d = ED[type];
  e.type = type; e.target = tgt; e.ix = ix; e.iy = iy;
  e.maxhp = e.hp = d.hp * hpMult();
  e.speed = d.speed * frange(0.9f, 1.12f);
  e.dps = d.dps * (1 + g_time / 240.0f) * (1 + g_heat * 0.5f);
  e.bounty = d.bounty * (1 + g_time / 900.0f);
  e.xp = d.xp; e.lane = type == E_CAR ? 2.5f : frange(-3.5f, 3.5f); e.wait = wait; e.anim = frand() * 10;
  e.x = ixPos(ix); e.y = ixPos(iy);
  setGoal(e); nextStep(e);
  EN.push_back(e);
}
static void retarget(Enemy& e) {
  float best = 1e18f; int bi = -1;
  for (int i = 0; i < (int)LM.size(); i++) if (LM[i].alive) {
    float dx = LM[i].cx - e.x, dy = LM[i].cy - e.y, d = dx * dx + dy * dy;
    if (d < best) { best = d; bi = i; }
  }
  if (bi < 0) return;
  e.target = bi;
  if (e.atk) { e.atk = false; e.ix = (int)lroundf((e.x - ROAD * 0.5f) / PER); e.iy = (int)lroundf((e.y - ROAD * 0.5f) / PER); e.t = 0; setGoal(e); nextStep(e); }
  else setGoal(e);
}

static void gainXp(float x) {
  g_xp += x;
  while (g_xp >= g_xpNext) { g_xp -= g_xpNext; g_level++; g_xpNext = floorf(10 * powf(1.33f, (float)g_level)); g_pending++; }
}
static void killEnemy(Enemy& e) {
  e.dead = true; g_kills++;
  float b = e.bounty * (1 + 0.4f * g_perk[PK_FORFEIT]);
  g_money += b; g_earned += b;
  gainXp(e.xp);
  const EDef& d = ED[e.type];
  if (e.type == E_CAR) {
    burst(e.x, e.y, 3, 28, P(C_ORANGE), 40, 0.7f, 1.5f); burst(e.x, e.y, 3, 14, P(C_YELLOW), 25, 0.5f);
    burst(e.x, e.y, 6, 10, P(C_SLATE2), 8, 1.6f, 2, false);
    sfx(500, 40, 0.6f, 0.45f, W_NOISE); sfx(90, 30, 0.5f, 0.35f, W_SINE); g_shake = fmaxf(g_shake, 3);
  } else {
    burst(e.x, e.y, 3, e.type == E_BOSS ? 40 : 7, P(d.col), 30, 0.5f);
    burst(e.x, e.y, 2, e.type == E_BOSS ? 20 : 3, P(C_LGREEN), 20, 0.6f);
    if (g_sfxBudget > 0) { g_sfxBudget--; sfx(420, 90, 0.12f, 0.1f, W_SQUARE); }
  }
  if (e.type == E_BOSS || e.type == E_CAR || e.type == E_BRUISER) {
    char s[24], n[16]; fmtNum(n, b); sprintf(s, "+$%s", n); ftext(e.x, e.y, 10, s, P(C_LGREEN));
  }
  if (e.type == E_BOSS) {
    g_bossKills++; say("KINGPIN BUSTED!", P(C_LGREEN)); g_shake = 5;
    sfx(523, 523, 0.15f, 0.15f, W_SQUARE); sfx(659, 659, 0.15f, 0.15f, W_SQUARE, 0.12f); sfx(784, 784, 0.3f, 0.15f, W_SQUARE, 0.24f);
    g_pending++;
  }
}
static void hurt(Enemy& e, float d, bool procs) {
  if (e.dead) return;
  if (procs) {
    if (frand() < critCh()) { d *= 3; ftext(e.x, e.y, 8, "CRIT", P(C_YELLOW)); }
    if (frand() < 0.1f * g_perk[PK_FLASH]) e.stun = 0.6f;
  }
  e.hp -= d; e.flash = 0.07f;
  if (e.hp <= 0) killEnemy(e);
}

// ------------------------------------------------------------------------------------------------ run setup
static void centerCam(float x, float y, bool snap) {
  g_camTx = x; g_camTy = y; g_camGo = true;
  if (snap) { g_camx = x; g_camy = y; g_camGo = false; }
}
// Teleport the camera straight to a target.
static void goTo(int i) {
  if (i < 0 || i >= (int)LM.size()) return;
  centerCam(LM[i].cx, LM[i].cy, true);
  g_teleFlash = 0.25f;
  sfx(200, 1400, 0.18f, 0.12f, W_SAW); sfx(6000, 1500, 0.2f, 0.06f, W_NOISE);
  if (g_alertLm == i) g_alertT = fminf(g_alertT, 0.6f);
}
static void raiseAlert(int i, int kind) {
  g_alertLm = i; g_alertKind = kind; g_alertT = kind == 1 ? 15 : 8;
}
static void resetGame() {
  g_alertLm = -1; g_alertT = 0; g_teleFlash = 0;
  LM.clear(); TW.clear(); EN.clear(); GS.clear(); TR.clear(); PT.clear(); FT.clear();
  g_seed = rnd() | 1;
  g_money = 130; g_earned = 0; g_time = 0; g_spawnAcc = -5; g_raidT = 40; g_lmT = 90; g_bossT = 180; g_overT = 0; g_heat = 0; g_crowd = 1;
  g_xp = 0; g_level = 1; g_xpNext = 12; g_kills = 0; g_order = 3; g_budget = 0; g_armory = 0; g_bossKills = 0;
  memset(g_perk, 0, sizeof g_perk); g_pending = 0; g_choosing = false; g_paused = false;
  for (int i = 0; i < T_COUNT; i++) g_unlocked[i] = i <= T_SNIPER;
  g_sel = 0; g_selTower = -1; g_speedIdx = 0; g_shake = 0; g_alarmT = 0;
  addLandmark();
  centerCam(LM[0].cx, LM[0].cy, true);
  g_msgT = 0; g_msg2T = 0;
}

static void rollPerks() {
  int pool[PK_COUNT], n = 0;
  for (int i = 0; i < PK_COUNT; i++) {
    if (g_perk[i] >= PK[i].maxS) continue;
    if (PK[i].need >= 0 && !g_unlocked[PK[i].need]) continue;
    pool[n++] = i;
  }
  for (int i = 0; i < 3; i++) {
    if (n == 0) { g_choice[i] = PK_DONUT; continue; }
    int k = rnd() % n; g_choice[i] = pool[k]; pool[k] = pool[--n];
  }
  g_choosing = true;
  sfx(523, 523, 0.1f, 0.12f, W_SQUARE); sfx(659, 659, 0.1f, 0.12f, W_SQUARE, 0.08f);
  sfx(784, 784, 0.1f, 0.12f, W_SQUARE, 0.16f); sfx(1046, 1046, 0.25f, 0.12f, W_SQUARE, 0.24f);
}
static void takePerk(int slot) {
  int p = g_choice[slot];
  g_perk[p]++;
  if (p == PK_REINF) for (auto& l : LM) if (l.alive) { l.maxhp *= 1.4f; l.hp = l.maxhp; }
  if (p == PK_DONUT) { g_money += incomeRate() * 45; g_earned += incomeRate() * 45; }
  g_choosing = false; g_pending--;
  char s[64]; sprintf(s, "PERK: %s", PK[p].name); say2(s, 2.5f);
  sfx(880, 1760, 0.15f, 0.12f, W_SQUARE);
}

static void gameOver() {
  g_state = ST_OVER; g_overT = 0;
  if (g_time > g_best) g_best = g_time;
  sfx(400, 60, 1.6f, 0.35f, W_SQUARE); sfx(300, 40, 1.8f, 0.3f, W_SAW, 0.2f); sfx(800, 50, 1.2f, 0.3f, W_NOISE);
}

// ------------------------------------------------------------------------------------------------ actions
static void tryUpgrade() {
  if (g_selTower < 0) return;
  Tower& w = TW[g_selTower];
  if (w.lvl >= 8) { say2("MAX RANK"); return; }
  float c = upCost(w);
  if (g_money < c) { say2("NOT ENOUGH CASH"); sfx(150, 100, 0.1f, 0.12f, W_SQUARE); return; }
  g_money -= c; w.spent += c; w.lvl++; w.flash = 0.4f;
  burst(w.cx, w.cy, w.h + 4, 12, P(C_YELLOW), 20, 0.5f);
  sfx(660, 660, 0.06f, 0.12f, W_SQUARE); sfx(880, 880, 0.06f, 0.12f, W_SQUARE, 0.06f); sfx(1320, 1320, 0.12f, 0.12f, W_SQUARE, 0.12f);
}
static void trySell() {
  if (g_selTower < 0) return;
  Tower& w = TW[g_selTower];
  g_money += floorf(w.spent * 0.6f);
  burst(w.cx, w.cy, w.h + 3, 10, P(C_LGREEN), 15, 0.5f);
  sfx(1200, 600, 0.12f, 0.1f, W_SQUARE);
  TW.erase(TW.begin() + g_selTower); g_selTower = -1;
}
static void buyBudget() {
  float c = budgetCost();
  if (g_money < c) { say2("NOT ENOUGH CASH"); sfx(150, 100, 0.1f, 0.12f, W_SQUARE); return; }
  g_money -= c; g_budget++;
  sfx(1600, 1600, 0.05f, 0.1f, W_SQUARE); sfx(2400, 2400, 0.15f, 0.1f, W_SQUARE, 0.05f);
}
static void buyArmory() {
  float c = armoryCost();
  if (g_money < c) { say2("NOT ENOUGH CASH"); sfx(150, 100, 0.1f, 0.12f, W_SQUARE); return; }
  g_money -= c; g_armory++;
  sfx(300, 300, 0.06f, 0.15f, W_SQUARE); sfx(450, 450, 0.12f, 0.15f, W_SQUARE, 0.06f);
}
static void selectType(int t) {
  if (t < 0 || t >= T_COUNT) return;
  if (!g_unlocked[t]) { say2(t == T_GAS ? "TEAR GAS UNLOCKS WITH THE 2ND TARGET" : "CHOPPER UNLOCKS WITH THE 3RD TARGET"); return; }
  g_sel = (g_sel == t) ? -1 : t; g_selTower = -1;
}
static void jumpToTrouble() {
  int best = -1; float bt = -1;
  for (int i = 0; i < (int)LM.size(); i++) if (LM[i].alive) {
    float s = LM[i].attackT * 10 + (1 - LM[i].hp / LM[i].maxhp);
    if (s > bt) { bt = s; best = i; }
  }
  if (best >= 0) goTo(best);
}
#define PANEL_X (SW - 70)
#define PROMPT_X (SW * 0.5f - 90)
static const float PANEL_Y = 12, PANEL_ROW = 9;
static const float PROMPT_Y = 33, PROMPT_W = 180, PROMPT_H = 12;
// Clicks on the alert prompt, the targets panel or an edge arrow; true if one was hit.
static bool clickNav(float mx, float my) {
  if (g_alertT > 0 && g_alertLm >= 0 && inRect(mx, my, PROMPT_X, PROMPT_Y, PROMPT_W, PROMPT_H)) { goTo(g_alertLm); return true; }
  if (g_panel)
    for (int r = 0; r < g_panelRows; r++)
      if (inRect(mx, my, PANEL_X, PANEL_Y + 8 + r * PANEL_ROW, 68, PANEL_ROW)) { goTo(g_panelIdx[r]); return true; }
  for (int i = 0; i < (int)LM.size() && i < 64; i++)
    if (g_arrowOn[i] && fabsf(mx - g_arrowX[i]) < 8 && fabsf(my - g_arrowY[i]) < 8) { goTo(i); return true; }
  return false;
}

static void gameKey(int k) {
  if (g_state == ST_TITLE) { if (k == VK_RETURN || k == VK_SPACE) { resetGame(); g_state = ST_PLAY; say("DEFEND TOWN HALL!", P(C_YELLOW), 4); say2("PICK A UNIT (1-5) AND CLICK A LOT INSIDE THE BLUE ZONE", 6); } return; }
  if (g_state == ST_OVER) { if ((k == 'R' || k == VK_RETURN || k == VK_SPACE) && g_overT > 1.0f) { resetGame(); g_state = ST_PLAY; } return; }
  if (g_choosing) { if (k >= '1' && k <= '3') takePerk(k - '1'); return; }
  if (k >= '1' && k <= '5') selectType(k - '1');
  if (k == 'U') tryUpgrade();
  if (k == 'X' || k == VK_DELETE) trySell();
  if (k == 'Q') buyBudget();
  if (k == 'E') buyArmory();
  if (k == 'P') g_paused = !g_paused;
  if (k == 'F') g_speedIdx = (g_speedIdx + 1) % 3;
  if (k == VK_SPACE) jumpToTrouble();
  if (k == 'H') centerCam(LM[0].cx, LM[0].cy, false);
  if (k == VK_TAB) {
    int n = (int)LM.size();
    for (int i = 0; i < n; i++) { g_camCycle = (g_camCycle + 1) % n; if (LM[g_camCycle].alive) break; }
    centerCam(LM[g_camCycle].cx, LM[g_camCycle].cy, false);
  }
  if (k == VK_ESCAPE) { g_sel = -1; g_selTower = -1; }
  if (k == 'B') g_badges = !g_badges;
  if (k == 'T') g_panel = !g_panel;
  if (k == 'G') { if (g_alertT > 0 && g_alertLm >= 0) goTo(g_alertLm); else jumpToTrouble(); }
  if (k == 'Z') setZoom(g_zoomIdx >= homeZoom() ? homeZoom() - 2 : homeZoom());  // quick overview toggle
  if (k == VK_OEM_MINUS || k == VK_SUBTRACT || k == VK_NEXT) setZoom(g_zoomIdx - 1);
  if (k == VK_OEM_PLUS || k == VK_ADD || k == VK_PRIOR) setZoom(g_zoomIdx + 1);
  if (k == 'R' && g_keys[VK_SHIFT]) { resetGame(); }
}

// ------------------------------------------------------------------------------------------------ simulation
static void simulate(float dt) {
  g_time += dt;
  float inc = incomeRate();
  g_money += inc * dt; g_earned += inc * dt;

  // new targets for the gang
  g_lmT -= dt;
  if (g_lmT <= 0) {
    addLandmark();
    const Landmark& L = LM.back();
    g_lmT = 65 + 4 * (float)LM.size();
    char s[80]; sprintf(s, "INTEL: THE GANG IS GOING FOR THE %s!", LMDEF[L.kind].name);
    say(s, P(C_LRED), 5);
    if (LM.size() == 2) { g_unlocked[T_GAS] = true; say2("NEW TARGET = FREE PERK. TEAR GAS UNLOCKED (4)", 5); }
    else if (LM.size() == 3) { g_unlocked[T_CHOPPER] = true; say2("NEW TARGET = FREE PERK. CHOPPER UNLOCKED (5)", 5); }
    else say2("NEW TARGET = FREE PERK. 25s TO SET UP BEFORE THE GANG HITS IT", 4);
    g_pending++;
    raiseAlert((int)LM.size() - 1, 1);
    for (int i = 0; i < 4; i++) { sfx(650, 1000, 0.33f, 0.1f, W_SQUARE, i * 0.66f); sfx(1000, 650, 0.33f, 0.1f, W_SQUARE, i * 0.66f + 0.33f); }
  }
  for (auto& L : LM) {
    if (!L.alive) continue;
    L.rTarget = fminf(110 + g_time * 0.1f, 185);
    if (L.r < L.rTarget) L.r = fminf(L.rTarget, L.r + dt * (L.r < 105 ? 70 : 6));
    L.flash -= dt; L.attackT -= dt;
    L.hp = fminf(L.maxhp, L.hp + L.maxhp * (0.0004f + 0.005f * g_perk[PK_REPAIR]) * dt);
  }

  // spawns
  float rate = (0.45f + g_time * 0.008f + powf(g_time / 420.0f, 2.0f)) * (1 + g_heat * 0.6f);
  // past 6 a second the street can't take more bodies: the extra pressure turns into tougher gang members
  g_crowd = fmaxf(1, rate / 6); rate = fminf(rate, 6);
  // heat builds while every target is quiet, and cools off fast once something is getting hit
  bool anyHit = false;
  for (auto& L : LM) if (L.alive && g_time - L.lastHit < 20) anyHit = true;
  g_heat = anyHit ? fmaxf(0, g_heat - dt * 0.01f) : g_heat + dt * 0.01f * clampf((g_time - 120) / 240, 0, 1);
  g_spawnAcc += dt * rate;
  while (g_spawnAcc >= 1) {
    g_spawnAcc -= 1;
    float r = frand() * 100;
    int type = E_THUG;
    if (g_time > 20 && r < 30) type = E_RUNNER;
    if (g_time > 55 && r > 76) type = E_BRUISER;
    if (g_time > 100 && r > 91) type = E_CAR;
    int tgt = pickTarget(), ix, iy; spawnPoint(tgt, ix, iy);
    spawnEnemy(type, tgt, ix, iy, 0);
  }
  g_raidT -= dt;
  if (g_raidT <= 0) {
    g_raidT = frange(16, 26);
    int n = 5 + (int)(g_time / 15); if (n > 60) n = 60;
    int tgt = pickTarget(), ix, iy; spawnPoint(tgt, ix, iy);
    for (int i = 0; i < n; i++) {
      float r = frand();
      int type = r < 0.45f ? E_THUG : r < 0.72f ? E_RUNNER : (g_time > 75 ? E_BRUISER : E_THUG);
      if (g_time > 90 && r > 0.9f) type = E_CAR;
      spawnEnemy(type, tgt, ix, iy, i * 0.3f);
    }
    say2("GANG RAID INCOMING!", 2.5f);
  }
  g_bossT -= dt;
  if (g_bossT <= 0) {
    g_bossT = 120;
    int tgt = pickTarget(), ix, iy; spawnPoint(tgt, ix, iy);
    spawnEnemy(E_BOSS, tgt, ix, iy, 0);
    for (int i = 0; i < 4 + (int)(g_time / 300); i++) spawnEnemy(E_BRUISER, tgt, ix, iy, 0.4f + i * 0.4f);
    char s[80]; sprintf(s, "A KINGPIN HITS THE %s!", LMDEF[LM[tgt].kind].name);
    say(s, P(C_LRED), 5);
    for (int i = 0; i < 3; i++) sfx(200, 100, 0.5f, 0.25f, W_SAW, i * 0.55f);
  }

  // enemies
  for (auto& e : EN) {
    if (e.dead) continue;
    e.flash -= dt;
    if (e.wait > 0) { e.wait -= dt; continue; }
    if (!LM[e.target].alive) retarget(e);
    float sp = e.speed * powf(0.9f, (float)g_perk[PK_SPIKES]);
    if (e.slowT > 0) { e.slowT -= dt; sp *= 1 - e.slowA; }
    if (e.stun > 0) { e.stun -= dt; sp = 0; }
    e.anim += dt * sp * 0.25f;
    if (!e.atk) {
      e.t += sp * dt / PER;
      while (e.t >= 1 && !e.atk) { e.ix = e.jx; e.iy = e.jy; e.t -= 1; nextStep(e); }
      if (!e.atk) {
        float x0 = ixPos(e.ix), y0 = ixPos(e.iy), dx = ixPos(e.jx) - x0, dy = ixPos(e.jy) - y0;
        e.x = x0 + dx * e.t - dy / PER * e.lane; e.y = y0 + dy * e.t + dx / PER * e.lane;
      }
    } else {
      float dx = e.ax - e.x, dy = e.ay - e.y, d = sqrtf(dx * dx + dy * dy);
      if (d > 0.5f) { float m = fminf(d, sp * dt); e.x += dx / d * m; e.y += dy / d * m; e.horiz = fabsf(dx) > fabsf(dy); }
      else {
        Landmark& L = LM[e.target];
        if (L.alive) {
          if (g_time - L.lastHit > 6) {  // a fresh attack on this target
            char s[80]; sprintf(s, "THE %s IS UNDER ATTACK!", LMDEF[L.kind].name);
            say(s, P(C_LRED), 3.5f);
            if (!(g_alertKind == 1 && g_alertT > 0 && g_alertLm != e.target)) raiseAlert(e.target, 0);
            for (int k = 0; k < 3; k++) { sfx(1200, 1200, 0.08f, 0.1f, W_SQUARE, k * 0.16f); sfx(900, 900, 0.08f, 0.1f, W_SQUARE, k * 0.16f + 0.08f); }
          }
          L.lastHit = g_time;
          L.hp -= e.dps * dt; L.attackT = 1.5f; L.flash = 0.1f;
          e.shootT -= dt;
          if (e.shootT <= 0) {
            e.shootT = frange(0.4f, 1.0f);
            addTracer(e.x, e.y, 3, L.cx + frange(-14, 14), L.cy + frange(-14, 14), frange(4, 12), P(C_LRED), 0.08f);
            if (g_sfxBudget > 0 && frand() < 0.25f) { g_sfxBudget--; sfx(900, 300, 0.05f, 0.05f, W_NOISE); }
          }
          if (L.hp <= 0) {
            L.alive = false; L.hp = 0; g_shake = 6;
            for (int i = 0; i < 6; i++) burst(L.cx + frange(-18, 18), L.cy + frange(-18, 18), 10, 14, P(i & 1 ? C_ORANGE : C_YELLOW), 50, 0.9f, 1.5f);
            burst(L.cx, L.cy, 15, 30, P(C_SLATE2), 12, 2.5f, 2.5f, false);
            sfx(400, 30, 1.2f, 0.5f, W_NOISE); sfx(80, 25, 1.0f, 0.4f, W_SINE);
            char s[80];
            if (L.kind == 0) { g_order = 0; sprintf(s, "TOWN HALL HAS FALLEN!"); }
            else { g_order--; sprintf(s, "THE %s HAS FALLEN! ORDER -1", LMDEF[L.kind].name); }
            say(s, P(C_RED), 5);
            if (g_order <= 0) { gameOver(); return; }
          }
        }
      }
    }
    float tdx = e.x - LM[e.target].cx, tdy = e.y - LM[e.target].cy;
    e.prog = tdx * tdx + tdy * tdy;
  }

  // towers
  for (auto& w : TW) {
    w.flash -= dt;
    float sx = w.cx, sy = w.cy, sz = w.h + 4;
    if (w.type == T_CHOPPER) { w.ca += dt * 0.8f; sx = w.cx + cosf(w.ca) * 34; sy = w.cy + sinf(w.ca) * 34; sz = 44; }
    w.cd -= dt * towerRate(w);
    if (w.cd > 0) continue;
    float rng = towerRange(w), r2 = rng * rng;
    Enemy* tgt = nullptr; float best = 1e18f;
    for (auto& e : EN) {
      if (e.dead || e.wait > 0) continue;
      float dx = e.x - sx, dy = e.y - sy, d2 = dx * dx + dy * dy;
      if (d2 > r2) continue;
      float score = w.type == T_SNIPER ? -e.hp : e.prog;
      if (score < best) { best = score; tgt = &e; }
    }
    if (!tgt) { w.cd = 0; continue; }
    w.cd += 1.0f;
    w.ang = atan2f(tgt->y - sy, tgt->x - sx);
    float dmg = towerDmg(w);
    Enemy& e = *tgt;
    float ex = e.x, ey = e.y;
    shotSfx(w.type);
    switch (w.type) {
      case T_COP: {
        addTracer(sx, sy, sz, ex, ey, 3, P(C_PYELLOW), 0.06f);
        hurt(e, dmg, true);
        Enemy* hit[6] = {&e}; int nh = 1;
        Enemy* last = &e;
        for (int k = 0; k < g_perk[PK_RICOCHET] && nh < 6; k++) {
          Enemy* nb = nullptr; float bd = 28 * 28;
          for (auto& o : EN) {
            if (o.dead || o.wait > 0) continue;
            bool used = false; for (int j = 0; j < nh; j++) if (hit[j] == &o) used = true;
            if (used) continue;
            float dx = o.x - last->x, dy = o.y - last->y, d2 = dx * dx + dy * dy;
            if (d2 < bd) { bd = d2; nb = &o; }
          }
          if (!nb) break;
          addTracer(last->x, last->y, 3, nb->x, nb->y, 3, P(C_YELLOW), 0.08f);
          hurt(*nb, dmg * 0.6f, true); hit[nh++] = nb; last = nb;
        }
      } break;
      case T_SHOT: {
        float rad = 11 + 5.0f * g_perk[PK_BUCKSHOT];
        for (int k = 0; k < 4; k++) addTracer(sx, sy, sz, ex + frange(-rad, rad) * 0.6f, ey + frange(-rad, rad) * 0.6f, 2, P(C_ORANGE), 0.07f);
        for (auto& o : EN) {
          if (o.dead || o.wait > 0) continue;
          float dx = o.x - ex, dy = o.y - ey;
          if (dx * dx + dy * dy < rad * rad) hurt(o, &o == &e ? dmg * 1.5f : dmg, true);
        }
      } break;
      case T_SNIPER:
        addTracer(sx, sy, sz, ex, ey, 3, P(C_WHITE), 0.15f, 2);
        burst(ex, ey, 3, 5, P(C_RED), 25, 0.3f);
        hurt(e, dmg, true);
        break;
      case T_GAS: {
        addTracer(sx, sy, sz, ex, ey, 1, P(C_PALE), 0.45f, 1, true);
        GS.push_back({ex, ey, 18, 4.5f, dmg, fminf(0.75f, 0.45f + 0.1f * g_perk[PK_PEPPER])});
      } break;
      case T_CHOPPER:
        addTracer(sx, sy, sz, ex + frange(-2, 2), ey + frange(-2, 2), 2, P(C_YELLOW), 0.05f);
        hurt(e, dmg, true);
        break;
    }
    if (e.dead) w.kills++;
  }

  // gas clouds
  for (auto& g : GS) {
    g.t -= dt;
    for (auto& e : EN) {
      if (e.dead || e.wait > 0) continue;
      float dx = e.x - g.x, dy = e.y - g.y;
      if (dx * dx + dy * dy < g.r * g.r) { e.slowA = e.slowT > 0 ? fmaxf(e.slowA, g.slow) : g.slow; e.slowT = 0.25f; hurt(e, g.dps * dt, false); }
    }
  }
  GS.erase(std::remove_if(GS.begin(), GS.end(), [](const Gas& g) { return g.t <= 0; }), GS.end());
  EN.erase(std::remove_if(EN.begin(), EN.end(), [](const Enemy& e) { return e.dead; }), EN.end());

  for (auto& L : LM) L.attackers = 0;
  for (auto& e : EN) if (e.atk && e.target >= 0 && e.target < (int)LM.size()) LM[e.target].attackers++;
  // alarm when something is under attack
  g_alarmT -= dt;
  for (auto& L : LM) if (L.alive && L.attackT > 1.4f && L.hp < L.maxhp * 0.6f && g_alarmT <= 0) {
    g_alarmT = 1.4f; sfx(880, 880, 0.09f, 0.08f, W_SQUARE); sfx(660, 660, 0.09f, 0.08f, W_SQUARE, 0.12f);
  }
}

static void updateEffects(float dt) {
  for (auto& t : TR) t.t += dt;
  TR.erase(std::remove_if(TR.begin(), TR.end(), [](const Tracer& t) { return t.t >= t.life; }), TR.end());
  for (auto& p : PT) {
    p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt; p.z += p.vz * dt;
    if (p.grav) { p.vz -= 120 * dt; if (p.z < 0) { p.z = 0; p.vz *= -0.3f; p.vx *= 0.6f; p.vy *= 0.6f; } }
    else { p.vz += 6 * dt; p.vx *= 0.98f; p.vy *= 0.98f; }
  }
  PT.erase(std::remove_if(PT.begin(), PT.end(), [](const Particle& p) { return p.t >= p.life; }), PT.end());
  for (auto& f : FT) { f.t += dt; f.z += dt * 12; }
  FT.erase(std::remove_if(FT.begin(), FT.end(), [](const FText& f) { return f.t > 1.2f; }), FT.end());
  // smoke from ruins
  for (auto& L : LM) if (!L.alive && frand() < dt * 6) burst(L.cx + frange(-15, 15), L.cy + frange(-15, 15), 4, 1, P(C_SLATE2), 4, 2.5f, 2, false);
}

// ------------------------------------------------------------------------------------------------ picking
static bool pickLot(float mx, float my, int& olx, int& oly) {
  float gx = mx - SW * 0.5f + g_cx, gy = my - SH * 0.5f + g_cy;
  int bx0 = ffl(gx / PER), by0 = ffl(gy / PER);
  float best = -1;
  for (int by = by0 - 1; by <= by0 + 1; by++)
    for (int bx = bx0 - 1; bx <= bx0 + 1; bx++)
      for (int k = 0; k < 4; k++) {
        int lx = bx * 2 + (k & 1), ly = by * 2 + (k >> 1);
        LotInfo li = lotInfo(lx, ly);
        if (li.kind == LOT_LANDMARK) continue;
        float x0, y0; lotRect(lx, ly, x0, y0);
        P2 a = proj(x0, y0, li.h), b = proj(x0 + LOT, y0 + LOT, li.h);
        // the roof drawn last (nearest the viewer) wins
        float dk = depthKey(y0 + LOT * 0.5f, x0 + LOT * 0.5f) + 1e6f;
        if (mx >= a.x && mx < b.x && my >= a.y && my < b.y && dk > best) { best = dk; olx = lx; oly = ly; }
      }
  return best >= 0;
}

// HUD button layout
#define BAR_Y (SH - 18)

static void handleClick(float mx, float my) {
  if (clickNav(mx, my)) return;
  if (my >= BAR_Y) {
    for (int i = 0; i < T_COUNT; i++) if (inRect(mx, my, 2 + i * 41.0f, BAR_Y + 1, 39, 16)) { selectType(i); return; }
    if (inRect(mx, my, 208, BAR_Y + 1, 54, 16)) { buyBudget(); return; }
    if (inRect(mx, my, 264, BAR_Y + 1, 54, 16)) { buyArmory(); return; }
    return;
  }
  if (g_selTower >= 0 && my >= BAR_Y - 13) {
    if (inRect(mx, my, 214, BAR_Y - 12, 58, 11)) { tryUpgrade(); return; }
    if (inRect(mx, my, 274, BAR_Y - 12, 44, 11)) { trySell(); return; }
  }
  if (my < 10) {
    if (inRect(mx, my, SW - 24, 0, 24, 10)) g_speedIdx = (g_speedIdx + 1) % 3;
    return;
  }
  int lx, ly;
  if (!pickLot(g_wx, g_wy, lx, ly)) { g_selTower = -1; return; }
  int ti = findTower(lx, ly);
  if (ti >= 0) { g_selTower = ti; return; }
  if (g_sel < 0) { g_selTower = -1; return; }
  float x0, y0; lotRect(lx, ly, x0, y0);
  float cx = x0 + LOT * 0.5f, cy = y0 + LOT * 0.5f;
  if (!inZone(cx, cy)) { say2("OUTSIDE THE PATROL ZONE"); sfx(150, 100, 0.1f, 0.12f, W_SQUARE); return; }
  float c = towerCost(g_sel);
  if (g_money < c) { say2("NOT ENOUGH CASH"); sfx(150, 100, 0.1f, 0.12f, W_SQUARE); return; }
  LotInfo li = lotInfo(lx, ly);
  Tower w = {};
  w.lx = lx; w.ly = ly; w.type = g_sel; w.lvl = 1; w.cx = cx; w.cy = cy; w.h = li.h; w.spent = c; w.ang = frand() * 6.28f; w.flash = 0.3f;
  g_money -= c;
  TW.push_back(w);
  burst(cx, cy, li.h + 2, 10, P(C_BBLUE), 18, 0.5f);
  sfx(300, 700, 0.08f, 0.14f, W_SQUARE); sfx(700, 700, 0.06f, 0.1f, W_SQUARE, 0.08f);
}

static void gameWheel(int delta) {
  if (delta > 0) setZoom(g_zoomIdx + 1);
  else if (delta < 0) setZoom(g_zoomIdx - 1);
}
static void gameUpdate(float rdt, float rmx, float rmy, bool ld, bool rd) {
  // rmx/rmy are in render-target pixels: HUD space is that over g_hs, world space depends on the zoom
  float mx = rmx / g_hs, my = rmy / g_hs;
  g_wx = (rmx - g_rw * 0.5f) / g_zoom + SW * 0.5f; g_wy = (rmy - g_rh * 0.5f) / g_zoom + SH * 0.5f;
  g_mx = mx; g_my = my; g_ld = ld; g_rd = rd;
  bool lclick = ld && !g_ldPrev;
  g_sfxBudget = 4;
  if (g_msgT > 0) g_msgT -= rdt;
  if (g_msg2T > 0) g_msg2T -= rdt;
  if (g_teleFlash > 0) g_teleFlash -= rdt;
  if (g_alertT > 0 && !g_choosing && !g_paused) g_alertT -= rdt;

  // camera: keys, right-drag, smooth jumps
  float pan = 170 * rdt * (g_keys[VK_SHIFT] ? 2.2f : 1) * 2 / g_zoom;
  float kx = 0, ky = 0;
  if (g_keys['A'] || g_keys[VK_LEFT]) kx -= 1;
  if (g_keys['D'] || g_keys[VK_RIGHT]) kx += 1;
  if (g_keys['W'] || g_keys[VK_UP]) ky -= 1;
  if (g_keys['S'] || g_keys[VK_DOWN]) ky += 1;
  if (kx || ky) { g_camGo = false; g_camx += kx * pan; g_camy += ky * pan; }
  if (rd) {
    if (!g_rdPrev) { g_dragX = g_wx; g_dragY = g_wy; g_dragDist = 0; }
    else { g_camx -= g_wx - g_dragX; g_camy -= g_wy - g_dragY; g_dragDist += fabsf(g_wx - g_dragX) + fabsf(g_wy - g_dragY); g_dragX = g_wx; g_dragY = g_wy; if (g_dragDist > 2) g_camGo = false; }
  }
  if (!rd && g_rdPrev && g_dragDist <= 2 && g_state == ST_PLAY && !g_choosing) { g_sel = -1; g_selTower = -1; }
  if (g_camGo) {
    float k = 1 - expf(-rdt * 6);
    g_camx += (g_camTx - g_camx) * k; g_camy += (g_camTy - g_camy) * k;
    if (fabsf(g_camTx - g_camx) < 0.5f && fabsf(g_camTy - g_camy) < 0.5f) g_camGo = false;
  }
  g_shake = fmaxf(0, g_shake - rdt * 12);

  if (g_state == ST_TITLE) {
    g_titleT += rdt;
    if (LM.empty()) resetGame();
    g_camx = LM[0].cx + sinf(g_titleT * 0.13f) * 220; g_camy = LM[0].cy + sinf(g_titleT * 0.09f) * 120 - 20;
    g_musicI = 0.12f;
    updateEffects(rdt);
    if (lclick) { resetGame(); g_state = ST_PLAY; say("DEFEND TOWN HALL!", P(C_YELLOW), 4); say2("PICK A UNIT (1-5) AND CLICK A LOT INSIDE THE BLUE ZONE", 6); }
    g_ldPrev = ld; g_rdPrev = rd;
    return;
  }
  if (g_state == ST_OVER) {
    g_overT += rdt;
    g_musicI = -1;
    updateEffects(rdt * 0.5f);
    if (lclick && g_overT > 1.0f) { resetGame(); g_state = ST_PLAY; }
    g_ldPrev = ld; g_rdPrev = rd;
    return;
  }

  // play
  if (!g_choosing && g_pending > 0) rollPerks();
  if (g_choosing) {
    if (lclick) for (int i = 0; i < 3; i++) if (inRect(mx, my, SW * 0.5f - 150 + i * 102.0f, 44, 96, 96)) { takePerk(i); break; }
  } else {
    if (lclick) handleClick(mx, my);
    static const float speeds[3] = {1, 2, 3};
    if (!g_paused) {
      float sdt = rdt * speeds[g_speedIdx];
      int steps = g_speedIdx + 1;
      for (int i = 0; i < steps && g_state == ST_PLAY; i++) simulate(sdt / steps);
      updateEffects(sdt);
    }
  }
  if (g_selTower >= (int)TW.size()) g_selTower = -1;
  g_hoverOk = my < BAR_Y && my >= 10 && pickLot(g_wx, g_wy, g_hoverLx, g_hoverLy);

  // music follows the fight
  int atk = 0; bool boss = false;
  for (auto& e : EN) { if (e.atk) atk++; if (e.type == E_BOSS) boss = true; }
  float target = 0.3f + fminf(0.35f, atk * 0.03f) + fminf(0.3f, g_time / 900.0f) + (boss ? 0.4f : 0);
  g_musicI = g_musicI < 0 ? 0.3f : g_musicI + (fminf(1, target) - g_musicI) * fminf(1, rdt * 0.5f);
  g_ldPrev = ld; g_rdPrev = rd;
}

// ------------------------------------------------------------------------------------------------ drawing: world
struct DItem { float key; int kind, a, b; };
enum { DK_LOT, DK_BLOCK, DK_LANDMARK, DK_ENEMY, DK_GTOWER, DK_LAMP, DK_PARK, DK_PARKING };
static std::vector<DItem> DL;

static void drawTower(const Tower& w, bool sel) {
  float z = w.h, cx = w.cx, cy = w.cy;
  bool blink = fmodf(g_time * 3 + w.lx * 0.3f, 1) < 0.5f;
  Col flash = w.flash > 0 ? P(C_WHITE) : P(C_BLUE);
  // outpost platform: a rim in the unit's colour so you can read what sits where from far away
  Col tc = w.flash > 0 ? P(C_WHITE) : P(TD[w.type].col);
  float zp = z + 1.2f;
  prism(cx - 10, cy - 10, cx + 10, cy + 10, z, zp, P(C_NAVY), tc);
  pquad(proj(cx - 8, cy - 8, zp), proj(cx + 8, cy - 8, zp), proj(cx + 8, cy + 8, zp), proj(cx - 8, cy + 8, zp), P(sel ? C_DBLUE : C_NAVY));
  for (int k = 0; k < 4; k++) {  // corner posts with alternating police lights
    float px = cx + ((k & 1) ? 9 : -9), py = cy + ((k >> 1) ? 9 : -9);
    bool on = ((k + (blink ? 1 : 0)) & 1) != 0;
    cube(px, py, 0.9f, zp, zp + 2.5f, on ? P(C_RED) : P(C_BBLUE), on ? P(C_LRED) : P(C_CYAN));
  }
  if (w.type == T_CHOPPER) {
    P2 a = proj(cx - 3, cy - 4, zp), b = proj(cx - 3, cy + 4, zp), c = proj(cx + 3, cy - 4, zp), d = proj(cx + 3, cy + 4, zp);
    P2 m0 = proj(cx - 3, cy, zp), m1 = proj(cx + 3, cy, zp);
    line(a.x, a.y, b.x, b.y, 1.5f, P(C_YELLOW)); line(c.x, c.y, d.x, d.y, 1.5f, P(C_YELLOW)); line(m0.x, m0.y, m1.x, m1.y, 1.5f, P(C_YELLOW));
    return;
  }
  z = zp - 1;
  float ca = cosf(w.ang), sa = sinf(w.ang);
  auto cop = [&](float x, float y, Col uni) {
    cube(x, y, 1.2f, z + 1, z + 4.5f, uni, uni);
    cube(x, y, 0.9f, z + 4.5f, z + 6, P(C_SKIN), P(C_NAVY));
    P2 g0 = proj(x, y, z + 3.5f), g1 = proj(x + ca * 3.5f, y + sa * 3.5f, z + 3.5f);
    line(g0.x, g0.y, g1.x, g1.y, 1, P(C_BLACK));
  };
  switch (w.type) {
    case T_COP:
      // cruiser parked on the pad plus the officer
      prism(cx - 6, cy + 2, cx + 2, cy + 6, z + 1, z + 3, P(C_WHITE), P(C_PALE));
      prism(cx - 4, cy + 2.5f, cx, cy + 5.5f, z + 3, z + 4.5f, P(C_BLACK), P(C_NAVY));
      cube(cx - 2, cy + 4, 0.7f, z + 4.5f, z + 5.3f, blink ? P(C_RED) : P(C_BBLUE), blink ? P(C_LRED) : P(C_CYAN));
      cop(cx + 2, cy - 2, flash);
      break;
    case T_SHOT:
      // sandbag ring and three officers
      prism(cx - 6, cy + 4, cx + 6, cy + 6, z + 1, z + 3, P(C_DSKIN), P(C_SKIN));
      prism(cx - 6, cy - 6, cx + 6, cy - 4, z + 1, z + 3, P(C_DSKIN), P(C_SKIN));
      cop(cx - 3, cy, flash); cop(cx + 3, cy, flash); cop(cx, cy + 1.5f, w.flash > 0 ? P(C_WHITE) : P(C_ORANGE));
      break;
    case T_SNIPER: {
      // tripod nest: a raised platform, prone sniper, long barrel and a red laser dot
      prism(cx - 4, cy - 4, cx + 4, cy + 4, z + 1, z + 3, P(C_SLATE), P(C_SLATE2));
      prism(cx - 2, cy - 2, cx + 2, cy + 2, z + 3, z + 4.5f, P(C_NAVY), P(C_NAVY));
      cube(cx, cy, 1.0f, z + 4.5f, z + 5.8f, P(C_SKIN), P(C_BLACK));
      P2 g0 = proj(cx, cy, z + 4.5f), g1 = proj(cx + ca * 11, cy + sa * 11, z + 4.5f);
      line(g0.x, g0.y, g1.x, g1.y, 1, P(C_BLACK));
      rect(g1.x - 0.5f, g1.y - 0.5f, 1, 1, P(C_LRED));
    } break;
    case T_GAS:
      // riot van with a launcher tube on top
      prism(cx - 6, cy - 4, cx + 6, cy + 4, z + 1, z + 6, P(C_PALE), w.flash > 0 ? P(C_YELLOW) : P(C_WHITE));
      cube(cx + 4, cy - 2, 0.7f, z + 6, z + 7, blink ? P(C_RED) : P(C_BBLUE), blink ? P(C_LRED) : P(C_CYAN));
      {
        P2 g0 = proj(cx - 1, cy, z + 6), g1 = proj(cx - 1 + ca * 5, cy + sa * 5, z + 10);
        line(g0.x, g0.y, g1.x, g1.y, 2, P(C_DGREEN));
      }
      break;
  }
}

static void drawChopper(const Tower& w) {
  float x = w.cx + cosf(w.ca) * 34, y = w.cy + sinf(w.ca) * 34, z = 44;
  float dir = w.ca + PI * 0.5f, ca = cosf(dir), sa = sinf(dir);
  bool horiz = fabsf(ca) > fabsf(sa);
  if (horiz) prism(x - 4, y - 2.5f, x + 4, y + 2.5f, z, z + 4, P(C_DBLUE), P(C_BLUE));
  else prism(x - 2.5f, y - 4, x + 2.5f, y + 4, z, z + 4, P(C_DBLUE), P(C_BLUE));
  P2 t0 = proj(x, y, z + 2.5f), t1 = proj(x - ca * 10, y - sa * 10, z + 3);
  line(t0.x, t0.y, t1.x, t1.y, 2, P(C_DBLUE));
  P2 c = proj(x + ca * 2.5f, y + sa * 2.5f, z + 3.5f);
  rect(c.x - 1, c.y - 1, 2, 2, P(C_CYAN));
  P2 r = proj(x, y, z + 5);
  float ra = g_time * 40;
  for (int i = 0; i < 2; i++) {
    float a = ra + i * PI * 0.5f;
    line(r.x - cosf(a) * 10, r.y - sinf(a) * 10, r.x + cosf(a) * 10, r.y + sinf(a) * 10, TL(), P(C_LGRAY, 0.75f));
  }
  bool blink = fmodf(g_time * 2, 1) < 0.2f;
  if (blink) rect(t1.x, t1.y - 1, 1, 1, P(C_LRED));
}

static void drawEnemy(const Enemy& e) {
  const EDef& d = ED[e.type];
  bool fl = e.flash > 0;
  Col c1 = fl ? P(C_WHITE) : P(d.col), c2 = fl ? P(C_WHITE) : P(d.col2);
  if (e.stun > 0 && fmodf(g_time * 10, 1) < 0.5f) c1 = P(C_YELLOW);
  float x = e.x, y = e.y;
  if (e.type == E_CAR) {
    if (e.horiz) {
      prism(x - 5, y - 3, x + 5, y + 3, 0.6f, 3.4f, c1, c1);
      prism(x - 2.5f, y - 2.4f, x + 2, y + 2.4f, 3.4f, 5.6f, P(C_BLACK), c2);
    } else {
      prism(x - 3, y - 5, x + 3, y + 5, 0.6f, 3.4f, c1, c1);
      prism(x - 2.4f, y - 2.5f, x + 2.4f, y + 2, 3.4f, 5.6f, P(C_BLACK), c2);
    }
    return;
  }
  float w = d.w, h = d.h, bob = sinf(e.anim * 6) > 0 ? 0.6f : 0;
  float lx = e.horiz ? 0 : 0.7f, ly = e.horiz ? 0.7f : 0;
  float s = sinf(e.anim * 6);
  cube(x + lx + s * ly * 0.8f, y + ly + s * lx * 0.8f, w * 0.35f, 0, h * 0.35f, P(C_NAVY), P(C_NAVY));
  cube(x - lx - s * ly * 0.8f, y - ly - s * lx * 0.8f, w * 0.35f, 0, h * 0.35f, P(C_NAVY), P(C_NAVY));
  cube(x, y, w, h * 0.35f + bob * 0.3f, h * 0.75f + bob * 0.3f, c1, c2);
  cube(x, y, w * 0.7f, h * 0.75f + bob * 0.3f, h + bob * 0.3f, fl ? P(C_WHITE) : P(C_DSKIN), e.type == E_BOSS ? P(C_BLACK) : P(C_BLACK));
  if (e.type == E_BOSS) {
    prism(x - 2.6f, y - 2.6f, x + 2.6f, y + 2.6f, h + 0.3f, h + 0.8f, P(C_BLACK), P(C_BLACK));
    cube(x, y, 1.5f, h + 0.8f, h + 3, P(C_BLACK), P(C_DPLUM));
  }
}

static void drawLandmark(const Landmark& L) {
  const LmDef& d = LMDEF[L.kind];
  float x0 = L.bx * PER + ROAD + 2, y0 = L.by * PER + ROAD + 2, x1 = x0 + 44, y1 = y0 + 44;
  uint32_t seed = hash2(L.bx, L.by, 99);
  if (!L.alive) {
    for (int i = 0; i < 14; i++) {
      uint32_t r = hash32(seed + i * 17);
      float px = x0 + 4 + (r % 36), py = y0 + 4 + ((r >> 8) % 36), s = 2 + ((r >> 16) % 4);
      prism(px - s, py - s, px + s, py + s, 0, 1.5f + ((r >> 20) % 6), P(i & 1 ? C_SLATE : C_BROWN), P(i & 1 ? C_GRAY : C_RUST));
    }
    return;
  }
  float f = L.flash > 0 && fmodf(g_time * 16, 1) < 0.5f ? 0.45f : 0;
  Col wall = mixc(P(d.wall), P(C_RED), f), roof = mixc(P(d.roof), P(C_LRED), f), acc = P(d.accent);
  float h1 = d.h1, h2 = d.h2;
  prism(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 0, h1, wall, roof, seed | 1, 0.6f);
  // roof trim
  P2 a = proj(x0 + 4, y0 + 4, h1), b = proj(x1 - 4, y1 - 4, h1);
  frame(a.x, a.y, b.x - a.x, b.y - a.y, shade(roof, 0.75f));
  switch (d.style) {
    case 0: {  // stepped civic building with a dome-ish top and a flag
      float m = (h2 - h1);
      prism(x0 + 9, y0 + 9, x1 - 9, y1 - 9, h1, h1 + m * 0.4f, wall, roof);
      prism(x0 + 14, y0 + 14, x1 - 14, y1 - 14, h1 + m * 0.4f, h1 + m * 0.75f, wall, acc);
      prism(x0 + 18, y0 + 18, x1 - 18, y1 - 18, h1 + m * 0.75f, h2, acc, roof);
      P2 p0 = proj(L.cx, L.cy, h2), p1 = proj(L.cx, L.cy, h2 + 10);
      line(p0.x, p0.y, p1.x, p1.y, 1, P(C_LGRAY));
      float wv = sinf(g_time * 5) > 0 ? 1 : 0;
      rect(p1.x + 1, p1.y, 5 + wv, 3, P(C_BLUE));
      rect(p1.x + 1, p1.y, 2, 1, P(C_WHITE));
    } break;
    case 1: {  // single tower with antenna
      prism(x0 + 12, y0 + 12, x1 - 12, y1 - 12, h1, h2, wall, roof, seed * 7 + 3, 0.6f);
      P2 p0 = proj(L.cx, L.cy, h2), p1 = proj(L.cx, L.cy, h2 + 12);
      line(p0.x, p0.y, p1.x, p1.y, 1, P(C_LGRAY));
      if (fmodf(g_time, 1) < 0.5f) rect(p1.x - 1, p1.y - 1, 2, 2, P(C_RED));
      prism(x0 + 10, y0 + 10, x1 - 10, y0 + 13, h1, h1 + 4, acc, acc);
    } break;
    case 2: {  // twin blocks / stacks
      prism(x0 + 6, y0 + 8, x0 + 18, y1 - 8, h1, h2, wall, roof, seed * 5 + 1, 0.4f);
      prism(x1 - 18, y0 + 8, x1 - 6, y1 - 8, h1, h2 * 0.85f, wall, acc, seed * 5 + 2, 0.4f);
    } break;
    default: {  // flat roof with a big lit sign
      prism(x0 + 8, y0 + 8, x1 - 8, y1 - 8, h1, h1 + 3, wall, roof);
      prism(x0 + 10, L.cy - 1, x1 - 10, L.cy + 1, h1 + 3, h2, acc, acc);
      for (int i = 0; i < 6; i++) {
        P2 p = proj(x0 + 12 + i * 4, L.cy + 1, h1 + 4 + (h2 - h1 - 6) * 0.5f);
        if (fmodf(g_time * 4 + i * 0.25f, 1) < 0.6f) rect(p.x, p.y, 2, 2, P(C_PYELLOW));
      }
    } break;
  }
}

static void drawLotBuilding(int lx, int ly) {
  LotInfo li = lotInfo(lx, ly);
  float x0, y0; lotRect(lx, ly, x0, y0);
  float cx = x0 + LOT * 0.5f, cy = y0 + LOT * 0.5f;
  float dk = inZone(cx, cy) ? 1.0f : 0.55f;
  prism(x0 + 1.5f, y0 + 1.5f, x0 + LOT - 1.5f, y0 + LOT - 1.5f, 0, li.h, shade(P(li.wall), dk), shade(P(li.roof), dk), li.hh | 1, 0.5f);
  P2 a = proj(x0 + 3, y0 + 3, li.h), b = proj(x0 + LOT - 3, y0 + LOT - 3, li.h);
  frame(a.x, a.y, b.x - a.x, b.y - a.y, shade(P(li.roof), dk * 0.7f));
  int ti = findTower(lx, ly);
  if (ti >= 0) drawTower(TW[ti], ti == g_selTower);
  else if ((li.hh >> 4) % 4 == 0) {
    float ax = x0 + 6 + ((li.hh >> 6) % 10), ay = y0 + 6 + ((li.hh >> 10) % 10);
    prism(ax - 2, ay - 1.5f, ax + 2, ay + 1.5f, li.h, li.h + 2.5f, shade(P(C_GRAY), dk), shade(P(C_LGRAY), dk));
  } else if ((li.hh >> 4) % 7 == 1) {
    float ax = x0 + 8, ay = y0 + 8;
    prism(ax - 2.5f, ay - 2.5f, ax + 2.5f, ay + 2.5f, li.h + 2, li.h + 7, shade(P(C_BROWN), dk), shade(P(C_RUST), dk));
  }
}
static void drawBlock(int bx, int by) {
  int lx = bx * 2, ly = by * 2;
  LotInfo li = lotInfo(lx, ly);
  float x0 = bx * PER + ROAD, y0 = by * PER + ROAD;
  float dk = inZone(x0 + 24, y0 + 24) ? 1.0f : 0.55f;
  prism(x0 + 2, y0 + 2, x0 + 46, y0 + 46, 0, li.h, shade(P(li.wall), dk), shade(P(li.roof), dk), li.hh | 1, 0.5f);
  P2 a = proj(x0 + 4, y0 + 4, li.h), b = proj(x0 + 44, y0 + 44, li.h);
  frame(a.x, a.y, b.x - a.x, b.y - a.y, shade(P(li.roof), dk * 0.7f));
  bool any = false;
  for (int k = 0; k < 4; k++) if (findTower(lx + (k & 1), ly + (k >> 1)) >= 0) any = true;
  if (!any && (li.hh >> 3) % 3 != 0) {
    float s = 6 + (li.hh >> 12) % 4;
    prism(x0 + 24 - s, y0 + 24 - s, x0 + 24 + s, y0 + 24 + s, li.h, li.h + 6 + (li.hh >> 20) % 10, shade(P(li.wall), dk), shade(P(li.roof), dk), li.hh * 3 + 1, 0.5f);
  }
  for (int k = 0; k < 4; k++) {
    int ti = findTower(lx + (k & 1), ly + (k >> 1));
    if (ti >= 0) drawTower(TW[ti], ti == g_selTower);
  }
}
static void drawPark(int lx, int ly) {
  LotInfo li = lotInfo(lx, ly);
  float x0, y0; lotRect(lx, ly, x0, y0);
  float dk = inZone(x0 + 12, y0 + 12) ? 1.0f : 0.55f;
  for (int i = 0; i < 4; i++) {
    uint32_t r = hash32(li.hh + i * 31);
    float tx = x0 + 5 + (i & 1) * 13 + (r % 4), ty = y0 + 5 + (i >> 1) * 13 + ((r >> 4) % 4);
    if (findTower(lx, ly) >= 0) break;
    cube(tx, ty, 0.8f, 0, 2, shade(P(C_BROWN), dk), shade(P(C_BROWN), dk));
    float s = 2.5f + (r >> 8) % 2;
    prism(tx - s, ty - s, tx + s, ty + s, 2, 6 + (r >> 12) % 3, shade(P(C_DGREEN), dk), shade(P(i & 1 ? C_GREEN : C_LGREEN), dk * 0.8f));
  }
  int ti = findTower(lx, ly);
  if (ti >= 0) drawTower(TW[ti], ti == g_selTower);
}
static void drawParking(int lx, int ly) {
  LotInfo li = lotInfo(lx, ly);
  float x0, y0; lotRect(lx, ly, x0, y0);
  float dk = inZone(x0 + 12, y0 + 12) ? 1.0f : 0.55f;
  static const int cc[5] = {C_RED, C_BLUE, C_YELLOW, C_PALE, C_TEAL};
  for (int i = 0; i < 4; i++) {
    uint32_t r = hash32(li.hh + i * 77);
    if (r % 3 == 0 || findTower(lx, ly) >= 0) continue;
    float cx = x0 + 4 + i * 5.3f, cy = y0 + 5;
    Col c = shade(P(cc[(r >> 4) % 5]), dk);
    prism(cx - 1.6f, cy - 3, cx + 1.6f, cy + 3, 0.4f, 2.2f, c, c);
    prism(cx - 1.3f, cy - 1.5f, cx + 1.3f, cy + 1.2f, 2.2f, 3.4f, P(C_BLACK), c);
  }
  int ti = findTower(lx, ly);
  if (ti >= 0) drawTower(TW[ti], ti == g_selTower);
}

static void drawWorld() {
  float shx = g_shake > 0 ? frange(-g_shake, g_shake) : 0, shy = g_shake > 0 ? frange(-g_shake, g_shake) : 0;
  g_tz = g_zoom;
  const bool fine = g_zoom >= 1;  // small street detail only when it is at least a pixel wide
  g_noWin = g_zoom < 0.5f;
  g_cx = roundf((g_camx + shx) * g_zoom) / g_zoom; g_cy = roundf((g_camy + shy) * g_zoom) / g_zoom;
  const float hw = VHW(), hh = VHH();
  rect(SW * 0.5f - hw, SH * 0.5f - hh, hw * 2, hh * 2, P(C_SLATE));
  int bx0 = ffl((g_cx - hw) / PER) - 1, bx1 = ffl((g_cx + hw) / PER) + 1;
  int by0 = ffl((g_cy - hh) / PER) - 1, by1 = ffl((g_cy + hh) / PER) + 1;
  DL.clear();
  // ---- ground
  for (int by = by0; by <= by1; by++)
    for (int bx = bx0; bx <= bx1; bx++) {
      float X = bx * PER - g_cx + SW * 0.5f, Y = by * PER - g_cy + SH * 0.5f;
      if (fine) for (int k = 0; k < 6; k++) {
        rect(X + 15 + k * 8, Y + 5, 4, 1, P(C_YELLOW, 0.5f));
        rect(X + 5, Y + 15 + k * 8, 1, 4, P(C_YELLOW, 0.5f));
      }
      if (fine) for (int k = 0; k < 5; k++) {
        rect(X + 13, Y + 1 + k * 2, 2, 1, P(C_LGRAY, 0.55f));
        rect(X + 1 + k * 2, Y + 13, 1, 2, P(C_LGRAY, 0.55f));
      }
      rect(X + ROAD, Y + ROAD, 48, 48, P(C_SLATE2));
      int lm = lmAtBlock(bx, by);
      if (lm >= 0) {
        rect(X + ROAD + 2, Y + ROAD + 2, 44, 44, LM[lm].alive ? P(C_DGREEN) : P(C_BROWN));
        rect(X + ROAD + 22, Y + ROAD + 2, 4, 44, P(C_GRAY));
        rect(X + ROAD + 2, Y + ROAD + 22, 44, 4, P(C_GRAY));
        DL.push_back({depthKey(by * PER + 36, bx * PER + 36), DK_LANDMARK, lm, 0});
      } else if (blockMerged(bx, by)) {
        DL.push_back({depthKey(by * PER + 36, bx * PER + 36), DK_BLOCK, bx, by});
      } else {
        for (int k = 0; k < 4; k++) {
          int lx = bx * 2 + (k & 1), ly = by * 2 + (k >> 1);
          LotInfo li = lotInfo(lx, ly);
          float lx0 = X + ROAD + (k & 1) * LOT, ly0 = Y + ROAD + (k >> 1) * LOT;
          float wx0, wy0; lotRect(lx, ly, wx0, wy0);
          float key = depthKey(wy0 + LOT * 0.5f, wx0 + LOT * 0.5f);
          if (li.kind == LOT_PARK) {
            rect(lx0 + 1, ly0 + 1, 22, 22, P(C_GREEN)); rect(lx0 + 11, ly0 + 1, 2, 22, P(C_SKIN, 0.6f));
            DL.push_back({key, DK_PARK, lx, ly});
          } else if (li.kind == LOT_PARKING) {
            rect(lx0 + 1, ly0 + 1, 22, 22, P(C_SLATE));
            if (fine) for (int i = 0; i < 5; i++) rect(lx0 + 2 + i * 5.3f, ly0 + 1, 1, 9, P(C_LGRAY, 0.6f));
            DL.push_back({key, DK_PARKING, lx, ly});
          } else DL.push_back({key, DK_LOT, lx, ly});
        }
      }
      if (fine) {
        DL.push_back({depthKey(by * PER + ROAD + 2, bx * PER + ROAD + 1), DK_LAMP, bx, by});
        disc(X + 14, Y + 14, 10, P(C_YELLOW, 0.1f));  // street light pool
      }
    }
  // ---- out-of-zone darkening
  {
    const float C = g_zoom < 1 ? 12 / g_zoom : 12;
    int cx0 = ffl((g_cx - hw) / C), cx1 = ffl((g_cx + hw) / C), cy0 = ffl((g_cy - hh) / C), cy1 = ffl((g_cy + hh) / C);
    for (int cy = cy0; cy <= cy1; cy++)
      for (int cx = cx0; cx <= cx1; cx++)
        if (!inZone(cx * C + C * 0.5f, cy * C + C * 0.5f)) rect(cx * C - g_cx + SW * 0.5f, cy * C - g_cy + SH * 0.5f, C, C, P(C_BLACK, 0.45f));
  }
  // ---- zone borders
  for (int li = 0; li < (int)LM.size(); li++) {
    const Landmark& L = LM[li];
    if (!L.alive || L.r < 2) continue;
    int n = 96;
    for (int i = 0; i < n; i++) {
      if (((i + (int)(g_time * 4)) & 3) == 0) continue;
      float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n;
      float mx = L.cx + cosf((a0 + a1) * 0.5f) * L.r, my = L.cy + sinf((a0 + a1) * 0.5f) * L.r;
      bool inside = false;
      for (int j = 0; j < (int)LM.size(); j++) if (j != li && LM[j].alive) {
        float dx = mx - LM[j].cx, dy = my - LM[j].cy; if (dx * dx + dy * dy < LM[j].r * LM[j].r) { inside = true; break; }
      }
      if (inside) continue;
      P2 p0 = proj(L.cx + cosf(a0) * L.r, L.cy + sinf(a0) * L.r, 0), p1 = proj(L.cx + cosf(a1) * L.r, L.cy + sinf(a1) * L.r, 0);
      line(p0.x, p0.y, p1.x, p1.y, fmaxf(1, 2 * TL()), P(C_BBLUE));
    }
  }
  // ---- gas clouds, shadows
  for (auto& g : GS) {
    P2 p = proj(g.x, g.y, 2);
    float a = clampf(g.t, 0, 1);
    disc(p.x, p.y, g.r, P(C_LIME, 0.28f * a));
    disc(p.x + sinf(g_time * 3 + g.x) * 3, p.y + cosf(g_time * 2 + g.y) * 3, g.r * 0.6f, P(C_PALE, 0.25f * a));
  }
  for (auto& w : TW) if (w.type == T_CHOPPER) {
    float x = w.cx + cosf(w.ca) * 34, y = w.cy + sinf(w.ca) * 34;
    P2 p = proj(x, y, 0);
    disc(p.x, p.y, 4, P(C_BLACK, 0.5f));
    disc(p.x + 3, p.y + 3, 12, P(C_PYELLOW, 0.14f));
  }
  // ---- 3D pass, painter's order: north and east first, so nearer (south/west) things draw over them
  for (int i = 0; i < (int)EN.size(); i++) {
    const Enemy& e = EN[i];
    if (e.wait > 0) continue;
    float sx = e.x - g_cx, sy = e.y - g_cy;
    if (fabsf(sx) > hw + 12 || fabsf(sy) > hh + 12) continue;
    DL.push_back({depthKey(e.y + 2, e.x), DK_ENEMY, i, 0});
  }
  std::sort(DL.begin(), DL.end(), [](const DItem& a, const DItem& b) { return a.key < b.key; });
  for (auto& it : DL) {
    switch (it.kind) {
      case DK_LOT: drawLotBuilding(it.a, it.b); break;
      case DK_BLOCK: drawBlock(it.a, it.b); break;
      case DK_LANDMARK: drawLandmark(LM[it.a]); break;
      case DK_ENEMY: drawEnemy(EN[it.a]); break;
      case DK_PARK: drawPark(it.a, it.b); break;
      case DK_PARKING: drawParking(it.a, it.b); break;
      case DK_LAMP: {
        float x = it.a * PER + ROAD + 1.5f, y = it.b * PER + ROAD + 1.5f;
        prism(x - 0.5f, y - 0.5f, x + 0.5f, y + 0.5f, 0, 11, P(C_GRAY), P(C_GRAY));
        P2 p = proj(x, y, 11);
        rect(p.x - 1, p.y - 1, 2, 2, P(C_PYELLOW));
      } break;
    }
  }
  for (auto& w : TW) if (w.type == T_CHOPPER) drawChopper(w);
  // ---- tracers, particles
  for (auto& t : TR) {
    float a = 1 - t.t / t.life;
    if (t.arc) {
      P2 prev = proj(t.x0, t.y0, t.z0);
      float k1 = t.t / t.life;
      for (int i = 1; i <= 8; i++) {
        float k = (float)i / 8 * k1;
        P2 p = proj(t.x0 + (t.x1 - t.x0) * k, t.y0 + (t.y1 - t.y0) * k, t.z0 + (t.z1 - t.z0) * k + sinf(k * PI) * 25);
        if (i == 8) rect(p.x - 1, p.y - 1, 2, 2, P(C_PALE));
        prev = p;
      }
      continue;
    }
    P2 p0 = proj(t.x0, t.y0, t.z0), p1 = proj(t.x1, t.y1, t.z1);
    line(p0.x, p0.y, p1.x, p1.y, t.w * TL(), withA(t.c, 0.4f + a));
  }
  for (auto& p : PT) {
    P2 s = proj(p.x, p.y, p.z);
    float a = 1 - p.t / p.life;
    float sz = p.grav ? p.sz : p.sz * (1 + p.t);
    rect(s.x - sz * 0.5f, s.y - sz * 0.5f, sz, sz, withA(p.c, p.grav ? 1 : a * 0.8f));
  }
}

// ------------------------------------------------------------------------------------------------ drawing: overlays + HUD
static void bar(float x, float y, float w, float k, Col c) {
  rect(x - 1, y - 1, w + 2, 4, P(C_BLACK));
  rect(x, y, w * clampf(k, 0, 1), 2, c);
}
static int hoverTower() { return (g_hoverOk && g_state == ST_PLAY) ? findTower(g_hoverLx, g_hoverLy) : -1; }
static void towerRing(const Tower& w, Col c) {
  P2 ctr = proj(w.cx, w.cy, w.h);
  P2 ctr0 = proj(w.cx, w.cy, 0);
  float r = towerRange(w);
  ctr = ctr0;  // range is on the street, so the ring sits on the ground under the unit
  if (w.type == T_CHOPPER) ring(ctr.x, ctr.y, 34, TL(), withA(c, 0.5f));
  ring(ctr.x, ctr.y, w.type == T_CHOPPER ? (34 + r) : r, TL() * 2, c);
}
// World-space overlays (drawn with the world zoom): range rings, selection and placement frames.
static void drawWorldOverlays() {
  // targets under attack: a pulsing red alarm ring on the ground and a spinning siren on the roof
  for (auto& L : LM) {
    if (!L.alive || L.attackT <= 0) continue;
    float ph = fmodf(g_time * 1.5f, 1);
    P2 c = proj(L.cx, L.cy, 0);
    ring(c.x, c.y, 30 + ph * 30, fmaxf(1, 2 * TL()), P(C_RED, 1 - ph));
    ring(c.x, c.y, 31, fmaxf(1, 2 * TL()), P(C_RED, 0.8f));
    P2 s = proj(L.cx, L.cy, LMDEF[L.kind].h2 + 3);
    float a = g_time * 10;
    for (int k = 0; k < 2; k++) {
      float b = a + k * PI;
      tri(s.x, s.y, s.x + cosf(b - 0.25f) * 26, s.y + sinf(b - 0.25f) * 26, s.x + cosf(b + 0.25f) * 26, s.y + sinf(b + 0.25f) * 26, P(k ? C_RED : C_BBLUE, 0.35f));
    }
    rect(s.x - 1.5f, s.y - 1.5f, 3, 3, fmodf(g_time * 4, 1) < 0.5f ? P(C_RED) : P(C_BBLUE));
  }
  // with a unit picked, every lot you can build on lights up (green, or orange if you can't afford it yet);
  // lots outside the patrol zone get a red cross
  if (g_sel >= 0 && g_state == ST_PLAY && !g_choosing) {
    const float hw = VHW(), hh = VHH();
    int lx0 = ffl((g_cx - hw) / PER) * 2 - 2, lx1 = ffl((g_cx + hw) / PER) * 2 + 3;
    int ly0 = ffl((g_cy - hh) / PER) * 2 - 2, ly1 = ffl((g_cy + hh) / PER) * 2 + 3;
    bool afford = g_money >= towerCost(g_sel);
    float pulse = 0.55f + 0.25f * sinf(g_time * 5);
    Col ok = afford ? P(C_LGREEN) : P(C_ORANGE);
    float t = fmaxf(1, TL() * 2);
    for (int ly = ly0; ly <= ly1; ly++)
      for (int lx = lx0; lx <= lx1; lx++) {
        LotInfo li = lotInfo(lx, ly);
        if (li.kind == LOT_LANDMARK || findTower(lx, ly) >= 0) continue;
        float x0, y0; lotRect(lx, ly, x0, y0);
        P2 a = proj(x0 + 2, y0 + 2, li.h), b = proj(x0 + LOT - 2, y0 + LOT - 2, li.h);
        float w = b.x - a.x, h = b.y - a.y;
        if (inZone(x0 + 12, y0 + 12)) {
          rect(a.x, a.y, w, h, withA(ok, 0.22f));
          float c = fminf(w, h) * 0.3f;
          Col fc = withA(ok, pulse);
          rect(a.x, a.y, c, t, fc); rect(a.x, a.y, t, c, fc);
          rect(b.x - c, a.y, c, t, fc); rect(b.x - t, a.y, t, c, fc);
          rect(a.x, b.y - t, c, t, fc); rect(a.x, b.y - c, t, c, fc);
          rect(b.x - c, b.y - t, c, t, fc); rect(b.x - t, b.y - c, t, c, fc);
        } else {
          float cx = (a.x + b.x) * 0.5f, cy = (a.y + b.y) * 0.5f, r = w * 0.18f;
          line(cx - r, cy - r, cx + r, cy + r, t, P(C_RED, 0.5f));
          line(cx - r, cy + r, cx + r, cy - r, t, P(C_RED, 0.5f));
        }
      }
  }
  int ht = hoverTower();
  for (int i = 0; i < (int)TW.size(); i++) {
    const Tower& w = TW[i];
    P2 p = proj(w.cx, w.cy, w.h);
    if (fabsf(p.x - SW * 0.5f) > VHW() + 140 || fabsf(p.y - SH * 0.5f) > VHH() + 140) continue;
    // footprint frame in the unit's colour, always visible on top of everything
    P2 a = proj(w.cx - 11, w.cy - 11, w.h), b = proj(w.cx + 11, w.cy + 11, w.h);
    if (i == g_selTower) {
      towerRing(w, P(C_YELLOW, 0.8f));
      frame(a.x - 1, a.y - 1, b.x - a.x + 2, b.y - a.y + 2, P(C_YELLOW));
    } else if (i == ht) {
      towerRing(w, withA(P(TD[w.type].col), 0.75f));
      frame(a.x, a.y, b.x - a.x, b.y - a.y, P(C_WHITE));
    }
  }
  if (g_state == ST_PLAY && !g_choosing && g_hoverOk && ht < 0 && g_sel >= 0) {
    LotInfo li = lotInfo(g_hoverLx, g_hoverLy);
    float x0, y0; lotRect(g_hoverLx, g_hoverLy, x0, y0);
    P2 a = proj(x0 + 1, y0 + 1, li.h), b = proj(x0 + LOT - 1, y0 + LOT - 1, li.h);
    bool ok = inZone(x0 + 12, y0 + 12) && g_money >= towerCost(g_sel);
    rect(a.x, a.y, b.x - a.x, b.y - a.y, ok ? P(C_LGREEN, 0.3f) : P(C_RED, 0.3f));
    frame(a.x, a.y, b.x - a.x, b.y - a.y, ok ? P(C_LGREEN) : P(C_RED));
    Tower t = {}; t.type = g_sel; t.lvl = 1; t.h = li.h; t.cx = x0 + 12; t.cy = y0 + 12;
    towerRing(t, ok ? P(C_LGREEN, 0.7f) : P(C_RED, 0.7f));
  }
}

// A map-pin style tag over a unit: its colour, a two-letter code, and rank pips. Drawn in HUD space.
static void drawBadge(float x, float y, int type, int lvl, bool sel, float a) {
  Col c = withA(P(TD[type].col), a);
  float bx = floorf(x - 6), by = floorf(y - 12);
  rect(bx - 1, by - 1, 13, 10, withA(P(sel ? C_YELLOW : C_BLACK), a));
  rect(bx, by, 11, 8, c);
  tri(x - 3, by + 9, x + 3, by + 9, x, y, withA(P(sel ? C_YELLOW : C_BLACK), a));
  tri(x - 2, by + 8, x + 2, by + 8, x, y - 1.5f, c);
  text(bx + 1, by + 2, TTAG[type], 1, withA(P(C_BLACK), a));
  for (int k = 0; k < lvl - 1; k++) rect(bx + 5.5f - (lvl - 1) + k * 2, by - 3, 1, 1, withA(P(C_YELLOW), a));
}

static void drawOverlays() {
  // enemy health
  for (auto& e : EN) {
    if (e.wait > 0 || e.hp >= e.maxhp) continue;
    P2 p = toHud(proj(e.x, e.y, ED[e.type].h + 3));
    if (p.x < -5 || p.x > SW + 5 || p.y < -5 || p.y > SH + 5) continue;
    float w = e.type == E_BOSS ? 16 : e.type >= E_BRUISER ? 8 : 5;
    rect(p.x - w * 0.5f, p.y, w, 1, P(C_BLACK));
    rect(p.x - w * 0.5f, p.y, w * clampf(e.hp / e.maxhp, 0, 1), 1, P(C_LRED));
  }
  // landmark labels and offscreen arrows
  const float right = g_panel ? PANEL_X - 2 : SW;
  for (int li = 0; li < (int)LM.size(); li++) {
    const Landmark& L = LM[li];
    if (li < 64) g_arrowOn[li] = false;
    P2 p = toHud(proj(L.cx, L.cy, LMDEF[L.kind].h2 + 6));
    bool on = p.x > 0 && p.x < right && p.y > 10 && p.y < BAR_Y;
    bool hot = L.alive && L.attackT > 0;
    if (on) {
      if (!L.alive) { textCS(p.x, p.y - 6, "RUINS", 1, P(C_GRAY)); continue; }
      bool blink = fmodf(g_time * 4, 1) < 0.5f;
      if (hot) {
        char s[24]; sprintf(s, "UNDER ATTACK x%d", L.attackers);
        textCS(p.x, p.y - 16, s, 1, blink ? P(C_RED) : P(C_YELLOW));
      } else if (g_time - L.born < GRACE) {
        char s[32]; sprintf(s, "GANG ARRIVES IN %ds", (int)ceilf(GRACE - (g_time - L.born)));
        textCS(p.x, p.y - 16, s, 1, P(C_ORANGE));
      }
      textCS(p.x, p.y - 8, LMDEF[L.kind].name, 1, hot && blink ? P(C_LRED) : P(C_WHITE));
      bar(p.x - 15, p.y, 30, L.hp / L.maxhp, L.hp < L.maxhp * 0.35f ? P(C_RED) : P(C_LGREEN));
    } else if (L.alive) {
      float cx = right * 0.5f, cy = (10 + BAR_Y) * 0.5f;
      float dx = p.x - cx, dy = p.y - cy;
      float sx = (cx - 10) / fmaxf(fabsf(dx), 1e-3f), sy = ((BAR_Y - 10) * 0.5f - 10) / fmaxf(fabsf(dy), 1e-3f);
      float s = fminf(sx, sy);
      float ax = cx + dx * s, ay = cy + dy * s;
      float an = atan2f(dy, dx);
      float k = hot ? 1.6f + 0.3f * sinf(g_time * 12) : 1;
      Col c = hot ? (fmodf(g_time * 4, 1) < 0.5f ? P(C_RED) : P(C_YELLOW)) : P(C_BBLUE);
      disc(ax, ay, 6 * k, P(C_BLACK, 0.7f));
      tri(ax + cosf(an) * 6 * k, ay + sinf(an) * 6 * k, ax + cosf(an + 2.4f) * 5 * k, ay + sinf(an + 2.4f) * 5 * k,
          ax + cosf(an - 2.4f) * 5 * k, ay + sinf(an - 2.4f) * 5 * k, c);
      char s2[4] = {LMDEF[L.kind].name[0] == 'T' && LMDEF[L.kind].name[1] == 'H' ? LMDEF[L.kind].name[4] : LMDEF[L.kind].name[0], 0};
      textCS(ax - cosf(an) * 9 - 1, ay - sinf(an) * 9 - 2, s2, 1, c);
      if (hot) bar(ax - cosf(an) * 9 - 5, ay - sinf(an) * 9 + 5, 10, L.hp / L.maxhp, P(C_RED));
      if (li < 64) { g_arrowOn[li] = true; g_arrowX[li] = ax; g_arrowY[li] = ay; }
    }
  }
  // overview: every gangster as a red dot so a horde is readable from far out
  if (g_zoom < 1)
    for (auto& e : EN) {
      if (e.wait > 0) continue;
      P2 p = toHud(proj(e.x, e.y, 0));
      if (p.x < 0 || p.x > SW || p.y < 10 || p.y > BAR_Y) continue;
      float s = e.type >= E_CAR ? 2 : 1;
      rect(floorf(p.x), floorf(p.y), s, s, e.type == E_BOSS ? P(C_WHITE) : P(C_LRED));
    }
  // unit badges (B toggles), selected / hovered ones always
  int ht = hoverTower();
  for (int i = 0; i < (int)TW.size(); i++) {
    const Tower& w = TW[i];
    bool sel = i == g_selTower, hot = i == ht;
    if (!g_badges && !sel && !hot) continue;
    P2 p = toHud(proj(w.cx, w.cy, w.h + (w.type == T_CHOPPER ? 3 : 8)));
    if (p.x < -10 || p.x > SW + 10 || p.y < 0 || p.y > BAR_Y + 10) continue;
    if (g_zoom < 1 && !sel && !hot) {  // overview: compact squares instead of pins
      P2 q = toHud(proj(w.cx, w.cy, w.h));
      rect(floorf(q.x) - 2, floorf(q.y) - 2, 5, 5, P(C_BLACK));
      rect(floorf(q.x) - 1, floorf(q.y) - 1, 3, 3, P(TD[w.type].col));
      continue;
    }
    drawBadge(p.x, p.y, w.type, w.lvl, sel, 1);
  }
  // hover tooltip / placement info
  if (g_state == ST_PLAY && !g_choosing && g_hoverOk) {
    LotInfo li = lotInfo(g_hoverLx, g_hoverLy);
    float x0, y0; lotRect(g_hoverLx, g_hoverLy, x0, y0);
    P2 b = toHud(proj(x0 + LOT, y0 + LOT, li.h));
    P2 c = toHud(proj(x0 + 12, y0 + 12, li.h));
    char s[48];
    if (ht >= 0) {
      const Tower& w = TW[ht];
      sprintf(s, "%s  RANK %d", TD[w.type].name, w.lvl);
      textCS(c.x, b.y + 3, s, 1, P(TD[w.type].col));
    } else if (g_sel >= 0) {
      sprintf(s, "%s", TD[g_sel].name);
      textCS(c.x, b.y + 3, s, 1, P(TD[g_sel].col));
      if (li.h > 0) { sprintf(s, "ROOF +%d RNG", (int)(li.h * 0.45f * (1 + g_perk[PK_ROOF]))); textCS(c.x, b.y + 10, s, 1, P(C_CYAN)); }
      float ly = b.y + (li.h > 0 ? 17 : 10);
      if (!inZone(x0 + 12, y0 + 12)) textCS(c.x, ly, "CAN'T BUILD: OUTSIDE PATROL ZONE", 1, P(C_RED));
      else if (g_money < towerCost(g_sel)) {
        char n[24]; fmtNum(n, towerCost(g_sel) - g_money); sprintf(s, "NEED $%s MORE", n);
        textCS(c.x, ly, s, 1, P(C_ORANGE));
      } else textCS(c.x, ly, "CLICK TO DEPLOY", 1, P(C_LGREEN));
    }
  }
  for (auto& f : FT) {
    P2 p = toHud(proj(f.x, f.y, f.z));
    textCS(p.x, p.y, f.s, 1, withA(f.c, 1.2f - f.t));
  }
}

static void drawButton(float x, float y, float w, float h, bool on, bool hot, bool dis) {
  rect(x, y, w, h, dis ? P(C_BLACK) : hot ? P(C_DBLUE) : P(C_NAVY));
  frame(x, y, w, h, on ? P(C_YELLOW) : dis ? P(C_SLATE) : P(C_SLATE2));
}
static void drawHud() {
  char s[96], n1[24], n2[24];
  // top bar
  rect(0, 0, SW, 10, P(C_BLACK, 0.9f));
  fmtNum(n1, g_money); fmtNum(n2, incomeRate());
  sprintf(s, "$%s", n1); textS(2, 2, s, 1, P(C_LGREEN));
  sprintf(s, "+%s/S", n2); text(4 + textW("$", 1) + textW(n1, 1) + 4, 2, s, 1, P(C_GREEN));
  sprintf(s, "LV%d", g_level); text(100, 2, s, 1, P(C_CYAN));
  bar(116, 3, 28, g_xp / g_xpNext, P(C_CYAN));
  int t = (int)g_time; sprintf(s, "%d:%02d", t / 60, t % 60); text(150, 2, s, 1, P(C_WHITE));
  sprintf(s, "THREAT %d", 1 + (int)(g_time / 45 + g_heat * 4)); text(178, 2, s, 1, g_heat > 0.15f && fmodf(g_time * 2, 1) < 0.5f ? P(C_ORANGE) : P(C_LRED));
  text(222, 2, "ORDER", 1, P(C_LGRAY));
  for (int i = 0; i < 3; i++) {
    Col c = i < g_order ? P(C_YELLOW) : P(C_SLATE);
    float x = 244 + i * 7;
    rect(x + 1, 2, 3, 5, c); rect(x, 3, 5, 3, c);
  }
  static const char* sp[3] = {">", ">>", ">>>"};
  if (g_paused) text(268, 2, "PAUSED", 1, P(C_YELLOW));
  textS(SW - 4 - textW(sp[g_speedIdx], 1), 2, sp[g_speedIdx], 1, g_speedIdx ? P(C_YELLOW) : P(C_LGRAY));

  // bottom bar
  rect(0, BAR_Y, SW, SH - BAR_Y, P(C_BLACK, 0.92f));
  for (int i = 0; i < T_COUNT; i++) {
    float x = 2 + i * 41.0f, y = BAR_Y + 1;
    bool hot = inRect(g_mx, g_my, x, y, 39, 16);
    bool lock = !g_unlocked[i];
    float c = towerCost(i);
    drawButton(x, y, 39, 16, g_sel == i, hot, lock);
    if (lock) { sprintf(s, "%d", i + 1); text(x + 2, y + 2, s, 1, P(C_SLATE2)); textC(x + 20, y + 6, "LOCKED", 1, P(C_SLATE2)); continue; }
    rect(x + 1, y + 1, 3, 14, P(TD[i].col));
    sprintf(s, "%d", i + 1); text(x + 5, y + 2, s, 1, P(C_SLATE2));
    textC(x + 22, y + 3, TD[i].shortName, 1, P(TD[i].col));
    fmtNum(n1, c); sprintf(s, "$%s", n1);
    textC(x + 22, y + 10, s, 1, g_money >= c ? P(C_LGREEN) : P(C_RED));
  }
  {
    float x = 208, y = BAR_Y + 1, c = budgetCost();
    drawButton(x, y, 54, 16, false, inRect(g_mx, g_my, x, y, 54, 16), false);
    sprintf(s, "Q BUDGET %d", g_budget); textC(x + 27, y + 3, s, 1, P(C_WHITE));
    fmtNum(n1, c); sprintf(s, "+INC $%s", n1); textC(x + 27, y + 10, s, 1, g_money >= c ? P(C_LGREEN) : P(C_RED));
    x = 264; c = armoryCost();
    drawButton(x, y, 54, 16, false, inRect(g_mx, g_my, x, y, 54, 16), false);
    sprintf(s, "E ARMORY %d", g_armory); textC(x + 27, y + 3, s, 1, P(C_WHITE));
    fmtNum(n1, c); sprintf(s, "+DMG $%s", n1); textC(x + 27, y + 10, s, 1, g_money >= c ? P(C_LGREEN) : P(C_RED));
  }
  // selected unit panel
  if (g_selTower >= 0) {
    const Tower& w = TW[g_selTower];
    float y = BAR_Y - 13;
    rect(0, y, SW, 13, P(C_BLACK, 0.85f));
    fmtNum(n1, towerDmg(w));
    sprintf(s, "%s RANK %d  DMG %s  RNG %d  ARRESTS %d", TD[w.type].name, w.lvl, n1, (int)towerRange(w), w.kills);
    text(3, y + 4, s, 1, P(C_CYAN));
    bool max = w.lvl >= 8;
    float uc = upCost(w);
    drawButton(214, y + 1, 58, 11, false, inRect(g_mx, g_my, 214, y + 1, 58, 11), max);
    if (max) textC(243, y + 4, "MAX RANK", 1, P(C_SLATE2));
    else { fmtNum(n1, uc); sprintf(s, "U RANK $%s", n1); textC(243, y + 4, s, 1, g_money >= uc ? P(C_LGREEN) : P(C_RED)); }
    drawButton(274, y + 1, 44, 11, false, inRect(g_mx, g_my, 274, y + 1, 44, 11), false);
    fmtNum(n1, floorf(w.spent * 0.6f)); sprintf(s, "X $%s", n1); textC(296, y + 4, s, 1, P(C_YELLOW));
  } else if (g_sel >= 0 && g_state == ST_PLAY) {
    float y = BAR_Y - 9;
    static const char* tips[T_COUNT] = {"CHEAP, STEADY PISTOL FIRE", "SHORT RANGE SPLASH", "HUGE RANGE, HITS THE TOUGHEST",
                                        "GAS CLOUDS SLOW AND BURN", "ORBITING GUNSHIP"};
    sprintf(s, "%s: %s. TALL ROOFS = MORE RANGE", TD[g_sel].name, tips[g_sel]);
    textCS(SW * 0.5f, y, s, 1, P(C_LGRAY));
  }
  // targets panel: every target, its health, and whether it is being hit; click a row to go there
  g_panelRows = 0;
  if (g_panel && g_state == ST_PLAY) {
    float x = PANEL_X, y = PANEL_Y;
    int alive = 0;
    for (auto& L : LM) alive += L.alive;
    int rows = alive < 16 ? alive : 16;
    rect(x, y, 68, 8 + rows * PANEL_ROW, P(C_BLACK, 0.75f));
    text(x + 2, y + 1, "TARGETS (T)", 1, P(C_SLATE2));
    bool blink = fmodf(g_time * 4, 1) < 0.5f;
    for (int i = 0; i < (int)LM.size() && g_panelRows < rows; i++) {
      const Landmark& L = LM[i];
      if (!L.alive) continue;
      float ry = y + 8 + g_panelRows * PANEL_ROW;
      bool hot = L.attackT > 0;
      bool over = inRect(g_mx, g_my, x, ry, 68, PANEL_ROW);
      if (hot) rect(x, ry, 68, PANEL_ROW, blink ? P(C_RED, 0.55f) : P(C_DPLUM, 0.7f));
      else if (over) rect(x, ry, 68, PANEL_ROW, P(C_DBLUE));
      if (g_alertKind == 1 && g_alertLm == i && g_alertT > 0) frame(x, ry, 68, PANEL_ROW, P(C_BBLUE));
      char nm[12]; strncpy(nm, LMDEF[L.kind].name, 10); nm[10] = 0;
      text(x + 2, ry + 2, nm, 1, hot ? (blink ? P(C_YELLOW) : P(C_WHITE)) : P(C_LGRAY));
      float k = L.hp / L.maxhp;
      rect(x + 45, ry + 3, 21, 3, P(C_BLACK));
      rect(x + 45, ry + 3, 21 * clampf(k, 0, 1), 3, k < 0.35f ? P(C_RED) : k < 0.7f ? P(C_YELLOW) : P(C_LGREEN));
      g_panelIdx[g_panelRows++] = i;
    }
  }
  // the alert prompt: go to a target under attack or a brand new one
  if (g_alertT > 0 && g_alertLm >= 0 && g_alertLm < (int)LM.size() && LM[g_alertLm].alive && g_state == ST_PLAY) {
    bool hotp = inRect(g_mx, g_my, PROMPT_X, PROMPT_Y, PROMPT_W, PROMPT_H);
    bool blink = fmodf(g_time * 3, 1) < 0.5f;
    Col bg = g_alertKind == 1 ? P(C_DBLUE) : P(C_DPLUM);
    rect(PROMPT_X, PROMPT_Y, PROMPT_W, PROMPT_H, hotp ? shade(bg, 1.4f) : bg);
    frame(PROMPT_X, PROMPT_Y, PROMPT_W, PROMPT_H, g_alertKind == 1 ? P(C_BBLUE) : (blink ? P(C_RED) : P(C_YELLOW)));
    if (g_alertKind == 1) sprintf(s, "NEW TARGET: %s - [G] OR CLICK TO GO", LMDEF[LM[g_alertLm].kind].name);
    else sprintf(s, "%s HIT! - [G] OR CLICK TO GO", LMDEF[LM[g_alertLm].kind].name);
    textC(PROMPT_X + PROMPT_W * 0.5f, PROMPT_Y + 4, s, 1, P(C_WHITE));
    rect(PROMPT_X + 1, PROMPT_Y + PROMPT_H - 2, (PROMPT_W - 2) * clampf(g_alertT / (g_alertKind == 1 ? 15.0f : 8.0f), 0, 1), 1, P(C_LGRAY));
  }
  // red pulse round the screen while a target you are not looking at is being hit
  {
    bool off = false;
    for (int i = 0; i < (int)LM.size() && i < 64; i++) if (LM[i].alive && LM[i].attackT > 0 && g_arrowOn[i]) off = true;
    if (off && g_state == ST_PLAY) {
      float a = 0.35f + 0.3f * sinf(g_time * 8);
      Col c = P(C_RED, a);
      rect(0, 10, SW, 3, c); rect(0, BAR_Y - 3, SW, 3, c); rect(0, 13, 3, BAR_Y - 16, c); rect(SW - 3, 13, 3, BAR_Y - 16, c);
    }
  }
  if (g_teleFlash > 0) rect(0, 0, SW, SH, P(C_WHITE, g_teleFlash * 2.5f));
  // messages
  if (g_msgT > 0) {
    float a = clampf(g_msgT, 0, 1);
    textCS(SW * 0.5f, 16, g_msg, 1, withA(g_msgC, a));
  }
  if (g_msg2T > 0) textCS(SW * 0.5f, 25, g_msg2, 1, withA(P(C_PALE), clampf(g_msg2T, 0, 1)));
}

static void drawPerkPick() {
  rect(0, 0, SW, SH, P(C_BLACK, 0.6f));
  textCS(SW * 0.5f, 22, "PROMOTION!", 2, P(C_YELLOW));
  textCS(SW * 0.5f, 34, "PICK ONE  (1 2 3)", 1, P(C_LGRAY));
  for (int i = 0; i < 3; i++) {
    int p = g_choice[i];
    float x = SW * 0.5f - 150 + i * 102.0f, y = 44;
    bool hot = inRect(g_mx, g_my, x, y, 96, 96);
    rect(x, y, 96, 96, hot ? P(C_DBLUE) : P(C_NAVY));
    frame(x, y, 96, 96, hot ? P(C_YELLOW) : P(C_BLUE));
    // badge
    rect(x + 40, y + 10, 16, 16, P(C_YELLOW)); rect(x + 43, y + 13, 10, 10, P(C_BLUE));
    char s[8]; sprintf(s, "%d", i + 1); textC(x + 48, y + 16, s, 1, P(C_WHITE));
    textC(x + 48, y + 34, PK[p].name, 1, P(C_WHITE));
    textC(x + 48, y + 50, PK[p].l1, 1, P(C_CYAN));
    textC(x + 48, y + 58, PK[p].l2, 1, P(C_CYAN));
    char o[24];
    if (PK[p].maxS < 99) sprintf(o, "OWNED %d/%d", g_perk[p], PK[p].maxS); else sprintf(o, "OWNED %d", g_perk[p]);
    textC(x + 48, y + 82, o, 1, P(C_SLATE2));
  }
}

static void drawTitle() {
  rect(0, 0, SW, SH, P(C_BLACK, 0.35f));
  float y = 34;
  textCS(SW * 0.5f + 1, y + 1, "SLICKERZ", 5, P(C_DBLUE));
  textCS(SW * 0.5f, y, "SLICKERZ", 5, fmodf(g_titleT, 1) < 0.5f ? P(C_BBLUE) : P(C_LRED));
  textCS(SW * 0.5f, y + 32, "THE GANG WANTS THE CITY. YOU'RE THE POLICE.", 1, P(C_WHITE));
  textCS(SW * 0.5f, y + 42, "HOLD EVERY TARGET THEY GO AFTER. IT NEVER ENDS.", 1, P(C_LGRAY));
  if (fmodf(g_titleT, 1) < 0.7f) textCS(SW * 0.5f, y + 62, "CLICK TO START", 2, P(C_YELLOW));
  textCS(SW * 0.5f, 132, "1-5 UNIT  LMB DEPLOY/SELECT  RMB DRAG OR WASD PAN", 1, P(C_LGRAY));
  textCS(SW * 0.5f, 140, "U RANK UP  X SELL  Q BUDGET  E ARMORY  F SPEED  P PAUSE", 1, P(C_LGRAY));
  textCS(SW * 0.5f, 148, "SPACE GO TO TROUBLE  TAB CYCLE TARGETS  H TOWN HALL", 1, P(C_LGRAY));
  textCS(SW * 0.5f, 156, "WHEEL/Z ZOOM  B TAGS  G GO TO ALERT  T TARGET LIST", 1, P(C_LGRAY));
  if (g_best > 0) { char s[40]; int t = (int)g_best; sprintf(s, "LONGEST SHIFT %d:%02d", t / 60, t % 60); textCS(SW * 0.5f, 168, s, 1, P(C_CYAN)); }
}

static void drawGameOver() {
  rect(0, 0, SW, SH, P(C_BLACK, 0.55f + clampf(g_overT * 0.2f, 0, 0.2f)));
  textCS(SW * 0.5f, 30, "CITY LOST", 4, P(C_RED));
  char s[64], n[24];
  int t = (int)g_time;
  sprintf(s, "SHIFT LASTED %d:%02d", t / 60, t % 60); textCS(SW * 0.5f, 62, s, 1, P(C_WHITE));
  sprintf(s, "ARRESTS %d   KINGPINS %d", g_kills, g_bossKills); textCS(SW * 0.5f, 72, s, 1, P(C_LGRAY));
  sprintf(s, "TARGETS DEFENDED %d   RANK %d", (int)LM.size(), g_level); textCS(SW * 0.5f, 82, s, 1, P(C_LGRAY));
  fmtNum(n, g_earned); sprintf(s, "CASH EARNED $%s", n); textCS(SW * 0.5f, 92, s, 1, P(C_LGREEN));
  t = (int)g_best; sprintf(s, "LONGEST SHIFT %d:%02d", t / 60, t % 60); textCS(SW * 0.5f, 106, s, 1, P(C_CYAN));
  if (g_overT > 1.0f && fmodf(g_overT, 1) < 0.7f) textCS(SW * 0.5f, 126, "CLICK FOR A NEW SHIFT", 1, P(C_YELLOW));
}

static void gameDraw() {
  drawWorld();  // sets g_tz to the zoom
  if (g_state != ST_TITLE) drawWorldOverlays();
  g_tz = g_hs;  // everything below is HUD space
  if (g_state == ST_TITLE) { drawTitle(); return; }
  drawOverlays();
  drawHud();
  if (g_choosing) drawPerkPick();
  if (g_state == ST_OVER) drawGameOver();
}
