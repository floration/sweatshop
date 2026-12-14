// Players on carpets, spells, homing fireballs, bots, menus, and drawing of the world + HUD.
// The map wraps: every distance and direction goes through wdelta(), and things are drawn at the copy nearest the eye.
#pragma once
#include "terrain.h"
#include "audio.h"

// ---------- tuning ----------
static const int NPLAYERS = 6;
static const float HOVER = 2.0f;        // carpet height above land / sea
static const float HEAD = 2.4f;         // room needed above the carpet
static const float CLEAR = HOVER + HEAD; // floor-to-ceiling gap you can fly through
static const float EYE = 1.5f;          // eye above the carpet
static const float SPEED = 34.0f;       // fast
static const float MOVE_ACCEL = 140.0f;
static const float GRAV = 7.0f;         // low gravity
static const float JUMPV = 9.0f;
static const float MAXHP = 100, MAXMANA = 100;
static const float FIRE_CD = 0.12f, FIRE_DMG = 10;
static const float WIN_KILLS = 20;
static const bool BOTS_ATTACK = false;  // bots fly around but don't cast at anyone (for now)

enum { SP_FIRE, SP_RAISE, SP_LOWER, SP_METEOR, SP_QUAKE, SP_COUNT };
static const char* SPELL_NAME[SP_COUNT] = {"Fireball", "Raise Land", "Lower Land", "Meteor", "Earthquake"};
static const float SPELL_CD[SP_COUNT] = {FIRE_CD, 0, 0, 1.2f, 3.0f};
static const float SPELL_MANA[SP_COUNT] = {0, 22, 22, 30, 45};  // raise / lower: per second

enum { ST_MENU, ST_PLAY, ST_PAUSE };
static int g_state = ST_MENU;
static bool g_quit = false;

struct Input {
  bool key[256] = {}, pressed[256] = {};
  bool lmb = false, rmb = false, lmbPressed = false;
  float mdx = 0, mdy = 0;
  float mx = 0, my = 0;  // cursor in window pixels (menus)
  int wheel = 0;
};

struct Player {
  bool bot = true;
  const char* name = "";
  Col col;
  V3 pos = {0, 0, 0};
  float vx = 0, vz = 0, vy = 0;
  float yaw = 0, pitch = 0;
  float hp = MAXHP, mana = MAXMANA;
  float maxHp = MAXHP, maxMana = MAXMANA;
  float land = MAXMANA, maxLand = MAXMANA;  // purple earth mana: pays for every terrain-shaping spell
  float handT = 0;                          // right-hand cast flash
  int level = 1, xp = 0;  // xp = mana balls stored in your castle toward the next level
  int stored = 0;         // every mana ball your castle has ever soaked up
  float castleVis = 1;    // castle level as drawn: catches up with `level` while the new tier grows out of the ground
  float levelFlash = 0;
  bool alive = true, grounded = false;
  float respawnT = 0;
  float cd[SP_COUNT] = {};
  int spell = SP_FIRE;
  int kills = 0, deaths = 0;
  float bank = 0, hitFlash = 0, camY = 0;
  V3 tower = {0, 0, 0};  // centre of the tower's cell
  int killedBy = -1;
  // bot brain
  int target = -1;
  float think = 0, aimErr = 0, strafe = 1, los = 0, stuck = 0, roam = 0;
  V3 wander = {0, 0, 0};
  int lastHurtBy = -1;
  float hurtT = 0;
};

struct Proj {
  int kind;  // 0 fireball, 1 meteor, 2 paint shot
  int owner, target, tkind;
  uint32_t tuid;
  V3 pos, vel;
  float age, life;
  bool dead;
};
struct Part {
  V3 p, v;
  float age, life, s0, s1, grav;
  Col col;
  Spr spr;
  bool add;
};
// terrain effects that play out over time
struct TEff {
  int kind;   // 0 crater, 1 earthquake tube
  int owner;
  int layer;  // crater: 0 floor, 1 ceiling
  V3 a, dir;
  float t, dur, len, y0;
  float wF, wC;  // crater: how strongly the floor / ceiling bowl applies (by how close the blast was to each)
  bool hit[NPLAYERS];
};
struct Feed { std::string s; float t; Col c; };

static Player P[NPLAYERS];
static std::vector<Proj> g_proj;
static std::vector<Part> g_parts;
static std::vector<TEff> g_teff;
static std::vector<Feed> g_feed;
static float g_time = 0, g_shake = 0, g_brush = 7;
static bool g_thirdPerson = false, g_showScores = false;
static float g_winT = 0;
static int g_winner = -1;
static uint32_t g_seed = 1;
static V3 g_eye, g_fwd, g_camR, g_camU;
static M4 g_vp;
static float g_W = 1280, g_H = 720;
static float g_helpT = 14;
static float g_grindT = 0;
static float g_menuT = 0;
static float g_mx = 0, g_my = 0;

static const char* BOT_NAMES[NPLAYERS] = {"You", "Morgana", "Zoltan", "Ignis", "Vesper", "Grimble"};
// player colours, straight from the art palette
static const Col COLORS[NPLAYERS] = {hexc(0x4f8fba), hexc(0xcf573c), hexc(0x75a743), hexc(0xa23e8c), hexc(0x73bed3), hexc(0xdf84a5)};

static V3 fwdOf(float yaw, float pitch) { return v3(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); }
// the copy of a point nearest the eye, for drawing
static V3 ne(V3 p) { return v3(g_eye.x + wd(p.x - g_eye.x), p.y, g_eye.z + wd(p.z - g_eye.z)); }
static float gapAt(float x, float z) { return ceilAt(x, z) - floorAt(x, z); }
static bool passable(float x, float z) { return !g_cave || gapAt(x, z) >= CLEAR; }

// ---- the castle: an obelisk on a stepped, Babel-style stack of square tiers ----
// Level 1 is the bare obelisk. Each level adds a wider tier at the bottom that grows up out of the ground and
// lifts everything above it. Tier 0 is the top (smallest) one.
static const float TIER_H = 5.0f;
static float castleBase(const Player& p) { return std::max(groundAt(p.tower.x, p.tower.z), g_sea); }
static float castleN(const Player& p) { return std::max(0.0f, p.castleVis - 1); }
static int tierCount(const Player& p) { return (int)ceilf(castleN(p) - 1e-4f); }
static float tierHalf(int i) { return CS * 0.5f + 4.0f * (i + 1); }
static float tierTop(const Player& p, int i) { return castleBase(p) + (castleN(p) - i) * TIER_H; }
static float castleHalf(const Player& p) { int n = tierCount(p); return n ? tierHalf(n - 1) : CS * 0.5f; }
// the terraces are floor you can fly up onto; -1e9 = no castle here
static float castleFloor(float x, float z) {
  float best = -1e9f;
  for (int k = 0; k < NPLAYERS; k++) {
    const Player& p = P[k];
    int n = tierCount(p);
    if (!n) continue;
    float ox = fabsf(wd(x - p.tower.x)), oz = fabsf(wd(z - p.tower.z));
    for (int i = 0; i < n; i++)
      if (ox < tierHalf(i) && oz < tierHalf(i)) { best = std::max(best, tierTop(p, i)); break; }
  }
  return best;
}
static float towerFloor(const Player& p) {
  if (castleN(p) > 0) return castleBase(p) + castleN(p) * TIER_H - 0.5f;
  float x0 = p.tower.x - CS * 0.5f, z0 = p.tower.z - CS * 0.5f, e = CS - 0.01f;
  float m = std::min(std::min(groundAt(x0, z0), groundAt(x0 + e, z0)), std::min(groundAt(x0, z0 + e), groundAt(x0 + e, z0 + e)));
  return m - 2.0f;
}
static float towerTop(const Player& p) {
  float n = castleN(p);
  float t = castleBase(p) + n * TIER_H + 24.0f + 4.0f * n;  // the obelisk itself grows taller too
  if (g_cave) t = std::min(t, ceilAt(p.tower.x, p.tower.z) - 0.5f);
  return t;
}
static V3 chest(const Player& p) { return p.pos + v3(0, 1.1f, 0); }
static const Col LAND_COL = {0.72f, 0.3f, 1.0f, -0.9f};  // purple earth magic (additive)
// spells leave from the right hand: a bit right of and below the eye, just in front
static V3 handPos(int i) {
  const Player& p = P[i];
  float y = (i == 0 ? p.camY : p.pos.y) + EYE - 0.65f;
  if (g_cave) y = std::min(y, ceilAt(p.pos.x, p.pos.z) - 1.0f);
  V3 f = fwdOf(p.yaw, p.pitch), r = v3(-cosf(p.yaw), 0, sinf(p.yaw));
  return v3(p.pos.x, y, p.pos.z) + f * 1.0f + r * 0.75f;
}

static float hearVol(V3 at, float base) { return base * clampf(1 - wdist(at, g_eye) / 260.0f, 0, 1); }
static void addFeed(const std::string& s, Col c) {
  g_feed.push_back({s, g_time, c});
  if (g_feed.size() > 6) g_feed.erase(g_feed.begin());
}
static void spawnPart(V3 p, V3 v, float life, float s0, float s1, Col c, const Spr& spr, bool add, float grav = 0) {
  if (g_parts.size() > 6000) return;
  g_parts.push_back({p, v, 0, life, s0, s1, grav, c, spr, add});
}
static void burst(V3 p, int n, Col c, float spd, float size, float life) {
  for (int i = 0; i < n; i++) {
    V3 d = norm(v3(frange(-1, 1), frange(-0.4f, 1), frange(-1, 1)));
    spawnPart(p, d * frange(spd * 0.3f, spd), life * frange(0.6f, 1.2f), size, size * 0.2f, c, SPR_FIRE, true, -4);
  }
}

static void respawn(int i) {
  Player& p = P[i];
  V3 b = p.tower;
  for (int tries = 0; tries < 20; tries++) {
    float a = frange(0, 2 * PI);
    p.pos = wrapPos(v3(b.x + sinf(a) * 7, 0, b.z + cosf(a) * 7));
    if (passable(p.pos.x, p.pos.z)) break;
  }
  p.pos.y = floorAt(p.pos.x, p.pos.z) + HOVER;
  p.camY = p.pos.y;
  p.vx = p.vz = p.vy = 0;
  p.hp = p.maxHp; p.mana = p.maxMana; p.land = p.maxLand; p.alive = true;
  V3 away = wdelta(b, p.pos);
  p.yaw = atan2f(away.x, away.z);
  p.pitch = 0;
  for (float& c : p.cd) c = 0;
  p.target = -1;
}

static void damage(int victim, int attacker, float amt, const char* how = 0) {
  Player& v = P[victim];
  if (!v.alive || g_winner >= 0) return;
  v.hp -= amt;
  v.hitFlash = std::min(1.0f, v.hitFlash + amt * 0.1f);
  v.lastHurtBy = attacker; v.hurtT = 3;
  if (victim == 0) g_shake = std::max(g_shake, 0.25f);
  if (attacker == 0 && victim != 0) playSnd(S_HIT, 0.5f, frange(0.9f, 1.1f));
  else if (amt >= 5) playSnd(S_HIT, hearVol(v.pos, 0.35f));
  if (v.hp <= 0) {
    v.hp = 0; v.alive = false; v.respawnT = 3.0f; v.deaths++;
    v.killedBy = attacker;
    burst(chest(v), 40, v.col, 14, 1.4f, 0.9f);
    for (int k = 0; k < 20; k++) spawnPart(chest(v), v3(frange(-3, 3), frange(1, 6), frange(-3, 3)), 1.6f, 1.5f, 3.5f, rgba(0.3f, 0.3f, 0.3f, 0.5f), SPR_SMOKE, false);
    playSnd(S_DIE, hearVol(v.pos, 0.7f));
    std::string s;
    if (attacker >= 0 && attacker != victim) {
      P[attacker].kills++;
      s = std::string(P[attacker].name) + " blasted " + v.name;
      if (P[attacker].kills >= WIN_KILLS && g_state != ST_MENU) { g_winner = attacker; g_winT = 7; }
    } else {
      s = std::string(v.name) + (how ? how : " fell");
    }
    addFeed(s, attacker >= 0 ? P[attacker].col : rgba(1, 1, 1));
  }
}

// ---------- XP ----------
// mana balls stored in your castle; 30 for level 2, then 15 more per level each time (30, 45, 60, ...)
static int xpNeed(int lvl) { return 30 + 15 * (lvl - 1); }
static void addXp(int i, int amt) {
  Player& p = P[i];
  p.xp += amt;
  while (p.xp >= xpNeed(p.level)) {
    p.xp -= xpNeed(p.level);
    p.level++;
    p.maxHp += 8; p.maxMana += 10;
    p.maxLand += 10;
    p.hp = std::min(p.maxHp, p.hp + 8); p.mana = std::min(p.maxMana, p.mana + 10); p.land = std::min(p.maxLand, p.land + 10);
    p.levelFlash = 2.5f;
    if (i == 0) playSnd(S_LEVEL, 0.5f);
    char b[64]; snprintf(b, sizeof b, "%s's castle reached level %d", p.name, p.level);
    addFeed(b, p.col);
    // underground: hollow out the cave above the castle so the new tier and taller obelisk fit
    if (g_cave) {
      float n = (float)(p.level - 1);
      float R = tierHalf(p.level - 2) + 6;
      float roof = castleBase(p) + n * TIER_H + 24 + 4 * n + 3;
      V3 c = p.tower;
      terrainEdit(LC, c.x - R, c.z - R, c.x + R, c.z + R, 2, [&](float x, float z) { return std::max(fabsf(x - c.x), fabsf(z - c.z)) - R; },
                  [&](float x, float z, float h) {
                    float d = std::max(fabsf(x - c.x), fabsf(z - c.z));
                    if (d >= R) return h;
                    return std::max(h, lerpf(roof, h, sstep(R - 6, R, d)));
                  });
    }
  }
}
// the castle catches up with the level: the new tier rises out of the ground over a few seconds
static void growCastles(float dt) {
  for (int i = 0; i < NPLAYERS; i++) {
    Player& p = P[i];
    if (p.castleVis >= p.level) { p.castleVis = (float)p.level; continue; }
    p.castleVis = std::min((float)p.level, p.castleVis + dt * 0.25f);
    float half = castleHalf(p);
    float dEye = wdist(p.tower, g_eye);
    g_shake = std::max(g_shake, clampf(1 - dEye / 80, 0, 1) * 0.2f);
    if (irand(2) == 0) {
      float a = frange(0, 2 * PI);
      V3 at = p.tower + v3(sinf(a) * half * 1.05f, 0, cosf(a) * half * 1.05f);
      at.y = floorAt(at.x, at.z);
      spawnPart(at, v3(frange(-2, 2), frange(2, 6), frange(-2, 2)), frange(1, 2), 2, 5, rgba(0.5f, 0.42f, 0.32f, 0.5f), SPR_SMOKE, false, 0);
    }
    static float rumbleT = 0;
    if (i == 0 && g_time - rumbleT > 1.6f) { rumbleT = g_time; playSnd(S_QUAKE, hearVol(p.tower, 0.5f), 0.8f); }
  }
}

// ---------- sheep and mana balls ----------
struct Sheep {
  V3 pos;
  float vx, vz;
  int flock;
  bool alive;
  uint32_t uid;
  float runT, rdx, rdz, wobT, walk, face, phase;
};
struct Flock { V3 c, goal; float panic, regrow; int maxN, count; };
struct Ball {
  V3 pos;
  int owner;  // -1 = white, unclaimed
  bool alive;
  uint32_t uid;
  float vy, spin, flash;
  float vx, vz, sparkT;  // free rolling while nobody owns it
};
static std::vector<Sheep> g_sheep;
static std::vector<Flock> g_flocks;
static std::vector<Ball> g_balls;
static uint32_t g_uid = 1;
static const float BALL_R = 0.7f, BALL_SPEED = 3.0f;
static const int BALL_XP = 10;

static bool sheepGround(float x, float z) { return passable(x, z) && groundAt(x, z) > g_sea + 0.3f && castleFloor(x, z) < -1e8f; }
static V3 openLandSpot() {
  for (int k = 0; k < 200; k++) {
    V3 q = v3(frange(0, WORLD), 0, frange(0, WORLD));
    if (!sheepGround(q.x, q.z)) continue;
    bool nearTower = false;
    for (int t = 0; t < NPLAYERS; t++) if (wdist(q, P[t].tower) < 30) nearTower = true;
    if (!nearTower) return q;
  }
  return v3(frange(0, WORLD), 0, frange(0, WORLD));
}
static void spawnSheep(int f, V3 around, float spread) {
  Sheep s = {};
  for (int k = 0; k < 20; k++) {
    s.pos = wrapPos(around + v3(frange(-spread, spread), 0, frange(-spread, spread)));
    if (sheepGround(s.pos.x, s.pos.z)) break;
  }
  s.pos.y = groundAt(s.pos.x, s.pos.z);
  s.flock = f; s.alive = true; s.uid = g_uid++;
  s.phase = frange(0, 10); s.face = frand() < 0.5f ? 1.0f : -1.0f;
  for (auto& o : g_sheep) if (!o.alive) { o = s; return; }  // reuse a dead slot
  g_sheep.push_back(s);
}
static void spawnFlocks() {
  g_sheep.clear(); g_balls.clear(); g_flocks.clear();
  int nf = g_cave ? 4 : 5;
  for (int f = 0; f < nf; f++) {
    Flock F = {};
    F.c = openLandSpot(); F.goal = F.c;
    F.maxN = 40 + irand(21);
    g_flocks.push_back(F);
    for (int k = 0; k < F.maxN; k++) spawnSheep(f, F.c, 9);
  }
}
// something shot at the flock: everyone gets jumpy, a few bolt off on their own
static void agitate(int f) {
  if (f < 0 || f >= (int)g_flocks.size()) return;
  bool was = g_flocks[f].panic > 0;
  g_flocks[f].panic = 6;
  for (auto& s : g_sheep) {
    if (!s.alive || s.flock != f) continue;
    if (frand() < (was ? 0.04f : 0.12f)) {
      float a = frange(0, 2 * PI);
      s.runT = frange(2, 4.5f); s.rdx = sinf(a); s.rdz = cosf(a);
    }
  }
  if (!was) playSnd(S_BAA, hearVol(g_flocks[f].c, 0.6f), frange(0.9f, 1.2f));
}
static void dropBall(V3 at) {
  Ball b = {};
  b.pos = at + v3(0, 1.0f, 0); b.owner = -1; b.alive = true; b.uid = g_uid++; b.vy = 4;
  { float a = frange(0, 2 * PI); b.vx = sinf(a) * 2; b.vz = cosf(a) * 2; b.sparkT = frange(0, 1); }
  for (auto& o : g_balls) if (!o.alive) { o = b; return; }
  if (g_balls.size() < 1500) g_balls.push_back(b);
}
static void killSheep(int idx, int killer) {
  Sheep& s = g_sheep[idx];
  if (!s.alive) return;
  s.alive = false;
  V3 c = s.pos + v3(0, 0.7f, 0);
  for (int k = 0; k < 14; k++) spawnPart(c, v3(frange(-4, 4), frange(1, 6), frange(-4, 4)), frange(0.6f, 1.2f), 0.6f, 1.1f, rgba(1, 1, 1, 0.9f), SPR_SMOKE, false, 6);
  burst(c, 6, rgba(1, 0.5f, 0.2f), 5, 0.7f, 0.3f);
  playSnd(S_BAA, hearVol(c, 0.45f), frange(1.2f, 1.5f));
  dropBall(s.pos);
  agitate(s.flock);
  (void)killer;
}

static void updateSheep(float dt) {
  int nf = (int)g_flocks.size();
  std::vector<std::vector<int>> members(nf);
  for (int i = 0; i < (int)g_sheep.size(); i++)
    if (g_sheep[i].alive) members[g_sheep[i].flock].push_back(i);
  for (int f = 0; f < nf; f++) {
    Flock& F = g_flocks[f];
    F.count = (int)members[f].size();
    F.panic = std::max(0.0f, F.panic - dt);
    if (F.count > 0) {
      // centre = average position (measured around the old centre so the wrap doesn't break it)
      V3 acc = v3(0, 0, 0);
      for (int i : members[f]) acc += wdelta(F.c, g_sheep[i].pos);
      F.c = wrapPos(F.c + acc * (1.0f / F.count));
      V3 tg = wdelta(F.c, F.goal);
      if (len2d(tg.x, tg.z) < 6 || frand() < dt * 0.03f) {
        for (int k = 0; k < 10; k++) {
          float a = frange(0, 2 * PI), r = frange(15, 45);
          V3 g = wrapPos(F.c + v3(sinf(a) * r, 0, cosf(a) * r));
          if (sheepGround(g.x, g.z)) { F.goal = g; break; }
        }
      }
    }
    // flocks grow back slowly; an emptied flock comes back somewhere else later
    F.regrow -= dt;
    if (F.regrow <= 0) {
      F.regrow = 2.5f;
      if (F.count == 0) {
        F.regrow = 25;
        F.c = openLandSpot(); F.goal = F.c;
        for (int k = 0; k < F.maxN / 2; k++) spawnSheep(f, F.c, 9);
      } else if (F.count < F.maxN && F.panic <= 0) spawnSheep(f, F.c, 5);
    }
  }
  for (int f = 0; f < nf; f++) {
    Flock& F = g_flocks[f];
    bool panic = F.panic > 0;
    V3 gd = wdelta(F.c, F.goal);
    float gl = len2d(gd.x, gd.z);
    float gx = gl > 0.1f ? gd.x / gl : 0, gz = gl > 0.1f ? gd.z / gl : 0;
    for (int i : members[f]) {
      Sheep& s = g_sheep[i];
      V3 toC = wdelta(s.pos, F.c);
      float spread = panic ? 13.0f : 7.0f;
      float dx = 0, dz = 0, speed;
      // stop-and-go grazing when calm
      bool moving = panic || sinf(g_time * 0.45f + s.phase) > -0.2f;
      if (s.runT > 0) {
        s.runT -= dt;
        dx = s.rdx; dz = s.rdz; speed = 8.5f;
      } else {
        dx = gx * (panic ? 0.3f : 0.7f) + toC.x / spread;
        dz = gz * (panic ? 0.3f : 0.7f) + toC.z / spread;
        if (panic) {
          s.wobT -= dt;
          if (s.wobT <= 0) { s.wobT = frange(0.2f, 0.6f); float a = frange(0, 2 * PI); s.rdx = sinf(a); s.rdz = cosf(a); }
          dx += s.rdx * 0.9f; dz += s.rdz * 0.9f;
        }
        speed = panic ? 6.5f : (moving ? 1.4f : 0.0f);
      }
      // personal space
      for (int j : members[f]) {
        if (j == i) continue;
        V3 o = wdelta(g_sheep[j].pos, s.pos);
        float d2 = o.x * o.x + o.z * o.z;
        if (d2 < 2.6f && d2 > 1e-4f) { float d = sqrtf(d2); dx += o.x / d * (1.6f - d) * 1.5f; dz += o.z / d * (1.6f - d) * 1.5f; }
      }
      float l = len2d(dx, dz);
      if (l > 1) { dx /= l; dz /= l; }
      float k = 1 - expf(-dt * (panic ? 6.0f : 2.5f));
      s.vx += (dx * speed - s.vx) * k; s.vz += (dz * speed - s.vz) * k;
      float nx = s.pos.x + s.vx * dt, nz = s.pos.z + s.vz * dt;
      if (sheepGround(nx, nz)) { s.pos.x = nx; s.pos.z = nz; }
      else { s.vx *= -0.3f; s.vz *= -0.3f; s.runT = 0; }
      s.pos = wrapPos(s.pos);
      s.pos.y = groundAt(s.pos.x, s.pos.z);
      float sp = len2d(s.vx, s.vz);
      s.walk += sp * dt * 1.6f;
      if (sp > 0.3f) s.face = s.vx * g_camR.x + s.vz * g_camR.z >= 0 ? 1.0f : -1.0f;
    }
  }
}

static void updateBalls(float dt) {
  for (auto& b : g_balls) {
    if (!b.alive) continue;
    b.flash = std::max(0.0f, b.flash - dt * 3);
    float fl = floorAt(b.pos.x, b.pos.z) + BALL_R;
    if (b.owner >= 0) {
      Player& o = P[b.owner];
      V3 d = wdelta(b.pos, o.tower);
      float dist = len2d(d.x, d.z);
      float reach = castleHalf(o) + 1.5f;
      if (fabsf(d.x) < reach && fabsf(d.z) < reach) {
        // home: the castle soaks it up and stores it
        b.alive = false;
        o.stored++;
        addXp(b.owner, 1);
        o.mana = std::min(o.maxMana, o.mana + 5);
        o.land = std::min(o.maxLand, o.land + 10);
        burst(b.pos, 16, o.col, 6, 1.0f, 0.6f);
        playSnd(S_CHIME, b.owner == 0 ? 0.35f : hearVol(b.pos, 0.25f), frange(0.95f, 1.1f));
        continue;
      }
      float mx = d.x / dist * BALL_SPEED * dt, mz = d.z / dist * BALL_SPEED * dt;
      auto ok = [&](float x, float z) { return !g_cave || gapAt(x, z) >= BALL_R * 2.2f; };
      if (ok(b.pos.x + mx, b.pos.z + mz)) { b.pos.x += mx; b.pos.z += mz; }
      else if (ok(b.pos.x + mx, b.pos.z)) b.pos.x += mx;
      else if (ok(b.pos.x, b.pos.z + mz)) b.pos.z += mz;
      b.pos = wrapPos(b.pos);
      b.spin += BALL_SPEED * dt / BALL_R;
      b.vx = mx / std::max(dt, 1e-4f); b.vz = mz / std::max(dt, 1e-4f);
      fl = floorAt(b.pos.x, b.pos.z) + BALL_R;
    } else if (b.pos.y <= fl + 0.05f) {
      // unclaimed gold rolls around: downhill under gravity, with a slow wandering push so it never quite settles
      const float e = 0.7f;
      float gx = (floorAt(b.pos.x + e, b.pos.z) - floorAt(b.pos.x - e, b.pos.z)) / (2 * e);
      float gz = (floorAt(b.pos.x, b.pos.z + e) - floorAt(b.pos.x, b.pos.z - e)) / (2 * e);
      float slopeK = 14.0f / (1 + gx * gx + gz * gz);
      float wa = vnoise(g_time * 0.25f, (float)(b.uid % 997) * 3.1f, 55) * 4 * PI;
      b.vx += (-gx * slopeK + sinf(wa) * 0.9f) * dt;
      b.vz += (-gz * slopeK + cosf(wa) * 0.9f) * dt;
      float damp = expf(-dt * 0.9f);
      b.vx *= damp; b.vz *= damp;
      float sp = len2d(b.vx, b.vz);
      if (sp > 9) { b.vx *= 9 / sp; b.vz *= 9 / sp; sp = 9; }
      float nx = b.pos.x + b.vx * dt, nz = b.pos.z + b.vz * dt;
      auto ok = [&](float x, float z) { return !g_cave || gapAt(x, z) >= BALL_R * 2.2f; };
      if (ok(nx, nz)) { b.pos.x = nx; b.pos.z = nz; }
      else if (ok(nx, b.pos.z)) { b.pos.x = nx; b.vz *= -0.5f; }
      else if (ok(b.pos.x, nz)) { b.pos.z = nz; b.vx *= -0.5f; }
      else { b.vx *= -0.5f; b.vz *= -0.5f; }
      b.pos = wrapPos(b.pos);
      b.spin += sp * dt / BALL_R;
      fl = floorAt(b.pos.x, b.pos.z) + BALL_R;
      b.pos.y = std::max(b.pos.y, fl);  // follow the ground down slopes without bouncing
      if (b.pos.y > fl) b.pos.y = std::max(fl, b.pos.y - (b.pos.y - fl) * std::min(1.0f, dt * 12));
    }
    // tiny gold sparkles now and then (only near enough to see)
    b.sparkT -= dt;
    if (b.sparkT <= 0) {
      b.sparkT = frange(0.4f, 1.6f);
      if (wdist(b.pos, g_eye) < 120) {
        V3 o = v3(frange(-1, 1), frange(-0.6f, 1), frange(-1, 1)) * (BALL_R * 1.1f);
        Col sc = b.owner >= 0 ? cmix(P[b.owner].col, rgba(1, 1, 1), 0.5f) : rgba(1, 0.9f, 0.45f);
        spawnPart(b.pos + o, v3(frange(-0.3f, 0.3f), frange(0.4f, 1.2f), frange(-0.3f, 0.3f)), 0.6f, 0.14f, 0.02f, calpha(sc, -1), SPR_STAR, true);
      }
    }
    // drop / settle onto the ground (or float on water and lava)
    if (b.pos.y > fl + 0.01f) { b.vy -= 18 * dt; b.pos.y += b.vy * dt; }
    if (b.pos.y <= fl) { b.pos.y = fl; b.vy = 0; }
    if (g_cave) b.pos.y = std::min(b.pos.y, ceilAt(b.pos.x, b.pos.z) - BALL_R);
  }
}

// ---------- Doom-style aiming ----------
// Only the horizontal angle matters. Fireballs pick enemies and sheep; paint shots pick mana balls you don't own.
enum { T_NONE, T_PLAYER, T_SHEEP, T_BALL };
struct Aim { int kind, idx; };
static bool inCone(V3 from, float yaw, V3 at, float size, float& diff) {
  V3 d3 = wdelta(from, at);
  float d = len2d(d3.x, d3.z);
  if (d > 240 || d < 0.3f) return false;
  diff = fabsf(wrapAng(atan2f(d3.x, d3.z) - yaw));
  return diff < std::max(3.0f * PI / 180, atanf(size / d));
}
static Aim findTarget(int me, float yaw, bool paint = false) {
  Aim best = {T_NONE, -1};
  float bestD = 1e9f, diff;
  const Player& m = P[me];
  if (!paint) {
    for (int i = 0; i < NPLAYERS; i++) {
      if (i == me || !P[i].alive) continue;
      if (inCone(m.pos, yaw, P[i].pos, 2.4f, diff) && diff < bestD) { bestD = diff; best = {T_PLAYER, i}; }
    }
    for (int i = 0; i < (int)g_sheep.size(); i++) {
      if (!g_sheep[i].alive) continue;
      if (inCone(m.pos, yaw, g_sheep[i].pos, 1.0f, diff) && diff < bestD) { bestD = diff; best = {T_SHEEP, i}; }
    }
  } else {
    for (int i = 0; i < (int)g_balls.size(); i++) {
      if (!g_balls[i].alive || g_balls[i].owner == me) continue;
      if (inCone(m.pos, yaw, g_balls[i].pos, 1.0f, diff) && diff < bestD) { bestD = diff; best = {T_BALL, i}; }
    }
  }
  return best;
}
static bool aimAlive(int kind, int idx, uint32_t uid) {
  if (idx < 0) return false;
  if (kind == T_PLAYER) return P[idx].alive;
  if (kind == T_SHEEP) return idx < (int)g_sheep.size() && g_sheep[idx].alive && g_sheep[idx].uid == uid;
  if (kind == T_BALL) return idx < (int)g_balls.size() && g_balls[idx].alive && g_balls[idx].uid == uid;
  return false;
}
static V3 aimPos(int kind, int idx) {
  if (kind == T_PLAYER) return chest(P[idx]);
  if (kind == T_SHEEP) return g_sheep[idx].pos + v3(0, 0.7f, 0);
  return g_balls[idx].pos;
}

// paint = the M2 shot: it colours mana balls instead of hurting anything
static void castFireball(int i, bool paint = false) {
  Player& p = P[i];
  Aim a = findTarget(i, p.yaw, paint);
  V3 f = fwdOf(p.yaw, p.pitch);
  Proj pr = {};
  pr.kind = paint ? 2 : 0; pr.owner = i; pr.target = a.idx; pr.tkind = a.kind;
  if (a.kind == T_SHEEP) { pr.tuid = g_sheep[a.idx].uid; agitate(g_sheep[a.idx].flock); }
  if (a.kind == T_BALL) pr.tuid = g_balls[a.idx].uid;
  pr.pos = handPos(i);
  p.handT = 0.18f;
  if (a.idx >= 0) {
    V3 to = norm(wdelta(pr.pos, aimPos(a.kind, a.idx)));
    pr.vel = norm(f * 0.5f + to * 0.5f) * 90.0f;
  } else { pr.vel = f * 110.0f; pr.target = -1; }
  pr.life = a.idx >= 0 ? 30.0f : 2.5f;
  g_proj.push_back(pr);
  p.cd[SP_FIRE] = i == 0 ? FIRE_CD : FIRE_CD * 1.9f;
  playSnd(S_FIRE, hearVol(p.pos, i == 0 ? 0.35f : 0.4f), paint ? frange(1.4f, 1.6f) : frange(0.9f, 1.15f));
}

static void castMeteor(int i, V3 goal) {
  Player& p = P[i];
  if (p.land < SPELL_MANA[SP_METEOR] || p.cd[SP_METEOR] > 0) return;
  p.land -= SPELL_MANA[SP_METEOR]; p.cd[SP_METEOR] = SPELL_CD[SP_METEOR];
  Proj pr = {};
  pr.kind = 1; pr.owner = i; pr.target = -1;
  pr.pos = handPos(i);
  p.handT = 0.35f;
  V3 to = wdelta(pr.pos, goal);
  float d = len(to);
  if (g_cave) {
    // no room to lob underground: it flies straight
    float T = std::max(0.15f, d / 80.0f);
    pr.vel = to * (1 / T); pr.life = T;
  } else {
    float T = clampf(d / 55.0f, 0.7f, 2.2f);
    V3 g = v3(0, -30, 0);
    pr.vel = to * (1 / T) - g * (0.5f * T);
    pr.life = T;
  }
  g_proj.push_back(pr);
  playSnd(S_WHOOSH, hearVol(p.pos, 0.5f));
}

// ---- terrain effect shapes ----
static const float CR_R = 13, CR_BOWL = 8.5f, CR_D = 7, CR_RIM = 2.6f;
static float craterShape(float r) {
  float bowl = r < CR_BOWL ? -CR_D * (1 - (r / CR_BOWL) * (r / CR_BOWL)) : 0;
  float rim = CR_RIM * expf(-((r - CR_BOWL) / 2.4f) * ((r - CR_BOWL) / 2.4f)) * (1 - sstep(CR_R * 0.72f, CR_R, r));
  return bowl + rim;
}
static const float QK_R = 4.5f, QK_SPEED = 110, QK_LEN = 95;

static void scorchQuake(const TEff& e);
static void castQuake(int i) {
  Player& p = P[i];
  if (p.land < SPELL_MANA[SP_QUAKE] || p.cd[SP_QUAKE] > 0) return;
  p.land -= SPELL_MANA[SP_QUAKE]; p.cd[SP_QUAKE] = SPELL_CD[SP_QUAKE];
  p.handT = 0.35f;
  {
    V3 h = handPos(i), g = p.pos + v3(sinf(p.yaw), 0, cosf(p.yaw)) * 3.0f;
    g.y = g_cave ? p.pos.y + 0.6f : groundAt(g.x, g.z);
    for (int k = 0; k < 12; k++) spawnPart(lerpv(h, g, k / 11.0f), v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)), 0.5f, 0.7f, 0.5f, LAND_COL, SPR_GLOW, true);
  }
  TEff e = {};
  e.kind = 1; e.owner = i;
  e.dir = v3(sinf(p.yaw), 0, cosf(p.yaw));
  e.a = p.pos + e.dir * 3.0f;
  e.len = QK_LEN; e.dur = e.len / QK_SPEED + 0.4f;
  // overground the tube's axis lies on the ground (a half circle is cut); underground it runs at carpet height
  e.y0 = g_cave ? p.pos.y + 0.6f : groundAt(p.pos.x, p.pos.z);
  e.a.y = e.y0;
  g_teff.push_back(e);
  scorchQuake(e);
  playSnd(S_QUAKE, hearVol(p.pos, 0.9f));
  playSnd(S_CAST, hearVol(p.pos, 0.4f), 0.7f);
}

// tube radius at a point along the line at time t (grows behind the moving front, rounded at both ends)
static float tubeRadius(const TEff& e, float s, float t) {
  if (s < -QK_R || s > e.len + QK_R) return 0;
  float endF = sstep(-QK_R, 2, s) * (1 - sstep(e.len - 4, e.len + QK_R, s));
  float prog = smooth01((t * QK_SPEED - s) / 10.0f);
  return QK_R * sqrtf(endF) * prog;
}
static void quakeLocal(const TEff& e, float x, float z, float& s, float& d) {
  float rx = x - e.a.x, rz = z - e.a.z;
  s = rx * e.dir.x + rz * e.dir.z;
  d = fabsf(rx * e.dir.z - rz * e.dir.x);
}
static float effDist(const TEff& e, float x, float z) {
  if (e.kind == 0) return len2d(x - e.a.x, z - e.a.z) - CR_R;
  float rx = x - e.a.x, rz = z - e.a.z;
  float s = clampf(rx * e.dir.x + rz * e.dir.z, -QK_R, e.len + QK_R);
  return len2d(x - (e.a.x + e.dir.x * s), z - (e.a.z + e.dir.z * s)) - (QK_R + 0.6f);
}
static void effBounds(const TEff& e, float& x0, float& z0, float& x1, float& z1) {
  if (e.kind == 0) { x0 = e.a.x - CR_R; x1 = e.a.x + CR_R; z0 = e.a.z - CR_R; z1 = e.a.z + CR_R; return; }
  V3 b = e.a + e.dir * e.len;
  x0 = std::min(e.a.x, b.x) - 8; x1 = std::max(e.a.x, b.x) + 8;
  z0 = std::min(e.a.z, b.z) - 8; z1 = std::max(e.a.z, b.z) + 8;
}
static void addEmber(float x, float z, int layer);
// the whole line a quake tears open is left burnt, with embers glowing along it
static void scorchQuake(const TEff& e) {
  V3 b = e.a + e.dir * e.len;
  float x0 = std::min(e.a.x, b.x) - QK_R - 3, x1 = std::max(e.a.x, b.x) + QK_R + 3;
  float z0 = std::min(e.a.z, b.z) - QK_R - 3, z1 = std::max(e.a.z, b.z) + QK_R + 3;
  auto w = [&](float x, float z) {
    float s, d; quakeLocal(e, x, z, s, d);
    if (s < -QK_R || s > e.len + QK_R) return 0.0f;
    float ragged = 0.8f + 0.4f * vnoise(x * 0.4f, z * 0.4f, 93);
    return 1 - sstep(QK_R * 0.6f, QK_R + 2.5f, d / ragged);
  };
  scorchPaint(0, x0, z0, x1, z1, w);
  if (g_cave) scorchPaint(1, x0, z0, x1, z1, w);
  for (int k = 0; k < 60; k++) {
    float s = frange(0, e.len), off = frange(-QK_R, QK_R) * 0.8f;
    addEmber(e.a.x + e.dir.x * s + e.dir.z * off, e.a.z + e.dir.z * s - e.dir.x * off, g_cave && (k & 1) ? 1 : 0);
  }
}

// ---- embers: glowing bits left in scorched ground, fading over a minute ----
struct Ember { float x, z; int layer; float t, life, size, ph; };
static std::vector<Ember> g_embers;
static void addEmber(float x, float z, int layer) {
  if (g_embers.size() >= 900) g_embers.erase(g_embers.begin());
  Ember e = {wrapf(x), wrapf(z), layer, 0, frange(25, 60), frange(0.25f, 0.6f), frange(0, 10)};
  g_embers.push_back(e);
}
static V3 emberPos(const Ember& e) {
  float y = e.layer ? ceilAt(e.x, e.z) - 0.08f : groundAt(e.x, e.z) + 0.08f;
  return v3(e.x, y, e.z);
}
static void updateEmbers(float dt) {
  for (size_t k = 0; k < g_embers.size();) {
    Ember& e = g_embers[k];
    e.t += dt;
    bool drowned = !e.layer && groundAt(e.x, e.z) < g_sea;
    if (e.t >= e.life || drowned) { g_embers[k] = g_embers.back(); g_embers.pop_back(); continue; }
    // the odd spark drifting up (or falling, from a ceiling)
    if (frand() < dt * 0.25f * (1 - e.t / e.life)) {
      V3 p = emberPos(e);
      spawnPart(p, v3(frange(-0.5f, 0.5f), e.layer ? -frange(1, 3) : frange(1.5f, 4), frange(-0.5f, 0.5f)), 1.2f, 0.18f, 0.04f,
                rgba(1, 0.5f, 0.1f, -1), SPR_GLOW, true);
    }
    k++;
  }
}
static void scorchCrater(V3 at, int layer, float strength) {
  if (strength < 0.05f) return;
  float R = CR_R * 0.95f;
  scorchPaint(layer, at.x - R, at.z - R, at.x + R, at.z + R, [&](float x, float z) {
    float r = len2d(x - at.x, z - at.z);
    float ragged = 0.8f + 0.4f * vnoise(x * 0.35f, z * 0.35f, 91);
    return strength * (1 - sstep(CR_R * 0.4f, R, r / ragged));
  });
  int n = (int)(40 * strength);
  for (int k = 0; k < n; k++) {
    float a = frange(0, 2 * PI), r = CR_R * 0.7f * sqrtf(frand());
    addEmber(at.x + sinf(a) * r, at.z + cosf(a) * r, layer);
  }
}

static const float BLAST_R = 6.5f;  // the sphere a meteor blows out of the rock around where it hits
static void meteorImpact(const Proj& pr) {
  V3 at = pr.pos;
  TEff e = {};
  e.kind = 0; e.owner = pr.owner; e.a = v3(at.x, 0, at.z); e.dur = 0.45f;
  e.y0 = at.y;
  e.layer = 0;
  e.wF = 1; e.wC = 0;
  if (g_cave) {
    // both floor and ceiling take the blast: the closer surface gets the full crater, the far one less,
    // and a ball of rock around the impact is blown out of both, so meteors into a wall bore tunnels
    float fl = groundAt(at.x, at.z), ce = ceilAt(at.x, at.z);
    e.layer = fabsf(at.y - ce) < fabsf(at.y - fl) ? 1 : 0;
    e.wF = 1 - sstep(3, 14, std::max(0.0f, at.y - fl));
    e.wC = 1 - sstep(3, 14, std::max(0.0f, ce - at.y));
    if (ce - fl < 1.0f) e.wF = e.wC = 1;  // hit inside a wall
  }
  scorchCrater(at, 0, std::max(e.wF, g_cave ? 0.0f : 1.0f));
  if (g_cave) scorchCrater(at, 1, e.wC);
  g_teff.push_back(e);
  playSnd(S_BOOM, hearVol(at, 1.0f));
  float dEye = wdist(at, g_eye);
  g_shake = std::max(g_shake, clampf(1 - dEye / 120, 0, 1) * 0.9f);
  burst(at, 70, rgba(1, 0.6f, 0.2f), 28, 3.0f, 1.0f);
  for (int k = 0; k < 30; k++)
    spawnPart(at + v3(frange(-4, 4), 0, frange(-4, 4)), v3(frange(-6, 6), frange(4, 14) * (e.layer ? -1.0f : 1.0f), frange(-6, 6)), frange(1.5f, 3), 3, 7,
              rgba(0.35f, 0.3f, 0.27f, 0.6f), SPR_SMOKE, false, 2);
  for (int k = 0; k < 24; k++)
    spawnPart(at, v3(frange(-15, 15), frange(10, 25) * (e.layer ? -0.3f : 1.0f), frange(-15, 15)), frange(1, 2), 0.7f, 0.5f, rgba(1, 1, 1, 1), SPR_ROCK, false, 25);
  for (int i = 0; i < NPLAYERS; i++) {
    if (!P[i].alive) continue;
    float d = wdist(P[i].pos, at);
    if (d < 11) damage(i, pr.owner, 15 + 25 * (1 - d / 11));
  }
  for (int i = 0; i < (int)g_sheep.size(); i++)
    if (g_sheep[i].alive && wdist(g_sheep[i].pos, at) < 9) killSheep(i, pr.owner);
  for (int f = 0; f < (int)g_flocks.size(); f++)
    if (g_flocks[f].count > 0 && wdist(g_flocks[f].c, at) < 40) agitate(f);
}

static void updateEffects(float dt) {
  for (size_t k = 0; k < g_teff.size();) {
    TEff& e = g_teff[k];
    float t0 = e.t, t1 = std::min(e.dur, e.t + dt);
    float x0, z0, x1, z1;
    effBounds(e, x0, z0, x1, z1);
    auto dist = [&](float x, float z) { return effDist(e, x, z); };
    if (e.kind == 0) {
      float dk = smooth01(t1 / e.dur) - smooth01(t0 / e.dur);
      float br = BLAST_R * smooth01(t1 / e.dur);
      // floor: bowl down
      if (e.wF > 0.01f || g_cave)
        terrainEdit(LF, x0, z0, x1, z1, 4, dist, [&](float x, float z, float h) {
          float r = len2d(x - e.a.x, z - e.a.z);
          h += craterShape(r) * dk * e.wF;
          if (g_cave && r < br) h = std::min(h, e.y0 - sqrtf(br * br - r * r));
          return h;
        });
      // ceiling: bowl up (rock removed overhead)
      if (g_cave)
        terrainEdit(LC, x0, z0, x1, z1, 4, dist, [&](float x, float z, float h) {
          float r = len2d(x - e.a.x, z - e.a.z);
          h -= craterShape(r) * dk * e.wC;
          if (r < br) h = std::max(h, e.y0 + sqrtf(br * br - r * r));
          return h;
        });
    } else {
      // tube: floor = lower half of the circle; underground the ceiling gets the upper half
      terrainEdit(LF, x0, z0, x1, z1, 8, dist, [&](float x, float z, float h) {
        float s, d; quakeLocal(e, x, z, s, d);
        float r = tubeRadius(e, s, t1);
        if (d >= r) return h;
        return std::min(h, e.y0 - sqrtf(r * r - d * d));
      });
      if (g_cave)
        terrainEdit(LC, x0, z0, x1, z1, 8, dist, [&](float x, float z, float h) {
          float s, d; quakeLocal(e, x, z, s, d);
          float r = tubeRadius(e, s, t1);
          if (d >= r) return h;
          return std::max(h, e.y0 + sqrtf(r * r - d * d));
        });
      float front = t1 * QK_SPEED;
      if (front < e.len) {
        V3 fp = e.a + e.dir * front;
        fp.y = g_cave ? e.y0 : groundAt(fp.x, fp.z);
        for (int q = 0; q < 3; q++)
          spawnPart(fp + v3(frange(-2, 2), 0.5f, frange(-2, 2)), v3(frange(-3, 3), frange(2, 8), frange(-3, 3)), frange(1, 2), 2, 5,
                    rgba(0.45f, 0.38f, 0.3f, 0.55f), SPR_SMOKE, false, g_cave ? 0 : 3);
        if (irand(2) == 0) spawnPart(fp, v3(frange(-6, 6), frange(4, 14), frange(-6, 6)), 1.4f, 0.5f, 0.4f, rgba(1, 1, 1, 1), SPR_ROCK, false, 25);
        g_shake = std::max(g_shake, clampf(1 - wdist(fp, g_eye) / 90, 0, 1) * 0.5f);
      }
      for (int i = 0; i < NPLAYERS; i++) {
        if (e.hit[i] || !P[i].alive || i == e.owner) continue;
        V3 rel = wdelta(e.a, P[i].pos);
        float s = rel.x * e.dir.x + rel.z * e.dir.z, d = fabsf(rel.x * e.dir.z - rel.z * e.dir.x);
        if (s > -2 && s < std::min(front, e.len + 2) && d < QK_R + 3) { e.hit[i] = true; damage(i, e.owner, 25); }
      }
      for (int i = 0; i < (int)g_sheep.size(); i++) {
        if (!g_sheep[i].alive) continue;
        V3 rel = wdelta(e.a, g_sheep[i].pos);
        float s = rel.x * e.dir.x + rel.z * e.dir.z, d = fabsf(rel.x * e.dir.z - rel.z * e.dir.x);
        if (s > -2 && s < std::min(front, e.len + 2) && d < QK_R + 1) killSheep(i, e.owner);
      }
    }
    e.t = t1 + 1e-6f;
    if (t1 >= e.dur) { g_teff[k] = g_teff.back(); g_teff.pop_back(); }
    else k++;
  }
}

// continuous raise / lower at a point. layer 1 = the ceiling: "raise" adds rock, so the ceiling comes down.
static void landBrush(int i, V3 at, float dir, int layer, float dt) {
  Player& p = P[i];
  float cost = SPELL_MANA[SP_RAISE] * dt;
  if (p.land < cost) return;
  p.land -= cost;
  p.handT = std::max(p.handT, 0.1f);
  if (irand(3) == 0) {
    // a purple stream from the right hand to the spot being shaped
    V3 h = handPos(i), to = h + wdelta(h, at);
    float t = frand();
    spawnPart(lerpv(h, to, t), v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)), 0.35f, 0.6f, 0.3f, LAND_COL, SPR_GLOW, true);
  }
  float R = i == 0 ? g_brush : 7.0f;
  int need = R < 5 ? 8 : R < 9 ? 4 : 2;
  float rate = 10.0f * dir * dt * (layer ? -1.0f : 1.0f);
  // raising while aimed at water / lava: an island pops up at once, just above the surface
  bool island = dir > 0 && layer == 0 && groundAt(at.x, at.z) < g_sea + 0.05f;
  terrainEdit(layer ? LC : LF, at.x - R, at.z - R, at.x + R, at.z + R, need, [&](float x, float z) { return len2d(x - at.x, z - at.z) - R; },
              [&](float x, float z, float h) {
                float r = len2d(x - at.x, z - at.z);
                if (r >= R) return h;
                float w = 1 - sstep(R * 0.45f, R, r);  // mesa: flat top, steep sides
                if (island) h = std::max(h, g_sea - 1.0f + 1.6f * w);
                return h + rate * w;
              });
  if (island && i == 0) playSnd(S_BOOM, 0.25f, 1.6f);
  if (g_time - g_grindT > 0.18f && i == 0) { g_grindT = g_time; playSnd(S_RAISE, 0.4f, dir > 0 ? 1.0f : 0.8f); }
  if (irand(3) == 0)
    spawnPart(v3(at.x + frange(-R, R) * 0.7f, at.y, at.z + frange(-R, R) * 0.7f), v3(0, frange(2, 5) * (layer ? -1.0f : 1.0f), 0), 1.2f, 1.5f, 3.5f,
              rgba(0.5f, 0.42f, 0.32f, 0.45f), SPR_SMOKE, false, 0);
}

// ---------- movement ----------
// returns true if a wall stopped the move
static bool movePlayer(int i, float fwdIn, float rightIn, bool jump, float dt) {
  Player& p = P[i];
  float sy = sinf(p.yaw), cy = cosf(p.yaw);
  // forward = (sin, cos); screen-right = (-cos, sin)
  float wx = sy * fwdIn - cy * rightIn, wz = cy * fwdIn + sy * rightIn;
  float wl = len2d(wx, wz);
  if (wl > 1) { wx /= wl; wz /= wl; }
  wx *= SPEED; wz *= SPEED;
  float dx = wx - p.vx, dz = wz - p.vz, dl = len2d(dx, dz), mx = MOVE_ACCEL * dt;
  if (dl > mx) { dx *= mx / dl; dz *= mx / dl; }
  p.vx += dx; p.vz += dz;
  bool blocked = false;
  float nx = p.pos.x + p.vx * dt, nz = p.pos.z + p.vz * dt;
  // cave walls: slide along them
  if (passable(nx, nz)) { p.pos.x = nx; p.pos.z = nz; }
  else if (passable(nx, p.pos.z)) { p.pos.x = nx; p.vz = 0; blocked = true; }
  else if (passable(p.pos.x, nz)) { p.pos.z = nz; p.vx = 0; blocked = true; }
  else { p.vx = p.vz = 0; blocked = true; }
  p.pos = wrapPos(p.pos);
  // towers are solid
  for (int t = 0; t < NPLAYERS; t++) {
    float half = CS * 0.5f + 0.9f;
    float ox = wd(p.pos.x - P[t].tower.x), oz = wd(p.pos.z - P[t].tower.z);
    if (fabsf(ox) < half && fabsf(oz) < half && p.pos.y < towerTop(P[t])) {
      if (half - fabsf(ox) < half - fabsf(oz)) ox = ox < 0 ? -half : half; else oz = oz < 0 ? -half : half;
      p.pos = wrapPos(v3(P[t].tower.x + ox, p.pos.y, P[t].tower.z + oz));
    }
  }
  // vertical: touching the ground = you ride it (and never keep upward speed from a slope);
  // off the ground = drift down slowly
  float fl = std::max(floorAt(p.pos.x, p.pos.z), castleFloor(p.pos.x, p.pos.z)) + HOVER;
  float ce = ceilAt(p.pos.x, p.pos.z) - HEAD;
  if (jump && p.grounded && ce > fl + 1) { p.vy = JUMPV; p.grounded = false; if (i == 0) playSnd(S_JUMP, 0.35f); }
  if (p.grounded) {
    // ground drops away faster than a gentle slope: let go and float down on low gravity
    if (p.pos.y > fl + 9.0f * dt + 0.02f) { p.grounded = false; p.vy = 0; }
    else { p.pos.y = fl; p.vy = 0; }
  }
  if (!p.grounded) {
    p.vy -= GRAV * dt;
    p.vy = std::max(p.vy, -12.0f);
    p.pos.y += p.vy * dt;
    if (p.pos.y <= fl) { p.pos.y = fl; p.vy = 0; p.grounded = true; }
  }
  if (p.pos.y > ce) { p.pos.y = std::max(ce, fl); if (p.vy > 0) p.vy = 0; }
  // rock closing in from above and below crushes you
  if (g_cave && gapAt(p.pos.x, p.pos.z) < CLEAR - 1.0f) damage(i, -1, 60 * dt, " was crushed");
  // camera follows smoothly (fast going up, so you never see through a rising hill)
  float k = 1 - expf(-dt * (p.pos.y > p.camY ? 22.0f : 14.0f));
  p.camY += (p.pos.y - p.camY) * k;
  if (p.camY < p.pos.y - 3) p.camY = p.pos.y - 3;
  // carpet banks into turns / strafes
  float side = (-cy * p.vx + sy * p.vz) / SPEED;
  p.bank += (side * 0.35f - p.bank) * (1 - expf(-dt * 6));
  return blocked;
}

static V3 randomOpenSpot() {
  for (int k = 0; k < 40; k++) {
    V3 q = v3(frange(0, WORLD), 0, frange(0, WORLD));
    if (passable(q.x, q.z)) return q;
  }
  return v3(frange(0, WORLD), 0, frange(0, WORLD));
}

static void updateBot(int i, float dt) {
  Player& p = P[i];
  p.think -= dt;
  p.roam -= dt;
  if (p.think <= 0) {
    p.think = frange(0.25f, 0.6f);
    int best = -1; float bd = 1e9f;
    for (int j = 0; j < NPLAYERS; j++) {
      if (j == i || !P[j].alive) continue;
      float d = wdist(P[j].pos, p.pos);
      if (j == p.lastHurtBy && p.hurtT > 0) d *= 0.4f;
      if (d < bd) { bd = d; best = j; }
    }
    p.target = (bd < 170 && p.roam <= 0) ? best : -1;
    p.aimErr = frange(-0.09f, 0.09f);
    if (irand(5) == 0) p.strafe = -p.strafe;
    V3 toW = wdelta(p.pos, p.wander);
    if (p.target < 0 && (irand(6) == 0 || len2d(toW.x, toW.z) < 15)) p.wander = randomOpenSpot();
    p.los = 0;
    if (p.target >= 0) {
      V3 e = chest(p), d = wdelta(e, chest(P[p.target])), hit;
      float L = len(d);
      p.los = (!terrainRay(e, d * (1 / L), L - 1, hit)) ? 1.0f : 0.0f;
    }
  }
  p.hurtT -= dt;
  float fwdIn = 0, rightIn = 0;
  bool retreat = p.hp < 30;
  bool chasing = p.target >= 0 && P[p.target].alive;
  V3 goal = retreat ? p.tower : p.wander;
  if (chasing) {
    Player& t = P[p.target];
    V3 dd = wdelta(p.pos, t.pos);
    float d = len2d(dd.x, dd.z);
    float want = atan2f(dd.x, dd.z) + p.aimErr * std::min(1.0f, 30 / std::max(d, 1.0f));
    float diff = wrapAng(want - p.yaw);
    p.yaw += clampf(diff, -3.2f * dt, 3.2f * dt);
    p.pitch = atan2f(dd.y, d);
    if (!retreat) {
      fwdIn = d > 50 ? 1 : d < 22 ? -0.7f : 0.15f;
      rightIn = p.strafe * 0.8f;
    }
    if (BOTS_ATTACK) {
      if (p.los > 0 && p.cd[SP_FIRE] <= 0 && findTarget(i, p.yaw).kind == T_PLAYER) castFireball(i);
      if (p.los > 0 && d > 25 && d < 120 && frand() < dt * 0.22f) {
        float T = clampf(d / 55.0f, 0.7f, 2.2f) * 0.6f;
        V3 g = p.pos + dd + v3(t.vx * T, 0, t.vz * T);
        g.y = floorAt(g.x, g.z);
        castMeteor(i, g);
      }
      if (d < 75 && fabsf(diff) < 0.1f && frand() < dt * 0.12f) castQuake(i);
    }
  }
  if (!chasing || retreat) {
    V3 dd = wdelta(p.pos, goal);
    float gy = atan2f(dd.x, dd.z);
    if (!chasing) {
      p.yaw += clampf(wrapAng(gy - p.yaw), -2.5f * dt, 2.5f * dt);
      p.pitch = 0;
      fwdIn = 1;
    } else {
      // keep facing the enemy while backing to the tower
      float rel = wrapAng(gy - p.yaw);
      fwdIn = cosf(rel); rightIn = -sinf(rel);
    }
    // a bot with spare mana at home builds a little hill next to its tower
    if (!g_cave && len2d(dd.x, dd.z) < 12 && p.land > 90 && frand() < dt * 0.05f) {
      V3 at = p.tower + v3(frange(-14, 14), 0, frange(-14, 14));
      at.y = groundAt(at.x, at.z);
      for (int k = 0; k < 20; k++) landBrush(i, at, 1, 0, 0.05f);
    }
  }
  bool jump = p.grounded && frand() < dt * 0.4f;
  bool blocked = movePlayer(i, fwdIn, rightIn, jump, dt);
  // stuck against a wall: give up on this goal for a bit and roam somewhere open
  p.stuck = blocked ? p.stuck + dt : std::max(0.0f, p.stuck - dt);
  if (p.stuck > 0.6f) {
    p.stuck = 0; p.roam = 3; p.target = -1;
    p.wander = randomOpenSpot();
    p.yaw += frange(-2, 2);
  }
}

static void resetMatch(bool cave) {
  g_seed = g_seed * 1664525u + 1013904223u;
  std::vector<V3> towers;
  float ofs = frange(0, WORLD);
  for (int i = 0; i < NPLAYERS; i++) {
    float a = i * 2 * PI / NPLAYERS + 0.4f;
    float x = wrapf(ofs + WORLD * 0.5f + sinf(a) * 125), z = wrapf(ofs * 0.7f + WORLD * 0.5f + cosf(a) * 125);
    int cx = std::min((int)(x / CS), TN - 1), cz = std::min((int)(z / CS), TN - 1);
    towers.push_back(v3((cx + 0.5f) * CS, 0, (cz + 0.5f) * CS));
  }
  terrainGenerate(g_seed, cave, towers);
  g_proj.clear(); g_parts.clear(); g_teff.clear(); g_feed.clear();
  for (int i = 0; i < NPLAYERS; i++) {
    Player& p = P[i];
    p.bot = i != 0;
    p.name = BOT_NAMES[i];
    p.col = COLORS[i];
    p.kills = p.deaths = 0;
    p.level = 1; p.xp = 0; p.maxHp = MAXHP; p.maxMana = MAXMANA; p.levelFlash = 0;
    p.stored = 0; p.castleVis = 1; p.maxLand = MAXMANA;
    p.tower = towers[i];
    float h = std::max(groundAt(p.tower.x, p.tower.z), g_sea + 3.0f);
    flattenPad(p.tower.x, p.tower.z, 6, h);
  }
  for (int i = 0; i < NPLAYERS; i++) { respawn(i); P[i].wander = randomOpenSpot(); }
  spawnFlocks();
  g_embers.clear();
  g_winner = -1;
  g_helpT = 14;
}

static void gameInit() {
  g_seed = GetTickCount() | 1;
  resetMatch(false);
  P[0].alive = false; P[0].respawnT = 1e9f;  // menu backdrop: you're not in it
}

// ---------- menus ----------
struct Btn { float x, y, w, h; const char* label; int id; };
enum { B_OVER, B_UNDER, B_QUIT, B_RESUME, B_MENU };
static std::vector<Btn> menuButtons() {
  std::vector<Btn> b;
  float s = std::max(0.75f, g_H / 900.0f);
  float w = 360 * s, h = 58 * s, x = g_W / 2 - w / 2, y = g_H * 0.45f, gap = 16 * s;
  if (g_state == ST_MENU) {
    b.push_back({x, y, w, h, "Overground", B_OVER});
    b.push_back({x, y + (h + gap), w, h, "Underground", B_UNDER});
    b.push_back({x, y + 2 * (h + gap), w, h, "Quit", B_QUIT});
  } else if (g_state == ST_PAUSE) {
    b.push_back({x, y, w, h, "Resume", B_RESUME});
    b.push_back({x, y + (h + gap), w, h, "Main menu", B_MENU});
    b.push_back({x, y + 2 * (h + gap), w, h, "Quit", B_QUIT});
  }
  return b;
}
static void startGame(bool cave) {
  resetMatch(cave);
  g_state = ST_PLAY;
  playSnd(S_CAST, 0.4f);
}
static void menuInput(Input& in) {
  if (g_state == ST_PAUSE && in.pressed[VK_ESCAPE]) { g_state = ST_PLAY; return; }
  if (!in.lmbPressed) return;
  for (auto& b : menuButtons()) {
    if (in.mx < b.x || in.my < b.y || in.mx > b.x + b.w || in.my > b.y + b.h) continue;
    playSnd(S_CAST, 0.3f, 1.3f);
    switch (b.id) {
      case B_OVER: startGame(false); break;
      case B_UNDER: startGame(true); break;
      case B_QUIT: g_quit = true; break;
      case B_RESUME: g_state = ST_PLAY; break;
      case B_MENU:
        g_state = ST_MENU;
        resetMatch(g_cave);
        P[0].alive = false; P[0].respawnT = 1e9f;
        break;
    }
    in.lmbPressed = false;
    in.lmb = false;
    return;
  }
}

// ---------- update ----------
static V3 g_aimHit;
static int g_aimLayer = 0;
static bool g_aimOk = false;

static void gameUpdate(Input& in, float dt) {
  g_mx = in.mx; g_my = in.my;
  if (g_state != ST_PLAY) {
    menuInput(in);
    if (g_state == ST_PAUSE) return;  // the world stands still while paused
  } else if (in.pressed[VK_ESCAPE]) {
    g_state = ST_PAUSE;
    return;
  }
  bool playing = g_state == ST_PLAY;
  g_time += dt;
  g_menuT += dt;
  if (playing) g_helpT -= dt;
  g_shake = std::max(0.0f, g_shake - dt * 1.5f);
  if (g_winner >= 0) {
    g_winT -= dt;
    if (g_winT <= 0) resetMatch(g_cave);
  }
  Player& me = P[0];
  if (playing) {
    if (in.pressed['V']) g_thirdPerson = !g_thirdPerson;
    g_showScores = in.key[VK_TAB];
    for (int k = 0; k < SP_COUNT; k++)
      if (in.pressed['1' + k]) { me.spell = k; playSnd(S_CAST, 0.15f, 1.5f); }
    if (in.wheel) {
      if (me.spell == SP_RAISE || me.spell == SP_LOWER) g_brush = clampf(g_brush + in.wheel, 3, 14);
      else me.spell = (me.spell - in.wheel + SP_COUNT * 10) % SP_COUNT;
    }
  }

  // players
  for (int i = 0; i < NPLAYERS; i++) {
    Player& p = P[i];
    if (i == 0 && !playing) continue;
    for (float& c : p.cd) c = std::max(0.0f, c - dt);
    p.hitFlash = std::max(0.0f, p.hitFlash - dt * 4);
    if (!p.alive) {
      p.respawnT -= dt;
      if (p.respawnT <= 0) respawn(i);
      continue;
    }
    // regen, faster at your own tower
    V3 tb = wdelta(p.pos, p.tower);
    bool home = len2d(tb.x, tb.z) < 22;
    p.mana = std::min(p.maxMana, p.mana + dt * (home ? 40.0f : 13.0f) * (1 + 0.05f * (p.level - 1)));
    if (home) p.hp = std::min(p.maxHp, p.hp + dt * 12);
    p.land = std::min(p.maxLand, p.land + dt * (home ? 40.0f : 13.0f) * (1 + 0.05f * (p.level - 1)));
    p.levelFlash = std::max(0.0f, p.levelFlash - dt);
    p.handT = std::max(0.0f, p.handT - dt);
    if (p.bot) { updateBot(i, dt); continue; }
    // human
    p.yaw -= in.mdx * 0.0022f;
    p.pitch = clampf(p.pitch - in.mdy * 0.0022f, -1.35f, 1.35f);
    p.yaw = wrapAng(p.yaw);
    float f = (in.key['W'] || in.key[VK_UP] ? 1.0f : 0.0f) - (in.key['S'] || in.key[VK_DOWN] ? 1.0f : 0.0f);
    float r = (in.key['D'] || in.key[VK_RIGHT] ? 1.0f : 0.0f) - (in.key['A'] || in.key[VK_LEFT] ? 1.0f : 0.0f);
    movePlayer(i, f, r, in.key[VK_SPACE], dt);
  }

  // aim point on the ground / ceiling (for land spells), from the eye along the view
  if (playing) {
    V3 eye = v3(me.pos.x, std::min(me.camY + EYE, ceilAt(me.pos.x, me.pos.z) - 0.4f), me.pos.z);
    g_aimOk = me.alive && terrainRay(eye, fwdOf(me.yaw, me.pitch), 260, g_aimHit, &g_aimLayer);
    if (me.alive && g_winner < 0) {
      if (in.rmb && me.cd[SP_FIRE] <= 0) castFireball(0, true);  // M2: paint shot
      if (in.lmb) {
        switch (me.spell) {
          case SP_FIRE: if (me.cd[SP_FIRE] <= 0) castFireball(0); break;
          case SP_RAISE: if (g_aimOk) landBrush(0, g_aimHit, 1, g_aimLayer, dt); break;
          case SP_LOWER: if (g_aimOk) landBrush(0, g_aimHit, -1, g_aimLayer, dt); break;
          case SP_METEOR: if (g_aimOk && in.lmbPressed) castMeteor(0, g_aimHit); break;
          case SP_QUAKE: if (in.lmbPressed) castQuake(0); break;
        }
      }
    }
  }

  // projectiles
  for (size_t k = 0; k < g_proj.size();) {
    Proj& pr = g_proj[k];
    pr.age += dt;
    if (pr.kind == 0 || pr.kind == 2) {
      bool paint = pr.kind == 2;
      Col pc = paint ? P[pr.owner].col : rgba(1, 0.45f, 0.1f);
      if (pr.target >= 0) {
        if (!aimAlive(pr.tkind, pr.target, pr.tuid)) { pr.dead = true; burst(pr.pos, 8, pc, 6, 0.8f, 0.4f); }
        else {
          V3 tp = aimPos(pr.tkind, pr.target);
          V3 to = wdelta(pr.pos, tp);
          float d = len(to);
          float spd = 90 + pr.age * 140;  // keeps accelerating: nothing outruns it
          if (d < spd * dt + 1.2f) {
            pr.dead = true;
            if (pr.tkind == T_PLAYER) {
              burst(tp, 14, rgba(1, 0.55f, 0.2f), 9, 1.0f, 0.4f);
              damage(pr.target, pr.owner, FIRE_DMG);
            } else if (pr.tkind == T_SHEEP) {
              killSheep(pr.target, pr.owner);  // one fireball, one sheep
            } else if (pr.tkind == T_BALL) {
              Ball& b = g_balls[pr.target];
              b.owner = pr.owner; b.flash = 1;
              burst(b.pos, 12, P[pr.owner].col, 5, 0.8f, 0.4f);
              playSnd(S_PAINT, pr.owner == 0 ? 0.4f : hearVol(b.pos, 0.3f), frange(0.9f, 1.2f));
            }
          } else {
            V3 cur = norm(pr.vel), want = to * (1 / d);
            float turn = pr.age > 0.35f ? 1.0f : clampf(dt * 9 + pr.age * 2, 0, 1);
            pr.vel = norm(lerpv(cur, want, turn)) * spd;
            pr.pos = wrapPos(pr.pos + pr.vel * dt);  // goes through hills, rock, towers, everything
          }
        }
      } else {
        pr.pos = wrapPos(pr.pos + pr.vel * dt);
        if (pr.age > pr.life || solidAt(pr.pos)) {
          pr.dead = true;
          burst(pr.pos, 10, pc, 7, 0.9f, 0.5f);
          // a near miss still spooks a flock
          for (int f = 0; f < (int)g_flocks.size(); f++)
            if (g_flocks[f].count > 0 && wdist(g_flocks[f].c, pr.pos) < 18) agitate(f);
        }
      }
      if (!pr.dead && irand(2) == 0) spawnPart(pr.pos, v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)), 0.3f, 0.9f, 0.2f, pc, paint ? SPR_GLOW : SPR_FIRE, true);
    } else {
      if (!g_cave) pr.vel.y -= 30 * dt;
      pr.pos = wrapPos(pr.pos + pr.vel * dt);
      if (pr.age >= pr.life || (pr.age > 0.1f && solidAt(pr.pos))) {
        if (!g_cave) pr.pos.y = floorAt(pr.pos.x, pr.pos.z);
        pr.dead = true;
        meteorImpact(pr);
      } else {
        spawnPart(pr.pos, v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)), 0.5f, 2.6f, 0.5f, rgba(1, 0.5f, 0.15f), SPR_FIRE, true);
        if (irand(2) == 0) spawnPart(pr.pos, v3(0, 1, 0), 1.2f, 1.2f, 3.0f, rgba(0.3f, 0.28f, 0.26f, 0.5f), SPR_SMOKE, false);
      }
    }
    if (pr.dead || pr.age > 30) { g_proj[k] = g_proj.back(); g_proj.pop_back(); }
    else k++;
  }

  updateEffects(dt);
  growCastles(dt);
  updateEmbers(dt);
  terrainSimplifyStep();
  updateSheep(dt);
  updateBalls(dt);

  for (size_t k = 0; k < g_parts.size();) {
    Part& q = g_parts[k];
    q.age += dt;
    q.v.y -= q.grav * dt;
    q.p += q.v * dt;
    if (q.age >= q.life) { g_parts[k] = g_parts.back(); g_parts.pop_back(); }
    else k++;
  }
  rebuildTerrainMesh();
}

// ---------- drawing ----------
// quad whose lit side faces `out`, whatever order the corners come in
static void quadOut(V3 a, V3 b, V3 c, V3 d, Col col, V3 out) {
  if (dot(cross(b - a, c - a), out) < 0) quad(VOp, d, c, b, a, col);
  else quad(VOp, a, b, c, d, col);
}

// stepped Babel-style tiers under the obelisk: one more, wider ring of wall per castle level
static void drawCastle(const Player& p) {
  int n = tierCount(p);
  if (!n) return;
  V3 c = ne(p.tower);
  float bottom = castleBase(p) - 10;
  Col stone = hexc(0xc7cfcc), dark = hexc(0x819796);
  const V3 outs[4] = {v3(0, 0, -1), v3(1, 0, 0), v3(0, 0, 1), v3(-1, 0, 0)};
  auto corner = [&](float half, float y, int k) {
    static const float sx[4] = {-1, 1, 1, -1}, sz[4] = {-1, -1, 1, 1};
    return v3(c.x + sx[k] * half, y, c.z + sz[k] * half);
  };
  for (int i = 0; i < n; i++) {
    float h = tierHalf(i), top = tierTop(p, i);
    float inner = i == 0 ? 0.0f : tierHalf(i - 1);
    Col wall = (i & 1) ? dark : stone;
    // outer wall
    for (int e = 0; e < 4; e++) {
      V3 a = corner(h, bottom, e), b = corner(h, bottom, (e + 1) % 4);
      V3 a2 = corner(h, top, e), b2 = corner(h, top, (e + 1) % 4);
      quadOut(a, b, b2, a2, wall, outs[e]);
      // coloured band near the top of each wall
      V3 bandL = corner(h + 0.05f, top - 1.6f, e), bandR = corner(h + 0.05f, top - 1.6f, (e + 1) % 4);
      V3 bandL2 = corner(h + 0.05f, top - 1.0f, e), bandR2 = corner(h + 0.05f, top - 1.0f, (e + 1) % 4);
      quadOut(bandL, bandR, bandR2, bandL2, p.col, outs[e]);
    }
    // terrace floor (the ring between this wall and the next tier up)
    if (inner <= 0) quadOut(corner(h, top, 0), corner(h, top, 1), corner(h, top, 2), corner(h, top, 3), stone, v3(0, 1, 0));
    else
      for (int e = 0; e < 4; e++)
        quadOut(corner(h, top, e), corner(h, top, (e + 1) % 4), corner(inner, top, (e + 1) % 4), corner(inner, top, e), stone, v3(0, 1, 0));
    // battlements along the outer edge
    if (i > 0 || n == 1) {
      int per = (int)(h * 2 / 2.0f);
      for (int e = 0; e < 4; e++) {
        V3 A = corner(h, top, e), B = corner(h, top, (e + 1) % 4);
        V3 inw = outs[e] * -0.8f;
        for (int k = 0; k < per; k += 2) {
          float t0 = (k + 0.5f) / per, t1 = (k + 1.5f) / per;
          V3 p0 = lerpv(A, B, t0), p1 = lerpv(A, B, t1);
          V3 q0 = p0 + inw, q1 = p1 + inw, up = v3(0, 1.0f, 0);
          quadOut(p0, p1, p1 + up, p0 + up, wall, outs[e]);
          quadOut(q1, q0, q0 + up, q1 + up, wall, outs[e] * -1);
          quadOut(p0 + up, p1 + up, q1 + up, q0 + up, stone, v3(0, 1, 0));
          V3 sd = norm(B - A);
          quadOut(p0, q0, q0 + up, p0 + up, wall, sd * -1);
          quadOut(p1, q1, q1 + up, p1 + up, wall, sd);
        }
      }
    }
  }
}

static void drawTower(const Player& p) {
  drawCastle(p);
  float base = towerFloor(p);
  float top = towerTop(p);
  float tipH = std::min(4.0f, (top - base) * 0.2f);
  float shaftTop = top - tipH;
  V3 c = ne(p.tower);
  Col stone = hexc(0xebede9);
  auto ring = [&](float y, float half, V3* o) {
    o[0] = v3(c.x - half, y, c.z - half); o[1] = v3(c.x + half, y, c.z - half);
    o[2] = v3(c.x + half, y, c.z + half); o[3] = v3(c.x - half, y, c.z + half);
  };
  float H = shaftTop - base;
  // shaft in sections so coloured bands can wrap it
  float ys[6] = {base, base + 2.5f + H * 0.12f, base + 3.3f + H * 0.12f, shaftTop - 3.0f, shaftTop - 2.2f, shaftTop};
  float hs[6];
  for (int k = 0; k < 6; k++) hs[k] = lerpf(CS * 0.5f, CS * 0.3f, clampf((ys[k] - base) / std::max(H, 1.0f), 0, 1));
  for (int s = 0; s < 5; s++) {
    if (ys[s + 1] <= ys[s]) continue;
    V3 a[4], b[4];
    ring(ys[s], hs[s], a); ring(ys[s + 1], hs[s + 1], b);
    Col cc = (s == 1 || s == 3) ? p.col : stone;
    for (int e = 0; e < 4; e++) {
      V3 mid = (a[e] + a[(e + 1) % 4]) * 0.5f;
      quadOut(a[e], a[(e + 1) % 4], b[(e + 1) % 4], b[e], cc, v3(mid.x - c.x, 0, mid.z - c.z));
    }
  }
  // pyramidion in the player colour
  V3 a[4];
  ring(shaftTop, hs[5], a);
  V3 tip = v3(c.x, top, c.z);
  for (int e = 0; e < 4; e++) {
    V3 m = (a[e] + a[(e + 1) % 4]) * 0.5f, out = v3(m.x - c.x, 0.3f, m.z - c.z);
    if (dot(cross(a[(e + 1) % 4] - a[e], tip - a[e]), out) < 0) tri(VOp, a[(e + 1) % 4], a[e], tip, cmix(p.col, rgba(1, 1, 1), 0.25f));
    else tri(VOp, a[e], a[(e + 1) % 4], tip, cmix(p.col, rgba(1, 1, 1), 0.25f));
  }
  float pulse = 0.75f + 0.25f * sinf(g_time * 3 + p.tower.x);
  spriteQuad(VTr, tip + v3(0, 0.3f, 0), g_camR * 3.5f * pulse, g_camU * 3.5f * pulse, SPR_GLOW, calpha(p.col, -0.9f));
}

// ---- the floating menaces: low-poly, smooth (Gouraud) shaded, white with armour in the player's colour ----
struct Basis { V3 o, x, y, z; V3 at(float a, float b, float c) const { return o + x * a + y * b + z * c; } };
// ellipsoid with radii along the basis axes, centred at local (cx, cy, cz)
static void ellipsoid(const Basis& B, V3 lc, V3 r, Col col, int L = 5, int M = 8) {
  V3 c = B.at(lc.x, lc.y, lc.z);
  auto P = [&](int i, int j, V3& pos, V3& nrm) {
    float th = PI * i / L, ph = 2 * PI * j / M;
    float sx = sinf(th) * cosf(ph), sy = cosf(th), sz = sinf(th) * sinf(ph);
    pos = c + B.x * (sx * r.x) + B.y * (sy * r.y) + B.z * (sz * r.z);
    nrm = norm(B.x * (sx / r.x) + B.y * (sy / r.y) + B.z * (sz / r.z));
  };
  for (int i = 0; i < L; i++)
    for (int j = 0; j < M; j++) {
      V3 p00, n00, p01, n01, p10, n10, p11, n11;
      P(i, j, p00, n00); P(i, j + 1, p01, n01); P(i + 1, j, p10, n10); P(i + 1, j + 1, p11, n11);
      if (i > 0) { pushV(VOp, p00, n00, -1, -1, col); pushV(VOp, p10, n10, -1, -1, col); pushV(VOp, p01, n01, -1, -1, col); }
      if (i < L - 1) { pushV(VOp, p01, n01, -1, -1, col); pushV(VOp, p10, n10, -1, -1, col); pushV(VOp, p11, n11, -1, -1, col); }
    }
}
// tapered six-sided limb between two local points
static void limb(const Basis& B, V3 la, V3 lb, float r0, float r1, Col col, int S = 6) {
  V3 a = B.at(la.x, la.y, la.z), b = B.at(lb.x, lb.y, lb.z);
  V3 d = norm(b - a);
  V3 u = norm(cross(d, fabsf(d.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0))), w = cross(d, u);
  for (int k = 0; k < S; k++) {
    float a0 = 2 * PI * k / S, a1 = 2 * PI * (k + 1) / S;
    V3 n0 = u * cosf(a0) + w * sinf(a0), n1 = u * cosf(a1) + w * sinf(a1);
    V3 p0 = a + n0 * r0, p1 = a + n1 * r0, q0 = b + n0 * r1, q1 = b + n1 * r1;
    pushV(VOp, p0, n0, -1, -1, col); pushV(VOp, p1, n1, -1, -1, col); pushV(VOp, q1, n1, -1, -1, col);
    pushV(VOp, p0, n0, -1, -1, col); pushV(VOp, q1, n1, -1, -1, col); pushV(VOp, q0, n0, -1, -1, col);
  }
}
static void drawMenace(const Player& p) {
  float t = g_time + p.tower.x * 0.37f;
  float sy = sinf(p.yaw), cy = cosf(p.yaw);
  V3 F = v3(sy, 0, cy), Rt = v3(-cy, 0, sy), U = v3(0, 1, 0);
  // lean into the direction of travel, roll into turns
  float fwdSpeed = p.vx * F.x + p.vz * F.z;
  float lean = clampf(fwdSpeed / SPEED, -1, 1) * 0.35f;
  V3 U1 = U * cosf(lean) + F * sinf(lean), F1 = F * cosf(lean) - U * sinf(lean);
  float cb = cosf(p.bank), sb = sinf(p.bank);
  V3 R2 = Rt * cb + U1 * sb, U2 = U1 * cb - Rt * sb;
  Basis B = {ne(p.pos + v3(0, -0.35f + sinf(t * 2.1f) * 0.09f, 0)), R2, U2, F1};

  Col white = hexc(0xebede9);
  Col acc = p.col;
  if (p.hitFlash > 0) { white = cmix(white, hexc(0xcf573c), p.hitFlash); acc = cmix(acc, rgba(1, 1, 1), p.hitFlash); }
  Col accHi = cmix(acc, rgba(1, 1, 1), 0.25f);
  float sway = sinf(t * 1.3f) * 0.06f;

  // torso: hips, waist, a broad chest
  ellipsoid(B, v3(0, 1.0f, 0), v3(0.25f, 0.2f, 0.18f), white);
  limb(B, v3(0, 1.05f, 0), v3(0, 1.3f, 0.01f), 0.17f, 0.22f, white);
  ellipsoid(B, v3(0, 1.45f, 0.02f), v3(0.36f, 0.26f, 0.23f), white);
  ellipsoid(B, v3(0, 1.43f, 0.19f), v3(0.17f, 0.12f, 0.07f), acc);            // chest plate
  // shoulder pads
  ellipsoid(B, v3(-0.43f, 1.63f, 0), v3(0.17f, 0.12f, 0.17f), accHi);
  ellipsoid(B, v3(0.43f, 1.63f, 0), v3(0.17f, 0.12f, 0.17f), accHi);
  // neck and head: smooth white face under a domed cap
  limb(B, v3(0, 1.62f, 0), v3(0, 1.8f, 0.02f), 0.08f, 0.08f, white);
  ellipsoid(B, v3(0, 1.97f, 0.03f), v3(0.18f, 0.22f, 0.19f), white, 6, 10);
  ellipsoid(B, v3(0, 2.06f, -0.03f), v3(0.195f, 0.19f, 0.2f), acc, 6, 10);   // dome
  ellipsoid(B, v3(-0.19f, 1.97f, 0.0f), v3(0.035f, 0.05f, 0.05f), white, 3, 6);  // ear nubs
  ellipsoid(B, v3(0.19f, 1.97f, 0.0f), v3(0.035f, 0.05f, 0.05f), white, 3, 6);
  // narrow red eyes (unlit so they read in the dark)
  {
    Col eye = hexc(0xa53030);
    for (int s = -1; s <= 1; s += 2) {
      V3 e0 = B.at(s * 0.045f, 1.98f, 0.205f), e1 = B.at(s * 0.12f, 2.0f, 0.17f);
      V3 up = B.y * 0.022f;
      quad(VOp, e0 - up, e1 - up * 0.4f, e1 + up * 0.6f, e0 + up, eye, false);
    }
  }
  // arms held out, palms open; elbows and hands
  for (int s = -1; s <= 1; s += 2) {
    float k = s * sway;
    V3 sh = v3(s * 0.43f, 1.55f, 0), el = v3(s * 0.66f, 1.22f + k, 0.08f), wr = v3(s * 0.8f, 0.98f + k, 0.26f);
    limb(B, sh, el, 0.1f, 0.075f, white);
    ellipsoid(B, el, v3(0.08f, 0.08f, 0.08f), white, 3, 6);
    limb(B, el, wr, 0.08f, 0.065f, white);
    limb(B, el + (wr - el) * 0.55f, wr, 0.085f, 0.08f, acc);                   // wrist band
    ellipsoid(B, wr + v3(s * 0.05f, -0.03f, 0.06f), v3(0.07f, 0.03f, 0.1f), white, 3, 6);  // hand
  }
  // legs hang together, knees slightly bent, toes pointed down
  for (int s = -1; s <= 1; s += 2) {
    V3 hip = v3(s * 0.13f, 0.92f, 0), knee = v3(s * 0.11f, 0.52f, 0.13f), ank = v3(s * 0.08f, 0.14f, 0.0f);
    limb(B, hip, knee, 0.12f, 0.085f, white);
    ellipsoid(B, knee, v3(0.085f, 0.085f, 0.085f), white, 3, 6);
    limb(B, knee, ank, 0.08f, 0.055f, white);
    limb(B, knee + (ank - knee) * 0.1f, knee + (ank - knee) * 0.85f, 0.092f, 0.07f, acc);  // shin guard
    limb(B, ank, ank + v3(0, -0.12f, 0.2f), 0.055f, 0.015f, white);                         // pointed foot
  }
  // a faint coloured aura where it floats
  spriteQuad(VTr, B.at(0, 0.1f, 0), g_camR * 0.9f, g_camU * 0.5f, SPR_GLOW, calpha(acc, -0.35f - 0.1f * sinf(t * 3)));
  if (g_cave) spriteQuad(VTr, B.at(0, 1.4f, 0), g_camR * 1.6f, g_camU * 1.6f, SPR_GLOW, calpha(p.col, -0.4f));
}

static void drawCarpet(const Player& p, bool self) {
  float sy = sinf(p.yaw), cy = cosf(p.yaw);
  V3 F = v3(sy, 0, cy), Rt = v3(-cy, 0, sy), U = v3(0, 1, 0);
  float cb = cosf(p.bank), sb = sinf(p.bank);
  V3 R2 = Rt * cb + U * sb, U2 = U * cb - Rt * sb;
  const int NX = 6, NZ = 10;
  float W = 2.0f, L = 3.4f;
  V3 o = ne(v3(p.pos.x, self ? p.camY : p.pos.y, p.pos.z));
  V3 pts[NZ + 1][NX + 1];
  for (int j = 0; j <= NZ; j++)
    for (int i = 0; i <= NX; i++) {
      float u = i / (float)NX - 0.5f, v = j / (float)NZ - 0.5f;
      float wave = sinf(g_time * 7 - v * 6 + p.tower.x) * 0.09f * (0.6f - v);
      pts[j][i] = o + R2 * (u * W) + F * (v * L) + U2 * wave;
    }
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      bool border = i == 0 || i == NX - 1 || j == 0 || j == NZ - 1;
      Col c = border ? rgba(0.95f, 0.78f, 0.3f) : (((i + j) & 1) ? p.col : cmul(p.col, 0.6f));
      if (!border && (i == NX / 2 || i == NX / 2 - 1) && (j % 3 == 1)) c = rgba(0.95f, 0.9f, 0.8f);
      quad(VOp, pts[j][i], pts[j][i + 1], pts[j + 1][i + 1], pts[j + 1][i], c);
    }
  for (int i = 0; i <= NX; i += 2) {
    V3 a = pts[0][i], b = pts[NZ][i];
    quad(VOp, a, a + R2 * 0.08f, a + R2 * 0.08f - F * 0.35f - U2 * 0.1f, a - F * 0.35f - U2 * 0.1f, rgba(0.95f, 0.8f, 0.3f));
    quad(VOp, b, b + R2 * 0.08f, b + R2 * 0.08f + F * 0.35f - U2 * 0.1f, b + F * 0.35f - U2 * 0.1f, rgba(0.95f, 0.8f, 0.3f));
  }
}

static void drawWizard(const Player& p) {
  V3 rh = norm(v3(g_camR.x, 0, g_camR.z));
  V3 c = ne(p.pos + v3(0, 1.0f, 0));
  Col robe = p.hitFlash > 0 ? cmix(p.col, rgba(1, 1, 1), p.hitFlash) : p.col;
  spriteQuad(VOp, c, rh * 0.5f, v3(0, 1.0f, 0), SPR_ROBE, robe);
  V3 toCam = norm(g_eye - c);
  spriteQuad(VOp, c + toCam * 0.03f, rh * 0.5f, v3(0, 1.0f, 0), SPR_WIZ, rgba(1, 1, 1));
  // underground each wizard carries a little light
  if (g_cave) spriteQuad(VTr, c + v3(0, 1.2f, 0), g_camR * 1.6f, g_camU * 1.6f, SPR_GLOW, calpha(p.col, -0.5f));
}

// thin glowing line hugging the surface (floor, or the ceiling when layer = 1)
static float surfAt(float x, float z, int layer) { return layer ? ceilAt(x, z) - 0.3f : floorAt(x, z) + 0.3f; }
static void groundLine(V3 a, V3 b, float w, Col c, int layer = 0) {
  V3 d = b - a;
  float L = len2d(d.x, d.z);
  int n = std::max(1, (int)(L / 1.5f));
  V3 side = norm(v3(-d.z, 0, d.x)) * (w * 0.5f);
  for (int k = 0; k < n; k++) {
    V3 p0 = a + d * (k / (float)n), p1 = a + d * ((k + 1) / (float)n);
    p0.y = surfAt(p0.x, p0.z, layer); p1.y = surfAt(p1.x, p1.z, layer);
    quad(VTr, p0 - side, p0 + side, p1 + side, p1 - side, c, false);
  }
}
static void groundRing(V3 at, float R, Col c, int layer = 0) {
  const int N = 40;
  for (int k = 0; k < N; k++) {
    float a0 = k * 2 * PI / N, a1 = (k + 1) * 2 * PI / N;
    groundLine(at + v3(sinf(a0) * R, 0, cosf(a0) * R), at + v3(sinf(a1) * R, 0, cosf(a1) * R), 0.35f, c, layer);
  }
}

static void bar(float x, float y, float w, float h, float frac, Col c) {
  uiRect(x - 2, y - 2, w + 4, h + 4, rgba(0, 0, 0, 0.6f));
  uiRect(x, y, w * clampf(frac, 0, 1), h, c);
}

static void drawMenu() {
  float W = g_W, H = g_H, s = std::max(0.75f, H / 900.0f);
  uiRect(0, 0, W, H, rgba(0, 0, 0, g_state == ST_PAUSE ? 0.5f : 0.25f));
  if (g_state == ST_MENU) {
    float bob = sinf(g_menuT * 1.5f) * 6 * s;
    textC(W / 2, H * 0.17f + bob, 110 * s, "CARPET", rgba(1, 0.82f, 0.35f));
    textC(W / 2, H * 0.17f + 130 * s, 22 * s, "floating overlords, reshaping the land", rgba(1, 1, 1, 0.85f));
  } else {
    textC(W / 2, H * 0.25f, 64 * s, "PAUSED", rgba(1, 0.82f, 0.35f));
  }
  for (auto& b : menuButtons()) {
    bool hover = g_mx >= b.x && g_my >= b.y && g_mx <= b.x + b.w && g_my <= b.y + b.h;
    uiRect(b.x, b.y, b.w, b.h, hover ? rgba(0.35f, 0.25f, 0.08f, 0.9f) : rgba(0.05f, 0.04f, 0.1f, 0.75f));
    uiFrame(b.x, b.y, b.w, b.h, 2 * s, hover ? rgba(1, 0.85f, 0.4f) : rgba(1, 1, 1, 0.35f));
    textC(b.x + b.w / 2, b.y + b.h / 2 - 16 * s, 30 * s, b.label, hover ? rgba(1, 0.9f, 0.6f) : rgba(1, 1, 1));
  }
  if (g_state == ST_MENU) {
    textC(W / 2, H * 0.45f + 230 * s, 17 * s, "Overground: hills and sea under an open sky.   Underground: caves where floor and ceiling meet in rock walls.", rgba(1, 1, 1, 0.7f));
    textC(W / 2, H * 0.45f + 256 * s, 17 * s, "Both maps wrap around: fly off one edge and you come back on the other.", rgba(1, 1, 1, 0.7f));
  }
}

static void drawHud() {
  Player& me = P[0];
  float W = g_W, H = g_H, s = std::max(0.75f, H / 900.0f);
  char buf[160];
  if (me.hitFlash > 0) uiRect(0, 0, W, H, rgba(0.8f, 0.05f, 0.0f, me.hitFlash * 0.25f));
  // name tags + health bars over enemies, lock brackets for the Doom-style auto-aim
  Aim fa = me.alive ? findTarget(0, me.yaw) : Aim{T_NONE, -1};
  Aim pa = me.alive ? findTarget(0, me.yaw, true) : Aim{T_NONE, -1};
  int lock = fa.kind == T_PLAYER ? fa.idx : -1;
  // small brackets on a locked sheep (fireball) and a locked mana ball (paint, in your colour)
  auto brackets = [&](V3 at, float r, Col c) {
    float bx, by;
    if (!project(g_vp, ne(at), W, H, bx, by)) return;
    float t = 2 * s, l = r * 0.5f;
    uiRect(bx - r, by - r, l, t, c); uiRect(bx - r, by - r, t, l, c);
    uiRect(bx + r - l, by - r, l, t, c); uiRect(bx + r - t, by - r, t, l, c);
    uiRect(bx - r, by + r - t, l, t, c); uiRect(bx - r, by + r - l, t, l, c);
    uiRect(bx + r - l, by + r - t, l, t, c); uiRect(bx + r - t, by + r - l, t, l, c);
  };
  if (fa.kind == T_SHEEP) {
    V3 at = aimPos(T_SHEEP, fa.idx);
    brackets(at, clampf(500 / std::max(wdist(at, g_eye), 1.0f), 10, 40) * s, rgba(1, 0.3f, 0.2f, 0.9f));
  }
  if (pa.kind == T_BALL) {
    V3 at = aimPos(T_BALL, pa.idx);
    brackets(at, clampf(500 / std::max(wdist(at, g_eye), 1.0f), 10, 40) * s * 1.25f, calpha(me.col, 0.95f));
  }
  for (int i = 1; i < NPLAYERS; i++) {
    Player& p = P[i];
    if (!p.alive) continue;
    float sx, sy;
    V3 at = ne(p.pos);
    if (!project(g_vp, at + v3(0, 2.6f, 0), W, H, sx, sy)) continue;
    V3 cv = ne(chest(p)) - g_eye;
    float d = len(cv);
    V3 hit;
    bool visible = !terrainRay(g_eye, cv * (1 / d), d - 1.5f, hit);
    if (i == lock) {
      float bx, by;
      if (project(g_vp, ne(chest(p)), W, H, bx, by)) {
        float r = clampf(900 / std::max(d, 1.0f), 16, 80) * s;
        Col lc = rgba(1, 0.25f, 0.15f, 0.95f);
        float t = 3 * s, l = r * 0.5f;
        uiRect(bx - r, by - r, l, t, lc); uiRect(bx - r, by - r, t, l, lc);
        uiRect(bx + r - l, by - r, l, t, lc); uiRect(bx + r - t, by - r, t, l, lc);
        uiRect(bx - r, by + r - t, l, t, lc); uiRect(bx - r, by + r - l, t, l, lc);
        uiRect(bx + r - l, by + r - t, l, t, lc); uiRect(bx + r - t, by + r - l, t, l, lc);
      }
    }
    if (!visible && i != lock) continue;
    if (d > 230) continue;
    float bw = 64 * s;
    textC(sx, sy - 30 * s, 17 * s, p.name, calpha(p.col, 1));
    bar(sx - bw / 2, sy - 8 * s, bw, 6 * s, p.hp / p.maxHp, rgba(0.9f, 0.15f, 0.1f));
  }
  // crosshair
  {
    float cx = W / 2, cy = H / 2, l = 9 * s, t = 2 * s;
    Col c = fa.kind != T_NONE ? rgba(1, 0.3f, 0.2f, 0.95f) : rgba(1, 1, 1, 0.85f);
    uiRect(cx - l, cy - t / 2, l - 3 * s, t, c); uiRect(cx + 3 * s, cy - t / 2, l - 3 * s, t, c);
    uiRect(cx - t / 2, cy - l, t, l - 3 * s, c); uiRect(cx - t / 2, cy + 3 * s, t, l - 3 * s, c);
  }
  // health / mana
  {
    float x = 24 * s, y = H - 92 * s, w = 300 * s;
    text(x, y - 30 * s, 20 * s, "HEALTH", rgba(1, 0.8f, 0.8f));
    snprintf(buf, sizeof buf, "%d", (int)ceilf(me.hp));
    bar(x, y, w, 22 * s, me.hp / me.maxHp, rgba(0.85f, 0.12f, 0.1f));
    text(x + w + 12 * s, y - 4 * s, 24 * s, buf, rgba(1, 1, 1));
    bar(x, y + 36 * s, w, 14 * s, me.mana / me.maxMana, rgba(0.25f, 0.45f, 1.0f));
    snprintf(buf, sizeof buf, "%d mana", (int)me.mana);
    text(x + w + 12 * s, y + 30 * s, 18 * s, buf, rgba(0.7f, 0.8f, 1));
    bar(x, y + 60 * s, w, 14 * s, me.land / me.maxLand, rgba(0.62f, 0.25f, 0.95f));
    snprintf(buf, sizeof buf, "%d earth", (int)me.land);
    text(x + w + 12 * s, y + 54 * s, 18 * s, buf, rgba(0.85f, 0.65f, 1));
    // level + xp
    snprintf(buf, sizeof buf, "LEVEL %d", me.level);
    Col lc = me.levelFlash > 0 ? cmix(rgba(1, 0.85f, 0.3f), rgba(1, 1, 1), 0.5f + 0.5f * sinf(g_time * 20)) : rgba(1, 0.85f, 0.3f);
    text(x, y - 64 * s, 22 * s, buf, lc);
    bar(x + 120 * s, y - 56 * s, w - 120 * s, 8 * s, me.xp / (float)xpNeed(me.level), rgba(1, 0.8f, 0.25f));
    snprintf(buf, sizeof buf, "%d / %d balls stored   (%d total)", me.xp, xpNeed(me.level), me.stored);
    text(x + w + 12 * s, y - 64 * s, 18 * s, buf, rgba(1, 0.9f, 0.6f));
    if (me.levelFlash > 0) textC(W / 2, H * 0.22f, 48 * s, "LEVEL UP!", calpha(lc, clampf(me.levelFlash, 0, 1)));
  }
  // spell bar
  {
    // two groups: attack (blue mana) | earth (purple mana, everything that reshapes terrain)
    float bw = 120 * s, bh = 64 * s, gap = 8 * s, split = 36 * s;
    float x0 = W / 2 - (SP_COUNT * bw + (SP_COUNT - 1) * gap + split) / 2, y = H - bh - 20 * s;
    textC(x0 + bw / 2, y - 22 * s, 16 * s, "ATTACK", rgba(0.6f, 0.75f, 1));
    textC(x0 + bw + gap + split + (4 * bw + 3 * gap) / 2, y - 22 * s, 16 * s, "EARTH", rgba(0.85f, 0.6f, 1));
    uiRect(x0 + bw + gap + split, y - 6 * s, 4 * bw + 3 * gap, 3 * s, rgba(0.62f, 0.25f, 0.95f, 0.8f));
    uiRect(x0, y - 6 * s, bw, 3 * s, rgba(0.25f, 0.45f, 1.0f, 0.8f));
    for (int k = 0; k < SP_COUNT; k++) {
      float x = x0 + k * (bw + gap) + (k > 0 ? split : 0);
      bool sel = me.spell == k;
      bool earth = k != SP_FIRE;
      float pool = earth ? me.land : me.mana;
      bool cant = pool < (k == SP_RAISE || k == SP_LOWER ? 2 : SPELL_MANA[k]);
      Col selBg = earth ? rgba(0.2f, 0.07f, 0.28f, 0.85f) : rgba(0.25f, 0.2f, 0.05f, 0.85f);
      uiRect(x, y, bw, bh, sel ? selBg : (earth ? rgba(0.08f, 0.02f, 0.12f, 0.6f) : rgba(0, 0, 0, 0.55f)));
      uiFrame(x, y, bw, bh, 2 * s, sel ? (earth ? rgba(0.85f, 0.55f, 1) : rgba(1, 0.8f, 0.3f)) : rgba(1, 1, 1, 0.25f));
      if (me.cd[k] > 0 && SPELL_CD[k] > 0.5f) uiRect(x, y + bh * (1 - me.cd[k] / SPELL_CD[k]), bw, bh * me.cd[k] / SPELL_CD[k], rgba(0, 0, 0, 0.5f));
      snprintf(buf, sizeof buf, "%d", k + 1);
      text(x + 6 * s, y + 2 * s, 20 * s, buf, rgba(1, 0.85f, 0.4f));
      textC(x + bw / 2, y + 24 * s, 17 * s, SPELL_NAME[k], cant ? rgba(0.6f, 0.6f, 0.6f) : rgba(1, 1, 1));
      if (k == SP_FIRE) snprintf(buf, sizeof buf, "free");
      else if (k == SP_RAISE || k == SP_LOWER) snprintf(buf, sizeof buf, "%d/s  r%d", (int)SPELL_MANA[k], (int)g_brush);
      else snprintf(buf, sizeof buf, "%d earth", (int)SPELL_MANA[k]);
      textC(x + bw / 2, y + 44 * s, 13 * s, buf, earth ? rgba(0.85f, 0.65f, 1, 0.9f) : rgba(0.6f, 0.75f, 1, 0.9f));
    }
  }
  // minimap
  {
    float m = 200 * s, mx = W - m - 16 * s, my = 16 * s, k = m / WORLD;
    uiRect(mx, my, m, m, rgba(0.05f, 0.08f, 0.1f, 0.6f));
    const int G2 = 32;
    float cs = m / G2;
    for (int j = 0; j < G2; j++)
      for (int i = 0; i < G2; i++) {
        float x = (i + 0.5f) * WORLD / G2, z = (j + 0.5f) * WORLD / G2;
        Col c;
        if (g_cave) {
          float gp = gapAt(x, z);
          c = gp < CLEAR ? rgba(0.18f, 0.15f, 0.2f, 0.85f) : cmix(rgba(0.35f, 0.3f, 0.25f, 0.7f), rgba(0.6f, 0.55f, 0.45f, 0.7f), clampf((gp - CLEAR) / 15, 0, 1));
          if (gp >= CLEAR && groundAt(x, z) < g_sea) c = rgba(0.9f, 0.35f, 0.05f, 0.8f);
        } else {
          float h = groundAt(x, z);
          c = h < g_sea ? rgba(0.15f, 0.3f, 0.5f, 0.7f) : cmix(rgba(0.25f, 0.45f, 0.2f, 0.7f), rgba(0.8f, 0.8f, 0.75f, 0.7f), clampf(h / 30, 0, 1));
        }
        uiRect(mx + i * cs, my + j * cs, cs + 0.5f, cs + 0.5f, c);
      }
    uiFrame(mx, my, m, m, 2 * s, rgba(1, 1, 1, 0.4f));
    for (auto& F : g_flocks)
      if (F.count > 0) uiRect(mx + F.c.x * k - 3 * s, my + F.c.z * k - 3 * s, 6 * s, 6 * s, rgba(1, 1, 1, 0.55f));
    for (auto& b : g_balls)
      if (b.alive) uiRect(mx + b.pos.x * k - 1.5f * s, my + b.pos.z * k - 1.5f * s, 3 * s, 3 * s, b.owner >= 0 ? P[b.owner].col : rgba(1, 0.8f, 0.25f, 0.9f));
    for (int i = 0; i < NPLAYERS; i++) {
      V3 tb = P[i].tower;
      uiRect(mx + tb.x * k - 4 * s, my + tb.z * k - 4 * s, 8 * s, 8 * s, rgba(0, 0, 0, 0.8f));
      uiRect(mx + tb.x * k - 3 * s, my + tb.z * k - 3 * s, 6 * s, 6 * s, P[i].col);
      if (!P[i].alive) continue;
      float r = (i == 0 ? 5 : 4) * s;
      uiRect(mx + P[i].pos.x * k - r, my + P[i].pos.z * k - r, 2 * r, 2 * r, i == 0 ? rgba(1, 1, 1) : P[i].col);
    }
    if (me.alive)
      for (int q = 1; q < 8; q++) {
        float px = mx + wrapf(me.pos.x + sinf(me.yaw) * q * 4) * k, pz = my + wrapf(me.pos.z + cosf(me.yaw) * q * 4) * k;
        uiRect(px - 1 * s, pz - 1 * s, 2 * s, 2 * s, rgba(1, 1, 1, 0.8f));
      }
    snprintf(buf, sizeof buf, "subdivided cells: %d", g_subdivCount);
    text(mx, my + m + 6 * s, 14 * s, buf, rgba(1, 1, 1, 0.6f));
  }
  for (size_t k = 0; k < g_feed.size(); k++) {
    float age = g_time - g_feed[k].t;
    if (age > 8) continue;
    float a = clampf(8 - age, 0, 1);
    text(16 * s, 16 * s + k * 24 * s, 18 * s, g_feed[k].s.c_str(), calpha(g_feed[k].c, a));
  }
  {
    int lead = 0;
    for (int i = 1; i < NPLAYERS; i++) if (P[i].kills > P[lead].kills) lead = i;
    snprintf(buf, sizeof buf, "Kills %d   |   Leader: %s %d   |   First to %d", me.kills, P[lead].name, P[lead].kills, (int)WIN_KILLS);
    textC(W / 2, 12 * s, 20 * s, buf, rgba(1, 1, 1, 0.9f));
  }
  if (g_showScores || g_winner >= 0) {
    int ord[NPLAYERS];
    for (int i = 0; i < NPLAYERS; i++) ord[i] = i;
    std::sort(ord, ord + NPLAYERS, [](int a, int b) { return P[a].kills > P[b].kills; });
    float w = 420 * s, h = (70 + NPLAYERS * 34) * s, x = W / 2 - w / 2, y = H / 2 - h / 2 - 40 * s;
    uiRect(x, y, w, h, rgba(0, 0, 0, 0.7f));
    uiFrame(x, y, w, h, 2 * s, rgba(1, 0.8f, 0.3f, 0.8f));
    textC(W / 2, y + 12 * s, 24 * s, "WIZARDS", rgba(1, 0.85f, 0.4f));
    for (int r = 0; r < NPLAYERS; r++) {
      Player& p = P[ord[r]];
      float yy = y + (56 + r * 34) * s;
      uiRect(x + 20 * s, yy + 4 * s, 18 * s, 18 * s, p.col);
      text(x + 50 * s, yy, 22 * s, p.name, ord[r] == 0 ? rgba(1, 1, 0.7f) : rgba(1, 1, 1));
      snprintf(buf, sizeof buf, "lv %d", p.level);
      text(x + w - 200 * s, yy, 22 * s, buf, rgba(1, 0.85f, 0.4f));
      snprintf(buf, sizeof buf, "%d / %d", p.kills, p.deaths);
      text(x + w - 120 * s, yy, 22 * s, buf, rgba(1, 1, 1));
    }
  }
  if (g_winner >= 0) {
    snprintf(buf, sizeof buf, "%s %s!", P[g_winner].name, g_winner == 0 ? "win" : "wins");
    textC(W / 2, H * 0.18f, 54 * s, buf, P[g_winner].col);
    textC(W / 2, H * 0.18f + 64 * s, 20 * s, "a new land rises shortly...", rgba(1, 1, 1, 0.8f));
  } else if (!me.alive) {
    if (me.killedBy > 0) snprintf(buf, sizeof buf, "Blasted by %s", P[me.killedBy].name);
    else snprintf(buf, sizeof buf, "You died");
    textC(W / 2, H * 0.3f, 44 * s, buf, me.killedBy > 0 ? P[me.killedBy].col : rgba(1, 1, 1));
    snprintf(buf, sizeof buf, "back at your tower in %.1f", std::max(0.0f, me.respawnT));
    textC(W / 2, H * 0.3f + 56 * s, 22 * s, buf, rgba(1, 1, 1, 0.9f));
  }
  if (g_helpT > 0) {
    float a = clampf(g_helpT, 0, 1);
    const char* lines[] = {"WASD move   Mouse look   Space jump   V third person   Tab scores   Esc menu",
                           "1-5 pick a spell   Left click cast   Right click paint shot",
                           "Shoot sheep for mana balls, paint them with right click: they roll to your tower for XP",
                           g_cave ? "Aim at the ceiling to reshape it too. Earthquake bores a round tunnel." : "Mouse wheel: brush size for Raise / Lower Land. Earthquake cuts a half-pipe."};
    for (int k = 0; k < 4; k++) textC(W / 2, H * 0.62f + k * 26 * s, 19 * s, lines[k], rgba(1, 1, 0.85f, a));
  }
}

static std::vector<Vtx> g_sky;
static void buildSky() {
  g_sky.clear();
  if (g_cave) return;
  // N64-style skybox (after the godotshaders.com "N64 Style Skybox"): a flat panorama slid across the screen
  // by the camera's yaw and pitch, mapped linearly in screen space rather than projected onto a sphere.
  float yaw = atan2f(g_fwd.x, g_fwd.z), pitch = asinf(clampf(g_fwd.y, -1, 1));
  float vfov = 75 * PI / 180, hfov = 2 * atanf(tanf(vfov / 2) * g_W / g_H);
  float uL = (-yaw - hfov / 2) / (2 * PI) + g_time * 0.0015f;  // panorama u at the left edge (slow cloud drift)
  float du = hfov / (2 * PI);                                  // u across the screen
  float vT = 0.5f - (pitch + vfov / 2) / PI;                   // panorama v at the top edge
  float dv = vfov / PI;
  // v is clamped to the strip: above the zenith row and below the bottom row just repeat the edge colour
  const float ve = 1.0f / SKY_H;
  auto atlasU = [&](float u) { return SPR_SKY.u0 + (SPR_SKY.u1 - SPR_SKY.u0) * u; };
  auto atlasV = [&](float v) { return SPR_SKY.v0 + (SPR_SKY.v1 - SPR_SKY.v0) * clampf(v, ve, 1 - ve); };
  V3 n = v3(0, 0, 0);
  Col w = rgba(1, 1, 1);
  // split into horizontal pieces where the panorama wraps around
  float u = uL;
  float x = 0;
  while (x < g_W - 0.01f) {
    float uf = u - floorf(u);
    float toEdge = (1 - uf) / du * g_W;  // pixels until u wraps
    float x1 = std::min(g_W, x + std::max(toEdge, 0.01f));
    float u0 = uf, u1 = uf + (x1 - x) / g_W * du;
    // vertical: three slabs so the clamped parts stay flat colour
    float ys[4] = {0, 0, 0, g_H};
    ys[1] = clampf((ve - vT) / dv * g_H, 0, g_H);
    ys[2] = clampf((1 - ve - vT) / dv * g_H, 0, g_H);
    for (int k = 0; k < 3; k++) {
      float y0 = ys[k], y1 = ys[k + 1];
      if (y1 - y0 < 0.01f) continue;
      float v0 = atlasV(vT + y0 / g_H * dv), v1 = atlasV(vT + y1 / g_H * dv);
      float a0 = atlasU(u0), a1 = atlasU(std::min(u1, 1.0f));
      pushV(g_sky, v3(x, y0, 0), n, a0, v0, w); pushV(g_sky, v3(x1, y0, 0), n, a1, v0, w); pushV(g_sky, v3(x1, y1, 0), n, a1, v1, w);
      pushV(g_sky, v3(x, y0, 0), n, a0, v0, w); pushV(g_sky, v3(x1, y1, 0), n, a1, v1, w); pushV(g_sky, v3(x, y1, 0), n, a0, v1, w);
    }
    u += (x1 - x) / g_W * du;
    x = x1;
  }
}

static FrameParams g_frame;
static void gameDraw(float W, float H) {
  g_W = W; g_H = H;
  VOp.clear(); VTr.clear(); VUi.clear();
  Player& me = P[0];
  V3 f, eye;
  bool menuCam = g_state == ST_MENU;
  if (menuCam) {
    // slow flight over the land, looking around
    float a = g_menuT * 0.05f;
    V3 c = v3(wrapf(WORLD * 0.5f + g_menuT * 6), 0, wrapf(WORLD * 0.3f + g_menuT * 2));
    if (g_cave) {
      c = P[1].pos;
      eye = c + v3(sinf(a * 3) * 6, 3, cosf(a * 3) * 6);
      eye.y = std::min(eye.y, ceilAt(eye.x, eye.z) - 1);
      f = norm(wdelta(eye, c + v3(0, 1, 0)));
    } else {
      eye = c; eye.y = std::max(floorAt(c.x, c.z), g_sea) + 45;
      f = norm(v3(sinf(a), -0.3f, cosf(a)));
    }
  } else {
    f = fwdOf(me.yaw, me.pitch);
    eye = v3(me.pos.x, me.camY + EYE, me.pos.z);
    if (!me.alive) eye.y += (3 - std::max(0.0f, me.respawnT)) * (g_cave ? 0.5f : 4.0f);
    if (g_thirdPerson) {
      V3 back = eye;
      for (float dd = 0.5f; dd <= 9; dd += 0.5f) {
        V3 q = eye - f * dd + v3(0, dd * 0.28f, 0);
        if (solidAt(q) || (g_cave && q.y > ceilAt(q.x, q.z) - 0.6f)) break;
        back = q;
      }
      eye = back;
    }
    if (g_cave) eye.y = std::min(eye.y, ceilAt(eye.x, eye.z) - 0.4f);
  }
  if (g_shake > 0) eye += v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)) * (g_shake * 0.35f);
  g_eye = eye; g_fwd = f;
  g_camR = norm(cross(f, v3(0, 1, 0)));
  g_camU = cross(g_camR, f);
  float fog = g_cave ? 150.0f : 300.0f;
  M4 proj = perspective(75 * PI / 180, W / H, 0.2f, 900);
  g_vp = mmul(proj, lookAt(eye, eye + f, v3(0, 1, 0)));

  // which copies of the wrapped terrain are within sight
  g_frame.tiles.clear();
  for (int oz = -1; oz <= 1; oz++)
    for (int ox = -1; ox <= 1; ox++) {
      float x0 = ox * WORLD, z0 = oz * WORLD;
      float dx = std::max(std::max(x0 - eye.x, eye.x - (x0 + WORLD)), 0.0f);
      float dz = std::max(std::max(z0 - eye.z, eye.z - (z0 + WORLD)), 0.0f);
      if (len2d(dx, dz) < fog + 20) g_frame.tiles.push_back({x0, z0});
    }

  for (int i = 0; i < NPLAYERS; i++) drawTower(P[i]);
  for (int i = 0; i < NPLAYERS; i++) {
    if (!P[i].alive) continue;
    bool self = i == 0;
    if (self && menuCam) continue;
    if (!self || g_thirdPerson) drawMenace(P[i]);
  }
  // the sea (overground) / lava lake (underground): one opaque surface, nothing below it is ever seen
  if (!g_cave) {
    Col wc = hexc(0x3c5e8b);
    float e = 1000, y = g_sea;
    V3 n = v3(0, 1, 0);
    V3 a = v3(eye.x - e, y, eye.z - e), b = v3(eye.x + e, y, eye.z - e), c = v3(eye.x + e, y, eye.z + e), d = v3(eye.x - e, y, eye.z + e);
    pushV(VOp, a, n, -1, -1, wc); pushV(VOp, b, n, -1, -1, wc); pushV(VOp, c, n, -1, -1, wc);
    pushV(VOp, a, n, -1, -1, wc); pushV(VOp, c, n, -1, -1, wc); pushV(VOp, d, n, -1, -1, wc);
  } else {
    // glowing, slowly churning lava: unlit, coloured per vertex from drifting noise
    const int N = 80;  // 320 m across: reaches past the cave fog
    const float Q = 4.0f;
    float bx = floorf(eye.x / Q) * Q - N * Q / 2, bz = floorf(eye.z / Q) * Q - N * Q / 2;
    static Col lc[N + 1][N + 1];
    for (int j = 0; j <= N; j++)
      for (int i = 0; i <= N; i++) {
        float x = bx + i * Q, z = bz + j * Q;
        float u = vnoise(x * 0.06f + g_time * 0.15f, z * 0.06f, 41) * 0.6f + vnoise(x * 0.17f, z * 0.17f - g_time * 0.25f, 42) * 0.4f;
        float hot = sstep(0.35f, 0.75f, u);
        lc[j][i] = cmix(hexc(0x752438), cmix(hexc(0xcf573c), hexc(0xe8c170), sstep(0.7f, 1, hot)), hot);
      }
    V3 n0 = v3(0, 0, 0);
    float y = g_sea;
    for (int j = 0; j < N; j++)
      for (int i = 0; i < N; i++) {
        V3 a = v3(bx + i * Q, y, bz + j * Q), b = a + v3(Q, 0, 0), c = a + v3(Q, 0, Q), d = a + v3(0, 0, Q);
        pushV(VOp, a, n0, -1, -1, lc[j][i]); pushV(VOp, b, n0, -1, -1, lc[j][i + 1]); pushV(VOp, c, n0, -1, -1, lc[j + 1][i + 1]);
        pushV(VOp, a, n0, -1, -1, lc[j][i]); pushV(VOp, c, n0, -1, -1, lc[j + 1][i + 1]); pushV(VOp, d, n0, -1, -1, lc[j + 1][i]);
      }
  }
  if (g_state == ST_PLAY && me.alive) {
    if (g_aimOk) {
      if (me.spell == SP_RAISE || me.spell == SP_LOWER)
        groundRing(g_aimHit, g_brush, me.spell == SP_RAISE ? rgba(0.4f, 1, 0.4f, -0.8f) : rgba(1, 0.6f, 0.2f, -0.8f), g_aimLayer);
      if (me.spell == SP_METEOR) {
        groundRing(g_aimHit, CR_R, rgba(1, 0.4f, 0.1f, -0.8f), g_aimLayer);
        groundRing(g_aimHit, CR_BOWL * 0.4f, rgba(1, 0.4f, 0.1f, -0.5f), g_aimLayer);
      }
    }
    if (me.spell == SP_QUAKE) {
      V3 d = v3(sinf(me.yaw), 0, cosf(me.yaw)), side = v3(d.z, 0, -d.x);
      V3 a = ne(me.pos) + d * 3.0f, b = a + d * QK_LEN;
      groundLine(a + side * QK_R, b + side * QK_R, 0.3f, rgba(1, 0.7f, 0.3f, -0.6f));
      groundLine(a - side * QK_R, b - side * QK_R, 0.3f, rgba(1, 0.7f, 0.3f, -0.6f));
    }
  }
  // sheep: 2D billboards, flipped to face the way they walk
  for (auto& sh : g_sheep) {
    if (!sh.alive) continue;
    V3 p = ne(sh.pos);
    V3 d = p - g_eye;
    if (d.x * d.x + d.z * d.z > 200 * 200) continue;
    Spr sp = ((int)sh.walk & 1) ? SPR_SHEEP1 : SPR_SHEEP0;
    if (sh.face < 0) std::swap(sp.u0, sp.u1);
    V3 rh = norm(v3(g_camR.x, 0, g_camR.z));
    spriteQuad(VOp, p + v3(0, 0.68f, 0), rh * 0.9f, v3(0, 0.9f, 0), sp, rgba(1, 1, 1));
  }
  // mana balls: gold until painted, then in the painter's colour
  for (auto& b : g_balls) {
    if (!b.alive) continue;
    V3 p = ne(b.pos);
    V3 d = p - g_eye;
    if (d.x * d.x + d.z * d.z > 220 * 220) continue;
    Col c = b.owner >= 0 ? P[b.owner].col : hexc(0xe8c170);
    if (b.flash > 0) c = cmix(c, rgba(1, 1, 1), b.flash);
    float bob = 0.04f * fabsf(sinf(b.spin * 2));
    // a quick twinkle on the surface every so often
    float tw = sinf(g_time * 2.3f + b.uid * 1.7f);
    if (tw > 0.97f) spriteQuad(VTr, p - g_fwd * (BALL_R * 1.1f) + g_camR * (BALL_R * 0.35f) + g_camU * (BALL_R * 0.4f), g_camR * 0.35f, g_camU * 0.35f, SPR_STAR, rgba(1, 1, 0.85f, -(tw - 0.97f) * 33));
    spriteQuad(VOp, p + v3(0, bob, 0), g_camR * BALL_R, g_camU * BALL_R, SPR_BALL, c);
    spriteQuad(VTr, p, g_camR * (BALL_R * 2.2f), g_camU * (BALL_R * 2.2f), SPR_GLOW, calpha(c, -0.35f));
  }
  // embers glowing in scorched ground, flickering, dimming as they cool
  for (auto& e : g_embers) {
    V3 p = ne(emberPos(e));
    V3 d = p - g_eye;
    if (d.x * d.x + d.z * d.z > 160 * 160) continue;
    float heat = 1 - e.t / e.life;
    float flick = 0.7f + 0.3f * sinf(g_time * 7 + e.ph) * sinf(g_time * 3.1f + e.ph * 2);
    float a = heat * flick;
    float r = e.size * (0.6f + 0.4f * heat);
    spriteQuad(VTr, p, g_camR * r * 2.2f, g_camU * r * 2.2f, SPR_GLOW, rgba(1, 0.32f, 0.05f, -0.55f * a));
    spriteQuad(VTr, p, g_camR * r * 0.6f, g_camU * r * 0.6f, SPR_GLOW, rgba(1, 0.8f, 0.4f, -0.9f * a));
  }
  // the casting hand: a small glow at the lower right that flares when a spell leaves it
  for (int i = 0; i < NPLAYERS; i++) {
    const Player& pl = P[i];
    if (!pl.alive || (i == 0 && g_state != ST_PLAY)) continue;
    if (i != 0 && pl.handT <= 0) continue;
    bool earth = pl.spell != SP_FIRE;
    Col hc = earth ? LAND_COL : rgba(1, 0.5f, 0.15f, -0.8f);
    float f = clampf(pl.handT / 0.2f, 0, 1);
    float r = (i == 0 ? 0.07f : 0.4f) + f * (i == 0 ? 0.22f : 0.9f);
    V3 hp = handPos(i);
    spriteQuad(VTr, ne(hp), g_camR * r, g_camU * r, SPR_GLOW, calpha(hc, -(0.45f + 0.5f * f)));
  }
  for (auto& pr : g_proj) {
    V3 p = ne(pr.pos);
    if (pr.kind == 2) {
      Col c = P[pr.owner].col;
      spriteQuad(VTr, p, g_camR * 1.8f, g_camU * 1.8f, SPR_GLOW, calpha(c, -0.9f));
      spriteQuad(VTr, p, g_camR * 0.6f, g_camU * 0.6f, SPR_GLOW, rgba(1, 1, 1, -1));
    } else if (pr.kind == 0) {
      float s = 0.9f + 0.15f * sinf(g_time * 40 + pr.age * 13);
      spriteQuad(VTr, p, g_camR * (2.2f * s), g_camU * (2.2f * s), SPR_GLOW, rgba(1, 0.4f, 0.1f, -0.7f));
      spriteQuad(VTr, p, g_camR * (1.0f * s), g_camU * (1.0f * s), SPR_FIRE, rgba(1, 1, 1, -1));
    } else {
      spriteQuad(VOp, p, g_camR * 1.8f, g_camU * 1.8f, SPR_ROCK, rgba(1, 1, 1));
      spriteQuad(VTr, p, g_camR * 4.0f, g_camU * 4.0f, SPR_GLOW, rgba(1, 0.45f, 0.1f, -0.8f));
    }
  }
  for (auto& q : g_parts) {
    float t = q.age / q.life, sz = lerpf(q.s0, q.s1, t);
    float fade = 1 - t;
    V3 p = ne(q.p);
    if (q.spr.u0 == SPR_ROCK.u0) { spriteQuad(VOp, p, g_camR * sz, g_camU * sz, q.spr, q.col); continue; }
    Col c = q.col;
    c.a = q.add ? -fabsf(q.col.a) * fade : q.col.a * fade;
    spriteQuad(VTr, p, g_camR * sz, g_camU * sz, q.spr, c);
  }
  if (g_state == ST_MENU || g_state == ST_PAUSE) drawMenu();
  else drawHud();
  buildSky();

  g_frame.vp = g_vp; g_frame.eye = eye; g_frame.fog = fog; g_frame.time = g_time;
  g_frame.fogc = g_cave ? hexc(0x090a14) : hexc(0xa4dddb);  // horizon colour of the skybox
  g_frame.lamp = g_cave;
}
