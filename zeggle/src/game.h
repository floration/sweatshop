// zeggle: endless peg drop. The ball falls forever through pegs, bars, spinners and bumpers between wandering walls
// while a red toothed ceiling chases it down. Hold left mouse to auto-fire at pegs, hold right mouse to slow time to
// 1/10 and aim a dash, release to dash. Popped pegs drop XP; every level pauses the game for a choice of 3 powerups.
#pragma once
#include <stdio.h>
#include "draw.h"
#include "audio.h"
#include "sprites.h"

static const float WORLD_W = 560;   // outer bounds x = 0 .. WORLD_W (35 tiles of 16); the walls wander inside it
static const float BALL_R = 6;      // 12 px ball inside its 16x16 sprite
static const float PEG_R = 5;       // 10 px ring inside its 16x16 sprite
static const float BUMP_R = 8;      // full 16x16 sprite
static const float GRAV = 640;
static const float MAX_SPEED = 760;
static const float DASH_SPEED = 640;
static const float DASH_CD = 1.0f;  // real seconds
static const float SLOW = 0.1f;
static const float CAM_Y = 150;     // ball's fixed screen height (camera locked to the ball)
static const float PX_PER_M = 32;
static const float FIRE_RATE = 3.5f;  // shots per second (Rapid Fire adds 30% per level)
static const float BULLET_SPEED = 520;
static const float BULLET_LIFE = 0.6f;

static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rnd() >> 8) * (1.0f / 16777216.0f); }
static inline float frand(float a, float b) { return a + (b - a) * frand(); }
static inline int irand(int n) { return (int)(rnd() % (uint32_t)n); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// ---------------------------------------------------------------- powerups
enum {
  PU_RAPID, PU_SPREAD, PU_PIERCE, PU_RICO, PU_BIG, PU_HOMING, PU_BOOM, PU_LONG,
  PU_CHAIN, PU_ORBIT, PU_DASHCD, PU_DASHX2, PU_SHOCK, PU_SHIELD, PU_XP,
  PU_HEAVY, PU_DULL, PU_BUMPER,
  PU_BLAST, PU_BUMPBOMB, PU_JACKPOT, PU_SCAV, PU_SLUG, PU_RUSH, PU_BANDOLIER,
  PU_BACKFIRE, PU_MISSILE, PU_BREAKER, PU_PHASE, PU_COUNT
};
// nBase/nStep: "every Nth" upgrades, N = nBase - (level-1)*nStep
struct PUInfo { const char* name; int max; const char* desc[3]; int nBase, nStep; };
static const PUInfo PUS[PU_COUNT] = {
  {"RAPID FIRE", 5, {"FIRE 30% FASTER", "", ""}},
  {"SPREAD SHOT", 4, {"+1 BULLET PER SHOT", "FANNED OUT", ""}},
  {"PIERCING", 5, {"BULLETS GO THROUGH", "+1 MORE PEG", ""}},
  {"RICOCHET", 4, {"BULLETS BOUNCE OFF", "WALLS AND BARS", "+1 BOUNCE"}},
  {"BIG SHOT", 4, {"FATTER BULLETS", "THAT HIT EASIER", ""}},
  {"HOMING", 4, {"BULLETS CURVE", "TOWARD PEGS", ""}},
  {"EXPLOSIVE", 4, {"BULLETS BURST AND", "POP PEGS NEARBY", "BIGGER BLAST"}},
  {"LONG SHOT", 3, {"FASTER BULLETS", "WITH MORE RANGE", ""}},
  {"CHAIN POP", 5, {"A POPPED PEG MAY ZAP", "A NEIGHBOUR, WHICH", "CAN CHAIN AGAIN"}},
  {"ORBITER", 4, {"A SATELLITE CIRCLES", "YOU POPPING PEGS", "+1 SATELLITE"}},
  {"QUICK DASH", 4, {"SHORTER WAIT", "BETWEEN DASHES", ""}},
  {"EXTRA DASH", 3, {"+1 MAX DASH CHARGE", "AND +1 DASH NOW", ""}},
  {"SHOCKWAVE", 4, {"DASHING POPS EVERY", "PEG AROUND YOU", "BIGGER RADIUS"}},
  {"SHIELD", 3, {"BLOCKS ONE DEADLY HIT", "(SPIKES OR CEILING).", "SINGLE USE, +1 CHARGE"}},
  {"WISDOM", 5, {"+25% XP", "", ""}},
  {"LEAD BALL", 3, {"+15% GRAVITY AND", "A HIGHER TOP SPEED", "OUTFALL THE TEETH"}},
  {"DULL TEETH", 4, {"THE CEILING CHASES", "YOU 10% SLOWER", ""}},
  {"SUPER BUMPERS", 3, {"BUMPERS KICK 25%", "HARDER AND DROP XP", ""}},
  {"BLAST ROUNDS", 3, {"EVERY NTH PEG YOU", "SHOOT EXPLODES", ""}, 5, 1},
  {"BUMP BOMB", 3, {"EVERY NTH PEG YOU", "BOUNCE OFF EXPLODES", ""}, 4, 1},
  {"JACKPOT", 3, {"EVERY NTH PEG", "GIVES DOUBLE XP", ""}, 5, 1},
  {"SCAVENGER", 3, {"EVERY NTH PEG", "REFILLS SOME AMMO", ""}, 8, 2},
  {"SLUG", 3, {"EVERY NTH SHOT IS A", "HUGE PIERCING SLUG", ""}, 6, 1},
  {"RUSH", 3, {"EVERY NTH COMBO HIT", "REFILLS A DASH", ""}, 10, 2},
  {"BANDOLIER", 3, {"+20 MAX AMMO AND", "AMMO PEGS GIVE", "50% MORE"}},
  {"BACKFIRE", 3, {"EVERY NTH SHOT ALSO", "FIRES BACKWARDS", ""}, 4, 1},
  {"MISSILES", 3, {"EVERY NTH SHOT ALSO", "LAUNCHES A HOMING", "MISSILE THAT BLOWS UP"}, 8, 2},
  {"SPIKE BREAKER", 3, {"SMASH THROUGH ONE", "WALL SPIKE TRAP.", "NOT THE CEILING!"}},
  {"PHASE DASH", 3, {"DASH THROUGH RED PEGS:", "THEY POP FOR XP", "INSTEAD OF KILLING YOU"}},
};
static int nOf(int c, int lv) { return PUS[c].nBase - (lv - 1) * (PUS[c].nStep ? PUS[c].nStep : 1); }
static const char* ordinal(int n) {
  static char buf[4][12]; static int k = 0; k = (k + 1) & 3;
  int t = n % 100;
  const char* s = (t / 10 == 1) ? "TH" : (n % 10 == 1 ? "ST" : n % 10 == 2 ? "ND" : n % 10 == 3 ? "RD" : "TH");
  snprintf(buf[k], sizeof buf[k], "%d%s", n, s);
  return buf[k];
}

enum { O_PEG, O_BUMP, O_BAR, O_SPIN, O_SPIKE };
// O_SPIKE: a strip of wall spikes on a vertical wall stretch; x = wall edge, y = top, len = height, av = side (0 L, 1 R)
// special: 1 = ammo peg. cause: what lit a peg (0 ball, 1 bullet, 2 chain/explosion/orbiter)
// grp: 1-based index into G.groups for pegs that belong to a shape (0 = loose peg); lx,ly: offset from the shape centre
struct Obj { int k; float x, y, r, len, ang, av, hitT, flash; bool hit, dead; int special, cause; int grp; float lx, ly; };
// peg shapes: pop every peg in one for a reward
enum { GK_GREEN = 1, GK_BLUE, GK_ORANGE, GK_YELLOW, GK_GRAY };  // GK_GRAY: a wall-to-wall barrier
static const int SP_AMMO = 1, SP_DUD = 2, SP_RED = 3;  // Obj.special: ammo peg / X dud (no XP) / red UFO peg (lethal)
// the UFO miniboss: hovers at the bottom of the screen between the walls, dropping red pegs
struct Ufo { bool active, entering, leaving; float x, y, vx, t, dropT, hp, maxHp, flash; int kills; };
static const Col GRAY = {0.55f, 0.55f, 0.55f, 1};
struct Group { float cx, cy, ang, av; int kind, total, popped; };
struct HudPop { float x, y, vx, vy, t, life; char s[24]; Col c; float sc; int sym; };  // screen-space flying text/symbols
// symbols a shape peg throws off when popped (sym = group kind): plus, heraldic shield, star, thunderbolt
static const char* SYM_PLUS[] = {"..###..", "..###..", "#######", "#######", "#######", "..###..", "..###..", 0};
static const char* SYM_SHIELD[] = {"#######", "#######", "#######", "#######", ".#####.", ".#####.", "..###..", "...#...", 0};
static const char* SYM_STAR[] = {"....#....", "....#....", "...###...", "#########", ".#######.", "..#####..", "..##.##..", ".##...##.", "##.....##", 0};
static const char* SYM_BOLT[] = {"....###", "...###.", "..###..", ".######", "...###.", "..###..", ".###...", ".##....", "#......", 0};
static const char* const* symFor(int kind) {
  return kind == 1 ? SYM_PLUS : kind == 2 ? SYM_SHIELD : kind == 3 ? SYM_STAR : SYM_BOLT;  // GK_GREEN/BLUE/ORANGE/YELLOW
}
static const Col GREEN  = {0.25f, 0.95f, 0.35f, 1};
static const Col BLUE   = {0.25f, 0.5f, 1.0f, 1};
static const Col ORANGE = {1.0f, 0.55f, 0.1f, 1};
static Col groupCol(int kind) {
  return kind == GK_GREEN ? GREEN : kind == GK_BLUE ? BLUE : kind == GK_ORANGE ? ORANGE : kind == GK_GRAY ? GRAY : YELLOW;
}
struct Part { float x, y, vx, vy, life, max, size; Col c; };
struct WP { float y, x; };  // wall polyline point: world y (increasing) and the wall edge's world x
struct Bullet { float x, y, vx, vy, life, r; int pierce, bounces; bool dead; int kind; float age; bool hitUfo; };  // kind 1 = missile
struct Fw { float x, y, vx, vy, life, max, delay; Col c; };  // 1px rainbow firework spark
struct Zap { float x0, y0, x1, y1, t; };

static int g_keyPick = 0;  // 1..3 from the keyboard on the level-up screen
static float g_mouseX = 0, g_mouseY = 0;  // virtual-space mouse, for hover on the level-up cards

static struct Game {
  int state;  // 0 play, 1 dead, 2 level-up choice
  float bx, by, vx, vy;
  float doomY;
  float genY, nextLineY;  // nextLineY: world y of the next wall-to-wall peg barrier
  float cd, dashT, ts, aimX, aimY, fireT;
  int charges;
  bool aiming, prevDown, prevRDown, dashedOnce, needRelease, needReleaseR, spiked;
  int spikeSide;
  const char* deathMsg;
  std::vector<WP> wall[2];  // [0] left edge, [1] right edge
  std::vector<WP> spikeLog; // every spike strip generated (y, side) for the minimap
  int score, combo, best, bestDepth;
  float comboT, gt, rt, deadT, readyPulse, wallSndT, barSndT, fireSndT;
  // progression
  int lvl[PU_COUNT];
  int level;
  float xp;
  int choices[3];
  float lvlT;
  int shields; float invT, orbitA, lvlFlash;  // shields: single-use charges, never recharge
  std::vector<Obj> objs;
  std::vector<Part> parts;
  std::vector<Bullet> bullets;
  std::vector<Fw> fw;  // level-up fireworks (keep running while paused)
  bool lvlPending;
  int choiceKind;      // what the choice screen is for: 0 level-up, 1 small upgrade (green circle)
  int smallPending;    // small-upgrade windows still to show
  bool orangePending;  // an orange X was completed this frame: blow up the screen at the end of it
  std::vector<Group> groups;
  std::vector<HudPop> hudPops;
  float nextGreenY, nextBlueY, nextXY;
  Ufo ufo; float ufoNextY;
  bool redHit; int redIdx;     // touched a red peg this frame (and which)
  float phaseT; int phaseLeft;  // Phase Dash: window after a dash, red pegs it may still pass through
  std::vector<Zap> zaps;
  int ammo, shots, pops, shotPops, bumpPops, xpPegs;
  int breakers, spikeIdx;  // one-shot spike breakers left; which spike strip the ball touched
  float dryT, ammoFlash;
  float trail[40][2]; int trN;
} G;

static int nCur(int c) { return nOf(c, G.lvl[c]); }
static float chainChance(int lv) { return 0.10f + 0.15f * lv; }   // 25 40 55 70 85 %
static float chainRange(int lv) { return 56.0f + 12.0f * lv; }
static int chainTargets(int lv) { return lv >= 5 ? 3 : (lv >= 3 ? 2 : 1); }

// What a powerup does at a given level, for the level-up cards ("NOW > NEXT").
static void statLine(int c, int lv, char* out, int n) {
  switch (c) {
    case PU_RAPID: snprintf(out, n, "+%d%% FIRE RATE", 30 * lv); break;
    case PU_SPREAD: snprintf(out, n, "%d BULLETS", 1 + lv); break;
    case PU_PIERCE: snprintf(out, n, "PIERCE %d", lv); break;
    case PU_RICO: snprintf(out, n, "%d BOUNCES", lv); break;
    case PU_BIG: snprintf(out, n, "%dPX BULLETS", (int)((3.0f + 1.5f * lv) * 2 + 0.5f)); break;
    case PU_HOMING: snprintf(out, n, "SEEK %dPX", 90 + 20 * lv); break;
    case PU_BOOM: snprintf(out, n, "BLAST %dPX", 14 + 9 * lv); break;
    case PU_LONG: snprintf(out, n, "+%d%% SPEED", 25 * lv); break;
    case PU_CHAIN: snprintf(out, n, "%d%% X%d, %dPX", (int)(chainChance(lv) * 100 + 0.5f), chainTargets(lv), (int)chainRange(lv)); break;
    case PU_ORBIT: snprintf(out, n, "%d SATELLITE%s", lv, lv > 1 ? "S" : ""); break;
    case PU_DASHCD: snprintf(out, n, "%.2fS COOLDOWN", DASH_CD * powf(0.8f, (float)lv)); break;
    case PU_DASHX2: snprintf(out, n, "%d CHARGES", 2 + lv); break;
    case PU_SHOCK: snprintf(out, n, "%dPX SHOCKWAVE", 30 + 16 * lv); break;
    case PU_SHIELD: {  // single-use: show charges you hold now, and after picking
      int s = lv == G.lvl[PU_SHIELD] ? G.shields : G.shields + 1;
      snprintf(out, n, "%d CHARGE%s", s, s == 1 ? "" : "S");
    } break;
    case PU_XP: snprintf(out, n, "+%d%% XP", 25 * lv); break;
    case PU_HEAVY: snprintf(out, n, "+%d%% GRAVITY", 15 * lv); break;
    case PU_DULL: snprintf(out, n, "CEILING -%d%%", 10 * lv); break;
    case PU_BUMPER: snprintf(out, n, "+%d%% KICK", 25 * lv); break;
    case PU_BANDOLIER: snprintf(out, n, "%d MAX AMMO", 40 + 20 * lv); break;
    case PU_BREAKER: snprintf(out, n, "%d CHARGE%s", lv, lv > 1 ? "S" : ""); break;
    case PU_PHASE: snprintf(out, n, "%d RED PEG%s PER DASH", lv, lv > 1 ? "S" : ""); break;
    default: snprintf(out, n, "EVERY %s", ordinal(nOf(c, lv))); break;
  }
}
static int maxAmmo() { return 40 + 20 * G.lvl[PU_BANDOLIER]; }
static int boxAmmo() { return (int)(14 * (1 + 0.5f * G.lvl[PU_BANDOLIER])); }

// XP for the next level: quick for the first 5 (6, 9.5, 13, 16.5, 20), then it climbs steeply
// (44, 76, 116, 164, 220, 284 ... ~700 by level 15) so you can't snowball into a god ball
static float xpNeed(int level) {
  if (level < 5) return 6 + 3.5f * level;
  float k = (float)(level - 4);
  return 20 + 20 * k + 4 * k * k;
}
static float dashCd() { return DASH_CD * powf(0.8f, (float)G.lvl[PU_DASHCD]); }
static int maxCharges() { return 2 + G.lvl[PU_DASHX2]; }

static void burst(float x, float y, int n, float spd, Col c, float life = 0.5f, float size = 1.5f) {
  for (int i = 0; i < n; i++) {
    float a = frand(0, 2 * PI), s = frand(0.2f, 1.0f) * spd;
    G.parts.push_back({x, y, cosf(a) * s, sinf(a) * s, life * frand(0.6f, 1.0f), life, size * frand(0.7f, 1.3f), c});
  }
}

// ---------------------------------------------------------------- level generation
static float segDist(float px, float py, float ax, float ay, float bx, float by, float& cx, float& cy) {
  float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
  float t = l2 > 0 ? clampf(((px - ax) * dx + (py - ay) * dy) / l2, 0, 1) : 0;
  cx = ax + dx * t; cy = ay + dy * t;
  return sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy));
}
static void barEnds(const Obj& o, float& ax, float& ay, float& bx, float& by) {
  float c = cosf(o.ang) * o.len, s = sinf(o.ang) * o.len;
  ax = o.x - c; ay = o.y - s; bx = o.x + c; by = o.y + s;
}
// ---- the side walls: two polylines that wander in and out with slopes, ledges, bumpers and (rarely) spikes
static const float MAX_INSET = 140;  // how far a wall may push in from the outer bound (gap stays >= 280)
static float wallX(int s, float y) {
  auto& w = G.wall[s];
  if (w.empty()) return s ? WORLD_W : 0;
  if (y <= w.front().y) return w.front().x;
  int lo = 0, hi = (int)w.size() - 1;
  if (y >= w[hi].y) return w[hi].x;
  while (hi - lo > 1) { int m = (lo + hi) / 2; if (w[m].y <= y) lo = m; else hi = m; }
  float t = (y - w[lo].y) / (w[hi].y - w[lo].y);
  return w[lo].x + (w[hi].x - w[lo].x) * t;
}
static inline float insetToX(int s, float in) { return floorf(s ? WORLD_W - in : in); }
static Obj mk(int k, float x, float y, float r) { Obj o = {}; o.k = k; o.x = x; o.y = y; o.r = r; return o; }
static void extendWall(int s, float upto) {
  auto& w = G.wall[s];
  while (w.back().y < upto) {
    float y = w.back().y, x = w.back().x, in = s ? WORLD_W - x : x;
    float r = frand();
    if (y < 500) { w.push_back({y + 64, x}); continue; }  // open start
    if (r < 0.32f) {  // straight stretch, maybe with a bumper or spikes on it
      if (y > 1600 && frand() < 0.12f) {
        float len = 48 + 16 * irand(3);
        Obj o = mk(O_SPIKE, x, y + 16, 8); o.len = len; o.av = (float)s;
        G.objs.push_back(o);
        G.spikeLog.push_back({y + 16 + len * 0.5f, (float)s});
        w.push_back({y + len + 32, x});
      } else {
        float dy = floorf(frand(48, 160));
        w.push_back({y + dy, x});
        if (dy >= 64 && frand() < 0.4f) G.objs.push_back(mk(O_BUMP, x, y + floorf(dy * 0.5f), BUMP_R));
      }
    } else if (r < 0.75f) {  // slope to a new inset
      float ni = floorf(frand(0, MAX_INSET));
      float dy = fmaxf(32, floorf(fabsf(ni - in) * frand(0.9f, 1.7f)));
      w.push_back({y + dy, insetToX(s, ni)});
    } else {  // a ledge that juts in and back out
      float d = frand(30, 70); if (in + d > MAX_INSET) d = MAX_INSET - in;
      if (d < 16) { w.push_back({y + 48, insetToX(s, in * 0.3f)}); continue; }
      float d1 = floorf(d * frand(1.0f, 1.6f)), flat = floorf(frand(16, 48)), d2 = floorf(d * frand(0.8f, 1.4f));
      w.push_back({y + d1, insetToX(s, in + d)});
      w.push_back({y + d1 + flat, insetToX(s, in + d)});
      if (flat >= 32 && frand() < 0.3f) G.objs.push_back(mk(O_BUMP, insetToX(s, in + d), y + d1 + floorf(flat * 0.5f), BUMP_R));
      w.push_back({y + d1 + flat + d2, insetToX(s, in)});
    }
  }
}

// Is there room for something of radius rad at (x,y), leaving a ball-sized gap to everything else?
static bool freeAt(float x, float y, float rad) {
  if (x < rad + 16 || x > WORLD_W - rad - 16) return false;
  for (float dy = -rad - 14; dy <= rad + 14; dy += rad + 14)
    if (x - rad - 16 < wallX(0, y + dy) || x + rad + 16 > wallX(1, y + dy)) return false;
  for (auto& o : G.objs) {
    if (o.dead || o.k == O_SPIKE || fabsf(o.y - y) > 220) continue;
    float d;
    if (o.k == O_SPIN) d = hypotf(x - o.x, y - o.y) - o.len;
    else if (o.k == O_BAR) { float ax, ay, bx, by, cx, cy; barEnds(o, ax, ay, bx, by); d = segDist(x, y, ax, ay, bx, by, cx, cy); }
    else d = hypotf(x - o.x, y - o.y);
    if (d < rad + o.r + BALL_R * 2 + 8) return false;
  }
  return true;
}
static bool addPeg(float x, float y) {
  if (!freeAt(x, y, PEG_R)) return false;
  Obj o = mk(O_PEG, x, y, PEG_R);
  // deeper down, more and more pegs are gray X duds (from ~80 m, up to 45% by ~1500 m)
  float dud = clampf((y / PX_PER_M - 80) / 1300.0f, 0, 0.45f);
  if (frand() < dud) o.special = SP_DUD;
  else o.special = frand() < 0.1f ? SP_AMMO : 0;
  G.objs.push_back(o);
  return true;
}
static void scatter(float y0, float h, int n) {
  for (int i = 0, placed = 0; i < n * 6 && placed < n; i++) placed += addPeg(frand(20, WORLD_W - 20), frand(y0, y0 + h));
}
static void addBar(float x0, float y0, float x1, float y1, int k, float av) {
  Obj o = mk(k, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, 3.5f);
  o.len = hypotf(x1 - x0, y1 - y0) * 0.5f; o.ang = atan2f(y1 - y0, x1 - x0); o.av = av;
  G.objs.push_back(o);
}

static void updateGroups(float dt);
// ---- peg shapes: green circle / blue square / orange X spin around their centre, yellow lines sit still
static void addGroup(int kind, float cx, float cy, const float* off, int n, float av) {
  Group g = {cx, cy, frand(0, 2 * PI), av, kind, n, 0};
  G.groups.push_back(g);
  int id = (int)G.groups.size();
  for (int i = 0; i < n; i++) {
    Obj o = mk(O_PEG, cx, cy, PEG_R);
    o.grp = id; o.lx = off[i * 2]; o.ly = off[i * 2 + 1];
    G.objs.push_back(o);
  }
  updateGroups(0);
}
// make room: clear loose stuff (not spikes, not other shapes) within r of (x,y)
static void clearAround(float x, float y, float r) {
  for (auto& o : G.objs) {
    if (o.dead || o.k == O_SPIKE || o.grp) continue;
    if (hypotf(o.x - x, o.y - y) < r + o.len + o.r) o.dead = true;
  }
}
// try to put a spinning shape of the given kind near y; reach = how far its pegs swing from the centre
// Shapes start small (8 or 9 pegs) and grow every 200 m: circle +2 pegs, square +1 per side, X +1 per arm.
static bool placeShape(int kind, float y) {
  float off[2 * 32]; int n = 0;
  int steps = (int)(y / PX_PER_M / 400);
  if (kind == GK_GREEN) {  // pegs 11 px apart around the ring: no gap the ball fits through
    int cnt = 8 + 2 * steps; if (cnt > 24) cnt = 24;
    float R = 5.5f / sinf(PI / cnt);
    for (int i = 0; i < cnt; i++) { off[n * 2] = cosf(i * 2 * PI / cnt) * R; off[n * 2 + 1] = sinf(i * 2 * PI / cnt) * R; n++; }
  } else if (kind == GK_BLUE) {  // k pegs per side round the edge of a square (8, 12, 16 ...)
    int k = 2 + steps; if (k > 6) k = 6;
    float half = 5.5f * k;
    for (int i = 0; i < k; i++) {
      float t = -half + 11 * i;
      off[n * 2] = t; off[n * 2 + 1] = -half; n++;
      off[n * 2] = half; off[n * 2 + 1] = t; n++;
      off[n * 2] = -t; off[n * 2 + 1] = half; n++;
      off[n * 2] = -half; off[n * 2 + 1] = -t; n++;
    }
  } else {  // orange X: a centre peg plus 4 diagonal arms (9, 13, 17 ...)
    int arm = 2 + steps; if (arm > 6) arm = 6;
    off[0] = 0; off[1] = 0; n = 1;
    for (int a = 0; a < 4; a++) {
      float ang = PI / 4 + a * PI / 2;
      for (int k = 1; k <= arm; k++) { off[n * 2] = cosf(ang) * 11 * k; off[n * 2 + 1] = sinf(ang) * 11 * k; n++; }
    }
  }
  float reach = 0;
  for (int i = 0; i < n; i++) reach = fmaxf(reach, hypotf(off[i * 2], off[i * 2 + 1]));
  reach += PEG_R;
  float lo = -1e9f, hi = 1e9f;
  for (float dy = -reach - 12; dy <= reach + 12; dy += 8) {
    lo = fmaxf(lo, wallX(0, y + dy)); hi = fminf(hi, wallX(1, y + dy));
  }
  lo += reach + 16; hi -= reach + 16;
  if (hi < lo) return false;
  float cx = floorf(frand(lo, hi));
  clearAround(cx, y, reach + BALL_R * 2 + 6);
  float spin = kind == GK_GREEN ? 0.8f : kind == GK_BLUE ? 0.7f : 0.55f;
  addGroup(kind, cx, y, off, n, (irand(2) ? 1 : -1) * spin * frand(0.8f, 1.2f));
  return true;
}
// a gapless row of yellow pegs (4, +1 every 250 m); pop them all to refill a dash
static void placeYellowLine(float y0, float h) {
  int n = 4 + (int)(y0 / PX_PER_M / 400); if (n > 14) n = 14;
  const float sp = 11;  // pegs are 10 wide: touching, no gap
  for (int tries = 0; tries < 8; tries++) {
    float y = frand(y0 + 20, y0 + h - 20);
    float x = frand(30, WORLD_W - 30 - (n - 1) * sp);
    bool ok = true;
    for (int i = 0; i < n && ok; i++) ok = freeAt(x + i * sp, y, PEG_R);
    if (!ok) continue;
    float mid = (n - 1) * 0.5f;
    Group g = {x + mid * sp, y, 0, 0, GK_YELLOW, n, 0};
    G.groups.push_back(g);
    int id = (int)G.groups.size();
    for (int i = 0; i < n; i++) {
      Obj o = mk(O_PEG, x + i * sp, y, PEG_R);
      o.grp = id; o.lx = (i - mid) * sp; o.ly = 0;
      G.objs.push_back(o);
    }
    return;
  }
}

static void genChunk() {
  const float H = 240;
  float y0 = G.genY; G.genY += H;
  // walls are generated well ahead so the minimap can show spikes coming
  extendWall(0, y0 + H + 2000); extendWall(1, y0 + H + 2000);
  float diff = clampf(y0 / 30000.0f, 0, 1);
  // every 25-75m: a solid barrier of pegs wall to wall, more rows the deeper you are
  bool barrier = G.nextLineY < y0 + H;
  if (barrier) {
    float ly = fmaxf(G.nextLineY, y0 + 20);
    int rows = 1 + (int)(ly / PX_PER_M / 150); if (rows > 8) rows = 8;
    const float ROW_DY = 10;
    float bandTop = ly - 16, bandBot = ly + (rows - 1) * ROW_DY + 16;
    for (auto& o : G.objs)  // clear anything already sitting in the band
      if (!o.dead && o.k != O_SPIKE && o.y + o.len > bandTop - BALL_R * 2 && o.y - o.len < bandBot + BALL_R * 2) o.dead = true;
    // the whole barrier is one gray group: its pegs give nothing, but clearing every one is a full refill
    float gcx = (wallX(0, ly) + wallX(1, ly)) * 0.5f;
    Group grp = {gcx, ly, 0, 0, GK_GRAY, 0, 0};
    G.groups.push_back(grp);
    int gid = (int)G.groups.size();
    for (int r = 0; r < rows; r++) {
      float y = ly + r * ROW_DY;
      float wl = wallX(0, y), wr = wallX(1, y);
      int n = (int)ceilf((wr - wl) / 11.0f);
      float sp = (wr - wl) / n;  // <= 11px apart: pegs are 10 wide, so the 12px ball can't squeeze between
      for (int i = 0; i <= n; i++) {
        float x = wl + i * sp + ((r & 1) ? sp * 0.5f : 0);
        if (x > wr) continue;
        Obj o = mk(O_PEG, x, y, PEG_R);
        o.special = SP_DUD;
        o.grp = gid; o.lx = x - gcx; o.ly = y - ly;
        G.objs.push_back(o);
        G.groups[gid - 1].total++;
      }
    }
    G.nextLineY = ly + frand(25, 75) * PX_PER_M;
  }
  int p = irand(7);
  switch (p) {
    case 0: scatter(y0, H, 12 + irand(6)); break;
    case 1: { // lattice
      int row = 0;
      for (float y = y0 + 26; y < y0 + H - 10; y += 50, row++)
        for (float x = 34 + (row & 1) * 27; x < WORLD_W - 30; x += 54)
          if (frand() < 0.72f) addPeg(x, y);
    } break;
    case 2: { // slanted bars
      int nb = 1 + irand(2);
      for (int i = 0; i < nb; i++) {
        float len = frand(40, 75), x = frand(len + 30, WORLD_W - len - 30), y = frand(y0 + 40, y0 + H - 40);
        float a = (irand(2) ? 1 : -1) * frand(0.3f, 0.65f);
        if (freeAt(x, y, len)) addBar(x - cosf(a) * len, y - sinf(a) * len, x + cosf(a) * len, y + sinf(a) * len, O_BAR, 0);
      }
      scatter(y0, H, 8);
    } break;
    case 3: { // spinners
      int ns = 1 + (frand() < 0.3f + diff * 0.5f);
      for (int i = 0; i < ns; i++) {
        float len = frand(36, 58), x = frand(len + 30, WORLD_W - len - 30), y = frand(y0 + 60, y0 + H - 60);
        float av = (irand(2) ? 1 : -1) * frand(1.2f, 2.4f + diff * 2);
        if (freeAt(x, y, len)) addBar(x - len, y, x + len, y, O_SPIN, av);
      }
      scatter(y0, H, 8);
    } break;
    case 4: { // bumpers
      int nb = 3 + irand(3);
      for (int i = 0; i < nb; i++) {
        float r = BUMP_R, x = frand(r + 30, WORLD_W - r - 30), y = frand(y0 + 30, y0 + H - 30);
        if (freeAt(x, y, r)) G.objs.push_back(mk(O_BUMP, x, y, r));
      }
      scatter(y0, H, 7);
    } break;
    case 5: { // ring of pegs with a gap
      float R = frand(55, 80), cx = frand(R + 40, WORLD_W - R - 40), cy = y0 + H * 0.5f;
      int n = (int)(2 * PI * R / 36), gap = irand(n);
      for (int i = 0; i < n; i++) {
        if ((i - gap + n) % n < 3) continue;
        float a = i * 2 * PI / n;
        addPeg(cx + cosf(a) * R, cy + sinf(a) * R);
      }
      scatter(y0, H, 4);
    } break;
    case 6: { // V funnel
      float cx = frand(170, WORLD_W - 170), y = y0 + 70;
      if (freeAt(cx - 75, y + 40, 60) && freeAt(cx + 75, y + 40, 60)) {
        addBar(cx - 135, y, cx - 26, y + 80, O_BAR, 0);
        addBar(cx + 135, y, cx + 26, y + 80, O_BAR, 0);
      }
      scatter(y0, H, 8);
    } break;
  }
  // later on, sprinkle extra spinners in
  if (frand() < diff * 0.4f) {
    float len = frand(30, 50), x = frand(len + 30, WORLD_W - len - 30), y = frand(y0 + 40, y0 + H - 40);
    if (freeAt(x, y, len)) addBar(x - len, y, x + len, y, O_SPIN, (irand(2) ? 1 : -1) * frand(2, 4));
  }
  // one spinning shape per chunk at most, never in a barrier chunk; each kind comes round every ~100-150 m
  if (!barrier) {
    float sy = y0 + H * 0.5f;
    if (G.nextXY < y0 + H) { if (placeShape(GK_ORANGE, sy)) G.nextXY = sy + frand(120, 180) * PX_PER_M; }
    else if (G.nextGreenY < y0 + H) { if (placeShape(GK_GREEN, sy)) G.nextGreenY = sy + frand(80, 120) * PX_PER_M; }
    else if (G.nextBlueY < y0 + H) { if (placeShape(GK_BLUE, sy)) G.nextBlueY = sy + frand(80, 120) * PX_PER_M; }
  }
  if (y0 > 300 && frand() < 0.3f) placeYellowLine(y0, H);  // common
}

static void reset() {
  int best = G.best, bestDepth = G.bestDepth;
  G = Game();
  G.best = best; G.bestDepth = bestDepth;
  G.bx = WORLD_W * 0.5f; G.by = 0; G.vx = frand(-30, 30); G.vy = 0;
  G.doomY = -320; G.genY = 140; G.nextLineY = frand(25, 45) * PX_PER_M; G.ts = 1;
  G.ufoNextY = 500 * PX_PER_M;
  G.nextGreenY = frand(60, 90) * PX_PER_M; G.nextBlueY = frand(110, 150) * PX_PER_M; G.nextXY = frand(160, 210) * PX_PER_M; G.aimX = 0; G.aimY = 1;
  G.prevDown = true; G.prevRDown = true; G.needRelease = true; G.needReleaseR = true;
  G.deathMsg = "CAUGHT";
  G.charges = maxCharges();
  G.ammo = maxAmmo();
  for (int s = 0; s < 2; s++) { G.wall[s].push_back({-2000, insetToX(s, 0)}); G.wall[s].push_back({300, insetToX(s, 0)}); }
}

// ---------------------------------------------------------------- progression
// stat bumps live in the "small upgrade" pool (green circles); everything else comes from levelling up
static bool isSmall(int c) {
  switch (c) {
    case PU_RAPID: case PU_LONG: case PU_DASHCD: case PU_DASHX2: case PU_XP:
    case PU_HEAVY: case PU_DULL: case PU_BANDOLIER: return true;
    default: return false;
  }
}
static void rollChoices() {
  int pool[PU_COUNT], n = 0;
  bool small = G.choiceKind == 1;
  for (int i = 0; i < PU_COUNT; i++) if (G.lvl[i] < PUS[i].max && isSmall(i) == small) pool[n++] = i;
  for (int i = n - 1; i > 0; i--) { int j = irand(i + 1); int t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
  for (int i = 0; i < 3; i++) G.choices[i] = i < n ? pool[i] : -1;
}
static void dropAmmo(float x, float y);
static Col hueCol(float h) {  // fully saturated rainbow colour, h in [0,1)
  h = (h - floorf(h)) * 6;
  float f = h - floorf(h);
  switch ((int)h) {
    case 0: return {1, f, 0, 1};
    case 1: return {1 - f, 1, 0, 1};
    case 2: return {0, 1, f, 1};
    case 3: return {0, 1 - f, 1, 1};
    case 4: return {f, 0, 1, 1};
    default: return {1, 0, 1 - f, 1};
  }
}
// level-up: every peg on screen bursts into 1px rainbow fireworks (no XP, so it can't chain level-ups)
static void levelFireworks() {
  float cx = floorf(G.bx - VW * 0.5f), cy = floorf(G.by - CAM_Y);
  int n = 0;
  for (auto& o : G.objs) {
    if (o.k != O_PEG || o.dead || o.grp) continue;  // shapes survive, so a level-up never ruins one
    if (o.x < cx - 8 || o.x > cx + VW + 8 || o.y < cy - 8 || o.y > cy + VH + 8) continue;
    o.dead = true;
    if (o.special == 1) dropAmmo(o.x, o.y);
    float d = sqrtf((o.x - G.bx) * (o.x - G.bx) + (o.y - G.by) * (o.y - G.by));
    float delay = d * 0.0018f + frand(0, 0.08f);  // ripple outward from the ball
    float hue = frand(0, 1);
    int sparks = 22 + (int)frand(0, 10);
    float spd = frand(70, 120);
    for (int i = 0; i < sparks; i++) {
      float a = (i + frand(0, 0.5f)) / sparks * 2 * PI, s = spd * frand(0.75f, 1.05f);
      float life = frand(0.9f, 1.5f);
      Col c = hueCol(hue + frand(-0.08f, 0.08f) + (i & 1) * 0.5f * (frand() < 0.3f));
      G.fw.push_back({o.x, o.y, cosf(a) * s, sinf(a) * s - 20, life, life, delay, c});
    }
    n++;
  }
  if (n) { sfx(90, 40, 0.5f, 0.3f, W_NOISE); sfx(1200, 2400, 0.4f, 0.08f, W_SINE); }
}
static void updateFw(float dt) {
  for (auto& p : G.fw) {
    if (p.delay > 0) { p.delay -= dt; continue; }
    p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 70 * dt; p.vx *= 1 - 1.6f * dt; p.vy *= 1 - 1.2f * dt; p.life -= dt;
  }
  size_t w = 0;
  for (size_t i = 0; i < G.fw.size(); i++) if (G.fw[i].life > 0) G.fw[w++] = G.fw[i];
  G.fw.resize(w);
}
static void openLevelUp() {
  G.state = 2; G.lvlT = 0; G.aiming = false; G.lvlPending = false; G.choiceKind = 0;
  rollChoices();
  levelFireworks();
  sfx(523, 523, 0.12f, 0.2f, W_TRI); sfx(659, 659, 0.16f, 0.16f, W_TRI); sfx(784, 1568, 0.35f, 0.14f, W_SINE);
}
static void openSmall() {  // a finished green circle: pick 1 of 3 small stat upgrades
  G.state = 2; G.lvlT = 0; G.aiming = false; G.choiceKind = 1;
  G.smallPending--;
  rollChoices();
  sfx(660, 990, 0.15f, 0.16f, W_TRI); sfx(990, 1320, 0.2f, 0.1f, W_SINE);
}
// XP counts the instant a peg pops; the level-up screen opens at the end of this frame's update
static void addXp(float v) {
  G.xp += v * (1 + 0.25f * G.lvl[PU_XP]);
  if (G.state == 0 && G.xp >= xpNeed(G.level)) G.lvlPending = true;
}
static void pickPowerup(int slot) {
  int c = G.choices[slot];
  if (G.choiceKind == 0) {
    // the bar starts empty after a level: overflow from the pops that filled it (chains, explosions) is dropped
    G.xp = 0;
    G.level++;
    G.lvlFlash = 1;
  }
  if (c >= 0) {
    G.lvl[c]++;
    if (c == PU_DASHX2) G.charges++;
    if (c == PU_SHIELD) G.shields++;
    if (c == PU_BANDOLIER) G.ammo += 20;
    if (c == PU_BREAKER) G.breakers++;
  } else G.score += 1000;
  sfx(784, 1175, 0.2f, 0.2f, W_SQUARE);
  // more choices queued? level-ups first, then small upgrades
  if (G.xp >= xpNeed(G.level)) { G.lvlT = 0; G.choiceKind = 0; rollChoices(); }
  else if (G.smallPending > 0) openSmall();
  else G.state = 0;
}

// ---------------------------------------------------------------- simulation
static const int PENTA[5] = {0, 2, 4, 7, 9};
// a peg gets lit (combo, score, note); it pops right away (bullets) or a moment later (ball)
static void hitPeg(Obj& o) {
  o.hit = true; o.hitT = 0;
  // XP lands the same frame the peg is hit, not when its pop animation finishes; gray X duds give none
  if (o.special != SP_DUD) {
    G.xpPegs++;
    int v = (G.lvl[PU_JACKPOT] && G.xpPegs % nCur(PU_JACKPOT) == 0) ? 2 : 1;
    addXp((float)v);
    if (v > 1) burst(o.x, o.y, 6, 60, YELLOW, 0.4f, 1.0f);
  }
  G.combo++; G.comboT = 1.6f;
  if (G.lvl[PU_RUSH] && G.combo % nCur(PU_RUSH) == 0 && G.charges < maxCharges()) {
    G.charges++; G.readyPulse = 1;
    if (G.charges >= maxCharges()) G.cd = 0;
    sfx(1400, 2100, 0.1f, 0.08f, W_SINE);
  }
  int c = G.combo < 50 ? G.combo : 50;
  G.score += 10 * c;
  int i = G.combo - 1; if (i > 19) i = 19;
  float semi = (float)(PENTA[i % 5] + 12 * (i / 5));
  float f = 523.25f * powf(2, semi / 12);
  sfx(f, f * 1.01f, 0.22f, 0.18f, W_SINE);
  sfx(f * 2, f * 2, 0.08f, 0.04f, W_TRI);
}
static void popPeg(Obj& o, int cause);
static void popRadius(float x, float y, float r) {
  for (auto& o : G.objs) if (o.k == O_PEG && !o.dead && hypotf(o.x - x, o.y - y) < r + o.r) popPeg(o, 2);
}
static void hudPop(float wx, float wy, const char* s, Col c, float sc = 1, int sym = 0);
// ammo pegs (and Scavenger) refill ammo the instant they pop
static void dropAmmo(float x, float y) {
  int before = G.ammo;
  G.ammo = G.ammo + boxAmmo() > maxAmmo() ? maxAmmo() : G.ammo + boxAmmo();
  G.ammoFlash = 1;
  sfx(660, 990, 0.08f, 0.12f, W_SQUARE); sfx(990, 1320, 0.1f, 0.08f, W_SQUARE);
  burst(x, y, 8, 80, YELLOW, 0.3f, 1.5f);
  char b[16]; snprintf(b, sizeof b, "+%d AMMO", G.ammo - before);
  if (G.ammo > before) hudPop(x, y - 10, b, YELLOW, 1);
}
// ---- peg shapes
// a number on the HUD that hops up a little, then falls off the screen in an arc
static void hudPop(float wx, float wy, const char* s, Col c, float sc, int sym) {
  HudPop p;
  p.sym = sym;
  p.x = wx - floorf(G.bx - VW * 0.5f); p.y = wy - floorf(G.by - CAM_Y);
  p.vx = frand(-45, 45); p.vy = frand(-140, -100); p.t = 0; p.life = 2.2f; p.c = c; p.sc = sc;
  snprintf(p.s, sizeof p.s, "%s", s);
  G.hudPops.push_back(p);
}
static void updateHudPops(float dt) {
  for (auto& p : G.hudPops) { p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 360 * dt; }
  size_t w = 0;
  for (size_t i = 0; i < G.hudPops.size(); i++)
    if (G.hudPops[i].t < G.hudPops[i].life && G.hudPops[i].y < VH + 20) G.hudPops[w++] = G.hudPops[i];
  G.hudPops.resize(w);
}
// a shape peg popped: count it, and pay out when the whole shape is gone
static void groupCredit(const Obj& o) {
  if (!o.grp || o.grp > (int)G.groups.size()) return;
  Group& g = G.groups[o.grp - 1];
  g.popped++;
  Col c = groupCol(g.kind);
  if (g.kind != GK_GRAY) hudPop(o.x, o.y - 8, "", c, 2, g.kind);  // the shape's symbol hops off the screen
  if (g.popped < g.total) return;
  switch (g.kind) {
    case GK_GREEN:
      G.smallPending++;
      hudPop(g.cx, g.cy - 20, "SMALL UPGRADE!", GREEN, 2);
      break;
    case GK_BLUE:
      G.shields++;
      hudPop(g.cx, g.cy - 20, "+1 SHIELD", BLUE, 2);
      sfx(500, 1000, 0.25f, 0.15f, W_TRI);
      break;
    case GK_ORANGE:
      G.orangePending = true;
      hudPop(g.cx, g.cy - 20, "KABOOM!", ORANGE, 2);
      break;
    case GK_GRAY:  // a whole barrier cleared: full ammo, full dashes, shield back up
      G.ammo = maxAmmo();
      G.charges = maxCharges(); G.cd = 0; G.readyPulse = 1;
      if (G.shields < 1 + G.lvl[PU_SHIELD]) G.shields = 1 + G.lvl[PU_SHIELD];
      G.ammoFlash = 1;
      hudPop(G.bx, G.by - 30, "FULL REFILL!", WHITE, 2);
      sfx(400, 1600, 0.35f, 0.2f, W_TRI); sfx(800, 2400, 0.3f, 0.1f, W_SINE);
      break;
    case GK_YELLOW:
      if (G.charges < maxCharges()) { G.charges++; G.readyPulse = 1; hudPop(g.cx, g.cy - 14, "+1 DASH", YELLOW, 2); }
      else hudPop(g.cx, g.cy - 14, "DASH FULL", YELLOW, 1);
      sfx(1400, 2100, 0.12f, 0.1f, W_SINE);
      break;
  }
  burst(g.cx, g.cy, 24, 200, c, 0.6f, 2);
}
// a finished orange X: every peg on screen goes up in orange fireworks, and unlike a level-up they pay XP
static void orangeBlast() {
  G.orangePending = false;
  float cx = floorf(G.bx - VW * 0.5f), cy = floorf(G.by - CAM_Y);
  int n = 0;
  for (auto& o : G.objs) {
    if (o.k != O_PEG || o.dead) continue;
    if (o.x < cx - 8 || o.x > cx + VW + 8 || o.y < cy - 8 || o.y > cy + VH + 8) continue;
    o.dead = true;
    G.pops++;
    if (o.special != SP_DUD) addXp(1);
    if (o.special == SP_AMMO) dropAmmo(o.x, o.y);
    groupCredit(o);
    float d = hypotf(o.x - G.bx, o.y - G.by);
    float delay = d * 0.0015f + frand(0, 0.06f);
    int sparks = 20 + irand(8);
    float spd = frand(70, 120);
    for (int i = 0; i < sparks; i++) {
      float a = (i + frand(0, 0.5f)) / sparks * 2 * PI, s = spd * frand(0.75f, 1.05f), life = frand(0.8f, 1.4f);
      float r = frand();
      Col c = r < 0.2f ? YELLOW : r < 0.4f ? Col{1, 0.32f, 0.05f, 1} : ORANGE;  // deep orange, never the "lethal" red
      G.fw.push_back({o.x, o.y, cosf(a) * s, sinf(a) * s - 20, life, life, delay, c});
    }
    n++;
  }
  G.score += 50 * n;
  sfx(80, 30, 0.6f, 0.35f, W_NOISE); sfx(220, 55, 0.4f, 0.25f, W_SQUARE); sfx(900, 1800, 0.4f, 0.08f, W_SINE);
}
// keep shape pegs glued to their spinning shape
static void updateGroups(float dt) {
  for (auto& g : G.groups) g.ang += g.av * dt;
  for (auto& o : G.objs) {
    if (!o.grp || o.dead) continue;
    const Group& g = G.groups[o.grp - 1];
    float c = cosf(g.ang), s = sinf(g.ang);
    o.x = g.cx + o.lx * c - o.ly * s;
    o.y = g.cy + o.lx * s + o.ly * c;
  }
}

// an "every Nth" explosion: pops every peg around it
static void kaboom(float x, float y) {
  const float r = 38;
  for (int i = 0; i < 20; i++) {
    float a = i * 2 * PI / 20;
    G.parts.push_back({x + cosf(a) * 4, y + sinf(a) * 4, cosf(a) * r * 4, sinf(a) * r * 4, 0.22f, 0.22f, 2, WHITE});
  }
  burst(x, y, 10, 160, YELLOW, 0.3f, 2);
  sfx(140, 40, 0.3f, 0.3f, W_NOISE);
  sfx(110, 55, 0.25f, 0.25f, W_SQUARE);
  popRadius(x, y, r);
}
static void popPeg(Obj& o, int cause) {
  if (o.dead) return;
  if (!o.hit) hitPeg(o);
  o.dead = true;
  burst(o.x, o.y, 6, 90, WHITE, 0.35f, 1.4f);
  G.pops++;
  groupCredit(o);
  if (o.special != SP_DUD) {  // gray X duds drop nothing (XP was already paid when the peg got hit)
    if (o.special == SP_AMMO) dropAmmo(o.x, o.y);
    if (G.lvl[PU_SCAV] && G.pops % nCur(PU_SCAV) == 0) dropAmmo(o.x, o.y);
  }
  if (cause == 1) { G.shotPops++; if (G.lvl[PU_BLAST] && G.shotPops % nCur(PU_BLAST) == 0) kaboom(o.x, o.y); }
  if (cause == 0) { G.bumpPops++; if (G.lvl[PU_BUMPBOMB] && G.bumpPops % nCur(PU_BUMPBOMB) == 0) kaboom(o.x, o.y); }
  // chain pop: zap the nearest unlit peg(s); zapped pegs can chain again, so high levels cascade
  if (G.lvl[PU_CHAIN]) {
    int lv = G.lvl[PU_CHAIN];
    for (int z = 0; z < chainTargets(lv); z++) {
      if (frand() >= chainChance(lv)) continue;
      Obj* best = nullptr; float bd = chainRange(lv);
      for (auto& p : G.objs) {
        if (p.k != O_PEG || p.dead || p.hit) continue;
        float d = hypotf(p.x - o.x, p.y - o.y);
        if (d < bd) { bd = d; best = &p; }
      }
      if (!best) break;
      hitPeg(*best); best->hitT = 0.27f; best->cause = 2;
      G.zaps.push_back({o.x, o.y, best->x, best->y, 0.15f});
    }
  }
}

static void wallBounce(float nx, float ny) {
  float vn = G.vx * nx + G.vy * ny;
  if (vn >= 0) return;
  if (vn < -150 && G.wallSndT <= 0) { sfx(180, 120, 0.06f, 0.12f, W_SQUARE); G.wallSndT = 0.08f; }
  G.vx -= 1.55f * vn * nx; G.vy -= 1.55f * vn * ny;
}

static void collide() {
  if (G.bx < BALL_R) { G.bx = BALL_R; if (G.vx < 0) G.vx = -G.vx * 0.7f; }
  if (G.bx > WORLD_W - BALL_R) { G.bx = WORLD_W - BALL_R; if (G.vx > 0) G.vx = -G.vx * 0.7f; }
  // shaped side walls: each polyline segment pushes the ball back toward the play area
  for (int s = 0; s < 2; s++) {
    auto& w = G.wall[s];
    for (size_t i = 0; i + 1 < w.size(); i++) {
      WP p0 = w[i], p1 = w[i + 1];
      if (p1.y < G.by - BALL_R - 2 || p0.y > G.by + BALL_R + 2) continue;
      float dx = p1.x - p0.x, dy = p1.y - p0.y, l = sqrtf(dx * dx + dy * dy);
      if (l < 1e-3f) continue;
      float nx = (s == 0 ? dy : -dy) / l, ny = (s == 0 ? -dx : dx) / l;  // points into the play area
      float t = ((G.bx - p0.x) * dx + (G.by - p0.y) * dy) / (l * l);
      if (t >= 0 && t <= 1) {
        float sd = (G.bx - p0.x) * nx + (G.by - p0.y) * ny;
        if (sd < BALL_R && sd > -40) { G.bx += (BALL_R - sd) * nx; G.by += (BALL_R - sd) * ny; wallBounce(nx, ny); }
      } else {
        WP c = t < 0 ? p0 : p1;
        float ex = G.bx - c.x, ey = G.by - c.y, d = sqrtf(ex * ex + ey * ey);
        if (d < BALL_R && d > 1e-4f && ex * nx + ey * ny > 0) {
          ex /= d; ey /= d; G.bx = c.x + ex * BALL_R; G.by = c.y + ey * BALL_R; wallBounce(ex, ey);
        }
      }
    }
    float wx = wallX(s, G.by);
    if (s == 0 && G.bx < wx + 1) { G.bx = wx + BALL_R; if (G.vx < 0) G.vx = -G.vx * 0.5f; }
    if (s == 1 && G.bx > wx - 1) { G.bx = wx - BALL_R; if (G.vx > 0) G.vx = -G.vx * 0.5f; }
  }
  for (size_t oi = 0; oi < G.objs.size(); oi++) {
    Obj& o = G.objs[oi];
    if (o.dead) continue;
    if (o.k == O_SPIKE) {
      if (G.by + BALL_R - 2 > o.y && G.by - BALL_R + 2 < o.y + o.len &&
          (o.av < 0.5f ? G.bx - BALL_R < o.x + 6 : G.bx + BALL_R > o.x - 6)) { G.spiked = true; G.spikeSide = (int)o.av; G.spikeIdx = (int)oi; }
      continue;
    }
    float reach = (o.k == O_BAR || o.k == O_SPIN ? o.len : 0) + o.r + BALL_R + 2;
    if (fabsf(o.y - G.by) > reach || fabsf(o.x - G.bx) > reach) continue;
    float cx = o.x, cy = o.y, d;
    if (o.k == O_BAR || o.k == O_SPIN) { float ax, ay, bx, by; barEnds(o, ax, ay, bx, by); d = segDist(G.bx, G.by, ax, ay, bx, by, cx, cy); }
    else d = hypotf(G.bx - o.x, G.by - o.y);
    float rr = BALL_R + o.r;
    if (d >= rr) continue;
    if (o.k == O_PEG && o.special == SP_RED) {  // red UFO peg: deadly, unless you're phase-dashing through it
      if (G.phaseT > 0 && G.phaseLeft > 0) {
        G.phaseLeft--;
        popPeg(o, 0);
        burst(o.x, o.y, 12, 140, WHITE, 0.3f, 1.5f);
        sfx(1600, 400, 0.15f, 0.15f, W_TRI);
        continue;
      }
      if (G.invT > 0) continue;
      G.redHit = true; G.redIdx = (int)oi;
      continue;
    }
    float nx, ny;
    if (d > 1e-4f) { nx = (G.bx - cx) / d; ny = (G.by - cy) / d; } else { nx = 0; ny = -1; }
    G.bx = cx + nx * rr; G.by = cy + ny * rr;
    float sx = 0, sy = 0;  // surface velocity (spinners)
    if (o.k == O_SPIN) { sx = -o.av * (cy - o.y); sy = o.av * (cx - o.x); }
    float rvx = G.vx - sx, rvy = G.vy - sy, vn = rvx * nx + rvy * ny;
    if (vn < 0) {
      float e = o.k == O_PEG ? 0.7f : (o.k == O_BUMP ? 1.0f : 0.5f);
      rvx -= (1 + e) * vn * nx; rvy -= (1 + e) * vn * ny;
      float tn = rvx * nx + rvy * ny;
      rvx = (rvx - tn * nx) * 0.98f + tn * nx; rvy = (rvy - tn * ny) * 0.98f + tn * ny;
      G.vx = rvx + sx; G.vy = rvy + sy;
      if (o.k == O_BUMP) {
        float kick = 420 * (1 + 0.25f * G.lvl[PU_BUMPER]);
        float out = G.vx * nx + G.vy * ny;
        if (out < kick) { G.vx += nx * (kick - out); G.vy += ny * (kick - out); }
        if (o.flash < 0.5f && G.lvl[PU_BUMPER]) addXp(1);
        o.flash = 1;
        sfx(160, 420, 0.18f, 0.25f, W_SINE);
        burst(cx + nx * o.r, cy + ny * o.r, 8, 120, WHITE, 0.3f);
        G.score += 5;
      } else if (o.k == O_PEG) {
        if (!o.hit) { hitPeg(o); o.cause = 0; }
      } else if (-vn > 90 && G.barSndT <= 0) {
        o.flash = 1; G.barSndT = 0.07f;
        sfx(o.k == O_SPIN ? 330.f : 220.f, 150, 0.07f, 0.12f, W_SQUARE);
      }
    } else {
      G.vx = rvx + sx; G.vy = rvy + sy;
    }
  }
}

static void dash() {
  G.vx = G.aimX * DASH_SPEED; G.vy = G.aimY * DASH_SPEED;
  G.dashT = 0.14f; G.aiming = false; G.ts = 1; G.dashedOnce = true;
  G.charges--;
  G.cd = G.charges > 0 ? dashCd() : 0;
  G.phaseT = 0.4f; G.phaseLeft = G.lvl[PU_PHASE];  // Phase Dash window
  sfx(1800, 300, 0.22f, 0.35f, W_NOISE);
  sfx(220, 660, 0.12f, 0.12f, W_TRI);
  for (int i = 0; i < 14; i++) {
    float a = atan2f(-G.aimY, -G.aimX) + frand(-0.5f, 0.5f), s = frand(60, 220);
    G.parts.push_back({G.bx, G.by, cosf(a) * s, sinf(a) * s, frand(0.2f, 0.45f), 0.45f, frand(1, 2.2f), YELLOW});
  }
  if (G.lvl[PU_SHOCK]) {
    float r = 30 + 16 * G.lvl[PU_SHOCK];
    popRadius(G.bx, G.by, r);
    for (int i = 0; i < 24; i++) {
      float a = i * 2 * PI / 24;
      G.parts.push_back({G.bx + cosf(a) * 8, G.by + sinf(a) * 8, cosf(a) * r * 3.5f, sinf(a) * r * 3.5f, 0.25f, 0.25f, 2, WHITE});
    }
    sfx(90, 40, 0.3f, 0.3f, W_SINE);
  }
}

static void fire() {
  if (G.ammo <= 0) {
    G.dryT = 0.6f;
    if (G.fireSndT <= 0) { sfx(300, 280, 0.02f, 0.08f, W_SQUARE); G.fireSndT = 0.15f; }
    return;
  }
  G.ammo--;
  G.shots++;
  bool slug = G.lvl[PU_SLUG] && G.shots % nCur(PU_SLUG) == 0;
  int n = 1 + G.lvl[PU_SPREAD];
  float base = atan2f(G.aimY, G.aimX), spread = 0.14f;
  float spd = BULLET_SPEED * (1 + 0.25f * G.lvl[PU_LONG]);
  for (int i = 0; i < n; i++) {
    float a = base + (i - (n - 1) * 0.5f) * spread;
    Bullet b = {};
    b.x = G.bx + cosf(a) * 7; b.y = G.by + sinf(a) * 7;
    b.vx = cosf(a) * spd + G.vx; b.vy = sinf(a) * spd + G.vy;  // inherit the ball's speed so you never outrun your shots
    b.life = BULLET_LIFE * (1 + 0.3f * G.lvl[PU_LONG]);
    b.r = 3.0f + 1.5f * G.lvl[PU_BIG];
    b.pierce = G.lvl[PU_PIERCE]; b.bounces = G.lvl[PU_RICO];
    if (slug) { b.r += 3.5f; b.pierce += 5; }
    G.bullets.push_back(b);
    if (i == 0 && G.lvl[PU_BACKFIRE] && G.shots % nCur(PU_BACKFIRE) == 0) {  // one extra shot straight back
      Bullet r = b;
      float ra = base + PI;
      r.x = G.bx + cosf(ra) * 7; r.y = G.by + sinf(ra) * 7;
      r.vx = cosf(ra) * spd + G.vx; r.vy = sinf(ra) * spd + G.vy;
      G.bullets.push_back(r);
    }
  }
  if (G.lvl[PU_MISSILE] && G.shots % nCur(PU_MISSILE) == 0) {
    Bullet m = {};
    m.kind = 1;
    m.x = G.bx + G.aimX * 8; m.y = G.by + G.aimY * 8;
    m.vx = G.aimX * 160 + G.vx * 0.8f; m.vy = G.aimY * 160 + G.vy * 0.8f;
    m.life = 2.5f; m.r = 3;
    G.bullets.push_back(m);
    sfx(400, 900, 0.25f, 0.12f, W_NOISE);
  }
  if (slug) sfx(160, 70, 0.15f, 0.2f, W_SQUARE);
  else if (G.fireSndT <= 0) { sfx(1100, 600, 0.04f, 0.05f, W_SQUARE); G.fireSndT = 0.05f; }
}

static void missileBoom(Bullet& b) {
  b.dead = true;
  const float r = 30;
  for (int i = 0; i < 16; i++) {
    float a = i * 2 * PI / 16;
    G.parts.push_back({b.x, b.y, cosf(a) * r * 4, sinf(a) * r * 4, 0.2f, 0.2f, 2, WHITE});
  }
  burst(b.x, b.y, 8, 120, YELLOW, 0.3f, 2);
  sfx(180, 50, 0.25f, 0.25f, W_NOISE);
  popRadius(b.x, b.y, r);
}

// ---- UFO miniboss (first at 500 m): slides in from a side, hugs the bottom of the screen inside the walls,
// patrols left/right and drops a deadly red peg every 2 s. Shoot it down for a big payout.
static const float UFO_HW = 15, UFO_HH = 7;  // hit box half-size
static void ufoDie() {
  Ufo& u = G.ufo;
  u.active = false; u.kills++;
  G.ufoNextY = G.by + 750 * PX_PER_M;
  addXp(20.0f + 10 * u.kills);
  G.score += 2500 * u.kills;
  burst(u.x, u.y, 50, 260, WHITE, 0.8f, 2.2f);
  for (int i = 0; i < 90; i++) {
    float a = frand(0, 2 * PI), s = frand(40, 170), life = frand(0.7f, 1.4f);
    Col c = i % 3 == 0 ? YELLOW : (i % 3 == 1 ? GREEN : WHITE);
    G.fw.push_back({u.x, u.y, cosf(a) * s, sinf(a) * s - 30, life, life, frand(0, 0.15f), c});
  }
  hudPop(u.x, u.y - 20, "UFO DOWN!", GREEN, 2);
  sfx(70, 30, 0.8f, 0.4f, W_NOISE); sfx(400, 60, 0.6f, 0.25f, W_SQUARE); sfx(1200, 2400, 0.5f, 0.1f, W_SINE);
}
// a bullet at (x,y) radius r: does it hit the UFO? (damage applied here)
static bool ufoHit(float x, float y, float r, float dmg) {
  Ufo& u = G.ufo;
  if (!u.active || u.entering || u.leaving) return false;
  if (fabsf(x - u.x) > UFO_HW + r || fabsf(y - u.y) > UFO_HH + r) return false;
  u.hp -= dmg; u.flash = 1;
  burst(x, y, 5, 90, WHITE, 0.2f, 1.2f);
  sfx(900, 500, 0.05f, 0.08f, W_SQUARE);
  if (u.hp <= 0) ufoDie();
  return true;
}
static void updateUfo(float dt) {
  Ufo& u = G.ufo;
  float wy = floorf(G.by - CAM_Y) + VH - 34;  // glued to the bottom of the screen
  if (!u.active) {
    if (G.by < G.ufoNextY) return;
    int kills = u.kills;
    u = Ufo(); u.kills = kills;
    u.active = true; u.entering = true;
    u.maxHp = u.hp = 30.0f + 15 * kills;
    bool fromLeft = irand(2) == 0;
    u.x = fromLeft ? G.bx - VW * 0.5f - 30 : G.bx + VW * 0.5f + 30;
    u.vx = fromLeft ? 170.0f : -170.0f;
    u.dropT = 1.0f;
    hudPop(G.bx, G.by + 60, "UFO INCOMING!", GREEN, 2);
    sfx(200, 900, 0.6f, 0.15f, W_SINE);
  }
  u.y = wy; u.t += dt;
  u.flash = fmaxf(0, u.flash - dt * 6);
  float wl = fmaxf(wallX(0, wy - 8), wallX(0, wy + 8)) + UFO_HW + 4;
  float wr = fminf(wallX(1, wy - 8), wallX(1, wy + 8)) - UFO_HW - 4;
  if (u.entering) {
    u.x += u.vx * dt;
    if (u.x > wl && u.x < wr) { u.entering = false; u.vx = (u.vx > 0 ? 1 : -1) * 80.0f; }
    return;
  }
  if (u.leaving) {
    u.x += u.vx * dt; u.vx *= 1 + 2 * dt;
    if (fabsf(u.x - G.bx) > VW) { u.active = false; G.ufoNextY = G.by + 500 * PX_PER_M; }
    return;
  }
  // patrol between the walls, now and then turning on its own
  u.x += u.vx * dt;
  if (u.x < wl) { u.x = wl; u.vx = fabsf(u.vx); }
  if (u.x > wr) { u.x = wr; u.vx = -fabsf(u.vx); }
  if (frand() < dt * 0.4f) u.vx = -u.vx;
  // drop a red peg every 2 s
  u.dropT -= dt;
  if (u.dropT <= 0) {
    u.dropT = 2.0f;
    Obj o = mk(O_PEG, floorf(u.x), floorf(u.y + UFO_HH + 6), PEG_R);
    o.special = SP_RED;
    G.objs.push_back(o);
    sfx(300, 120, 0.2f, 0.12f, W_SQUARE);
  }
  if (u.t > 50) { u.leaving = true; u.vx = (u.vx > 0 ? 1 : -1) * 120.0f; }  // gives up after 50 s
}
static void drawUfo(float cx, float cy) {
  const Ufo& u = G.ufo;
  if (!u.active) return;
  float x = floorf(u.x - cx), y = floorf(u.y - cy);
  Col hull = u.flash > 0.3f ? YELLOW : WHITE;
  Col dome = {0.55f, 1.0f, 0.85f, 1};
  // dome
  for (int dy = -11; dy <= -4; dy++) { float hw = floorf(sqrtf(fmaxf(0, 49.0f - (dy + 4) * (dy + 4))) + 0.5f); rect(x - hw, y + dy, hw * 2, 1, dome); }
  rect(x - 3, y - 9, 2, 2, WHITE);  // glint
  // saucer
  static const int HW[7] = {9, 13, 15, 15, 13, 10, 6};
  for (int i = 0; i < 7; i++) rect(x - HW[i], y - 4 + i, HW[i] * 2, 1, hull);
  // running lights
  for (int i = -2; i <= 2; i++) {
    bool on = ((int)(u.t * 8) + i) & 1;
    rect(x + i * 6 - 1, y - 1, 2, 2, on ? YELLOW : BLACK);
  }
  // drop beam just before a peg comes out
  if (!u.entering && !u.leaving && u.dropT < 0.35f)
    for (int i = 0; i < 6; i++) rect(x - 3 + (i & 1), y + 4 + i * 2, 6 - 2 * (i & 1), 1, withA(RED, 0.6f));
  // health bar
  if (!u.entering) {
    float k = clampf(u.hp / u.maxHp, 0, 1);
    rect(x - 16, y + 7, 32, 3, BLACK);
    rect(x - 15, y + 8, floorf(30 * k), 1, GREEN);
  }
}

static void updateBullets(float dt) {
  // shots that leave the view (plus a small margin) are gone, so nothing off screen gets popped
  const float MARGIN = 16;
  float vx0 = floorf(G.bx - VW * 0.5f) - MARGIN, vy0 = floorf(G.by - CAM_Y) - MARGIN;
  float vx1 = vx0 + VW + 2 * MARGIN, vy1 = vy0 + VH + 2 * MARGIN;
  for (auto& b : G.bullets) {
    if (b.dead) continue;
    if (b.x < vx0 || b.x > vx1 || b.y < vy0 || b.y > vy1) { b.dead = true; continue; }
    b.life -= dt;
    if (b.life <= 0) { if (b.kind == 1) missileBoom(b); b.dead = true; continue; }
    if (b.kind == 1) {
      // missile: speeds up and steers hard at the nearest peg, trailing smoke
      b.age += dt;
      Obj* t = nullptr; float bd = 260;
      for (auto& o : G.objs) {
        if (o.k != O_PEG || o.dead || fabsf(o.y - b.y) > bd) continue;
        float d = hypotf(o.x - b.x, o.y - b.y);
        if (d < bd) { bd = d; t = &o; }
      }
      float sp = sqrtf(b.vx * b.vx + b.vy * b.vy), a = atan2f(b.vy, b.vx);
      if (t) {
        float want = atan2f(t->y - b.y, t->x - b.x), da = want - a;
        while (da > PI) da -= 2 * PI; while (da < -PI) da += 2 * PI;
        a += clampf(da, -7 * dt, 7 * dt);
      }
      sp = fminf(sp + 1400 * dt, 700);
      b.vx = cosf(a) * sp; b.vy = sinf(a) * sp;
      if (frand() < 0.7f) G.parts.push_back({b.x - cosf(a) * 4, b.y - sinf(a) * 4, frand(-15, 15), frand(-15, 15), 0.3f, 0.3f, 1.5f, WHITE});
    } else if (G.lvl[PU_HOMING]) {
      Obj* t = nullptr; float bd = 90 + 20 * G.lvl[PU_HOMING];
      for (auto& o : G.objs) {
        if (o.k != O_PEG || o.dead || fabsf(o.y - b.y) > bd) continue;
        float d = hypotf(o.x - b.x, o.y - b.y);
        if (d < bd) { bd = d; t = &o; }
      }
      if (t) {
        float sp = sqrtf(b.vx * b.vx + b.vy * b.vy), a = atan2f(b.vy, b.vx), want = atan2f(t->y - b.y, t->x - b.x);
        float da = want - a; while (da > PI) da -= 2 * PI; while (da < -PI) da += 2 * PI;
        float turn = 5.0f * G.lvl[PU_HOMING] * dt;
        a += clampf(da, -turn, turn);
        b.vx = cosf(a) * sp; b.vy = sinf(a) * sp;
      }
    }
    float sp = sqrtf(b.vx * b.vx + b.vy * b.vy);
    int steps = (int)ceilf(sp * dt / 3); if (steps < 1) steps = 1; if (steps > 20) steps = 20;
    float h = dt / steps;
    for (int s = 0; s < steps && !b.dead; s++) {
      b.x += b.vx * h; b.y += b.vy * h;
      if (b.x < vx0 || b.x > vx1 || b.y < vy0 || b.y > vy1) { b.dead = true; break; }
      if (!b.hitUfo && ufoHit(b.x, b.y, b.r, b.kind == 1 ? 6.0f : 1.0f)) {
        b.hitUfo = true;  // a piercing shot only damages it once
        if (b.kind == 1) { missileBoom(b); break; }
        if (b.pierce > 0) b.pierce--; else { b.dead = true; break; }
      }
      float wl = wallX(0, b.y), wr = wallX(1, b.y);
      if (b.x - b.r < wl || b.x + b.r > wr) {
        if (b.kind == 1) { missileBoom(b); break; }
        if (b.bounces > 0) { b.bounces--; b.vx = b.x - b.r < wl ? fabsf(b.vx) : -fabsf(b.vx); b.x = clampf(b.x, wl + b.r, wr - b.r); }
        else { b.dead = true; burst(b.x, b.y, 3, 40, YELLOW, 0.2f, 1); break; }
      }
      for (auto& o : G.objs) {
        if (o.dead || o.k == O_SPIKE) continue;
        float reach = (o.k == O_BAR || o.k == O_SPIN ? o.len : 0) + o.r + b.r + 2;
        if (fabsf(o.y - b.y) > reach || fabsf(o.x - b.x) > reach) continue;
        float cx = o.x, cy = o.y, d;
        if (o.k == O_BAR || o.k == O_SPIN) { float ax, ay, ex, ey; barEnds(o, ax, ay, ex, ey); d = segDist(b.x, b.y, ax, ay, ex, ey, cx, cy); }
        else d = hypotf(b.x - o.x, b.y - o.y);
        if (d >= o.r + b.r) continue;
        if (b.kind == 1) { if (o.k == O_PEG) popPeg(o, 1); missileBoom(b); break; }
        if (o.k == O_PEG) {
          popPeg(o, 1);
          if (G.lvl[PU_BOOM]) {
            float r = 14 + 9 * G.lvl[PU_BOOM];
            popRadius(b.x, b.y, r);
            burst(b.x, b.y, 10, r * 4, WHITE, 0.2f, 1.5f);
            sfx(200, 60, 0.12f, 0.12f, W_NOISE);
          }
          if (b.pierce > 0) b.pierce--; else { b.dead = true; break; }
        } else {
          if (o.k == O_BUMP) o.flash = fmaxf(o.flash, 0.6f);
          if (b.bounces > 0) {
            b.bounces--;
            float nx = (b.x - cx) / fmaxf(d, 1e-4f), ny = (b.y - cy) / fmaxf(d, 1e-4f);
            float vn = b.vx * nx + b.vy * ny;
            if (vn < 0) { b.vx -= 2 * vn * nx; b.vy -= 2 * vn * ny; }
            b.x = cx + nx * (o.r + b.r + 0.5f); b.y = cy + ny * (o.r + b.r + 0.5f);
          } else { b.dead = true; burst(b.x, b.y, 3, 40, YELLOW, 0.2f, 1); break; }
        }
      }
    }
  }
  size_t w = 0;
  for (size_t i = 0; i < G.bullets.size(); i++) if (!G.bullets[i].dead) G.bullets[w++] = G.bullets[i];
  G.bullets.resize(w);
}

static void die(const char* why) {
  G.state = 1; G.deadT = 0; G.aiming = false; G.ts = 1; G.deathMsg = why;
  int depth = (int)(G.by / PX_PER_M);
  if (G.score > G.best) G.best = G.score;
  if (depth > G.bestDepth) G.bestDepth = depth;
  burst(G.bx, G.by, 40, 260, YELLOW, 0.9f, 2.2f);
  sfx(320, 50, 0.9f, 0.35f, W_SQUARE);
  sfx(2000, 100, 0.6f, 0.25f, W_NOISE);
}
// something deadly touched you: the shield eats it if it can
static void lethal(const char* why) {
  if (G.invT > 0) return;
  // spike breaker: used up on wall spikes only, and smashes the whole strip
  if (why[0] == 'S' && G.breakers > 0 && G.spikeIdx >= 0 && G.spikeIdx < (int)G.objs.size()) {
    Obj& s = G.objs[G.spikeIdx];
    G.breakers--; G.invT = 0.4f;
    s.dead = true;
    for (size_t i = 0; i < G.spikeLog.size(); i++)
      if ((int)G.spikeLog[i].x == (int)s.av && fabsf(G.spikeLog[i].y - (s.y + s.len * 0.5f)) < 1) { G.spikeLog.erase(G.spikeLog.begin() + i); break; }
    float dir = s.av < 0.5f ? 1.0f : -1.0f;
    for (float y = 0; y < s.len; y += 3)
      G.parts.push_back({s.x + dir * 4, s.y + y, dir * frand(60, 220), frand(-120, 40), frand(0.4f, 0.8f), 0.8f, frand(1, 2.5f), RED});
    burst(G.bx, G.by, 14, 140, WHITE, 0.4f, 2);
    sfx(600, 80, 0.35f, 0.3f, W_NOISE); sfx(220, 110, 0.2f, 0.2f, W_SQUARE);
    G.vx = dir * fmaxf(fabsf(G.vx), 260.0f);
    return;
  }
  if (G.shields > 0) {
    G.shields--; G.invT = 1.2f;
    burst(G.bx, G.by, 30, 200, WHITE, 0.5f, 2);
    sfx(1200, 200, 0.4f, 0.3f, W_TRI);
    if (why[0] == 'S') { G.vx = (G.spikeSide == 0 ? 1 : -1) * 420.0f; G.vy = fminf(G.vy, 100); }
    else if (why[0] == 'Z') {  // red peg: the shield eats it
      if (G.redIdx >= 0 && G.redIdx < (int)G.objs.size()) popPeg(G.objs[G.redIdx], 0);
    }
    else { G.doomY -= 220; G.vy = fmaxf(G.vy, 350); }
    return;
  }
  die(why);
}

static void updateParts(float dt) {
  for (auto& p : G.parts) { p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 300 * dt; p.vx *= 1 - 2 * dt; p.life -= dt; }
  size_t w = 0;
  for (size_t i = 0; i < G.parts.size(); i++) if (G.parts[i].life > 0) G.parts[w++] = G.parts[i];
  G.parts.resize(w);
  for (auto& z : G.zaps) z.t -= dt;
  w = 0;
  for (size_t i = 0; i < G.zaps.size(); i++) if (G.zaps[i].t > 0) G.zaps[w++] = G.zaps[i];
  G.zaps.resize(w);
}

// Level-up card layout (shared by input and drawing)
static const float CARD_W = 180, CARD_H = 150, CARD_Y = 96;
static float cardX(int i) { return floorf(VW * 0.5f - (CARD_W * 3 + 16 * 2) * 0.5f + i * (CARD_W + 16)); }
static int cardAt(float mx, float my) {
  for (int i = 0; i < 3; i++)
    if (mx >= cardX(i) && mx < cardX(i) + CARD_W && my >= CARD_Y && my < CARD_Y + CARD_H) return i;
  return -1;
}

// down/rdown: left/right mouse held; mx,my: mouse in virtual 640x360 coordinates
static void update(float rdt, bool down, bool rdown, float mx, float my) {
  G.rt += rdt;
  g_mouseX = mx; g_mouseY = my;
  bool pressed = down && !G.prevDown;
  G.prevDown = down;
  bool rreleased = !rdown && G.prevRDown;
  G.prevRDown = rdown;
  G.lvlFlash = fmaxf(0, G.lvlFlash - rdt * 2);
  updateFw(rdt);
  if (G.state == 1) {
    G.deadT += rdt;
    updateParts(rdt);
    updateHudPops(rdt);
    for (auto& o : G.objs) if (o.k == O_SPIN) o.ang += o.av * rdt;
    if (pressed && G.deadT > 0.6f) reset();
    g_keyPick = 0;
    return;
  }
  if (G.state == 2) {  // paused on the level-up screen
    G.lvlT += rdt;
    int pick = -1;
    if (g_keyPick >= 1 && g_keyPick <= 3) pick = g_keyPick - 1;
    else if (pressed && G.lvlT > 0.35f) pick = cardAt(mx, my);
    g_keyPick = 0;
    if (pick >= 0 && G.lvlT > 0.2f) pickPowerup(pick);
    return;
  }
  g_keyPick = 0;
  (void)rreleased;

  // dashes don't regenerate: yellow peg lines (and Rush) refill them. cd is just the wait between two dashes.
  if (G.cd > 0) { G.cd -= rdt; if (G.cd <= 0 && G.charges > 0) { G.cd = 0; G.readyPulse = 1; sfx(1400, 1500, 0.05f, 0.06f, W_SINE); } }
  if (G.cd < 0) G.cd = 0;
  updateHudPops(rdt);
  G.readyPulse = fmaxf(0, G.readyPulse - rdt * 4);
  G.invT = fmaxf(0, G.invT - rdt);
  G.dryT = fmaxf(0, G.dryT - rdt);
  G.ammoFlash = fmaxf(0, G.ammoFlash - rdt * 2);

  float ax = mx - (G.bx - floorf(G.bx - VW * 0.5f)), ay = my - (G.by - floorf(G.by - CAM_Y)), al = sqrtf(ax * ax + ay * ay);
  if (al > 3) { G.aimX = ax / al; G.aimY = ay / al; }
  if (!down) G.needRelease = false;
  if (!rdown) G.needReleaseR = false;
  if (!G.aiming && rdown && G.charges > 0 && G.cd <= 0 && !G.needReleaseR) { G.aiming = true; sfx(300, 140, 0.3f, 0.12f, W_SINE); }
  if (G.aiming && !rdown) dash();
  float target = G.aiming ? SLOW : 1.0f;
  G.ts += (target - G.ts) * fminf(1, rdt * 30);
  if (fabsf(G.ts - target) < 0.005f) G.ts = target;

  float dt = rdt * G.ts;
  G.gt += dt;
  G.wallSndT -= rdt; G.barSndT -= rdt; G.fireSndT -= rdt;

  // auto fire while the left button is held
  if (down && !G.needRelease) {
    G.fireT -= dt;
    float rate = FIRE_RATE * (1 + 0.3f * G.lvl[PU_RAPID]);
    while (G.fireT <= 0) { fire(); G.fireT += 1 / rate; }
  } else G.fireT = fmaxf(G.fireT - dt, 0);

  updateGroups(dt);

  // ball
  float grav = GRAV * (1 + 0.15f * G.lvl[PU_HEAVY]), vmax = MAX_SPEED + 70 * G.lvl[PU_HEAVY];
  float sp = sqrtf(G.vx * G.vx + G.vy * G.vy);
  int steps = (int)ceilf(sp * dt / 2.5f); if (steps < 1) steps = 1; if (steps > 16) steps = 16;
  float h = dt / steps;
  G.spiked = false;
  for (int s = 0; s < steps; s++) {
    if (G.dashT > 0) G.dashT -= h; else G.vy += grav * h;
    float v = sqrtf(G.vx * G.vx + G.vy * G.vy);
    if (v > vmax) { G.vx *= vmax / v; G.vy *= vmax / v; }
    G.bx += G.vx * h; G.by += G.vy * h;
    for (auto& o : G.objs) if (o.k == O_SPIN) o.ang += o.av * h;
    collide();
  }

  updateBullets(dt);
  updateUfo(dt);
  G.phaseT -= dt;

  // orbiters
  G.orbitA += dt * 4.2f;
  for (int i = 0; i < G.lvl[PU_ORBIT]; i++) {
    float a = G.orbitA + i * 2 * PI / G.lvl[PU_ORBIT];
    float ox = G.bx + cosf(a) * 26, oy = G.by + sinf(a) * 26;
    for (auto& o : G.objs) if (o.k == O_PEG && !o.dead && fabsf(o.y - oy) < 10 && hypotf(o.x - ox, o.y - oy) < o.r + 3) popPeg(o, 2);
  }

  // trail
  if (G.trN < 40) G.trN++;
  for (int i = G.trN - 1; i > 0; i--) { G.trail[i][0] = G.trail[i - 1][0]; G.trail[i][1] = G.trail[i - 1][1]; }
  G.trail[0][0] = G.bx; G.trail[0][1] = G.by;

  // pegs the ball lit pop shortly after
  for (auto& o : G.objs) {
    o.flash = fmaxf(0, o.flash - dt * 5);
    if (o.k == O_PEG && o.hit && !o.dead) {
      o.hitT += dt;
      if (o.hitT > 0.35f) popPeg(o, o.cause);
    }
  }
  if (G.combo > 0) { G.comboT -= dt; if (G.comboT <= 0) G.combo = 0; }

  // the chasing ceiling
  float gap = G.by - G.doomY;
  float spd = (75 + fminf(G.gt, 400.0f) * 0.6f) * (1 - 0.1f * G.lvl[PU_DULL]);
  if (gap > 430) spd += (gap - 430) * 2.2f;
  G.doomY += spd * dt;
  if (G.by - BALL_R < G.doomY) { lethal("CAUGHT"); if (G.state == 1) return; }
  if (G.spiked) { lethal("SPIKED"); if (G.state == 1) return; }
  if (G.redHit) { G.redHit = false; lethal("ZAPPED"); if (G.state == 1) return; }

  updateParts(dt);
  if (G.orangePending && G.state == 0) orangeBlast();
  if (G.lvlPending && G.state == 0) openLevelUp();
  else if (G.smallPending > 0 && G.state == 0) openSmall();

  while (G.genY < G.by + 700) genChunk();
  for (int s = 0; s < 2; s++) {
    auto& wl = G.wall[s];
    size_t drop = 0;
    while (drop + 2 < wl.size() && wl[drop + 1].y < G.by - 800) drop++;
    if (drop) wl.erase(wl.begin(), wl.begin() + drop);
  }
  size_t w = 0;
  for (size_t i = 0; i < G.objs.size(); i++) {
    Obj& o = G.objs[i];
    if (o.dead || o.y + o.len < G.by - 700) continue;
    G.objs[w++] = o;
  }
  G.objs.resize(w);
}

// ---------------------------------------------------------------- drawing
// ---- layers of the earth: the wall texture changes every 250 m
struct Layer { const char* name; Col tint; };
static const Layer LAYERS[] = {
  {"THE SHAFT",  {1.00f, 1.00f, 1.00f, 1}},  // 0-250: built brick shaft
  {"TOPSOIL",    {0.80f, 0.66f, 0.50f, 1}},
  {"CLAY",       {0.92f, 0.72f, 0.52f, 1}},
  {"COBBLES",    {0.78f, 0.78f, 0.74f, 1}},
  {"SLATE",      {0.62f, 0.68f, 0.82f, 1}},
  {"CRYSTAL",    {0.70f, 0.92f, 1.00f, 1}},
  {"BASALT",     {0.62f, 0.60f, 0.66f, 1}},
  {"MAGMA ROCK", {1.00f, 0.62f, 0.28f, 1}},
};
static const int NLAYERS = (int)(sizeof LAYERS / sizeof LAYERS[0]);
static int layerAt(float worldY) {
  int i = worldY <= 0 ? 0 : (int)(worldY / PX_PER_M / 250);
  if (i >= NLAYERS) i = 4 + (i - 4) % (NLAYERS - 4);  // past magma, the deep layers repeat
  return i;
}
static const char* TEX_CLAY[16] = {
  "################", "................", "..##.......###..", "................",
  "################", "................", "................", "######....######",
  "......####......", "................", "################", "................",
  ".###......##....", "................", "################", "................"};
static const char* TEX_COBBLE[16] = {
  "..####....####..", ".#....#..#....#.", "#......##......#", "#......##......#",
  "#......##......#", "#......##......#", ".#....#..#....#.", "..####....####..",
  "##....####....##", "..#..#....#..#..", "...##......##...", "...##......##...",
  "...##......##...", "...##......##...", "..#..#....#..#..", "##....####....##"};
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u;
  h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
  return h;
}
// is texel (x,y) of layer's 16x16 tile lit?
static bool wallTex(int layer, int x, int y) {
  switch (layer) {
    case 0: return SPR_BRICK[y][x] == '#';
    case 1: return hash2(x, y) % 5 == 0;                                        // speckled dirt
    case 2: return TEX_CLAY[y][x] == '#';                                       // strata
    case 3: return TEX_COBBLE[y][x] == '#';                                     // cobblestones
    case 4: return ((x + y) & 7) == 0 || ((y & 7) == 3 && (x & 1));             // diagonal slate
    case 5: { int a = (x & 7) - 4, b = (y & 7) - 4; return abs(a) + abs(b) == 4; }  // crystal lattice
    case 6: return (x & 7) == 0 || (y & 7) == (((x >> 3) & 1) ? 4 : 0);        // basalt columns
    default: return hash2(x, y) % 3 != 0 && ((x * 3 + y * 5) % 11 != 0);        // dense magma rock with cracks
  }
}
// rocks, gems and skulls set into the walls (deterministic per world spot, so they scroll with the walls)
static const char* DEC_ROCK[8] = {"..####..", ".######.", "###..###", "##.#####", "########", ".######.", "..####..", "........"};
static const char* DEC_GEM[8]  = {"..####..", ".#.##.#.", "########", ".######.", "..####..", "...##...", "........", "........"};
static const char* DEC_SKULL[8] = {".######.", "########", "#..##..#", "#..##..#", "########", ".##..##.", ".#.##.#.", "........"};
static void drawWallDecor(float cx, float cy) {
  const int CELL = 40;
  static const Col GEMS[4] = {{0.3f, 1, 0.9f, 1}, {0.4f, 1, 0.4f, 1}, {0.85f, 0.35f, 1, 1}, {0.35f, 0.6f, 1, 1}};
  for (int gy = (int)floorf(cy / CELL) - 1; gy <= (int)floorf((cy + VH) / CELL); gy++) {
    if (gy * CELL < 200) continue;
    for (int gx = (int)floorf(cx / CELL) - 1; gx <= (int)floorf((cx + VW) / CELL); gx++) {
      uint32_t h = hash2(gx, gy);
      if (h % 100 >= 14) continue;
      float px = (float)(gx * CELL + (int)((h >> 8) % 28)), py = (float)(gy * CELL + (int)((h >> 16) % 28));
      // only fully inside a wall, clear of its edge
      bool left = px + 12 < wallX(0, py) && px + 12 < wallX(0, py + 8);
      bool right = px - 4 > wallX(1, py) && px - 4 > wallX(1, py + 8);
      if (!left && !right) continue;
      int kind = (h >> 24) % 8;  // 0-3 rock, 4-5 gem, 6-7 skull
      const char* const* spr = kind < 4 ? DEC_ROCK : kind < 6 ? DEC_GEM : DEC_SKULL;
      Col c = kind < 4 ? withA(LAYERS[layerAt(py)].tint, 1) : kind < 6 ? GEMS[(h >> 4) & 3] : Col{0.95f, 0.92f, 0.82f, 1};
      if (kind < 4) { c.r *= 0.7f; c.g *= 0.7f; c.b *= 0.7f; }  // rocks a shade darker than the wall
      float sx = floorf(px - cx), sy = floorf(py - cy);
      rect(sx - 1, sy - 1, 10, 9, BLACK);  // cut a hole in the texture
      for (int r = 0; r < 8; r++)
        for (int i = 0; i < 8;) {
          if (spr[r][i] != '#') { i++; continue; }
          int e = i; while (e < 8 && spr[r][e] == '#') e++;
          rect(sx + i, sy + r, (float)(e - i), 1, c);
          i = e;
        }
      if (kind >= 4 && kind < 6 && fmodf(G.rt * 1.3f + (h & 255) * 0.1f, 3.0f) < 0.12f) rect(sx + 2, sy + 1, 1, 1, WHITE);  // gem glint
    }
  }
}

// level-up fireworks: single 1px rainbow sparks with a faint trail, twinkling as they burn out
static void drawFw() {
  float cx = floorf(G.bx - VW * 0.5f), cy = floorf(G.by - CAM_Y);
  for (auto& p : G.fw) {
    if (p.delay > 0) continue;
    float k = clampf(p.life / p.max, 0, 1);
    if (k < 0.35f && fmodf(p.life * 23 + p.x, 0.12f) < 0.05f) continue;  // twinkle
    float x = floorf(p.x - cx), y = floorf(p.y - cy);
    if (x < 0 || x >= VW || y < 0 || y >= VH) continue;
    rect(floorf(p.x - p.vx * 0.03f - cx), floorf(p.y - p.vy * 0.03f - cy), 1, 1, withA(p.c, 0.45f * k));
    rect(x, y, 1, 1, withA(k > 0.85f ? WHITE : p.c, 0.35f + 0.65f * k));
  }
}
static void drawWorld() {
  // camera snapped to whole pixels so the 1-bit art never shimmers
  float cx = floorf(G.bx - VW * 0.5f), cy = floorf(G.by - CAM_Y);
  // the walls, filled row by row so slopes come out as clean pixel staircases with a 2 px edge;
  // the texture is the earth layer at that depth (changes every 250 m)
  float lw = -cx;
  float prevL = 0, prevR = 0;
  for (int sy = -1; sy < (int)VH; sy++) {
    float wy = cy + sy + 0.5f;
    float L = floorf(wallX(0, wy) - cx + 0.5f), Rr = floorf(wallX(1, wy) - cx + 0.5f);
    if (sy >= 0) {
      int layer = layerAt(wy);
      Col tc = LAYERS[layer].tint;
      int by = (((int)(cy + sy)) % 16 + 16) % 16;
      bool row[16];
      for (int c = 0; c < 16; c++) row[c] = wallTex(layer, c, by);
      for (int side = 0; side < 2; side++) {
        float x0 = side ? Rr + 3 : 0, x1 = side ? VW : L - 3;
        if (x1 <= x0) continue;
        int wx0 = (int)floorf(x0 + cx), wx1 = (int)ceilf(x1 + cx);
        for (int t = (int)floorf(wx0 / 16.0f) * 16; t < wx1; t += 16) {
          int c = 0;
          while (c < 16) {
            if (!row[c]) { c++; continue; }
            int e = c; while (e < 16 && row[e]) e++;
            float a = fmaxf(t + c - cx, x0), b = fminf(t + e - cx, x1);
            if (b > a) rect(a, (float)sy, b - a, 1, tc);
            c = e;
          }
        }
      }
      float l0 = fminf(prevL, L), l1 = fmaxf(prevL, L);
      rect(l0 - 2, (float)sy, l1 - l0 + 2, 1, tc);
      float r0 = fminf(prevR, Rr), r1 = fmaxf(prevR, Rr);
      rect(r0, (float)sy, r1 - r0 + 2, 1, tc);
    }
    prevL = L; prevR = Rr;
  }
  drawWallDecor(cx, cy);
  // depth markers every 25 m
  float step = 25 * PX_PER_M;
  for (float y = floorf(cy / step) * step; y < cy + VH + step; y += step) {
    if (y <= 0) continue;
    float sy = y - cy, lx = floorf(wallX(0, y) - cx);
    char b[40];
    int m = (int)(y / PX_PER_M + 0.5f);
    if (m % 250 == 0) snprintf(b, sizeof b, "%dM %s", m, LAYERS[layerAt(y + 1)].name);  // entering a new layer
    else snprintf(b, sizeof b, "%dM", m);
    for (float x = lx + 3; x < lx + 13; x += 2) rect(x, sy, 1, 1, WHITE);
    text(lx + 15, sy - 2, b, 1, WHITE);
  }

  for (auto& o : G.objs) {
    float sx = floorf(o.x - cx + 0.5f), sy = floorf(o.y - cy + 0.5f);
    float reach = o.len + o.r + 16;
    if (sx < -reach || sx > VW + reach || sy < -reach || sy > VH + reach) continue;
    switch (o.k) {
      case O_PEG:
        if (o.special == SP_DUD && !o.hit) {  // worthless X peg: a darker shade of the wall it's in
          Col t = LAYERS[layerAt(o.y)].tint;
          sprC(SPR_PEG_X, sx, sy, Col{t.r * 0.5f, t.g * 0.5f, t.b * 0.5f, 1});
        }
        else if (o.grp) {  // shape pegs wear their shape's colour
          Col gc = groupCol(G.groups[o.grp - 1].kind);
          if (!o.hit) sprC(SPR_PEG, sx, sy, gc);
          else if (o.hitT < 0.25f) sprC(SPR_PEG_HIT, sx, sy, WHITE);
          else sprC(SPR_POP, sx, sy, gc);
        }
        else if (!o.hit && o.special == SP_AMMO) sprC(SPR_AMMO, sx, sy);  // ammo peg: the ammo crate
        else if (!o.hit && o.special == SP_RED) {  // red UFO peg: deadly, pulses
          sprC(fmodf(G.rt * 3 + o.x * 0.01f, 1.0f) < 0.5f ? SPR_PEG_HIT : SPR_PEG, sx, sy, RED);
        }
        else if (!o.hit) sprC(SPR_PEG, sx, sy);
        else if (o.hitT < 0.25f) sprC(SPR_PEG_HIT, sx, sy);
        else sprC(SPR_POP, sx, sy);
        break;
      case O_BUMP:
        disc(sx, sy, 8, BLACK);  // cut out of the brick when it sits on a wall
        sprC(o.flash > 0.3f ? SPR_BUMPER_HIT : SPR_BUMPER, sx, sy);
        break;
      case O_SPIKE:
        for (float y = 0; y < o.len; y += 16) {
          if (o.av < 0.5f) spr(SPR_SPIKE, sx, sy + y, RED);
          else spr(SPR_SPIKE, sx - 16, sy + y, RED, 1, true);
        }
        break;
      case O_BAR:
      case O_SPIN: {
        float ax, ay, bx, by; barEnds(o, ax, ay, bx, by);
        capsule(ax - cx, ay - cy, bx - cx, by - cy, o.r, WHITE);
        if (o.flash < 0.3f) capsule(ax - cx, ay - cy, bx - cx, by - cy, o.r - 1.6f, BLACK);
        if (o.k == O_SPIN) sprC(SPR_HUB, sx, sy);
      } break;
    }
  }

  // chain zaps
  for (auto& z : G.zaps) {
    float px = z.x0 - cx, py = z.y0 - cy;
    for (int i = 1; i <= 4; i++) {
      float t = i / 4.0f;
      float qx = z.x0 + (z.x1 - z.x0) * t - cx + (i < 4 ? frand(-4, 4) : 0), qy = z.y0 + (z.y1 - z.y0) * t - cy + (i < 4 ? frand(-4, 4) : 0);
      line(px, py, qx, qy, 1, WHITE); px = qx; py = qy;
    }
  }
  // bullets
  // bullets swap green/yellow on every single drawn frame (all in sync, ~16 ms at 60 Hz). Counting frames instead
  // of the clock means no frame is ever skipped or doubled, so it's a clean hard strobe.
  static int g_frameNo = 0;
  int g_bulletFrame = ++g_frameNo;
  for (auto& b : G.bullets) {
    if (b.kind == 1) {  // missile: a little yellow dart with a white nose
      float a = atan2f(b.vy, b.vx), x = floorf(b.x - cx), y = floorf(b.y - cy);
      line(x - cosf(a) * 5, y - sinf(a) * 5, x + cosf(a) * 3, y + sinf(a) * 3, 3, YELLOW);
      rect(floorf(x + cosf(a) * 3), floorf(y + sinf(a) * 3), 2, 2, WHITE);
      continue;
    }
    // round pixel ball, drawn row by row so the edge stays crisp
    Col c = (g_bulletFrame & 1) ? GREEN : YELLOW;
    float r = fmaxf(2.5f, b.r + 0.5f);
    int ir = (int)ceilf(r);
    float px = floorf(b.x - cx), py = floorf(b.y - cy);
    for (int dy = -ir; dy < ir; dy++) {
      float yc = dy + 0.5f;
      float hw = r * r - yc * yc;
      if (hw <= 0) continue;
      float w = floorf(sqrtf(hw) + 0.5f);
      if (w > 0) rect(px - w, py + dy, w * 2, 1, c);
    }
  }

  drawUfo(cx, cy);

  // the red ceiling of teeth
  float dsy = floorf(G.doomY - cy);
  if (dsy > -2) {
    float top = dsy - 9;
    if (top > 0) rect(0, 0, VW, top, withA(RED, 0.5f));
    for (float tx = lw + floorf(-lw / 16) * 16; tx < VW; tx += 16) spr(SPR_TEETH, tx, top, RED);
  }

  // particles: whole-pixel squares
  for (auto& p : G.parts) {
    float k = clampf(p.life / p.max, 0, 1);
    float s = p.size >= 1.8f ? 2.0f : 1.0f;
    rect(floorf(p.x - cx), floorf(p.y - cy), s, s, withA(p.c, 0.3f + 0.7f * k));
  }
  if (G.state != 2) drawFw();

  if (G.state == 1) return;
  float bsx = floorf(G.bx - cx + 0.5f), bsy = floorf(G.by - cy + 0.5f);
  // trail
  for (int i = 1; i < G.trN; i++) {
    float k = 1 - (float)i / G.trN;
    line(G.trail[i - 1][0] - cx, G.trail[i - 1][1] - cy, G.trail[i][0] - cx, G.trail[i][1] - cy, BALL_R * 1.6f * k, withA(YELLOW, 0.5f * k));
  }
  // orbiters
  for (int i = 0; i < G.lvl[PU_ORBIT]; i++) {
    float a = G.orbitA + i * 2 * PI / G.lvl[PU_ORBIT];
    float ox = floorf(bsx + cosf(a) * 26), oy = floorf(bsy + sinf(a) * 26);
    rect(ox - 2, oy - 2, 4, 4, YELLOW); rect(ox - 1, oy - 1, 2, 2, BLACK);
  }
  // dash cooldown arc, charge pips, ready pulse
  if (G.cd > 0) {
    float k = 1 - G.cd / dashCd();
    arc(bsx, bsy, 11, 1.2f, -PI / 2, -PI / 2 + k * 2 * PI, WHITE);
  }
  if (maxCharges() > 1)
    for (int i = 0; i < maxCharges(); i++) {
      float x = bsx - (maxCharges() * 4 - 2) * 0.5f + i * 4;
      if (i < G.charges) rect(x, bsy - 14, 2, 2, YELLOW); else rect(x, bsy - 14, 2, 2, withA(WHITE, 0.5f));
    }
  if (G.readyPulse > 0) ring(bsx, bsy, 10 + (1 - G.readyPulse) * 12, 1.2f, withA(YELLOW, 0.3f + 0.7f * G.readyPulse));
  for (int i = 0; i < G.shields; i++) ring(bsx, bsy, 13.0f + i * 3, 1, withA(WHITE, 0.55f + 0.2f * sinf(G.rt * 6)));

  if (G.aiming) {
    // predicted dash path
    float px = G.bx, py = G.by, pvx = G.aimX * DASH_SPEED, pvy = G.aimY * DASH_SPEED, dT = 0.14f;
    float grav = GRAV * (1 + 0.15f * G.lvl[PU_HEAVY]);
    for (int i = 0; i < 26; i++) {
      for (int s = 0; s < 4; s++) {
        float hh = 0.008f;
        if (dT > 0) dT -= hh; else pvy += grav * hh;
        px += pvx * hh; py += pvy * hh;
        float wl = wallX(0, py) + BALL_R, wr = wallX(1, py) - BALL_R;
        if (px < wl) { px = wl; pvx = fabsf(pvx) * 0.5f; }
        if (px > wr) { px = wr; pvx = -fabsf(pvx) * 0.5f; }
      }
      if (i >= 2 && (i & 1) == 0) rect(floorf(px - cx), floorf(py - cy), 2, 2, WHITE);
    }
    ring(bsx, bsy, 18, 1, withA(YELLOW, 0.5f));
    float dx = G.aimX, dy = G.aimY, nx = -dy, ny = dx;
    line(bsx + dx * 10, bsy + dy * 10, bsx + dx * 34, bsy + dy * 34, 2.5f, YELLOW);
    tri(bsx + dx * 46, bsy + dy * 46, bsx + dx * 33 + nx * 7, bsy + dy * 33 + ny * 7, bsx + dx * 33 - nx * 7, bsy + dy * 33 - ny * 7, YELLOW);
  }
  if (G.dryT > 0) textC(bsx, bsy + 12, "NO AMMO", 1, fmodf(G.rt, 0.2f) < 0.1f ? YELLOW : WHITE);
  if (G.invT > 0 && fmodf(G.invT, 0.16f) < 0.08f) return;  // blink while invulnerable
  sprC(SPR_PLAYER, bsx, bsy);
  // eyes look where you're aiming, or where you're going
  float ex = G.aimX, ey = G.aimY;
  if (!G.aiming && !G.prevDown) { float v = sqrtf(G.vx * G.vx + G.vy * G.vy); ex = v > 20 ? G.vx / v : 0; ey = v > 20 ? G.vy / v : 0; }
  float ox = roundf(ex * 1.4f), oy = roundf(ey * 1.4f);
  rect(bsx - 8 + 5 + ox, bsy - 8 + 6 + oy, 1, 2, BLACK);
  rect(bsx - 8 + 10 + ox, bsy - 8 + 6 + oy, 1, 2, BLACK);
}

// vertical minimap on the right: whole run from 0 m, a line every 500 m, spikes, the ceiling and you
static void drawMinimap() {
  const float x = VW - 12, w = 7, y0 = 30, y1 = VH - 16, h = y1 - y0;
  float depth = fmaxf(0, G.by / PX_PER_M);
  float maxM = fmaxf(500, ceilf((depth + 60) / 500) * 500);
  auto my = [&](float worldY) { return floorf(y0 + clampf(worldY / PX_PER_M / maxM, 0, 1) * h); };
  rect(x - 1, y0 - 1, w + 2, h + 2, WHITE);
  rect(x, y0, w, h, BLACK);
  // ceiling: red from the top of the map down to it
  float dy = my(G.doomY);
  if (dy > y0) rect(x, y0, w, dy - y0, withA(RED, 0.5f));
  rect(x, dy, w, 1, RED);
  // 500 m lines
  for (float m = 500; m < maxM; m += 500) {
    float ly = y0 + m / maxM * h;
    for (float lx = x; lx < x + w; lx += 2) rect(lx, floorf(ly), 1, 1, WHITE);
    char b[8]; snprintf(b, sizeof b, "%d", (int)m);
    text(x - 2 - textW(b, 1), floorf(ly) - 2, b, 1, withA(WHITE, 0.6f));
  }
  // spikes
  for (auto& s : G.spikeLog) {
    float sy = my(s.y);
    rect(s.x < 0.5f ? x : x + w - 3, sy - 1, 3, 2, RED);
  }
  // you
  float py = my(G.by);
  rect(x - 1, py - 1, w + 2, 3, YELLOW);
  tri(x - 5, py - 3, x - 5, py + 3, x - 2, py, YELLOW);
}

static void drawLevelUp() {
  rect(0, 0, VW, VH, withA(BLACK, 0.7f));
  drawFw();  // the fireworks go off over the dimmed world, under the cards
  float a = clampf(G.lvlT * 4, 0, 1);
  char b[64];
  if (G.choiceKind == 1) {
    textC(VW * 0.5f, 34, "SMALL UPGRADE!", 4, withA(GREEN, a));
    snprintf(b, sizeof b, "GREEN CIRCLE CLEARED - PICK ONE: CLICK OR PRESS 1 2 3");
  } else {
    textC(VW * 0.5f, 34, "LEVEL UP!", 4, withA(YELLOW, a));
    snprintf(b, sizeof b, "LEVEL %d - PICK ONE: CLICK OR PRESS 1 2 3", G.level + 1);
  }
  textC(VW * 0.5f, 62, b, 1, withA(WHITE, a));
  int hover = cardAt(g_mouseX, g_mouseY);
  for (int i = 0; i < 3; i++) {
    float x = cardX(i), y = CARD_Y + floorf((1 - a) * 20);
    int c = G.choices[i];
    bool hv = hover == i;
    rect(x, y, CARD_W, CARD_H, BLACK);
    Col bc = hv ? YELLOW : WHITE;
    float t = hv ? 2.0f : 1.0f;
    rect(x, y, CARD_W, t, bc); rect(x, y + CARD_H - t, CARD_W, t, bc);
    rect(x, y, t, CARD_H, bc); rect(x + CARD_W - t, y, t, CARD_H, bc);
    snprintf(b, sizeof b, "%d", i + 1);
    text(x + 6, y + 6, b, 2, hv ? YELLOW : WHITE);
    if (c < 0) {
      textC(x + CARD_W * 0.5f, y + 30, "BONUS", 2, WHITE);
      textC(x + CARD_W * 0.5f, y + 72, "+1000 SCORE", 1, WHITE);
      continue;
    }
    const PUInfo& p = PUS[c];
    textC(x + CARD_W * 0.5f, y + 30, p.name, 2, hv ? YELLOW : WHITE);
    if (G.lvl[c] == 0) snprintf(b, sizeof b, "NEW!");
    else snprintf(b, sizeof b, "LV %d > %d", G.lvl[c], G.lvl[c] + 1);
    textC(x + CARD_W * 0.5f, y + 50, b, 1, G.lvl[c] == 0 ? YELLOW : WHITE);
    for (int l = 0; l < 3; l++) if (p.desc[l][0]) textC(x + CARD_W * 0.5f, y + 72 + l * 10, p.desc[l], 1, WHITE);
    if (p.nBase) {  // "every Nth" upgrades show their N
      if (G.lvl[c] == 0) snprintf(b, sizeof b, "N = EVERY %s", ordinal(nOf(c, 1)));
      else snprintf(b, sizeof b, "EVERY %s > %s", ordinal(nOf(c, G.lvl[c])), ordinal(nOf(c, G.lvl[c] + 1)));
      textC(x + CARD_W * 0.5f, y + 106, b, 1, YELLOW);
    } else {  // everything else shows its numbers now and after this pick
      char s1[40], s2[40];
      statLine(c, G.lvl[c] + 1, s2, sizeof s2);
      if (G.lvl[c] == 0) { textC(x + CARD_W * 0.5f, y + 106, s2, 1, YELLOW); }
      else {
        statLine(c, G.lvl[c], s1, sizeof s1);
        snprintf(b, sizeof b, "NOW  %s", s1); textC(x + CARD_W * 0.5f, y + 104, b, 1, WHITE);
        snprintf(b, sizeof b, "NEXT %s", s2); textC(x + CARD_W * 0.5f, y + 114, b, 1, YELLOW);
      }
    }
    // level pips
    float pw = p.max * 9 - 3, px = floorf(x + CARD_W * 0.5f - pw * 0.5f);
    for (int l = 0; l < p.max; l++) {
      float qx = px + l * 9, qy = y + CARD_H - 18;
      if (l < G.lvl[c]) rect(qx, qy, 6, 6, WHITE);
      else if (l == G.lvl[c]) { rect(qx, qy, 6, 6, YELLOW); }
      else { rect(qx, qy, 6, 1, WHITE); rect(qx, qy + 5, 6, 1, WHITE); rect(qx, qy, 1, 6, WHITE); rect(qx + 5, qy, 1, 6, WHITE); }
    }
  }
}

static void drawCrosshair() {  // yellow ring with a black outline so it reads on white pegs too
  float x = floorf(g_mouseX) + 0.5f, y = floorf(g_mouseY) + 0.5f;
  ring(x, y, 5, 3, BLACK);
  ring(x, y, 5, 1.2f, YELLOW);
}
static void drawHud() {
  char b[64];
  // shape counters hopping off the screen
  for (auto& p : G.hudPops) {
    float a = clampf((p.life - p.t) * 2, 0, 1);
    if (p.sym) {  // pixel symbol, 2x, with a 1px black shadow
      const char* const* rows = symFor(p.sym);
      int h = 0; while (rows[h]) h++;
      int w = (int)strlen(rows[0]);
      float s = p.sc, x0 = floorf(p.x - w * s * 0.5f), y0 = floorf(p.y - h * s * 0.5f);
      for (int pass = 0; pass < 2; pass++)
        for (int r = 0; r < h; r++)
          for (int i = 0; i < w; i++)
            if (rows[r][i] == '#') rect(x0 + i * s + (pass ? 0 : 1), y0 + r * s + (pass ? 0 : 1), s, s, withA(pass ? p.c : BLACK, a));
      continue;
    }
    float w = textW(p.s, p.sc);
    text(floorf(p.x - w * 0.5f) + 1, floorf(p.y) + 1, p.s, p.sc, withA(BLACK, a));
    text(floorf(p.x - w * 0.5f), floorf(p.y), p.s, p.sc, withA(p.c, a));
  }
  int depth = (int)(fmaxf(0, G.by) / PX_PER_M);
  snprintf(b, sizeof b, "DEPTH %dM", depth); text(8, 8, b, 2, WHITE);
  snprintf(b, sizeof b, "SCORE %d", G.score); text(VW - 8 - textW(b, 2), 8, b, 2, WHITE);
  if (G.combo > 1 && G.state == 0) {
    snprintf(b, sizeof b, "X%d", G.combo);
    float sc = G.combo >= 10 ? 3.0f : 2.0f;
    text(VW - 22 - textW(b, sc), 22, b, sc, withA(WHITE, clampf(G.comboT * 2, 0, 1)));
  }
  // distance to the ceiling, with the red danger arrows when it's close
  if (G.state != 1) {
    float gapM = fmaxf(0, (G.by - G.doomY) / PX_PER_M);
    float close = clampf(1 - (G.by - G.doomY - CAM_Y) / 260.0f, 0, 1);
    bool blink = close > 0 && fmodf(G.rt, 0.3f) < 0.18f;
    if (blink) spr(SPR_WARN, VW * 0.5f - 8, 2, RED, 0.4f + 0.6f * close);
    else { tri(VW * 0.5f - 4, 10, VW * 0.5f + 4, 10, VW * 0.5f, 6, RED); }
    snprintf(b, sizeof b, "%dM", (int)gapM);
    textC(VW * 0.5f, 20, b, 2, RED);
  }
  drawMinimap();
  // ammo: count plus a little magazine of pips
  {
    snprintf(b, sizeof b, "AMMO %d/%d", G.ammo, maxAmmo());
    bool low = G.ammo <= maxAmmo() / 5;
    Col c = G.ammoFlash > 0 && fmodf(G.rt, 0.16f) < 0.08f ? YELLOW : (low && fmodf(G.rt, 0.5f) < 0.25f ? YELLOW : WHITE);
    text(4, VH - 22, b, 1, c);
    if (G.breakers > 0) {
      snprintf(b, sizeof b, "SPIKE BREAKER X%d", G.breakers);
      text(4, VH - 32, b, 1, WHITE);
    }
    float px = 4 + textW(b, 1) + 6;
    int shown = maxAmmo() < 100 ? maxAmmo() : 100;
    for (int i = 0; i < shown; i++) {
      float x = px + i * 2;
      if (x > VW * 0.5f) break;
      rect(x, VH - 22, 1, 5, i < G.ammo ? YELLOW : withA(WHITE, 0.3f));
    }
  }
  // xp bar along the bottom
  {
    const float x0 = 28, x1 = VW - 8, y = VH - 9, hgt = 5;
    float k = clampf(G.xp / xpNeed(G.level), 0, 1);
    snprintf(b, sizeof b, "LV%d", G.level + 1);
    text(4, y, b, 1, G.lvlFlash > 0 && fmodf(G.rt, 0.2f) < 0.1f ? YELLOW : WHITE);
    rect(x0, y - 1, x1 - x0, 1, WHITE); rect(x0, y + hgt, x1 - x0, 1, WHITE);
    rect(x0 - 1, y, 1, hgt, WHITE); rect(x1, y, 1, hgt, WHITE);
    if (k > 0) rect(x0, y, floorf((x1 - x0) * k), hgt, YELLOW);
  }
  if (G.state == 0) {
    if (G.rt < 3.5f) {
      float a = clampf(3.5f - G.rt, 0, 1);
      textC(VW * 0.5f, 54, "ZEGGLE", 7, withA(WHITE, a));
    }
    if (!G.dashedOnce) {
      float a = 0.55f + 0.45f * sinf(G.rt * 4);
      textC(VW * 0.5f, VH - 44, "HOLD LEFT TO SHOOT - HOLD RIGHT TO AIM A DASH", 2, withA(WHITE, a));
      textC(VW * 0.5f, VH - 28, "POP PEGS FOR XP. DONT TOUCH ANYTHING RED", 1, withA(WHITE, a * 0.8f));
    }
  } else if (G.state == 2) {
    drawLevelUp();
  } else {
    float a = clampf(G.deadT * 3, 0, 1);
    rect(0, VH * 0.5f - 70, VW, 140, withA(BLACK, 0.85f * a));
    textC(VW * 0.5f, VH * 0.5f - 56, G.deathMsg, 6, withA(RED, a));
    snprintf(b, sizeof b, "DEPTH %dM   SCORE %d   LEVEL %d", depth, G.score, G.level + 1);
    textC(VW * 0.5f, VH * 0.5f - 18, b, 2, withA(WHITE, a));
    snprintf(b, sizeof b, "BEST DEPTH %dM   BEST SCORE %d", G.bestDepth, G.best);
    textC(VW * 0.5f, VH * 0.5f + 2, b, 1, withA(YELLOW, a));
    if (G.deadT > 0.6f) textC(VW * 0.5f, VH * 0.5f + 34, "CLICK TO DROP AGAIN", 2, withA(WHITE, a * (0.6f + 0.4f * sinf(G.rt * 5))));
  }
}
