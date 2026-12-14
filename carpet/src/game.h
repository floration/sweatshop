// Players on carpets, spells, homing fireballs, bots, and drawing of the world + HUD.
#pragma once
#include "terrain.h"
#include "audio.h"

// ---------- tuning ----------
static const int NPLAYERS = 6;
static const float HOVER = 2.0f;        // carpet height above land / sea
static const float EYE = 1.5f;          // eye above the carpet
static const float SPEED = 34.0f;       // fast
static const float MOVE_ACCEL = 140.0f;
static const float GRAV = 7.0f;         // low gravity
static const float JUMPV = 9.0f;
static const float MAXHP = 100, MAXMANA = 100;
static const float FIRE_CD = 0.12f, FIRE_DMG = 10;
static const float WIN_KILLS = 20;

enum { SP_FIRE, SP_RAISE, SP_LOWER, SP_METEOR, SP_QUAKE, SP_COUNT };
static const char* SPELL_NAME[SP_COUNT] = {"Fireball", "Raise Land", "Lower Land", "Meteor", "Earthquake"};
static const float SPELL_CD[SP_COUNT] = {FIRE_CD, 0, 0, 1.2f, 3.0f};
static const float SPELL_MANA[SP_COUNT] = {0, 22, 22, 30, 45};  // raise / lower: per second

struct Input {
  bool key[256] = {}, pressed[256] = {};
  bool lmb = false, rmb = false, lmbPressed = false;
  float mdx = 0, mdy = 0;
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
  bool alive = true, grounded = false;
  float respawnT = 0;
  float cd[SP_COUNT] = {};
  int spell = SP_FIRE;
  int kills = 0, deaths = 0;
  float bank = 0, hitFlash = 0, camY = 0;
  int tcx = 0, tcz = 0;  // tower cell
  int killedBy = -1;
  // bot brain
  int target = -1;
  float think = 0, aimErr = 0, strafe = 1, los = 0;
  V3 wander = {0, 0, 0};
  int lastHurtBy = -1;
  float hurtT = 0;
};

struct Proj {
  int kind;  // 0 fireball, 1 meteor
  int owner, target;
  V3 pos, vel;
  float age, life;
  V3 goal;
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
  int kind;  // 0 crater, 1 earthquake
  int owner;
  V3 a, dir;
  float t, dur, len;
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

static const char* BOT_NAMES[NPLAYERS] = {"You", "Morgana", "Zoltan", "Ignis", "Vesper", "Grimble"};
static const Col COLORS[NPLAYERS] = {{0.25f, 0.55f, 1.0f, 1}, {1.0f, 0.22f, 0.2f, 1}, {1.0f, 0.85f, 0.15f, 1},
                                     {0.3f, 0.9f, 0.35f, 1},  {0.72f, 0.35f, 1.0f, 1}, {1.0f, 0.55f, 0.1f, 1}};

static V3 fwdOf(float yaw, float pitch) { return v3(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); }
static V3 towerBase(const Player& p) { return v3((p.tcx + 0.5f) * CS, 0, (p.tcz + 0.5f) * CS); }
static float towerFloor(const Player& p) {
  float x0 = p.tcx * CS, z0 = p.tcz * CS;
  float m = std::min(std::min(groundAt(x0, z0), groundAt(x0 + CS - 0.01f, z0)), std::min(groundAt(x0, z0 + CS - 0.01f), groundAt(x0 + CS - 0.01f, z0 + CS - 0.01f)));
  return m - 2.0f;
}
static float towerTop(const Player& p) { return std::max(groundAt((p.tcx + 0.5f) * CS, (p.tcz + 0.5f) * CS), SEA) + 24.0f; }
static V3 chest(const Player& p) { return p.pos + v3(0, 1.1f, 0); }

static float hearVol(V3 at, float base) {
  float d = len(at - g_eye);
  return base * clampf(1 - d / 260.0f, 0, 1);
}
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
  V3 b = towerBase(p);
  float a = frange(0, 2 * PI);
  p.pos = v3(b.x + sinf(a) * 7, 0, b.z + cosf(a) * 7);
  p.pos.y = floorAt(p.pos.x, p.pos.z) + HOVER;
  p.camY = p.pos.y;
  p.vx = p.vz = p.vy = 0;
  p.hp = MAXHP; p.mana = MAXMANA; p.alive = true;
  p.yaw = atan2f(WORLD * 0.5f - p.pos.x, WORLD * 0.5f - p.pos.z);
  p.pitch = 0;
  for (float& c : p.cd) c = 0;
  p.target = -1;
}

static void damage(int victim, int attacker, float amt) {
  Player& v = P[victim];
  if (!v.alive || g_winner >= 0) return;
  v.hp -= amt;
  v.hitFlash = 1;
  v.lastHurtBy = attacker; v.hurtT = 3;
  if (victim == 0) g_shake = std::max(g_shake, 0.25f);
  if (attacker == 0 && victim != 0) playSnd(S_HIT, 0.5f, frange(0.9f, 1.1f));
  else playSnd(S_HIT, hearVol(v.pos, 0.35f));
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
      if (P[attacker].kills >= WIN_KILLS) { g_winner = attacker; g_winT = 7; }
    } else {
      s = std::string(v.name) + " fell";
    }
    addFeed(s, attacker >= 0 ? P[attacker].col : rgba(1, 1, 1));
  }
}

// Doom-style: only the horizontal angle matters. Returns the enemy closest to the aim line inside the cone.
static int findTarget(int me, float yaw) {
  int best = -1; float bestD = 1e9f;
  const Player& m = P[me];
  for (int i = 0; i < NPLAYERS; i++) {
    if (i == me || !P[i].alive) continue;
    float dx = P[i].pos.x - m.pos.x, dz = P[i].pos.z - m.pos.z, d = len2d(dx, dz);
    if (d > 240 || d < 0.5f) continue;
    float diff = fabsf(wrapAng(atan2f(dx, dz) - yaw));
    float allow = std::max(4.0f * PI / 180, atanf(2.4f / d));
    if (diff < allow && diff < bestD) { bestD = diff; best = i; }
  }
  return best;
}

static void castFireball(int i) {
  Player& p = P[i];
  int t = findTarget(i, p.yaw);
  V3 f = fwdOf(p.yaw, p.pitch);
  Proj pr = {};
  pr.kind = 0; pr.owner = i; pr.target = t;
  pr.pos = p.pos + v3(0, 1.3f, 0) + v3(sinf(p.yaw), 0, cosf(p.yaw)) * 1.2f;
  if (t >= 0) {
    V3 to = norm(chest(P[t]) - pr.pos);
    pr.vel = norm(f * 0.5f + to * 0.5f) * 90.0f;
  } else pr.vel = f * 110.0f;
  pr.life = t >= 0 ? 30.0f : 2.5f;
  g_proj.push_back(pr);
  p.cd[SP_FIRE] = i == 0 ? FIRE_CD : FIRE_CD * 1.9f;
  playSnd(S_FIRE, hearVol(p.pos, i == 0 ? 0.35f : 0.4f), frange(0.9f, 1.15f));
}

static void castMeteor(int i, V3 goal) {
  Player& p = P[i];
  if (p.mana < SPELL_MANA[SP_METEOR] || p.cd[SP_METEOR] > 0) return;
  p.mana -= SPELL_MANA[SP_METEOR]; p.cd[SP_METEOR] = SPELL_CD[SP_METEOR];
  Proj pr = {};
  pr.kind = 1; pr.owner = i; pr.target = -1;
  pr.pos = p.pos + v3(0, 3, 0);
  float d = len(goal - pr.pos);
  float T = clampf(d / 55.0f, 0.7f, 2.2f);
  V3 g = v3(0, -30, 0);
  pr.vel = (goal - pr.pos) * (1 / T) - g * (0.5f * T);
  pr.life = T; pr.goal = goal;
  g_proj.push_back(pr);
  playSnd(S_WHOOSH, hearVol(p.pos, 0.5f));
}

static void castQuake(int i) {
  Player& p = P[i];
  if (p.mana < SPELL_MANA[SP_QUAKE] || p.cd[SP_QUAKE] > 0) return;
  p.mana -= SPELL_MANA[SP_QUAKE]; p.cd[SP_QUAKE] = SPELL_CD[SP_QUAKE];
  TEff e = {};
  e.kind = 1; e.owner = i;
  e.dir = v3(sinf(p.yaw), 0, cosf(p.yaw));
  e.a = p.pos + e.dir * 5.0f; e.a.y = 0;
  e.len = 95; e.dur = e.len / 110.0f + 0.4f;
  g_teff.push_back(e);
  playSnd(S_QUAKE, hearVol(p.pos, 0.9f));
  playSnd(S_CAST, hearVol(p.pos, 0.4f), 0.7f);
}

// ---- terrain effect shapes (cumulative height change at time t) ----
static const float CR_R = 13, CR_BOWL = 8.5f, CR_D = 7, CR_RIM = 2.6f;
static float craterShape(float r) {
  float bowl = r < CR_BOWL ? -CR_D * (1 - (r / CR_BOWL) * (r / CR_BOWL)) : 0;
  float rim = CR_RIM * expf(-((r - CR_BOWL) / 2.4f) * ((r - CR_BOWL) / 2.4f)) * (1 - sstep(CR_R * 0.72f, CR_R, r));
  return bowl + rim;
}
static const float QK_HW = 2.4f, QK_D = 13, QK_SPEED = 110;
static float quakeShape(const TEff& e, float x, float z, float t) {
  float rx = x - e.a.x, rz = z - e.a.z;
  float s = rx * e.dir.x + rz * e.dir.z;
  float d = fabsf(rx * e.dir.z - rz * e.dir.x);
  if (s < -3 || s > e.len + 3 || d > QK_HW + 1) return 0;
  float endF = sstep(-1, 5, s) * (1 - sstep(e.len - 7, e.len + 1, s));
  float prog = smooth01((t * QK_SPEED - s) / 12.0f);
  float wall = 1 - sstep(QK_HW - 0.35f, QK_HW + 0.35f, d);
  return -QK_D * wall * endF * prog;
}
static float effShape(const TEff& e, float x, float z, float t) {
  if (e.kind == 0) return craterShape(len2d(x - e.a.x, z - e.a.z)) * smooth01(t / e.dur);
  return quakeShape(e, x, z, t);
}
static float effDist(const TEff& e, float x, float z) {
  if (e.kind == 0) return len2d(x - e.a.x, z - e.a.z) - CR_R;
  float rx = x - e.a.x, rz = z - e.a.z;
  float s = clampf(rx * e.dir.x + rz * e.dir.z, -3, e.len + 3);
  float px = e.a.x + e.dir.x * s, pz = e.a.z + e.dir.z * s;
  return len2d(x - px, z - pz) - (QK_HW + 1);
}
static void effBounds(const TEff& e, float& x0, float& z0, float& x1, float& z1) {
  if (e.kind == 0) { x0 = e.a.x - CR_R; x1 = e.a.x + CR_R; z0 = e.a.z - CR_R; z1 = e.a.z + CR_R; return; }
  V3 b = e.a + e.dir * e.len;
  x0 = std::min(e.a.x, b.x) - 6; x1 = std::max(e.a.x, b.x) + 6;
  z0 = std::min(e.a.z, b.z) - 6; z1 = std::max(e.a.z, b.z) + 6;
}

static void meteorImpact(const Proj& pr) {
  V3 at = pr.pos;
  TEff e = {};
  e.kind = 0; e.owner = pr.owner; e.a = v3(at.x, 0, at.z); e.dur = 0.45f;
  g_teff.push_back(e);
  playSnd(S_BOOM, hearVol(at, 1.0f));
  float dEye = len(at - g_eye);
  g_shake = std::max(g_shake, clampf(1 - dEye / 120, 0, 1) * 0.9f);
  burst(at + v3(0, 1, 0), 70, rgba(1, 0.6f, 0.2f), 28, 3.0f, 1.0f);
  for (int k = 0; k < 30; k++)
    spawnPart(at + v3(frange(-4, 4), 1, frange(-4, 4)), v3(frange(-6, 6), frange(4, 14), frange(-6, 6)), frange(1.5f, 3), 3, 7,
              rgba(0.35f, 0.3f, 0.27f, 0.6f), SPR_SMOKE, false, 2);
  for (int k = 0; k < 24; k++)
    spawnPart(at, v3(frange(-15, 15), frange(10, 25), frange(-15, 15)), frange(1, 2), 0.7f, 0.5f, rgba(1, 1, 1, 1), SPR_ROCK, false, 25);
  for (int i = 0; i < NPLAYERS; i++) {
    if (!P[i].alive) continue;
    float d = len(P[i].pos - at);
    if (d < 11) damage(i, pr.owner, 15 + 25 * (1 - d / 11));
  }
}

static void startEdit(TEff& e) {
  float x0, z0, x1, z1;
  effBounds(e, x0, z0, x1, z1);
  int need = e.kind == 0 ? 4 : 8;
  terrainEdit(x0, z0, x1, z1, need, [&](float x, float z) { return effDist(e, x, z); }, [](float, float) { return 0.0f; });
}

static void updateEffects(float dt) {
  for (size_t k = 0; k < g_teff.size();) {
    TEff& e = g_teff[k];
    if (e.t == 0) startEdit(e);
    float t0 = e.t, t1 = std::min(e.dur, e.t + dt);
    float x0, z0, x1, z1;
    effBounds(e, x0, z0, x1, z1);
    int need = e.kind == 0 ? 4 : 8;
    terrainEdit(x0, z0, x1, z1, need, [&](float x, float z) { return effDist(e, x, z); },
                [&](float x, float z) { return effShape(e, x, z, t1) - effShape(e, x, z, t0); });
    e.t = t1 + 1e-6f;
    if (e.kind == 1) {
      // the crack front: dust, rocks, and it hurts whoever is over it
      float front = t1 * QK_SPEED;
      if (front < e.len) {
        V3 fp = e.a + e.dir * front;
        fp.y = groundAt(fp.x, fp.z);
        for (int q = 0; q < 3; q++)
          spawnPart(fp + v3(frange(-2, 2), 0.5f, frange(-2, 2)), v3(frange(-3, 3), frange(5, 12), frange(-3, 3)), frange(1, 2), 2, 5,
                    rgba(0.45f, 0.38f, 0.3f, 0.55f), SPR_SMOKE, false, 3);
        if (irand(2) == 0) spawnPart(fp, v3(frange(-6, 6), frange(8, 18), frange(-6, 6)), 1.4f, 0.5f, 0.4f, rgba(1, 1, 1, 1), SPR_ROCK, false, 25);
        float dEye = len(fp - g_eye);
        g_shake = std::max(g_shake, clampf(1 - dEye / 90, 0, 1) * 0.5f);
      }
      for (int i = 0; i < NPLAYERS; i++) {
        if (e.hit[i] || !P[i].alive || i == e.owner) continue;
        float rx = P[i].pos.x - e.a.x, rz = P[i].pos.z - e.a.z;
        float s = rx * e.dir.x + rz * e.dir.z, d = fabsf(rx * e.dir.z - rz * e.dir.x);
        if (s > -2 && s < std::min(front, e.len + 2) && d < QK_HW + 3.5f) { e.hit[i] = true; damage(i, e.owner, 25); }
      }
    }
    if (t1 >= e.dur) { g_teff[k] = g_teff.back(); g_teff.pop_back(); }
    else k++;
  }
}

// continuous raise / lower at a point
static void landBrush(int i, V3 at, float dir, float dt) {
  Player& p = P[i];
  float cost = SPELL_MANA[SP_RAISE] * dt;
  if (p.mana < cost) return;
  p.mana -= cost;
  float R = g_brush;
  if (i != 0) R = 7;
  int need = R < 5 ? 8 : R < 9 ? 4 : 2;
  float rate = 10.0f * dir * dt;
  terrainEdit(at.x - R, at.z - R, at.x + R, at.z + R, need, [&](float x, float z) { return len2d(x - at.x, z - at.z) - R; },
              [&](float x, float z) {
                float r = len2d(x - at.x, z - at.z);
                if (r >= R) return 0.0f;
                return rate * (1 - sstep(R * 0.45f, R, r));  // mesa: flat top, steep sides
              });
  if (g_time - g_grindT > 0.18f && i == 0) { g_grindT = g_time; playSnd(S_RAISE, 0.4f, dir > 0 ? 1.0f : 0.8f); }
  if (irand(3) == 0)
    spawnPart(v3(at.x + frange(-R, R) * 0.7f, groundAt(at.x, at.z), at.z + frange(-R, R) * 0.7f), v3(0, frange(2, 5), 0), 1.2f, 1.5f, 3.5f,
              rgba(0.5f, 0.42f, 0.32f, 0.45f), SPR_SMOKE, false, 0);
}

// ---------- movement ----------
static void movePlayer(int i, float fwdIn, float rightIn, bool jump, float dt) {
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
  p.pos.x = clampf(p.pos.x + p.vx * dt, 3, WORLD - 3);
  p.pos.z = clampf(p.pos.z + p.vz * dt, 3, WORLD - 3);
  // towers are solid
  for (int t = 0; t < NPLAYERS; t++) {
    float x0 = P[t].tcx * CS - 0.9f, x1 = (P[t].tcx + 1) * CS + 0.9f, z0 = P[t].tcz * CS - 0.9f, z1 = (P[t].tcz + 1) * CS + 0.9f;
    if (p.pos.x > x0 && p.pos.x < x1 && p.pos.z > z0 && p.pos.z < z1 && p.pos.y < towerTop(P[t])) {
      float pl = p.pos.x - x0, pr = x1 - p.pos.x, pu = p.pos.z - z0, pd = z1 - p.pos.z;
      float m = std::min(std::min(pl, pr), std::min(pu, pd));
      if (m == pl) p.pos.x = x0; else if (m == pr) p.pos.x = x1; else if (m == pu) p.pos.z = z0; else p.pos.z = z1;
    }
  }
  // vertical: touching the ground = you ride it (and never keep upward speed from a slope);
  // off the ground = drift down slowly
  float fl = floorAt(p.pos.x, p.pos.z) + HOVER;
  if (jump && p.grounded) { p.vy = JUMPV; p.grounded = false; if (i == 0) playSnd(S_JUMP, 0.35f); }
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
  // camera follows smoothly (fast going up, so you never see through a rising hill)
  float k = 1 - expf(-dt * (p.pos.y > p.camY ? 22.0f : 14.0f));
  p.camY += (p.pos.y - p.camY) * k;
  if (p.camY < p.pos.y - 3) p.camY = p.pos.y - 3;
  // carpet banks into turns / strafes
  float side = (-cy * p.vx + sy * p.vz) / SPEED;
  p.bank += (side * 0.35f - p.bank) * (1 - expf(-dt * 6));
}

static void updateBot(int i, float dt) {
  Player& p = P[i];
  p.think -= dt;
  if (p.think <= 0) {
    p.think = frange(0.25f, 0.6f);
    int best = -1; float bd = 1e9f;
    for (int j = 0; j < NPLAYERS; j++) {
      if (j == i || !P[j].alive) continue;
      float d = len(P[j].pos - p.pos);
      if (j == p.lastHurtBy && p.hurtT > 0) d *= 0.4f;
      if (d < bd) { bd = d; best = j; }
    }
    p.target = bd < 170 ? best : -1;
    p.aimErr = frange(-0.09f, 0.09f);
    if (irand(5) == 0) p.strafe = -p.strafe;
    if (p.target < 0 && (irand(4) == 0 || len2d(p.wander.x - p.pos.x, p.wander.z - p.pos.z) < 15))
      p.wander = v3(frange(40, WORLD - 40), 0, frange(40, WORLD - 40));
    p.los = 0;
    if (p.target >= 0) {
      V3 e = chest(p), t = chest(P[p.target]), d = t - e, hit;
      float L = len(d);
      p.los = (!terrainRay(e, d * (1 / L), L - 1, hit)) ? 1.0f : 0.0f;
    }
  }
  p.hurtT -= dt;
  float fwdIn = 0, rightIn = 0;
  bool retreat = p.hp < 30;
  V3 goal = p.wander;
  if (p.target >= 0 && P[p.target].alive) {
    Player& t = P[p.target];
    float dx = t.pos.x - p.pos.x, dz = t.pos.z - p.pos.z, d = len2d(dx, dz);
    float want = atan2f(dx, dz) + p.aimErr * std::min(1.0f, 30 / std::max(d, 1.0f));
    float diff = wrapAng(want - p.yaw);
    p.yaw += clampf(diff, -3.2f * dt, 3.2f * dt);
    p.pitch = atan2f(t.pos.y - p.pos.y, d);
    if (!retreat) {
      fwdIn = d > 50 ? 1 : d < 22 ? -0.7f : 0.15f;
      rightIn = p.strafe * 0.8f;
    }
    if (p.los > 0 && p.cd[SP_FIRE] <= 0 && findTarget(i, p.yaw) >= 0) castFireball(i);
    if (p.los > 0 && d > 25 && d < 120 && frand() < dt * 0.22f) {
      float T = clampf(d / 55.0f, 0.7f, 2.2f) * 0.6f;
      V3 g = v3(t.pos.x + t.vx * T, 0, t.pos.z + t.vz * T);
      g.y = floorAt(g.x, g.z);
      castMeteor(i, g);
    }
    if (d < 75 && fabsf(diff) < 0.1f && frand() < dt * 0.12f) castQuake(i);
    if (retreat) goal = towerBase(p);
    else goal = v3(-1, 0, -1);
  }
  if (goal.x >= 0) {
    float dx = goal.x - p.pos.x, dz = goal.z - p.pos.z;
    float gy = atan2f(dx, dz);
    if (p.target < 0 || !P[p.target].alive) {
      p.yaw += clampf(wrapAng(gy - p.yaw), -2.5f * dt, 2.5f * dt);
      p.pitch = 0;
      fwdIn = 1;
    } else {
      // keep facing the enemy while backing to the tower: move in tower direction relative to yaw
      float rel = wrapAng(gy - p.yaw);
      fwdIn = cosf(rel); rightIn = -sinf(rel);
    }
    // a bot with spare mana at home builds a little hill next to its tower
    if (len2d(dx, dz) < 12 && p.mana > 90 && frand() < dt * 0.05f) {
      V3 at = towerBase(p) + v3(frange(-14, 14), 0, frange(-14, 14));
      for (int k = 0; k < 20; k++) landBrush(i, at, 1, 0.05f);
    }
  }
  bool jump = p.grounded && frand() < dt * 0.4f;
  movePlayer(i, fwdIn, rightIn, jump, dt);
}

static void resetMatch() {
  g_seed = g_seed * 1664525u + 1013904223u;
  terrainGenerate(g_seed);
  g_proj.clear(); g_parts.clear(); g_teff.clear(); g_feed.clear();
  for (int i = 0; i < NPLAYERS; i++) {
    Player& p = P[i];
    p.bot = i != 0;
    p.name = BOT_NAMES[i];
    p.col = COLORS[i];
    p.kills = p.deaths = 0;
    float a = i * 2 * PI / NPLAYERS + 0.4f;
    float x = WORLD * 0.5f + sinf(a) * 125, z = WORLD * 0.5f + cosf(a) * 125;
    p.tcx = (int)(x / CS); p.tcz = (int)(z / CS);
    float h = std::max(groundAt(x, z), 3.0f);
    flattenPad((p.tcx + 0.5f) * CS, (p.tcz + 0.5f) * CS, 6, h);
    respawn(i);
  }
  g_winner = -1;
}

static void gameInit() {
  g_seed = GetTickCount() | 1;
  resetMatch();
}

// ---------- update ----------
static V3 g_aimHit;
static bool g_aimOk = false;

static void gameUpdate(Input& in, float dt) {
  g_time += dt;
  g_helpT -= dt;
  g_shake = std::max(0.0f, g_shake - dt * 1.5f);
  if (g_winner >= 0) {
    g_winT -= dt;
    if (g_winT <= 0) resetMatch();
  }
  Player& me = P[0];
  if (in.pressed['V']) g_thirdPerson = !g_thirdPerson;
  g_showScores = in.key[VK_TAB];
  for (int k = 0; k < SP_COUNT; k++)
    if (in.pressed['1' + k]) { me.spell = k; playSnd(S_CAST, 0.15f, 1.5f); }
  if (in.wheel) {
    if (me.spell == SP_RAISE || me.spell == SP_LOWER) g_brush = clampf(g_brush + in.wheel, 3, 14);
    else me.spell = (me.spell - in.wheel + SP_COUNT * 10) % SP_COUNT;
  }

  // players
  for (int i = 0; i < NPLAYERS; i++) {
    Player& p = P[i];
    for (float& c : p.cd) c = std::max(0.0f, c - dt);
    p.hitFlash = std::max(0.0f, p.hitFlash - dt * 4);
    if (!p.alive) {
      p.respawnT -= dt;
      if (p.respawnT <= 0) respawn(i);
      continue;
    }
    // regen, faster at your own tower
    V3 tb = towerBase(p);
    bool home = len2d(tb.x - p.pos.x, tb.z - p.pos.z) < 22;
    p.mana = std::min(MAXMANA, p.mana + dt * (home ? 40.0f : 13.0f));
    if (home) p.hp = std::min(MAXHP, p.hp + dt * 12);
    if (p.bot) { updateBot(i, dt); continue; }
    // human
    p.yaw -= in.mdx * 0.0022f;
    p.pitch = clampf(p.pitch - in.mdy * 0.0022f, -1.35f, 1.35f);
    p.yaw = wrapAng(p.yaw);
    float f = (in.key['W'] || in.key[VK_UP] ? 1.0f : 0.0f) - (in.key['S'] || in.key[VK_DOWN] ? 1.0f : 0.0f);
    float r = (in.key['D'] || in.key[VK_RIGHT] ? 1.0f : 0.0f) - (in.key['A'] || in.key[VK_LEFT] ? 1.0f : 0.0f);
    movePlayer(i, f, r, in.key[VK_SPACE], dt);
  }

  // aim point on the ground (for land spells), from the eye along the view
  {
    V3 eye = v3(me.pos.x, me.camY + EYE, me.pos.z);
    g_aimOk = me.alive && terrainRay(eye, fwdOf(me.yaw, me.pitch), 260, g_aimHit);
  }
  // casting
  if (me.alive && g_winner < 0) {
    if (in.rmb && me.cd[SP_FIRE] <= 0) castFireball(0);
    if (in.lmb) {
      switch (me.spell) {
        case SP_FIRE: if (me.cd[SP_FIRE] <= 0) castFireball(0); break;
        case SP_RAISE: if (g_aimOk) landBrush(0, g_aimHit, 1, dt); break;
        case SP_LOWER: if (g_aimOk) landBrush(0, g_aimHit, -1, dt); break;
        case SP_METEOR: if (g_aimOk && in.lmbPressed) castMeteor(0, g_aimHit); break;
        case SP_QUAKE: if (in.lmbPressed) castQuake(0); break;
      }
    }
  }

  // projectiles
  for (size_t k = 0; k < g_proj.size();) {
    Proj& pr = g_proj[k];
    pr.age += dt;
    if (pr.kind == 0) {
      if (pr.target >= 0) {
        Player& t = P[pr.target];
        if (!t.alive) { pr.dead = true; burst(pr.pos, 8, rgba(1, 0.5f, 0.2f), 6, 0.8f, 0.4f); }
        else {
          V3 to = chest(t) - pr.pos;
          float d = len(to);
          float spd = 90 + pr.age * 140;  // keeps accelerating: nothing outruns it
          if (d < spd * dt + 1.2f) {
            pr.dead = true;
            burst(chest(t), 14, rgba(1, 0.55f, 0.2f), 9, 1.0f, 0.4f);
            damage(pr.target, pr.owner, FIRE_DMG);
          } else {
            V3 cur = norm(pr.vel), want = to * (1 / d);
            float turn = pr.age > 0.35f ? 1.0f : clampf(dt * 9 + pr.age * 2, 0, 1);
            pr.vel = norm(lerpv(cur, want, turn)) * spd;
            pr.pos += pr.vel * dt;  // goes through hills, towers, everything
          }
        }
      } else {
        pr.pos += pr.vel * dt;
        if (pr.age > pr.life || pr.pos.y < floorAt(pr.pos.x, pr.pos.z)) {
          pr.dead = true;
          burst(pr.pos, 10, rgba(1, 0.5f, 0.2f), 7, 0.9f, 0.5f);
        }
      }
      if (!pr.dead && irand(2) == 0) spawnPart(pr.pos, v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)), 0.3f, 0.9f, 0.2f, rgba(1, 0.45f, 0.1f), SPR_FIRE, true);
    } else {
      pr.vel.y -= 30 * dt;
      pr.pos += pr.vel * dt;
      if (pr.age >= pr.life || (pr.age > 0.2f && pr.pos.y <= floorAt(pr.pos.x, pr.pos.z))) {
        pr.pos.y = floorAt(pr.pos.x, pr.pos.z);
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

  // particles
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
static void drawTower(const Player& p) {
  float x0 = p.tcx * CS, z0 = p.tcz * CS;
  float base = towerFloor(p);
  float top = towerTop(p) - 4;
  V3 c = v3(x0 + CS * 0.5f, 0, z0 + CS * 0.5f);
  Col stone = rgba(0.82f, 0.79f, 0.72f);
  auto ring = [&](float y, float half, V3* o) {
    o[0] = v3(c.x - half, y, c.z - half); o[1] = v3(c.x + half, y, c.z - half);
    o[2] = v3(c.x + half, y, c.z + half); o[3] = v3(c.x - half, y, c.z + half);
  };
  // shaft in sections so a coloured band can wrap it
  float ys[6] = {base, base + 2.5f + (top - base) * 0.12f, base + 3.3f + (top - base) * 0.12f, top - 3.0f, top - 2.2f, top};
  float hs[6];
  for (int k = 0; k < 6; k++) hs[k] = lerpf(CS * 0.5f, CS * 0.3f, (ys[k] - base) / (top - base));
  for (int s = 0; s < 5; s++) {
    V3 a[4], b[4];
    ring(ys[s], hs[s], a); ring(ys[s + 1], hs[s + 1], b);
    Col cc = (s == 1 || s == 3) ? p.col : stone;
    for (int e = 0; e < 4; e++) quad(VOp, a[e], a[(e + 1) % 4], b[(e + 1) % 4], b[e], cc);
  }
  // pyramidion in the player colour
  V3 a[4];
  ring(top, hs[5], a);
  V3 tip = v3(c.x, top + 4, c.z);
  for (int e = 0; e < 4; e++) tri(VOp, a[e], a[(e + 1) % 4], tip, cmix(p.col, rgba(1, 1, 1), 0.25f));
  // beacon glow
  float pulse = 0.75f + 0.25f * sinf(g_time * 3 + p.tcx);
  spriteQuad(VTr, tip + v3(0, 0.6f, 0), g_camR * 3.5f * pulse, g_camU * 3.5f * pulse, SPR_GLOW, calpha(p.col, -0.9f));
}

static void drawCarpet(const Player& p, bool self) {
  float sy = sinf(p.yaw), cy = cosf(p.yaw);
  V3 F = v3(sy, 0, cy), Rt = v3(-cy, 0, sy), U = v3(0, 1, 0);
  // bank: roll around the forward axis
  float cb = cosf(p.bank), sb = sinf(p.bank);
  V3 R2 = Rt * cb + U * sb, U2 = U * cb - Rt * sb;
  const int NX = 6, NZ = 10;
  float W = 2.0f, L = 3.4f;
  V3 o = v3(p.pos.x, self ? p.camY : p.pos.y, p.pos.z);
  V3 pts[NZ + 1][NX + 1];
  for (int j = 0; j <= NZ; j++)
    for (int i = 0; i <= NX; i++) {
      float u = i / (float)NX - 0.5f, v = j / (float)NZ - 0.5f;
      float wave = sinf(g_time * 7 - v * 6 + p.tcx) * 0.09f * (0.6f - v);
      pts[j][i] = o + R2 * (u * W) + F * (v * L) + U2 * wave;
    }
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      bool border = i == 0 || i == NX - 1 || j == 0 || j == NZ - 1;
      Col c = border ? rgba(0.95f, 0.78f, 0.3f) : (((i + j) & 1) ? p.col : cmul(p.col, 0.6f));
      if (!border && (i == NX / 2 || i == NX / 2 - 1) && (j % 3 == 1)) c = rgba(0.95f, 0.9f, 0.8f);
      quad(VOp, pts[j][i], pts[j][i + 1], pts[j + 1][i + 1], pts[j + 1][i], c);
    }
  // tassels
  for (int i = 0; i <= NX; i += 2) {
    V3 a = pts[0][i], b = pts[NZ][i];
    quad(VOp, a, a + R2 * 0.08f, a + R2 * 0.08f - F * 0.35f - U2 * 0.1f, a - F * 0.35f - U2 * 0.1f, rgba(0.95f, 0.8f, 0.3f));
    quad(VOp, b, b + R2 * 0.08f, b + R2 * 0.08f + F * 0.35f - U2 * 0.1f, b + F * 0.35f - U2 * 0.1f, rgba(0.95f, 0.8f, 0.3f));
  }
}

static void drawWizard(const Player& p) {
  V3 rh = norm(v3(g_camR.x, 0, g_camR.z));
  V3 c = p.pos + v3(0, 1.0f, 0);
  Col robe = p.hitFlash > 0 ? cmix(p.col, rgba(1, 1, 1), p.hitFlash) : p.col;
  spriteQuad(VOp, c, rh * 0.5f, v3(0, 1.0f, 0), SPR_ROBE, robe);
  V3 toCam = norm(g_eye - c);
  spriteQuad(VOp, c + toCam * 0.03f, rh * 0.5f, v3(0, 1.0f, 0), SPR_WIZ, rgba(1, 1, 1));
}

// thin glowing line hugging the terrain
static void groundLine(V3 a, V3 b, float w, Col c) {
  V3 d = b - a;
  float L = len2d(d.x, d.z);
  int n = std::max(1, (int)(L / 1.5f));
  V3 side = norm(v3(-d.z, 0, d.x)) * (w * 0.5f);
  for (int k = 0; k < n; k++) {
    V3 p0 = a + d * (k / (float)n), p1 = a + d * ((k + 1) / (float)n);
    p0.y = floorAt(p0.x, p0.z) + 0.3f; p1.y = floorAt(p1.x, p1.z) + 0.3f;
    quad(VTr, p0 - side, p0 + side, p1 + side, p1 - side, c, false);
  }
}
static void groundRing(V3 at, float R, Col c) {
  const int N = 40;
  for (int k = 0; k < N; k++) {
    float a0 = k * 2 * PI / N, a1 = (k + 1) * 2 * PI / N;
    groundLine(at + v3(sinf(a0) * R, 0, cosf(a0) * R), at + v3(sinf(a1) * R, 0, cosf(a1) * R), 0.35f, c);
  }
}

static void bar(float x, float y, float w, float h, float frac, Col c) {
  uiRect(x - 2, y - 2, w + 4, h + 4, rgba(0, 0, 0, 0.6f));
  uiRect(x, y, w * clampf(frac, 0, 1), h, c);
}

static void drawHud() {
  Player& me = P[0];
  float W = g_W, H = g_H, s = std::max(0.75f, H / 900.0f);
  char buf[160];
  // hurt flash
  if (me.hitFlash > 0) uiRect(0, 0, W, H, rgba(0.8f, 0.05f, 0.0f, me.hitFlash * 0.25f));
  // name tags + health bars over enemies, lock brackets for the Doom-style auto-aim
  int lock = me.alive ? findTarget(0, me.yaw) : -1;
  for (int i = 1; i < NPLAYERS; i++) {
    Player& p = P[i];
    if (!p.alive) continue;
    float sx, sy;
    if (!project(g_vp, p.pos + v3(0, 2.6f, 0), W, H, sx, sy)) continue;
    float d = len(p.pos - g_eye);
    V3 hit;
    V3 dir = norm(chest(p) - g_eye);
    bool visible = !terrainRay(g_eye, dir, d - 1.5f, hit);
    if (i == lock) {
      float bx, by;
      if (project(g_vp, chest(p), W, H, bx, by)) {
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
    bar(sx - bw / 2, sy - 8 * s, bw, 6 * s, p.hp / MAXHP, rgba(0.9f, 0.15f, 0.1f));
  }
  // crosshair
  {
    float cx = W / 2, cy = H / 2, l = 9 * s, t = 2 * s;
    Col c = lock >= 0 ? rgba(1, 0.3f, 0.2f, 0.95f) : rgba(1, 1, 1, 0.85f);
    uiRect(cx - l, cy - t / 2, l - 3 * s, t, c); uiRect(cx + 3 * s, cy - t / 2, l - 3 * s, t, c);
    uiRect(cx - t / 2, cy - l, t, l - 3 * s, c); uiRect(cx - t / 2, cy + 3 * s, t, l - 3 * s, c);
  }
  // health / mana
  {
    float x = 24 * s, y = H - 92 * s, w = 300 * s;
    text(x, y - 30 * s, 20 * s, "HEALTH", rgba(1, 0.8f, 0.8f));
    snprintf(buf, sizeof buf, "%d", (int)ceilf(me.hp));
    bar(x, y, w, 22 * s, me.hp / MAXHP, rgba(0.85f, 0.12f, 0.1f));
    text(x + w + 12 * s, y - 4 * s, 24 * s, buf, rgba(1, 1, 1));
    bar(x, y + 36 * s, w, 14 * s, me.mana / MAXMANA, rgba(0.25f, 0.45f, 1.0f));
    snprintf(buf, sizeof buf, "%d mana", (int)me.mana);
    text(x + w + 12 * s, y + 30 * s, 18 * s, buf, rgba(0.7f, 0.8f, 1));
  }
  // spell bar
  {
    float bw = 120 * s, bh = 64 * s, gap = 8 * s;
    float x0 = W / 2 - (SP_COUNT * bw + (SP_COUNT - 1) * gap) / 2, y = H - bh - 20 * s;
    for (int k = 0; k < SP_COUNT; k++) {
      float x = x0 + k * (bw + gap);
      bool sel = me.spell == k;
      bool cant = me.mana < (k == SP_RAISE || k == SP_LOWER ? 2 : SPELL_MANA[k]);
      uiRect(x, y, bw, bh, sel ? rgba(0.25f, 0.2f, 0.05f, 0.85f) : rgba(0, 0, 0, 0.55f));
      uiFrame(x, y, bw, bh, 2 * s, sel ? rgba(1, 0.8f, 0.3f) : rgba(1, 1, 1, 0.25f));
      if (me.cd[k] > 0 && SPELL_CD[k] > 0.5f) uiRect(x, y + bh * (1 - me.cd[k] / SPELL_CD[k]), bw, bh * me.cd[k] / SPELL_CD[k], rgba(0, 0, 0, 0.5f));
      snprintf(buf, sizeof buf, "%d", k + 1);
      text(x + 6 * s, y + 2 * s, 20 * s, buf, rgba(1, 0.85f, 0.4f));
      textC(x + bw / 2, y + 24 * s, 17 * s, SPELL_NAME[k], cant ? rgba(0.6f, 0.6f, 0.6f) : rgba(1, 1, 1));
      if (k == SP_FIRE) snprintf(buf, sizeof buf, "free");
      else if (k == SP_RAISE || k == SP_LOWER) snprintf(buf, sizeof buf, "%d/s  r%d", (int)SPELL_MANA[k], (int)g_brush);
      else snprintf(buf, sizeof buf, "%d mana", (int)SPELL_MANA[k]);
      textC(x + bw / 2, y + 44 * s, 13 * s, buf, rgba(0.6f, 0.75f, 1, 0.9f));
    }
  }
  // minimap
  {
    float m = 200 * s, mx = W - m - 16 * s, my = 16 * s, k = m / WORLD;
    uiRect(mx, my, m, m, rgba(0.05f, 0.08f, 0.1f, 0.6f));
    // coarse terrain shading
    const int G2 = 32;
    float cs = m / G2;
    for (int j = 0; j < G2; j++)
      for (int i = 0; i < G2; i++) {
        float x = (i + 0.5f) * WORLD / G2, z = (j + 0.5f) * WORLD / G2, h = groundAt(x, z);
        Col c = h < SEA ? rgba(0.15f, 0.3f, 0.5f, 0.7f) : cmix(rgba(0.25f, 0.45f, 0.2f, 0.7f), rgba(0.8f, 0.8f, 0.75f, 0.7f), clampf(h / 30, 0, 1));
        uiRect(mx + i * cs, my + j * cs, cs + 0.5f, cs + 0.5f, c);
      }
    uiFrame(mx, my, m, m, 2 * s, rgba(1, 1, 1, 0.4f));
    for (int i = 0; i < NPLAYERS; i++) {
      V3 tb = towerBase(P[i]);
      uiRect(mx + tb.x * k - 4 * s, my + tb.z * k - 4 * s, 8 * s, 8 * s, rgba(0, 0, 0, 0.8f));
      uiRect(mx + tb.x * k - 3 * s, my + tb.z * k - 3 * s, 6 * s, 6 * s, P[i].col);
      if (!P[i].alive) continue;
      float r = (i == 0 ? 5 : 4) * s;
      uiRect(mx + P[i].pos.x * k - r, my + P[i].pos.z * k - r, 2 * r, 2 * r, i == 0 ? rgba(1, 1, 1) : P[i].col);
    }
    // view direction
    if (me.alive)
      for (int q = 1; q < 8; q++) {
        float px = mx + (me.pos.x + sinf(me.yaw) * q * 4) * k, pz = my + (me.pos.z + cosf(me.yaw) * q * 4) * k;
        uiRect(px - 1 * s, pz - 1 * s, 2 * s, 2 * s, rgba(1, 1, 1, 0.8f));
      }
    snprintf(buf, sizeof buf, "fine cells: %d", g_subdivCount);
    text(mx, my + m + 6 * s, 14 * s, buf, rgba(1, 1, 1, 0.6f));
  }
  // kill feed
  for (size_t k = 0; k < g_feed.size(); k++) {
    float age = g_time - g_feed[k].t;
    if (age > 8) continue;
    float a = clampf(8 - age, 0, 1);
    text(16 * s, 16 * s + k * 24 * s, 18 * s, g_feed[k].s.c_str(), calpha(g_feed[k].c, a));
  }
  // score line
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
      snprintf(buf, sizeof buf, "%d / %d", p.kills, p.deaths);
      text(x + w - 120 * s, yy, 22 * s, buf, rgba(1, 1, 1));
    }
  }
  if (g_winner >= 0) {
    snprintf(buf, sizeof buf, "%s %s!", P[g_winner].name, g_winner == 0 ? "win" : "wins");
    textC(W / 2, H * 0.18f, 54 * s, buf, P[g_winner].col);
    textC(W / 2, H * 0.18f + 64 * s, 20 * s, "a new land rises shortly...", rgba(1, 1, 1, 0.8f));
  } else if (!me.alive) {
    snprintf(buf, sizeof buf, me.killedBy > 0 ? "Blasted by %s" : "You fell", me.killedBy > 0 ? P[me.killedBy].name : "");
    textC(W / 2, H * 0.3f, 44 * s, buf, me.killedBy > 0 ? P[me.killedBy].col : rgba(1, 1, 1));
    snprintf(buf, sizeof buf, "back at your tower in %.1f", std::max(0.0f, me.respawnT));
    textC(W / 2, H * 0.3f + 56 * s, 22 * s, buf, rgba(1, 1, 1, 0.9f));
  }
  if (g_helpT > 0) {
    float a = clampf(g_helpT, 0, 1);
    const char* lines[] = {"WASD move   Mouse look   Space jump   V third person   Tab scores",
                           "1-5 pick a spell   Left click cast   Right click quick fireball",
                           "Fireballs home in on whoever is in front of you: just face them",
                           "Mouse wheel: brush size for Raise / Lower Land   Esc release mouse"};
    for (int k = 0; k < 4; k++) textC(W / 2, H * 0.62f + k * 26 * s, 19 * s, lines[k], rgba(1, 1, 0.85f, a));
  }
}

static std::vector<Vtx> g_sky;
static void buildSky() {
  g_sky.clear();
  // horizon line on screen from a far point straight ahead at eye height
  V3 hf = norm(v3(g_fwd.x, 0, g_fwd.z));
  float sx, hy;
  if (!project(g_vp, g_eye + hf * 1000, g_W, g_H, sx, hy)) hy = g_fwd.y > 0 ? g_H * 2 : -g_H;
  Col top = rgba(0.22f, 0.33f, 0.62f), mid = rgba(0.52f, 0.52f, 0.72f), hor = rgba(0.70f, 0.62f, 0.72f);
  float span = g_H * 1.1f;
  auto band = [&](float y0, float y1, Col c0, Col c1) {
    V3 n = v3(0, 0, 0);
    pushV(g_sky, v3(0, y0, 0), n, -1, -1, c0); pushV(g_sky, v3(g_W, y0, 0), n, -1, -1, c0); pushV(g_sky, v3(g_W, y1, 0), n, -1, -1, c1);
    pushV(g_sky, v3(0, y0, 0), n, -1, -1, c0); pushV(g_sky, v3(g_W, y1, 0), n, -1, -1, c1); pushV(g_sky, v3(0, y1, 0), n, -1, -1, c1);
  };
  band(hy - span * 3, hy - span, top, top);
  band(hy - span, hy - span * 0.35f, top, mid);
  band(hy - span * 0.35f, hy, mid, hor);
  band(hy, hy + span * 3, hor, hor);
}

static void gameDraw(float W, float H) {
  g_W = W; g_H = H;
  VOp.clear(); VTr.clear(); VUi.clear();
  Player& me = P[0];
  V3 f = fwdOf(me.yaw, me.pitch);
  V3 eye = v3(me.pos.x, me.camY + EYE, me.pos.z);
  if (!me.alive) eye.y += (3 - me.respawnT) * 4;
  if (g_thirdPerson) {
    eye = eye - f * 9 + v3(0, 2.5f, 0);
    eye.y = std::max(eye.y, floorAt(eye.x, eye.z) + 1.0f);
  }
  if (g_shake > 0) eye += v3(frange(-1, 1), frange(-1, 1), frange(-1, 1)) * (g_shake * 0.35f);
  g_eye = eye; g_fwd = f;
  g_camR = norm(cross(f, v3(0, 1, 0)));
  g_camU = cross(g_camR, f);
  M4 proj = perspective(75 * PI / 180, W / H, 0.2f, 900);
  g_vp = mmul(proj, lookAt(eye, eye + f, v3(0, 1, 0)));

  for (int i = 0; i < NPLAYERS; i++) drawTower(P[i]);
  for (int i = 0; i < NPLAYERS; i++) {
    if (!P[i].alive) continue;
    bool self = i == 0;
    drawCarpet(P[i], self && !g_thirdPerson);
    if (!self || g_thirdPerson) drawWizard(P[i]);
  }
  // sea
  {
    Col wc = rgba(0.16f, 0.36f, 0.58f, 0.72f);
    float e = 2000, y = SEA + 0.02f * sinf(g_time);
    V3 n = v3(0, 1, 0);
    V3 a = v3(-e, y, -e), b = v3(WORLD + e, y, -e), c = v3(WORLD + e, y, WORLD + e), d = v3(-e, y, WORLD + e);
    pushV(VTr, a, n, -1, -1, wc); pushV(VTr, b, n, -1, -1, wc); pushV(VTr, c, n, -1, -1, wc);
    pushV(VTr, a, n, -1, -1, wc); pushV(VTr, c, n, -1, -1, wc); pushV(VTr, d, n, -1, -1, wc);
  }
  // spell preview on the ground
  if (me.alive && g_aimOk) {
    if (me.spell == SP_RAISE || me.spell == SP_LOWER) groundRing(g_aimHit, g_brush, me.spell == SP_RAISE ? rgba(0.4f, 1, 0.4f, -0.8f) : rgba(1, 0.6f, 0.2f, -0.8f));
    if (me.spell == SP_METEOR) { groundRing(g_aimHit, CR_R, rgba(1, 0.4f, 0.1f, -0.8f)); groundRing(g_aimHit, CR_BOWL * 0.4f, rgba(1, 0.4f, 0.1f, -0.5f)); }
  }
  if (me.alive && me.spell == SP_QUAKE) {
    V3 d = v3(sinf(me.yaw), 0, cosf(me.yaw)), side = v3(d.z, 0, -d.x);
    V3 a = me.pos + d * 5.0f, b = a + d * 95.0f;
    groundLine(a + side * QK_HW, b + side * QK_HW, 0.3f, rgba(1, 0.7f, 0.3f, -0.6f));
    groundLine(a - side * QK_HW, b - side * QK_HW, 0.3f, rgba(1, 0.7f, 0.3f, -0.6f));
  }
  // projectiles: 2D billboard sprites
  for (auto& pr : g_proj) {
    if (pr.kind == 0) {
      float s = 0.9f + 0.15f * sinf(g_time * 40 + pr.age * 13);
      spriteQuad(VTr, pr.pos, g_camR * (2.2f * s), g_camU * (2.2f * s), SPR_GLOW, rgba(1, 0.4f, 0.1f, -0.7f));
      spriteQuad(VTr, pr.pos, g_camR * (1.0f * s), g_camU * (1.0f * s), SPR_FIRE, rgba(1, 1, 1, -1));
    } else {
      spriteQuad(VOp, pr.pos, g_camR * 1.8f, g_camU * 1.8f, SPR_ROCK, rgba(1, 1, 1));
      spriteQuad(VTr, pr.pos, g_camR * 4.0f, g_camU * 4.0f, SPR_GLOW, rgba(1, 0.45f, 0.1f, -0.8f));
    }
  }
  // particles
  for (auto& q : g_parts) {
    float t = q.age / q.life, sz = lerpf(q.s0, q.s1, t);
    float fade = 1 - t;
    if (q.spr.u0 == SPR_ROCK.u0) { spriteQuad(VOp, q.p, g_camR * sz, g_camU * sz, q.spr, q.col); continue; }
    Col c = q.col;
    c.a = q.add ? -fabsf(q.col.a) * fade : q.col.a * fade;
    spriteQuad(VTr, q.p, g_camR * sz, g_camU * sz, q.spr, c);
  }
  drawHud();
  buildSky();
}
