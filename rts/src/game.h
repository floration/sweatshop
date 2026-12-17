// Simulation: units and buildings, orders (move, attack-move, attack, patrol, hold), tile-to-tile path following
// with tile slots (no unit collisions), combat, the enemy (guard camps and timed waves from the fortress), production.
#pragma once
#include <queue>

struct UType { const char* name; float hp, speed, range, sight, dmg, cd, radius; int cost; float buildTime; bool melee, building; int bw; };
static const UType UT[UT_COUNT] = {
    {"Trooper", 60, 2.4f, 7.0f, 10.0f, 9, 0.9f, 0.18f, 50, 5.0f, false, false, 0},
    {"Bruiser", 150, 2.4f, 4.0f, 8.0f, 20, 1.2f, 0.22f, 75, 7.0f, false, false, 0},
    {"Runner", 42, 2.4f, 5.0f, 10.0f, 6, 0.55f, 0.16f, 40, 4.0f, false, false, 0},
    {"Barracks", 1600, 0, 0, 8, 0, 0, 1.0f, 0, 0, false, true, 2},
    {"Fortress", 2600, 0, 9.0f, 11, 14, 1.3f, 1.5f, 0, 0, false, true, 3},
};
static const char* UT_KEYS = "QWE";

enum { O_MOVE, O_AMOVE, O_ATTACK, O_PATROL, O_HOLD };
struct Order { int type; float x, y; int target; float x2, y2; };

struct Unit {
  bool alive = true; int team = 0, type = 0; float x = 0, y = 0, vx = 0, vy = 0, face = 0.8f, hp = 1;
  std::vector<Order> orders;
  bool orderStarted = false;
  // movement
  std::vector<P2> path; int pi = 0; bool moving = false, needPath = false, arrived = false; float gx = 0, gy = 0;
  int group = 0; float stuckT = 0, bestR = 1e9f, stuckClock = 0, skipT = 0; int repaths = 0; bool usePenalty = false;
  // combat
  int target = -1; int wallTarget = -1; float cd = 0, scanT = 0, atkAnim = 0, hitT = 0, chaseT = 0;
  bool autoEngaged = false, wasEngaged = false; float homeX = 0, homeY = 0;
  int ai = 0; float campX = 0, campY = 0; bool returning = false;
  // buildings
  int bx = 0, by = 0; std::vector<int> queue; float prodT = 0; float rallyX = 0, rallyY = 0; bool hasRally = false;
  float walkT = 0, lastHurt = -100;
  // soldiers drop prone after shooting from one spot for a moment, and get up when they move
  bool prone = false; float stillFire = 0, lastShot = -100;
  // the tile slot this soldier stands on (or is walking to): cell index and slot 0..4, -1 for none
  int resCell = -1, resSlot = -1; float claimT = 0;
  // a route worked out with the rest of the group (formation run) for the move order towards (preGX, preGY)
  std::vector<P2> prePath; float preGX = -1, preGY = -1;
  float remain = 0;  // route left this tick (who is further along, for taking turns in narrow spots)
  // the player's character: aims and shoots with the mouse, faces his aim while running (slower backwards/sideways)
  bool hero = false; float aimHold = 0, turnSlow = 0, moveMul = 1;
  int atkTarget = -1; bool chase = false; float lastAim = 0, gCd = 0, repathT = 0;  // attack order, chasing it, grenade cooldown
  bool throwPending = false; float throwX = 0, throwY = 0;
  // the attack in progress (Dota style): 0 none, 1 winding up, 2 winding down; atkT time in this phase
  int atkPhase = 0, atkTgt = -1; float atkT = 0;
  // off a cliff: a tumbling ragdoll (no control) until it comes to rest at the bottom, dead
  float climbMsgT = -100;
  bool falling = false; float fz = 0, fvx = 0, fvy = 0, fvz = 0, spin = 0, spinV = 0, fallT = 0, restT = 0, thudT = 0;
  float maxHp = 1;
};
// a fallen soldier plays its die or explode animation, then lies there for a while
struct Corpse { float x, y, t; int team, type, dir; bool boom; };
static std::vector<Corpse> g_corpses;
static float g_lastDmg = 0;
static std::vector<Unit> U;
// Homing shots (target >= 0: NPC fire, always lands) or free shots (free: the player's rifle). A free shot flies
// straight along (vx,vy) on the ground plane, so only the angle matters: it hits the first enemy it passes
// through, or stops on anything solid, or drops after its range.
struct Proj { float x, y, z, tx, ty; int target, team; float dmg, speed; bool bolt; int src; bool free = false; float vx = 0, vy = 0, life = 0; };
static std::vector<Proj> g_proj;
// a thrown grenade: arcs from (x0,y0) to (x1,y1) over dur seconds, then goes off
struct Grenade { float x0, y0, x1, y1, t, dur; int team, src; };
static std::vector<Grenade> g_gren;
// a hitscan shot: a thin line from muzzle to target, there for a few frames
struct Tracer { float x0, y0, z0, x1, y1, z1, t; int team; };
static std::vector<Tracer> g_tracers;
struct Decal { float x, y, life; int v; };
static std::vector<Decal> g_decals;
struct Particle { float x, y, z, vx, vy, vz, life, max; u32 col; };
static std::vector<Particle> g_parts;
struct Marker { float x, y, t; u32 col; };
static std::vector<Marker> g_markers;

struct GameState {
  float time = 0, gold = 200; int kills = 0, losses = 0;
  int wave = 0; float nextWave = 150;
  int state = 0;  // 0 play, 1 won, 2 lost
  float alertT = -100, alertX = 0, alertY = 0; const char* msg = ""; float msgT = -100;
  int nextGroup = 1;
  int barracks = -1, fortress = -1;
  // the player's one character, and what the mouse is doing to him this tick
  int hero = -1; float heroDeadT = 0;
  bool fireHeld = false; float aimX = 0, aimY = 0;
};
static GameState G;
static std::vector<int> g_pathQueue;

static inline bool isMobile(const Unit& u) { return !UT[u.type].building; }
static inline float urad(const Unit& u) { return UT[u.type].radius; }

static void say(const char* m) { G.msg = m; G.msgT = G.time; }

// ---------------------------------------------------------------- camera / sound hook ----------------------------------------------------------------
static float g_camX = 0, g_camY = 0, g_zoom = 1;
static const int PANEL_H = 72, VIEW_H = VH - PANEL_H;
static void sfxAt(float wx, float wy, float f0, float f1, float dur, float vol, int wave) {
  float ix, iy; isoOf(wx, wy, 0, ix, iy);
  float dx = (ix - g_camX) * g_zoom / (VW * 0.5f), dy = (iy - g_camY) * g_zoom / (VIEW_H * 0.5f);
  float d = sqrtf(dx * dx + dy * dy);
  float att = d < 1.1f ? 1.0f : d < 2.5f ? 0.35f : 0.0f;
  if (att > 0) sfx(f0, f1, dur, vol * att, wave);
}

// ---------------------------------------------------------------- spawning ----------------------------------------------------------------
static int spawnUnit(int type, int team, float x, float y) {
  Unit u; u.type = type; u.team = team; u.x = x; u.y = y; u.hp = u.maxHp = UT[type].hp; u.face = team == 0 ? 0.785f : 3.93f;
  u.homeX = x; u.homeY = y;
  U.push_back(u);
  return (int)U.size() - 1;
}
static int spawnBuilding(int type, int team, int bx, int by) {
  int w = UT[type].bw;
  int id = spawnUnit(type, team, bx + w * 0.5f, by + w * 0.5f);
  U[id].bx = bx; U[id].by = by;
  for (int y = by; y < by + w; y++)
    for (int x = bx; x < bx + w; x++) {
      Cell& c = M.c[cidx(x, y)];
      c.block = B_BUILDING; c.building = (int16_t)id;
      c.bsheet = type == UT_FORTRESS ? SH_STONE : SH_BRICK;
      c.btile = type == UT_FORTRESS ? (uint8_t)(((x + y) & 1) ? 0 : 2) : (uint8_t)(((x + y) & 1) ? 16 : 0);
    }
  M.version++;
  return id;
}

// ---------------------------------------------------------------- distances / targets ----------------------------------------------------------------
// distance from a point to the edge of a unit (rectangle for buildings, circle for units)
static float edgeDist(float px, float py, const Unit& t) {
  if (UT[t.type].building) {
    float w = (float)UT[t.type].bw;
    float nx = fmaxf((float)t.bx, fminf(px, t.bx + w)), ny = fmaxf((float)t.by, fminf(py, t.by + w));
    return hypotf(px - nx, py - ny);
  }
  return hypotf(px - t.x, py - t.y) - urad(t);
}
static bool canAttack(const Unit& u) { return UT[u.type].dmg > 0; }

static int acquire(const Unit& u, float radius) {
  int best = -1; float bs = 1e9f;
  for (int i = 0; i < (int)U.size(); i++) {
    const Unit& t = U[i];
    if (!t.alive || t.team == u.team) continue;
    float d = edgeDist(u.x, u.y, t) - urad(u);
    if (d > radius) continue;
    float score = d + (UT[t.type].building ? 4.0f : 0.0f);
    if (score < bs) { bs = score; best = i; }
  }
  return best;
}

// ---------------------------------------------------------------- movement ----------------------------------------------------------------
static void requestPath(int id) {
  Unit& u = U[id];
  if (!u.needPath) { u.needPath = true; g_pathQueue.push_back(id); }
}
// Walking distance (same rules as A*: terrain costs, no corner cutting) from the source cells to every cell.
static void distField(const std::vector<int>& src, std::vector<float>& D) {
  D.assign(MN, 1e9f);
  struct HN { float d; int i; bool operator<(const HN& o) const { return d > o.d; } };
  std::priority_queue<HN> pq;
  for (int s : src) if (s >= 0 && s < MN && D[s] > 0) { D[s] = 0; pq.push({0, s}); }
  static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
  while (!pq.empty()) {
    HN n = pq.top(); pq.pop();
    if (n.d > D[n.i]) continue;
    int x = n.i % MW, y = n.i / MW;
    float cc = passable(x, y) ? cellCost(x, y) : 1.0f;
    for (int d = 0; d < 8; d++) {
      int nx = x + DX[d], ny = y + DY[d];
      if (!passable(nx, ny)) continue;
      if (d >= 4 && (!passable(x + DX[d], y) || !passable(x, y + DY[d]))) continue;
      int j = cidx(nx, ny);
      float nd = n.d + isoLen((float)DX[d], (float)DY[d]) * (cc + cellCost(nx, ny)) * 0.5f;
      if (nd < D[j]) { D[j] = nd; pq.push({nd, j}); }
    }
  }
}

// Where a group stops: n spots in a loose, natural cluster around the click (a jittered sunflower spiral, about
// half a cell apart), each clear of walls, reachable, and not on top of anyone already standing there. No grid.
static void groupSpots(float tx, float ty, int comp, int n, int group, std::vector<P2>& out) {
  out.clear();
  int cx = (int)floorf(tx), cy = (int)floorf(ty);
  if (!(inMap(cx, cy) && passable(cx, cy) && M.comp[cidx(cx, cy)] == comp && circleFree(tx, ty, 0.22f))) {
    int ox, oy;
    if (!nearestInComp(tx, ty, comp, ox, oy)) return;
    tx = ox + 0.5f; ty = oy + 0.5f;
  }
  uint32_t rs = (uint32_t)group * 2246822519u + 7;
  auto rnd = [&rs]() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs & 0xffffff) / (float)0xffffff; };
  const float SP = 0.5f;
  for (int i = 0; i < 400 && (int)out.size() < n; i++) {
    float r = SP * 0.62f * sqrtf((float)i), a = i * 2.39996f;
    float x = tx + cosf(a) * r + (rnd() - 0.5f) * 0.16f, y = ty + sinf(a) * r + (rnd() - 0.5f) * 0.16f;
    int qx = (int)floorf(x), qy = (int)floorf(y);
    if (!inMap(qx, qy) || !passable(qx, qy) || M.comp[cidx(qx, qy)] != comp || !circleFree(x, y, 0.22f) || steepCell(qx, qy)) continue;
    bool crowded = false;
    for (auto& p : out) if ((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) < 0.4f * 0.4f) { crowded = true; break; }
    for (int k = 0; k < (int)U.size() && !crowded; k++) {
      const Unit& o = U[k];
      if (!o.alive || !isMobile(o) || o.moving || o.group == group) continue;
      if ((o.x - x) * (o.x - x) + (o.y - y) * (o.y - y) < 0.36f * 0.36f) crowded = true;
    }
    if (!crowded) out.push_back({x, y});
  }
}

static void moveTo(int id, float x, float y) {
  Unit& u = U[id];
  u.gx = x; u.gy = y; u.moving = true; u.arrived = false;
  u.stuckT = 0; u.bestR = 1e9f; u.stuckClock = 0; u.repaths = 0; u.usePenalty = false;
  u.path.clear(); u.pi = 0;
  if (!u.prePath.empty() && fabsf(u.preGX - x) < 0.01f && fabsf(u.preGY - y) < 0.01f) {
    // the group already planned this run together: keep formation instead of everyone taking the same line
    u.path.swap(u.prePath); u.prePath.clear(); u.needPath = false;
    return;
  }
  u.prePath.clear();
  requestPath(id);
}
static void stopMoving(Unit& u) { u.moving = false; u.needPath = false; u.path.clear(); u.pi = 0; }
static void arrive(Unit& u) { stopMoving(u); u.arrived = true; }

static void processPathQueue(double budgetMs) {
  LARGE_INTEGER t0, t1, fq; QueryPerformanceCounter(&t0); QueryPerformanceFrequency(&fq);
  size_t i = 0;
  for (; i < g_pathQueue.size(); i++) {
    int id = g_pathQueue[i];
    if (id < 0 || id >= (int)U.size()) continue;
    Unit& u = U[id];
    if (!u.alive || !u.needPath) continue;
    u.needPath = false;
    if (!u.moving) continue;
    g_steepMul = u.hero ? 6.0f : 400.0f; g_noClimb = u.hero;
    if (u.usePenalty) {
      // ignore our own footprint when routing around parked units
      int c = cidx((int)floorf(u.x), (int)floorf(u.y));
      float keep = inMap((int)floorf(u.x), (int)floorf(u.y)) ? g_penalty[c] : 0;
      if (keep > 0) g_penalty[c] = 0;
      findPath(u.x, u.y, u.gx, u.gy, urad(u), u.path, &u.gx, &u.gy);
      if (keep > 0) g_penalty[c] = keep;
    } else {
      static float saved[MN];
      memcpy(saved, g_penalty, sizeof saved);
      memset(g_penalty, 0, sizeof g_penalty);
      findPath(u.x, u.y, u.gx, u.gy, urad(u), u.path, &u.gx, &u.gy);
      memcpy(g_penalty, saved, sizeof saved);
    }
    g_steepMul = 400.0f; g_noClimb = false;
    u.pi = 0;
    if (u.path.empty()) arrive(u);
    QueryPerformanceCounter(&t1);
    if ((t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart > budgetMs) { i++; break; }
  }
  g_pathQueue.erase(g_pathQueue.begin(), g_pathQueue.begin() + i);
}

static float remainingPath(const Unit& u) {
  if (u.path.empty()) return hypotf(u.gx - u.x, u.gy - u.y);
  float r = hypotf(u.path[u.pi].x - u.x, u.path[u.pi].y - u.y);
  for (size_t k = u.pi + 1; k < u.path.size(); k++) r += hypotf(u.path[k].x - u.path[k - 1].x, u.path[k].y - u.path[k - 1].y);
  return r;
}

static inline float angDiffF(float a, float b) {
  float d = a - b;
  while (d > 3.14159265f) d -= 6.2831853f;
  while (d < -3.14159265f) d += 6.2831853f;
  return d;
}
static const float UNIT_SPEED = 2.4f;  // on-screen cells per second (isoLen units), the same for every soldier and direction
// Losing footing on a cliff: from here the man is a ragdoll. He keeps the speed he had, gravity pulls him down the
// slope, he bounces and spins off the rocks, and once he stops at the bottom he's dead.
static void startFall(int id) {
  Unit& u = U[id];
  if (u.falling) return;
  float gx, gy; slopeAt(u.x, u.y, &gx, &gy);
  float gl = sqrtf(gx * gx + gy * gy) + 1e-4f;
  u.falling = true; u.moving = false; u.needPath = false; u.path.clear(); u.pi = 0; u.orders.clear(); u.orderStarted = false;
  u.atkPhase = 0; u.target = -1; u.prone = false;
  u.fz = groundH(u.x, u.y) + 0.05f;
  u.fvx = u.vx * 0.8f - gx / gl * 1.2f; u.fvy = u.vy * 0.8f - gy / gl * 1.2f; u.fvz = 1.0f;
  u.spin = 0; u.spinV = (rndf() < 0.5f ? -1 : 1) * (6 + rndf() * 4); u.fallT = 0; u.restT = 0;
  if (u.hero) { say("Lost your footing!"); sfx(600, 200, 0.4f, 0.2f, W_TRI); }
  else sfxAt(u.x, u.y, 600, 200, 0.4f, 0.15f, W_TRI);
}
static void killUnit(int id, int byTeam);
static void tickFall(int id, float dt) {
  Unit& u = U[id];
  const float GRAV = 16.0f;
  u.fallT += dt; u.thudT -= dt;
  bool onGround = false;
  const int SUB = 4;
  for (int s = 0; s < SUB; s++) {
    float h = dt / SUB;
    u.fvz -= GRAV * h;
    u.x += u.fvx * h; u.y += u.fvy * h; u.fz += u.fvz * h;
    if (u.x < 0.3f) { u.x = 0.3f; u.fvx = fabsf(u.fvx) * 0.3f; }
    if (u.y < 0.3f) { u.y = 0.3f; u.fvy = fabsf(u.fvy) * 0.3f; }
    if (u.x > MW - 0.3f) { u.x = MW - 0.3f; u.fvx = -fabsf(u.fvx) * 0.3f; }
    if (u.y > MH - 0.3f) { u.y = MH - 0.3f; u.fvy = -fabsf(u.fvy) * 0.3f; }
    float gr = groundH(u.x, u.y);
    if (u.fz <= gr) {
      float gx, gy; slopeAt(u.x, u.y, &gx, &gy);
      u.fz = gr; onGround = true;
      float sv = u.fvx * gx + u.fvy * gy;  // the vertical speed that just follows the ground
      float imp = sv - u.fvz;
      if (imp > 0) {
        u.fvz = sv + (imp > 2.5f ? imp * 0.4f : 0);  // hard landings bounce
        if (imp > 3 && u.thudT <= 0) {
          u.thudT = 0.12f;
          u.spinV += (rndf() - 0.5f) * imp * 3;
          for (int k = 0; k < 5; k++) g_parts.push_back({u.x, u.y, gr + 0.1f, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1 + rndf() * 1.5f, 0.4f, 0.4f, k < 2 ? rgba(150, 20, 24) : rgba(120, 110, 95)});
          sfxAt(u.x, u.y, 160, 60, 0.08f, fminf(0.3f, imp * 0.03f), W_NOISE);
        }
      }
      // gravity along the slope, and the ground rubbing
      float s2 = gx * gx + gy * gy;
      u.fvx -= gx * GRAV / (1 + s2) * h; u.fvy -= gy * GRAV / (1 + s2) * h;
      // sliding friction: a body grinds to a halt on anything gentler than about 35 degrees, keeps going on cliffs
      float hv = sqrtf(u.fvx * u.fvx + u.fvy * u.fvy), dec = 0.7f * GRAV / sqrtf(1 + s2) * h;
      if (hv <= dec) { u.fvx = u.fvy = 0; } else { u.fvx -= u.fvx / hv * dec; u.fvy -= u.fvy / hv * dec; }
    }
  }
  float sp = sqrtf(u.fvx * u.fvx + u.fvy * u.fvy + u.fvz * u.fvz);
  u.spinV += ((u.spinV >= 0 ? 1 : -1) * sp * 2.5f - u.spinV) * fminf(1.0f, dt * 2);
  u.spin += u.spinV * dt;
  if (sp > 0.2f) u.face = atan2f(u.fvy, u.fvx);
  u.vx = u.fvx; u.vy = u.fvy;
  // the end: into the water, or come to rest on ground he could stand on
  int cx = (int)floorf(u.x), cy = (int)floorf(u.y);
  uint8_t t = inMap(cx, cy) ? M.c[cidx(cx, cy)].terr : T_GRASS;
  bool water = (t == T_WATER || t == T_DEEP) && u.fz <= 0.05f;
  if (onGround && sp < 0.6f && slopeAt(u.x, u.y) < STEEP) u.restT += dt; else u.restT = 0;
  if (water || u.restT > 0.35f || u.fallT > 10) {
    if (water) for (int k = 0; k < 14; k++) g_parts.push_back({u.x, u.y, 0.05f, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1.5f + rndf() * 2, 0.5f, 0.5f, rgba(190, 220, 240)});
    if (!passable(cx, cy) && inMap(cx, cy)) { int ox, oy; if (nearestInComp(u.x, u.y, -1, ox, oy)) { u.x = ox + 0.5f; u.y = oy + 0.5f; } }
    u.falling = false; u.vx = u.vy = 0;
    g_lastDmg = 0; u.hp = 0;
    if (u.hero) say("You fell to your death");
    killUnit(id, -1);
  }
}
static void steer(int id, float dt) {
  Unit& u = U[id];
  // every soldier walks at the same constant speed on any ground: full speed from the first tick, stops dead on the spot
  float step = UNIT_SPEED * dt * (u.hero ? u.moveMul : 1.0f);
  float x0 = u.x, y0 = u.y;
  bool waited = false;
  if (u.moving && !u.needPath && !u.path.empty()) {
    // narrow spots: let a group mate who is further along and right in front go first (full speed or standing,
    // never in between), so a squeezed block files through one by one instead of piling onto the same spot
    P2 w0 = u.path[u.pi];
    float hx = w0.x - u.x, hy = w0.y - u.y, hl = hypotf(hx, hy);
    if (hl > 1e-4f && u.group != 0 && !u.hero) {
      hx /= hl; hy /= hl;
      for (int j = 0; j < (int)U.size() && !waited; j++) {
        if (j == id) continue;
        const Unit& o = U[j];
        if (!o.alive || !o.moving || o.group != u.group || o.team != u.team) continue;
        if (o.remain > u.remain - 0.05f) continue;
        float ox = o.x - u.x, oy = o.y - u.y, od = hypotf(ox, oy);
        if (od < 0.3f && ox * hx + oy * hy > od * 0.5f) waited = true;
      }
    }
    if (waited) step = 0;
    // straight runs between the route's bends, then the exact goal point; leftover step carries round corners
    while (step > 0) {
      P2 w = u.path[u.pi];
      float ex = w.x - u.x, ey = w.y - u.y, sd = isoLen(ex, ey);  // speed is measured on screen (see isoLen)
      bool last = u.pi == (int)u.path.size() - 1;
      if (sd <= step) {
        u.x = w.x; u.y = w.y; step -= sd;
        if (last) { arrive(u); break; }
        u.pi++;
      } else { u.x += ex * step / sd; u.y += ey * step / sd; step = 0; }
    }
    // stuck detection on the remaining route length (walls pushing back against a waypoint): re-route, then give up
    if (!waited) u.stuckClock += dt;
    if (u.moving && u.stuckClock >= 0.5f) {
      u.stuckClock = 0;
      float R = remainingPath(u);
      if (R < u.bestR - 0.12f) { u.bestR = R; u.stuckT = 0; }
      else {
        u.stuckT += 0.5f;
        if (u.stuckT >= 1.5f) {
          if (R < 1.4f + 0.25f * u.repaths || u.repaths >= 4) arrive(u);
          else { u.repaths++; u.stuckT = 0; u.bestR = 1e9f; requestPath(id); }
        }
      }
    }
  } else if (!u.moving && !u.hero) {
    // standing still: no grid to settle on; if someone is standing right on top of us, ease a step apart
    float px = 0, py = 0;
    for (int j = 0; j < (int)U.size(); j++) {
      if (j == id) continue;
      const Unit& o = U[j];
      if (!o.alive || !isMobile(o) || o.moving) continue;
      float dx = u.x - o.x, dy = u.y - o.y, d2 = dx * dx + dy * dy;
      if (d2 >= 0.3f * 0.3f) continue;
      float d = sqrtf(d2);
      if (d < 1e-4f) { float a = id * 2.39996f; dx = cosf(a); dy = sinf(a); d = 1; }
      px += dx / d * (0.3f - fminf(d, 0.3f)); py += dy / d * (0.3f - fminf(d, 0.3f));
    }
    float pl = hypotf(px, py);
    if (pl > 1e-4f) {
      float mv = fminf(pl, step * 0.35f);
      float nx = u.x + px / pl * mv, ny = u.y + py / pl * mv;
      if (circleFree(nx, ny, urad(u) * 0.9f)) { u.x = nx; u.y = ny; }
    }
  }
  float mx = u.x - x0, my = u.y - y0;
  u.vx = dt > 0 ? mx / dt : 0; u.vy = dt > 0 ? my / dt : 0;
  // walked onto ground too steep to stand on: lose footing
  // (NPCs route round cliffs and only cross one when there's no other way at all; they keep their feet)
  if (u.hero && (mx != 0 || my != 0) && slopeAt(u.x, u.y) > STEEP * 1.1f) {
    // too steep: walking up into it he just can't (stops at the foot); walking down or across it he goes over
    float gx, gy; slopeAt(u.x, u.y, &gx, &gy);
    if (mx * gx + my * gy > 0) {
      u.x = x0; u.y = y0; u.vx = u.vy = 0;
      arrive(u);
      if (G.time - u.climbMsgT > 1.5f) { u.climbMsgT = G.time; say("Too steep to climb"); }
      return;
    }
    startFall(id); return;
  }
  if (mx * mx + my * my > 1e-8f) {
    if (!u.hero && u.moving) u.face = atan2f(my, mx);
    // stride rate follows on-screen speed, so it's the same every direction; backpedalling plays the run backwards
    float back = u.hero && cosf(angDiffF(atan2f(my, mx), u.face)) < -0.3f ? -1.0f : 1.0f;
    u.walkT += back * isoLen(mx, my) * 2.2f;
  }
}

// Soldiers never collide with each other (they share tiles on slots instead); only walls and the map edge push.
static void collide(float dt) {
  (void)dt;
  // push out of walls and the map edge
  for (auto& u : U) {
    if (!u.alive || !isMobile(u) || u.falling) continue;
    float r = urad(u);
    for (int it = 0; it < 2; it++) {
      int x0 = (int)floorf(u.x - r), x1 = (int)floorf(u.x + r), y0 = (int)floorf(u.y - r), y1 = (int)floorf(u.y + r);
      for (int cy = y0; cy <= y1; cy++)
        for (int cx = x0; cx <= x1; cx++) {
          if (passable(cx, cy)) continue;
          float nx = fmaxf((float)cx, fminf(u.x, cx + 1.0f)), ny = fmaxf((float)cy, fminf(u.y, cy + 1.0f));
          float ex = u.x - nx, ey = u.y - ny, d2 = ex * ex + ey * ey;
          if (d2 >= r * r) continue;
          float d = sqrtf(d2);
          if (d < 1e-5f) {
            // centre inside the block: leave by the nearest face
            float l = u.x - cx, rr = cx + 1 - u.x, t = u.y - cy, b = cy + 1 - u.y, m = fminf(fminf(l, rr), fminf(t, b));
            if (m == l) u.x = cx - r; else if (m == rr) u.x = cx + 1 + r; else if (m == t) u.y = cy - r; else u.y = cy + 1 + r;
          } else { u.x += ex / d * (r - d); u.y += ey / d * (r - d); }
        }
    }
    u.x = fmaxf(r, fminf(MW - r, u.x)); u.y = fmaxf(r, fminf(MH - r, u.y));
  }
}

// ---------------------------------------------------------------- combat ----------------------------------------------------------------
static void killUnit(int id, int byTeam) {
  Unit& u = U[id];
  if (!u.alive) return;
  u.alive = false;
  if (UT[u.type].building) {
    int w = UT[u.type].bw;
    for (int y = u.by; y < u.by + w; y++)
      for (int x = u.bx; x < u.bx + w; x++) { Cell& c = M.c[cidx(x, y)]; c.block = B_NONE; c.building = -1; setTerr(x, y, T_DIRT); }
    M.version++;
    for (int k = 0; k < 60; k++) {
      float a = rndf() * 6.283f, s = 0.5f + rndf() * 2.5f;
      g_parts.push_back({u.x + (rndf() - 0.5f) * w, u.y + (rndf() - 0.5f) * w, rndf() * 1.5f, cosf(a) * s, sinf(a) * s, 1 + rndf() * 3, 1.2f, 1.2f, rgba(150, 140, 130)});
    }
    sfxAt(u.x, u.y, 90, 30, 1.2f, 0.6f, W_NOISE);
  } else {
    bool boom = g_lastDmg >= 14 || u.hp < -12;
    int dir = ((int)floorf(u.face / 0.785398f + 0.5f) % 8 + 8) % 8;
    g_corpses.push_back({u.x, u.y, 0, u.team, u.type, dir, boom});
    g_decals.push_back({u.x, u.y, 40, rndi(4)});
    for (int k = 0; k < (boom ? 24 : 10); k++) {
      float a = rndf() * 6.283f, s = 0.5f + rndf() * 1.5f;
      g_parts.push_back({u.x, u.y, 0.3f, cosf(a) * s, sinf(a) * s, 1 + rndf() * 2, 0.6f, 0.6f, rgba(150, 20, 24)});
    }
    sfxAt(u.x, u.y, 300, 90, 0.35f, 0.25f, W_SQUARE);
  }
  if (u.team == 1 && byTeam == 0) { G.kills++; G.gold += UT[u.type].building ? 0 : 8; }
  if (u.team == 0) G.losses++;
}
static void damage(int id, float dmg, int byTeam, int attacker) {
  Unit& u = U[id];
  if (!u.alive) return;
  if (u.prone) dmg *= 0.6f;
  g_lastDmg = dmg;
  u.hp -= dmg; u.hitT = 0.12f;
  if (u.team == 0 && G.time - u.lastHurt > 4 && G.time - G.alertT > 6) { G.alertT = G.time; G.alertX = u.x; G.alertY = u.y; say(UT[u.type].building ? "Base under attack!" : "Units under attack!"); sfx(330, 330, 0.12f, 0.12f, W_TRI); }
  u.lastHurt = G.time;
  // idle units fight back
  if (attacker >= 0 && isMobile(u) && !u.hero && u.orders.empty() && u.target < 0 && canAttack(u) && U[attacker].alive) {
    u.target = attacker; if (!u.autoEngaged) { u.autoEngaged = true; u.homeX = u.x; u.homeY = u.y; }
  }
  if (u.hp <= 0) killUnit(id, byTeam);
}

// ---- attacks, Dota style: wind up (the attack point), the shot itself (hitscan: it lands the instant it fires),
// wind down (backswing), then the cooldown before the next one can start. Moving during the wind-up cancels the
// shot; moving during the wind-down just cuts the animation short.
static const float HERO_HP = 200, HERO_DMG = 20, HERO_RANGE = 14;
// accuracy: a sure hit out to half the range, then falling off in a straight line to 50% at full range
static float hitChance(float d, float range) {
  if (range <= 0 || d <= range * 0.5f) return 1.0f;
  return fmaxf(0.5f, 1.0f - 0.5f * (d - range * 0.5f) / (range * 0.5f));
}
static int g_shotsFired = 0, g_shotsHit = 0;  // for the test
struct AtkTimes { float wind, back, cd, dmg, range; };
static AtkTimes atkTimes(const Unit& u) {
  const UType& T = UT[u.type];
  if (u.hero) return {0.25f, 0.25f, 0.45f, HERO_DMG, HERO_RANGE};
  if (T.building) return {0.2f, 0.15f, T.cd, T.dmg, T.range};
  if (u.type == UT_BRUISER) return {0.45f, 0.4f, T.cd, T.dmg, T.range};
  if (u.type == UT_RUNNER) return {0.15f, 0.2f, T.cd, T.dmg, T.range};
  return {0.3f, 0.3f, T.cd, T.dmg, T.range};
}
static void startAttack(int id, int tid) {
  Unit& u = U[id];
  u.atkPhase = 1; u.atkT = 0; u.atkTgt = tid; u.lastShot = G.time;
}
// the shot: damage lands at once, a thin tracer shows it
static void fireHit(int id) {
  Unit& u = U[id];
  const UType& T = UT[u.type];
  int tid = u.atkTgt;
  if (tid < 0 || tid >= (int)U.size() || !U[tid].alive) return;
  AtkTimes at = atkTimes(u);
  u.atkAnim = 0.22f; u.lastShot = G.time;
  Unit& t = U[tid];
  if (T.melee) {
    damage(tid, at.dmg, u.team, id);
    sfxAt(u.x, u.y, 140, 60, 0.12f, 0.35f, W_NOISE);
    return;
  }
  float z = 2.2f, fx = u.x, fy = u.y;
  if (!T.building) {
    // the muzzle sits where the sprite shows it: facing locked to the 8 directions as seen by the (turned) camera
    float a = floorf((u.face + g_yaw) / 0.785398f + 0.5f) * 0.785398f - g_yaw, f = g_muzzleF[u.type][u.prone];
    z = g_muzzleZ[u.type][u.prone]; fx = u.x + cosf(a) * f; fy = u.y + sinf(a) * f;
  }
  float hx = t.x, hy = t.y, hz = t.prone ? 0.12f : 0.32f;
  if (UT[t.type].building) { float w = (float)UT[t.type].bw; hx = fmaxf((float)t.bx, fminf(u.x, t.bx + w)); hy = fmaxf((float)t.by, fminf(u.y, t.by + w)); hz = 0.8f; }
  float dist = edgeDist(u.x, u.y, t) - urad(u);
  bool hit = UT[t.type].building || rndf() < hitChance(dist, at.range);
  g_shotsFired++;
  if (hit) {
    g_shotsHit++;
    g_tracers.push_back({fx, fy, z, hx + (rndf() - 0.5f) * 0.1f, hy + (rndf() - 0.5f) * 0.1f, hz, 0, u.team});
    for (int k = 0; k < 3; k++) g_parts.push_back({hx, hy, hz, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1 + rndf(), 0.2f, 0.2f, UT[t.type].building ? rgba(200, 190, 170) : rgba(170, 30, 30)});
    damage(tid, at.dmg, u.team, id);
  } else {
    // a miss: the round goes past, close to him, and kicks up dirt behind
    float dx = hx - fx, dy = hy - fy, l = fmaxf(0.01f, hypotf(dx, dy));
    float side = (rndf() < 0.5f ? -1.0f : 1.0f) * (0.35f + rndf() * 0.35f), over = 0.6f + rndf() * 1.5f;
    float mx = hx + (-dy / l) * side + dx / l * over, my = hy + (dx / l) * side + dy / l * over;
    float mz = 0.05f;
    g_tracers.push_back({fx, fy, z, mx, my, mz, 0, u.team});
    for (int k = 0; k < 3; k++) g_parts.push_back({mx, my, mz, (rndf() - 0.5f) * 1.5f, (rndf() - 0.5f) * 1.5f, 1.2f + rndf(), 0.25f, 0.25f, rgba(150, 130, 100)});
  }
  if (u.hero) sfx(2200, 380, 0.09f, 0.2f, W_NOISE);
  else if (u.type == UT_RUNNER) sfxAt(u.x, u.y, 1400, 500, 0.06f, 0.14f, W_NOISE);
  else if (u.type == UT_BRUISER) sfxAt(u.x, u.y, 700, 120, 0.16f, 0.26f, W_NOISE);
  else sfxAt(u.x, u.y, 2200, 400, 0.09f, 0.18f, W_NOISE);
}
// runs every tick for every unit with an attack under way
static void tickAttack(int id, float dt) {
  Unit& u = U[id];
  if (u.atkPhase == 0) return;
  u.atkT += dt;
  int tid = u.atkTgt;
  bool gone = tid < 0 || tid >= (int)U.size() || !U[tid].alive;
  AtkTimes at = atkTimes(u);
  if (u.atkPhase == 1) {
    if (u.moving || gone || edgeDist(u.x, u.y, U[tid]) - urad(u) > at.range + 1.0f) { u.atkPhase = 0; return; }  // cancelled
    if (u.atkT >= at.wind) {
      fireHit(id);
      u.cd = at.cd * (u.hero ? 1.0f : 0.9f + rndf() * 0.2f);
      u.atkPhase = 2; u.atkT = 0;
    }
  } else if (u.atkPhase == 2) {
    if (u.moving || u.atkT >= at.back) u.atkPhase = 0;
  }
}
static void hitWall(int id, int cell) {
  Unit& u = U[id];
  u.cd = UT[u.type].cd; u.atkAnim = 0.22f;
  Cell& c = M.c[cell];
  if (c.block != B_WALL) return;
  c.wallHp -= (int16_t)UT[u.type].dmg;
  sfxAt(u.x, u.y, 180, 90, 0.1f, 0.25f, W_NOISE);
  for (int k = 0; k < 3; k++) g_parts.push_back({cell % MW + 0.5f, cell / MW + 0.5f, 0.5f, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1.5f, 0.4f, 0.4f, rgba(170, 160, 150)});
  if (c.wallHp <= 0) { c.block = B_NONE; M.version++; sfxAt(u.x, u.y, 120, 40, 0.4f, 0.4f, W_NOISE); }
}

// Engage target: shoot when in range, otherwise walk into range. Returns false if the target is gone.
static bool engage(int id, int tid, float dt) {
  Unit& u = U[id];
  if (tid < 0 || tid >= (int)U.size() || !U[tid].alive) return false;
  Unit& t = U[tid];
  float d = edgeDist(u.x, u.y, t) - urad(u);
  float range = UT[u.type].range;
  if (d <= range) {
    if (u.moving) stopMoving(u);
    float want = atan2f(t.y - u.y, t.x - u.x);
    if (isMobile(u)) u.face = want;
    if (u.atkPhase == 0 && u.cd <= 0) startAttack(id, tid);
    return true;
  }
  if (!isMobile(u)) return true;
  bool hold = !u.orders.empty() && u.orders[0].type == O_HOLD;
  if (hold) return false;
  u.chaseT -= dt;
  if (!u.moving || u.chaseT <= 0) {
    float gx = t.x, gy = t.y;
    if (UT[t.type].building) { float w = (float)UT[t.type].bw; gx = fmaxf((float)t.bx - 0.4f, fminf(u.x, t.bx + w + 0.4f)); gy = fmaxf((float)t.by - 0.4f, fminf(u.y, t.by + w + 0.4f)); }
    if (!u.moving || hypotf(u.gx - gx, u.gy - gy) > 0.8f) moveTo(id, gx, gy);
    u.chaseT = 0.5f;
  }
  return true;
}

// ---------------------------------------------------------------- the player's character ----------------------------------------------------------------
static const float HERO_TURN = 16.0f;  // radians per second: a half turn takes about a dozen frames
static inline float angDiff(float a, float b) { return angDiffF(a, b); }
// ---- grenades (a skill: the player's on Q; anyone could throw one)
static const float GREN_RANGE = 7.0f, GREN_RADIUS = 1.9f, GREN_DMG = 75, GREN_CD = 6.0f;
static void throwGrenade(int id, float tx, float ty) {
  Unit& u = U[id];
  float dx = tx - u.x, dy = ty - u.y, d = hypotf(dx, dy);
  if (d > GREN_RANGE) { tx = u.x + dx / d * GREN_RANGE; ty = u.y + dy / d * GREN_RANGE; d = GREN_RANGE; }
  g_gren.push_back({u.x, u.y, tx, ty, 0, 0.45f + d * 0.07f, u.team, id});
  u.atkAnim = 0.22f; u.lastShot = G.time;
  sfxAt(u.x, u.y, 500, 300, 0.08f, 0.12f, W_TRI);
}
static void grenadeBlast(const Grenade& g) {
  float x = g.x1, y = g.y1;
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& t = U[i];
    if (!t.alive || t.team == g.team) continue;
    float d = edgeDist(x, y, t);
    if (d > GREN_RADIUS) continue;
    float dmg = GREN_DMG * (1 - d / GREN_RADIUS) + 12;
    if (UT[t.type].building) dmg *= 0.5f;
    damage(i, dmg, g.team, g.src);
  }
  for (int cy = (int)(y - GREN_RADIUS); cy <= (int)(y + GREN_RADIUS); cy++)
    for (int cx = (int)(x - GREN_RADIUS); cx <= (int)(x + GREN_RADIUS); cx++) {
      if (!inMap(cx, cy)) continue;
      Cell& c = M.c[cidx(cx, cy)];
      if (c.block == B_WALL && hypotf(cx + 0.5f - x, cy + 0.5f - y) < GREN_RADIUS) { c.wallHp -= 120; if (c.wallHp <= 0) { c.block = B_NONE; M.version++; } }
    }
  for (int k = 0; k < 46; k++) {
    float a = rndf() * 6.283f, s = 0.6f + rndf() * 3.2f;
    u32 col = k < 24 ? rgba(255, 150 + rndi(90), 40) : rgba(70, 64, 58);
    g_parts.push_back({x, y, 0.2f, cosf(a) * s, sinf(a) * s, 1.5f + rndf() * 3.5f, 0.5f + rndf() * 0.5f, 1.0f, col});
  }
  g_decals.push_back({x, y, 30, rndi(4)});
  sfxAt(x, y, 160, 30, 0.7f, 0.55f, W_NOISE);
}

// Attack order (M1 on an enemy), Dota style: run until it's in range, stop, turn to it, wind up, fire (hitscan),
// wind down, wait out the cooldown, again, until it dies or you give another order. Any move cancels a wind-up.
// Facing follows the target while attacking (or the throw spot), otherwise the way he runs.
static void heroUpdate(int id, float dt) {
  Unit& u = U[id];
  u.gCd -= dt;
  int tid = u.atkTarget;
  if (tid >= 0 && (tid >= (int)U.size() || !U[tid].alive)) { u.atkTarget = tid = -1; if (u.chase) { u.chase = false; stopMoving(u); } }
  bool aiming = false, inRange = false; float aim = u.lastAim;
  if (u.throwPending) {
    aim = atan2f(u.throwY - u.y, u.throwX - u.x); aiming = true;
  } else if (tid >= 0) {
    Unit& t = U[tid];
    float d = edgeDist(u.x, u.y, t) - urad(u);
    float ax = t.x, ay = t.y;
    if (UT[t.type].building) { float w = (float)UT[t.type].bw; ax = t.bx + w * 0.5f; ay = t.by + w * 0.5f; }
    // once an attack has started he finishes it even if the target steps a little out of range
    inRange = d <= HERO_RANGE || (u.atkPhase != 0 && d <= HERO_RANGE + 1.0f);
    if (inRange) {
      if (u.moving) stopMoving(u);
      aim = atan2f(ay - u.y, ax - u.x); aiming = true;
    } else {
      u.repathT -= dt;
      if (!u.moving || u.repathT <= 0) { moveTo(id, ax, ay); u.repathT = 0.4f; }
    }
  }
  if (aiming) { u.aimHold = 0.5f; u.lastAim = aim; } else u.aimHold -= dt;
  float travel = u.face; bool going = false;
  if (u.moving && !u.needPath && !u.path.empty()) {
    P2 w = u.path[u.pi];
    if (hypotf(w.x - u.x, w.y - u.y) > 1e-3f) { travel = atan2f(w.y - u.y, w.x - u.x); going = true; }
  }
  float want = u.aimHold > 0 ? u.lastAim : going ? travel : u.face;
  float d = angDiff(want, u.face), st = HERO_TURN * dt;
  if (fabsf(d) <= st) u.face = want; else u.face += d > 0 ? st : -st;
  u.face = angDiff(u.face, 0);
  if (fabsf(d) > 0.15f) u.turnSlow = 0.08f; else u.turnSlow = fmaxf(0, u.turnSlow - dt);
  float mul = 1;
  if (going) {
    float c = cosf(angDiff(travel, u.face));
    mul = c >= 0 ? 0.65f + 0.35f * c : 0.65f + 0.15f * c;  // forwards 1, sideways 0.65, backwards 0.5
  }
  if (u.turnSlow > 0) mul *= 0.45f;
  u.moveMul = mul;
  float facingErr = fabsf(angDiff(aim, u.face));
  if (u.throwPending) {
    if (facingErr < 0.2f) { throwGrenade(id, u.throwX, u.throwY); u.throwPending = false; u.gCd = GREN_CD; }
  } else if (inRange && u.atkPhase == 0 && u.cd <= 0 && facingErr < 0.2f) startAttack(id, tid);
  tickAttack(id, dt);
}
// M1 on open ground: run there; it drops the attack order (and cancels a wind-up)
static inline bool heroControllable() { return G.hero >= 0 && U[G.hero].alive && !U[G.hero].falling; }
static void heroMove(float wx, float wy) {
  if (!heroControllable()) return;
  Unit& u = U[G.hero];
  u.orders.clear(); u.orderStarted = false; u.target = -1; u.resCell = -1; u.resSlot = -1; u.chase = false;
  u.atkTarget = -1;
  if (u.atkPhase == 1) u.atkPhase = 0;
  moveTo(G.hero, wx, wy);
}
// M1 on an enemy: go and attack it
static void heroAttack(int tid) {
  if (!heroControllable() || tid < 0) return;
  Unit& u = U[G.hero];
  if (u.atkTarget != tid && u.atkPhase == 1) u.atkPhase = 0;
  u.atkTarget = tid; u.chase = true;
  u.repathT = 0;
}
static void heroStop() {
  if (!heroControllable()) return;
  Unit& u = U[G.hero];
  stopMoving(u); u.orders.clear(); u.atkTarget = -1; u.chase = false; u.throwPending = false;
  if (u.atkPhase == 1) u.atkPhase = 0;
}
// a skill aimed at a spot (grenade): he turns, then throws
static bool heroThrow(float wx, float wy) {
  if (!heroControllable()) return false;
  Unit& u = U[G.hero];
  if (u.gCd > 0) return false;
  u.throwPending = true; u.throwX = wx; u.throwY = wy;
  return true;
}
static int spawnHero() {
  float x = M.px + 4.5f, y = M.py + 4.5f;
  std::vector<P2> used; P2 s;
  if (slotNear(x, y, compOfPoint(x, y), 0.3f, used, s)) { x = s.x; y = s.y; }
  int id = spawnUnit(UT_TROOPER, 0, x, y);
  U[id].hero = true; U[id].hp = U[id].maxHp = HERO_HP;
  G.hero = id; G.heroDeadT = 0;
  return id;
}

// ---------------------------------------------------------------- orders ----------------------------------------------------------------
static void startOrder(int id) {
  Unit& u = U[id];
  u.orderStarted = true; u.target = -1; u.wallTarget = -1; u.autoEngaged = false; u.returning = false; u.wasEngaged = false;
  if (u.orders.empty()) return;
  Order& o = u.orders[0];
  if (o.type == O_MOVE || o.type == O_AMOVE || o.type == O_PATROL) moveTo(id, o.x, o.y);
  else if (o.type == O_HOLD) stopMoving(u);
}
static void popOrder(int id) {
  Unit& u = U[id];
  if (!u.orders.empty()) u.orders.erase(u.orders.begin());
  u.orderStarted = false;
  if (u.orders.empty()) { u.homeX = u.x; u.homeY = u.y; u.target = -1; }
}

static void updateUnit(int id, float dt) {
  Unit& u = U[id];
  const UType& T = UT[u.type];
  u.cd -= dt; u.atkAnim -= dt; u.hitT -= dt;
  if (u.target >= 0 && (u.target >= (int)U.size() || !U[u.target].alive)) u.target = -1;
  if (!u.hero) tickAttack(id, dt);

  if (T.building) {
    if (T.dmg > 0) {
      u.scanT -= dt;
      if (u.target < 0 && u.scanT <= 0) { u.scanT = 0.3f; u.target = acquire(u, T.range); }
      if (u.target >= 0 && edgeDist(u.x, u.y, U[u.target]) - urad(u) > T.range + 1.0f) u.target = -1;
      if (u.target >= 0) engage(id, u.target, dt);
    }
    if (!u.queue.empty()) {
      u.prodT += dt;
      if (u.prodT >= UT[u.queue[0]].buildTime) {
        int type = u.queue[0];
        u.queue.erase(u.queue.begin()); u.prodT = 0;
        // step out of the front door
        std::vector<P2> used; P2 s;
        float ex = u.bx + UT[u.type].bw + 0.5f, ey = u.by + UT[u.type].bw + 0.5f;
        int comp = compOfPoint(ex, ey);
        if (slotNear(ex, ey, comp, UT[type].radius, used, s)) {
          int team = u.team; bool rally = u.hasRally; float rx = u.rallyX, ry = u.rallyY;
          int nid = spawnUnit(type, team, s.x, s.y);  // may reallocate U: don't touch `u` after this
          if (team == 0) { sfx(660, 990, 0.15f, 0.15f, W_TRI); say("Unit ready"); }
          Unit& n = U[nid];
          if (rally) { n.orders.push_back({O_MOVE, rx, ry, -1, 0, 0}); n.group = G.nextGroup++; }
        }
      }
    }
    return;
  }

  if (u.hero) { heroUpdate(id, dt); return; }
  if (!u.orders.empty() && !u.orderStarted) startOrder(id);
  Order* o = u.orders.empty() ? nullptr : &u.orders[0];

  if (!o) {
    // idle: fight what comes close, don't wander too far, then walk back
    if (u.returning) {
      if (!u.moving) u.returning = false;
      return;
    }
    if (u.target >= 0) {
      float leash = u.ai == 1 ? 11.0f : 7.0f;
      float hx = u.ai == 1 ? u.campX : u.homeX, hy = u.ai == 1 ? u.campY : u.homeY;
      if (hypotf(u.x - hx, u.y - hy) > leash && u.ai != 2) { u.target = -1; u.autoEngaged = false; u.returning = true; moveTo(id, hx, hy); return; }
      if (!engage(id, u.target, dt)) u.target = -1;
      return;
    }
    if (u.wallTarget >= 0) {
      if (M.c[u.wallTarget].block != B_WALL) u.wallTarget = -1;
      else {
        float wx = u.wallTarget % MW + 0.5f, wy = u.wallTarget / MW + 0.5f;
        if (hypotf(wx - u.x, wy - u.y) - 0.5f - urad(u) <= fmaxf(T.range, 0.35f)) { if (u.moving) stopMoving(u); u.face = atan2f(wy - u.y, wx - u.x); if (u.cd <= 0) hitWall(id, u.wallTarget); }
        else if (!u.moving) moveTo(id, wx, wy);
        return;
      }
    }
    u.scanT -= dt;
    if (u.scanT <= 0 && canAttack(u)) {
      u.scanT = 0.3f + rndf() * 0.1f;
      int t = acquire(u, T.sight);
      if (t >= 0) {
        u.target = t;
        if (!u.autoEngaged) { u.autoEngaged = true; if (u.ai != 1) { u.homeX = u.x; u.homeY = u.y; } }
        return;
      }
      if (u.autoEngaged && !u.moving) {
        u.autoEngaged = false;
        float hx = u.ai == 1 ? u.campX : u.homeX, hy = u.ai == 1 ? u.campY : u.homeY;
        if (hypotf(u.x - hx, u.y - hy) > 1.5f) { u.returning = true; moveTo(id, hx, hy); }
      }
      if (u.ai == 1 && !u.moving && u.hp < T.hp) u.hp = fminf(T.hp, u.hp + 2);
      // the enemy's wave troops look for something to break when they have nowhere to go
      if (u.ai == 2 && !u.moving) {
        int best = -1; float bd = 3.5f;
        for (int yy = (int)u.y - 3; yy <= (int)u.y + 3; yy++)
          for (int xx = (int)u.x - 3; xx <= (int)u.x + 3; xx++)
            if (inMap(xx, yy) && M.c[cidx(xx, yy)].block == B_WALL) { float d = hypotf(xx + 0.5f - u.x, yy + 0.5f - u.y); if (d < bd) { bd = d; best = cidx(xx, yy); } }
        if (best >= 0) u.wallTarget = best;
        else {
          int tgt = -1; float td = 1e9f;
          for (int i = 0; i < (int)U.size(); i++) if (U[i].alive && U[i].team == 0) { float d = hypotf(U[i].x - u.x, U[i].y - u.y) + (UT[U[i].type].building ? -20 : 0); if (d < td) { td = d; tgt = i; } }
          if (tgt >= 0 && hypotf(U[tgt].x - u.x, U[tgt].y - u.y) > 2) { u.orders.push_back({O_AMOVE, U[tgt].x, U[tgt].y, -1, 0, 0}); }
        }
      }
    }
    return;
  }

  switch (o->type) {
    case O_MOVE:
      if (!u.moving && !u.needPath) popOrder(id);
      break;
    case O_HOLD: {
      u.scanT -= dt;
      if (u.target >= 0 && edgeDist(u.x, u.y, U[u.target]) - urad(u) > T.range) u.target = -1;
      if (u.target < 0 && u.scanT <= 0) { u.scanT = 0.25f; u.target = acquire(u, T.range); }
      if (u.target >= 0) engage(id, u.target, dt);
      break;
    }
    case O_ATTACK:
      if (!engage(id, o->target, dt)) { stopMoving(u); popOrder(id); }
      break;
    case O_AMOVE:
    case O_PATROL: {
      u.scanT -= dt;
      if (u.target < 0 && u.scanT <= 0) {
        u.scanT = 0.25f + rndf() * 0.1f;
        int t = acquire(u, T.sight);
        if (t >= 0) u.target = t;
      }
      if (u.target >= 0) {
        u.wasEngaged = true;
        if (!engage(id, u.target, dt)) u.target = -1;
        if (u.target < 0) { u.wasEngaged = false; moveTo(id, o->x, o->y); }
        break;
      }
      if (u.wasEngaged) { u.wasEngaged = false; moveTo(id, o->x, o->y); break; }
      if (u.wallTarget >= 0) {
        if (M.c[u.wallTarget].block != B_WALL) { u.wallTarget = -1; moveTo(id, o->x, o->y); }
        else {
          float wx = u.wallTarget % MW + 0.5f, wy = u.wallTarget / MW + 0.5f;
          if (hypotf(wx - u.x, wy - u.y) - 0.5f - urad(u) <= fmaxf(T.range, 0.35f)) { if (u.moving) stopMoving(u); u.face = atan2f(wy - u.y, wx - u.x); if (u.cd <= 0) hitWall(id, u.wallTarget); }
          else if (!u.moving) moveTo(id, wx, wy);
        }
        break;
      }
      if (!u.moving && !u.needPath) {
        if (o->type == O_PATROL) { std::swap(o->x, o->x2); std::swap(o->y, o->y2); moveTo(id, o->x, o->y); }
        else {
          // blocked by player walls short of the goal? the enemy starts knocking them down
          if (u.ai == 2 && hypotf(o->x - u.x, o->y - u.y) > 3) {
            int best = -1; float bd = 4.0f;
            for (int yy = (int)u.y - 3; yy <= (int)u.y + 3; yy++)
              for (int xx = (int)u.x - 3; xx <= (int)u.x + 3; xx++)
                if (inMap(xx, yy) && M.c[cidx(xx, yy)].block == B_WALL) { float d = hypotf(xx + 0.5f - u.x, yy + 0.5f - u.y); if (d < bd) { bd = d; best = cidx(xx, yy); } }
            if (best >= 0) { u.wallTarget = best; break; }
          }
          popOrder(id);
        }
      }
      break;
    }
  }
}

// ---------------------------------------------------------------- commands from the player ----------------------------------------------------------------
// Group orders: used by enemy squads (waves) and test squads. Everyone in `ids` must be on one team.
static void issueGroupOrder(const std::vector<int>& ids, int type, float tx, float ty, int target, bool queue) {
  std::vector<int> mob;
  for (int id : ids) if (U[id].alive && isMobile(U[id]) && !U[id].hero) mob.push_back(id);
  if (mob.empty()) return;
  int group = G.nextGroup++;
  if (type == O_ATTACK || type == O_HOLD) {
    for (int id : mob) {
      Unit& u = U[id];
      if (!queue) { u.orders.clear(); u.orderStarted = false; stopMoving(u); }
      u.orders.push_back({type, tx, ty, target, 0, 0});
      u.group = group;
    }
    return;
  }
  // where each unit starts this leg from (its last queued point when shift-queuing)
  std::vector<P2> from;
  float cx = 0, cy = 0;
  for (int id : mob) {
    Unit& u = U[id];
    P2 p = {u.x, u.y};
    if (queue && !u.orders.empty()) { const Order& l = u.orders.back(); if (l.type != O_ATTACK && l.type != O_HOLD) p = {l.x, l.y}; }
    from.push_back(p); cx += p.x; cy += p.y;
  }
  cx /= mob.size(); cy /= mob.size();
  for (int id : mob) U[id].group = group;
  // where they'll stop: a loose cluster of free spots around the click (no tiles, no grid)
  int comp = compOfPoint(from[0].x, from[0].y);
  int N = (int)mob.size();
  std::vector<P2> slots;
  groupSpots(tx, ty, comp, N, group, slots);
  // Formation run: one route for the whole group (from the soldier nearest the middle) and every soldier follows it
  // at his own offset from that soldier, so they run as a loose block keeping their spacing instead of all
  // funnelling onto the same line of tile centres. Narrow spots squeeze the block sideways (and single file if they
  // must), and it opens back up after.
  std::vector<std::vector<P2>> run(N);
  std::vector<P2> endPt(from);
  auto okPt = [&](P2 a, P2 q) {
    int x = (int)floorf(q.x), y = (int)floorf(q.y);
    if (!inMap(x, y) || !passable(x, y) || M.comp[cidx(x, y)] != comp) return false;
    return circleFree(q.x, q.y, 0.24f) && walkLine(a.x, a.y, q.x, q.y, 0.23f) && lineNoSteep(a.x, a.y, q.x, q.y);  // clear of walls and cliffs
  };
  if (N >= 2) {
    int lead = 0; float bd = 1e9f;
    for (int k = 0; k < N; k++) { float d = hypotf(from[k].x - cx, from[k].y - cy); if (d < bd) { bd = d; lead = k; } }
    std::vector<P2> L;
    if (findPath(from[lead].x, from[lead].y, tx, ty, 0.18f, L) && !L.empty()) {
      // the leader's route is straight runs now; cut it into steps about a cell long so every man keeps his place
      // along the way (and the block can squeeze and open up again)
      {
        std::vector<P2> F; P2 a = from[lead];
        for (auto& q : L) {
          float l = hypotf(q.x - a.x, q.y - a.y); int n = std::max(1, (int)(l / 1.0f));
          for (int s = 1; s <= n; s++) F.push_back({a.x + (q.x - a.x) * s / n, a.y + (q.y - a.y) * s / n});
          a = q;
        }
        L.swap(F);
      }
      std::vector<P2> off(N);
      float maxL = 0;
      for (int k = 0; k < N; k++) { off[k] = {from[k].x - from[lead].x, from[k].y - from[lead].y}; maxL = fmaxf(maxL, hypotf(off[k].x, off[k].y)); }
      float Rmax = 0.6f + 0.42f * sqrtf((float)N);  // a scattered selection closes up into a block on the way
      if (maxL > Rmax) for (auto& o : off) { o.x *= Rmax / maxL; o.y *= Rmax / maxL; }
      std::vector<P2> dir(L.size());
      for (size_t i = 0; i < L.size(); i++) {
        P2 a = i ? L[i - 1] : from[lead];
        float dx = L[i].x - a.x, dy = L[i].y - a.y, l = hypotf(dx, dy);
        dir[i] = l > 1e-4f ? P2{dx / l, dy / l} : (i ? dir[i - 1] : P2{1, 0});
      }
      for (int k = 0; k < N; k++) {
        std::vector<P2>& R = run[k];
        P2 prev = from[k];
        float fl = 1;  // how much of the sideways offset is kept (squeezes in narrow spots, recovers after)
        // a bit of life: each man holds his place loosely. He drifts in towards the route by his own amount (so the
        // block is part block, part column), runs a little ahead of or behind his spot, and weaves gently side to side.
        uint32_t rs = (uint32_t)mob[k] * 2654435761u ^ (uint32_t)group * 40503u;
        auto rnd = [&rs]() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs & 0xffffff) / (float)0xffffff; };
        rnd(); rnd();
        float tight = 0.5f + 0.35f * rnd();
        float lag = (rnd() - 0.5f) * 0.5f;
        float wob = (rnd() - 0.5f) * 0.2f;
        for (size_t i = 0; i < L.size(); i++) {
          P2 p = L[i], d = dir[i];
          float a = off[k].x * d.x + off[k].y * d.y + lag;
          wob = fmaxf(-0.2f, fminf(0.2f, wob * 0.85f + (rnd() - 0.5f) * 0.16f));
          P2 lat = {(off[k].x - d.x * (a - lag)) * tight - d.y * wob, (off[k].y - d.y * (a - lag)) * tight + d.x * wob};
          float f1 = fminf(1.0f, fl + 0.35f);
          P2 cand[5] = {{p.x + d.x * a + lat.x * f1, p.y + d.y * a + lat.y * f1},
                        {p.x + d.x * a + lat.x * f1 * 0.5f, p.y + d.y * a + lat.y * f1 * 0.5f},
                        {p.x + d.x * a, p.y + d.y * a},
                        {p.x + lat.x * f1 * 0.5f, p.y + lat.y * f1 * 0.5f},
                        p};
          float cf[5] = {f1, f1 * 0.5f, 0, f1 * 0.5f, 0};
          int pick = -1;
          for (int c = 0; c < 5 && pick < 0; c++) if (okPt(prev, cand[c])) pick = c;
          if (pick >= 0) {
            if (hypotf(cand[pick].x - prev.x, cand[pick].y - prev.y) > 0.05f) R.push_back(cand[pick]);
            prev = cand[pick]; fl = cf[pick];
          } else {
            // no straight line: route round to this soldier's place in the column (or the centre line if that's blocked)
            P2 t = p;
            for (int c = 0; c < 3; c++) {
              int x = (int)floorf(cand[c].x), y = (int)floorf(cand[c].y);
              if (inMap(x, y) && passable(x, y) && M.comp[cidx(x, y)] == comp && circleFree(cand[c].x, cand[c].y, 0.24f)) { t = cand[c]; fl = cf[c]; break; }
              if (c == 2) fl = 0;
            }
            std::vector<P2> sp;
            if (findPath(prev.x, prev.y, t.x, t.y, 0.18f, sp)) for (auto& q : sp) R.push_back(q);
            prev = t;
          }
        }
        endPt[k] = prev;
      }
    }
  }
  // Hand out the stopping spots by where everyone ends up after the run: the total of squared distances from each
  // soldier's end point to his spot is made smallest, so the front of the block takes the deep spots and the back
  // the near ones, and nobody runs through the group.
  int S = (int)slots.size();
  std::vector<std::vector<float>> cost(N, std::vector<float>(S, 1e12f));
  for (int k = 0; k < N; k++)
    for (int s = 0; s < S; s++) {
      P2 p = slots[s];
      float dx = p.x - endPt[k].x, dy = p.y - endPt[k].y;
      cost[k][s] = dx * dx + dy * dy;
    }
  // greedy start (cheapest pair first), then swap pairs while that lowers the total
  std::vector<int> asg(N, -1), owner(S, -1);
  for (int it = 0; it < std::min(N, S); it++) {
    float bc = 1e30f; int bk = -1, bs = -1;
    for (int k = 0; k < N; k++) if (asg[k] < 0) for (int s = 0; s < S; s++) if (owner[s] < 0 && cost[k][s] < bc) { bc = cost[k][s]; bk = k; bs = s; }
    if (bk < 0) break;
    asg[bk] = bs; owner[bs] = bk;
  }
  for (int pass = 0; pass < 40; pass++) {
    bool better = false;
    for (int a = 0; a < N; a++)
      for (int b = a + 1; b < N; b++) {
        int sa = asg[a], sb = asg[b];
        if (sa < 0 || sb < 0) continue;
        if (cost[a][sb] + cost[b][sa] < cost[a][sa] + cost[b][sb] - 1e-3f) { asg[a] = sb; asg[b] = sa; better = true; }
      }
    if (!better) break;
  }
  for (int k = 0; k < N; k++) {
    Unit& u = U[mob[k]];
    float gx = tx, gy = ty;
    if (asg[k] >= 0) { gx = slots[asg[k]].x; gy = slots[asg[k]].y; }
    u.resCell = -1; u.resSlot = -1;
    if (!queue) { u.orders.clear(); u.orderStarted = false; u.target = -1; }
    u.prePath.clear();
    if (!run[k].empty() && u.orders.empty()) {
      // the formation run, then the last few steps onto his slot
      std::vector<P2>& R = run[k];
      P2 g = {gx, gy};
      if (okPt(endPt[k], g)) R.push_back(g);
      else { std::vector<P2> sp; if (findPath(endPt[k].x, endPt[k].y, gx, gy, 0.18f, sp)) for (auto& q : sp) R.push_back(q); else R.push_back(g); }
      u.prePath.swap(R); u.preGX = gx; u.preGY = gy;
    }
    Order o = {type, gx, gy, -1, from[k].x, from[k].y};
    u.orders.push_back(o);
  }
}

static void trainUnit(int bid, int type) {
  if (bid < 0 || !U[bid].alive) return;
  Unit& b = U[bid];
  if ((int)b.queue.size() >= 5) { say("Queue full"); sfx(140, 120, 0.15f, 0.15f, W_SQUARE); return; }
  if (G.gold < UT[type].cost) { say("Not enough gold"); sfx(140, 120, 0.15f, 0.15f, W_SQUARE); return; }
  G.gold -= UT[type].cost;
  b.queue.push_back(type);
  sfx(520, 620, 0.06f, 0.1f, W_TRI);
}

// ---------------------------------------------------------------- world setup ----------------------------------------------------------------
static void newGame(uint32_t seed) {
  U.clear(); g_proj.clear(); g_gren.clear(); g_tracers.clear(); g_decals.clear(); g_corpses.clear(); g_parts.clear(); g_markers.clear(); g_pathQueue.clear();
  G = GameState();
  generateMap(seed);
  ensureConnected();
  G.barracks = spawnBuilding(UT_BARRACKS, 0, M.px, M.py);
  G.fortress = spawnBuilding(UT_FORTRESS, 1, M.ex, M.ey);
  computeComponents();
  buildTerrain();
  buildNavH();
  // the player is one man, in front of the barracks (which is where he comes back if he falls)
  int comp = compOfPoint(M.px + 4.0f, M.py + 4.0f);
  spawnHero();
  U[G.barracks].hasRally = true; U[G.barracks].rallyX = M.px + 5.5f; U[G.barracks].rallyY = M.py + 5.5f;
  // guard camps across the map
  int mainComp = comp;
  int camps = 0;
  for (int tries = 0; tries < 400 && camps < 7; tries++) {
    int x = 12 + rndi(MW - 24), y = 12 + rndi(MH - 24);
    if (hypotf(x - M.px, y - M.py) < 38 || hypotf(x - M.ex, y - M.ey) < 16) continue;
    if (!passable(x, y) || M.comp[cidx(x, y)] != mainComp) continue;
    bool close = false;
    for (auto& u : U) if (u.ai == 1 && hypotf(u.campX - x, u.campY - y) < 18) close = true;
    if (close) continue;
    int n = 3 + rndi(3) + camps / 3;
    std::vector<P2> cu;
    for (int k = 0; k < n; k++) {
      P2 s;
      if (!slotNear(x + 0.5f, y + 0.5f, mainComp, 0.3f, cu, s)) break;
      int t = k == 0 ? 1 : rndi(3);
      int id = spawnUnit(t, 1, s.x, s.y);
      U[id].ai = 1; U[id].campX = s.x; U[id].campY = s.y;
    }
    camps++;
  }
  // fortress guards
  std::vector<P2> fu;
  int fcomp = compOfPoint(M.ex - 1.0f, M.ey - 1.0f);
  for (int k = 0; k < 5; k++) {
    P2 s;
    if (slotNear(M.ex - 1.0f, M.ey - 1.0f, fcomp, 0.3f, fu, s)) { int id = spawnUnit(k < 2 ? 1 : 0, 1, s.x, s.y); U[id].ai = 1; U[id].campX = s.x; U[id].campY = s.y; }
  }
  setYaw(0);
  isoOf(M.px + 3.0f, M.py + 3.0f, groundH(M.px + 3.0f, M.py + 3.0f), g_camX, g_camY);
}

static void sendWave() {
  G.wave++;
  int n = 3 + G.wave * 2; if (n > 22) n = 22;
  Unit& f = U[G.fortress];
  if (!f.alive) return;
  float tx = M.px + 1.0f, ty = M.py + 1.0f;
  if (G.barracks >= 0 && U[G.barracks].alive) { tx = U[G.barracks].x; ty = U[G.barracks].y; }
  std::vector<P2> used;
  int comp = compOfPoint(M.ex - 1.0f, M.ey - 1.0f);
  std::vector<int> ids;
  for (int k = 0; k < n; k++) {
    P2 s;
    if (!slotNear(M.ex - 1.5f, M.ey - 1.5f, comp, 0.3f, used, s)) break;
    int t = (k % 4 == 3) ? 1 : (k % 5 == 4 ? 2 : 0);
    int id = spawnUnit(t, 1, s.x, s.y);
    U[id].ai = 2;
    ids.push_back(id);
  }
  // the wave runs as one group, in formation, to the player's base
  issueGroupOrder(ids, O_AMOVE, tx + 3, ty + 3, -1, false);
  say("Enemy wave incoming!");
  sfx(110, 82, 1.2f, 0.35f, W_SQUARE);
  G.alertT = G.time; G.alertX = M.ex; G.alertY = M.ey;
}

static void simTick(float dt) {
  if (G.state != 0) dt *= 0.25f;
  G.time += dt;
  G.gold += dt * 3.0f;
  memset(g_penalty, 0, sizeof g_penalty);  // no crowd penalties: soldiers pass through each other
  int n = (int)U.size();
  for (int i = 0; i < n; i++) {
    if (!U[i].alive) continue;
    if (U[i].falling) { U[i].hitT -= dt; tickFall(i, dt); continue; }
    updateUnit(i, dt);
  }
  processPathQueue(4.0);
  for (int i = 0; i < n; i++) U[i].remain = U[i].alive && U[i].moving && !U[i].path.empty() ? remainingPath(U[i]) : 0;
  for (int i = 0; i < n; i++) if (U[i].alive && isMobile(U[i]) && !U[i].falling) steer(i, dt);
  collide(dt);
  // going prone: after shooting from the same spot for a moment; up again to move, or once the fight is over
  for (int i = 0; i < n; i++) {
    Unit& u = U[i];
    if (!u.alive || !isMobile(u)) continue;
    if (u.moving || u.falling) { u.prone = false; u.stillFire = 0; continue; }
    if (G.time - u.lastShot < 1.6f) { u.stillFire += dt; if (u.stillFire > 0.9f) u.prone = true; }
    else { u.stillFire = 0; if (G.time - u.lastShot > 5) u.prone = false; }
  }
  // paths that run through freshly built walls get redone
  static int lastVersion = -1;
  if (lastVersion != M.version) {
    lastVersion = M.version;
    for (int i = 0; i < n; i++) {
      Unit& u = U[i];
      if (!u.alive || !u.moving || u.path.empty()) continue;
      float ax = u.x, ay = u.y;
      for (size_t k = u.pi; k < u.path.size(); k++) {
        if (!walkLine(ax, ay, u.path[k].x, u.path[k].y, 0.05f)) { requestPath(i); break; }
        ax = u.path[k].x; ay = u.path[k].y;
      }
    }
  }
  // projectiles
  for (size_t pi = 0; pi < g_proj.size(); pi++) {
    Proj& p = g_proj[pi];
    if (!p.free) continue;
    // straight flight on the ground plane, in small steps so it can't skip over a man
    int ns = (int)ceilf(p.speed * dt / 0.08f);
    for (int k = 0; k < ns && p.speed > 0; k++) {
      p.x += p.vx * dt / ns; p.y += p.vy * dt / ns;
      int cx = (int)floorf(p.x), cy = (int)floorf(p.y);
      if (!inMap(cx, cy)) { p.speed = -1; break; }
      Cell& c = M.c[cidx(cx, cy)];
      if (c.block != B_NONE) {
        if (c.block == B_BUILDING && c.building >= 0 && U[c.building].alive && U[c.building].team != p.team) damage(c.building, p.dmg, p.team, p.src);
        else if (c.block == B_WALL) { c.wallHp -= (int16_t)p.dmg; if (c.wallHp <= 0) { c.block = B_NONE; M.version++; } }
        for (int q = 0; q < 3; q++) g_parts.push_back({p.x, p.y, p.z, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1, 0.25f, 0.25f, rgba(200, 190, 170)});
        p.speed = -1; break;
      }
      for (int i = 0; i < (int)U.size(); i++) {
        Unit& t = U[i];
        if (!t.alive || t.team == p.team || !isMobile(t)) continue;
        if (hypotf(t.x - p.x, t.y - p.y) > urad(t) + 0.06f) continue;
        damage(i, p.dmg, p.team, p.src);
        for (int q = 0; q < 3; q++) g_parts.push_back({p.x, p.y, 0.25f, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1, 0.25f, 0.25f, rgba(200, 30, 30)});
        p.speed = -1; break;
      }
    }
    p.z += (0.25f - p.z) * fminf(1.0f, dt * 4);
    p.life -= dt;
    if (p.life <= 0 && p.speed > 0) { g_parts.push_back({p.x, p.y, 0.05f, 0, 0, 0.5f, 0.3f, 0.3f, rgba(170, 150, 120)}); p.speed = -1; }
    p.tx = p.x + p.vx * 0.02f; p.ty = p.y + p.vy * 0.02f;  // for drawing the streak
  }
  for (auto& p : g_proj) {
    if (p.free) continue;
    if (p.target >= 0 && p.target < (int)U.size() && U[p.target].alive) { p.tx = U[p.target].x; p.ty = U[p.target].y; }
    float dx = p.tx - p.x, dy = p.ty - p.y, d = sqrtf(dx * dx + dy * dy), s = p.speed * dt;
    float tz = p.target >= 0 && UT[U[p.target].type].building ? 0.8f : (p.target >= 0 && U[p.target].prone ? 0.06f : 0.25f);
    if (d <= s + 0.05f) {
      if (p.target >= 0 && U[p.target].alive) {
        damage(p.target, p.dmg, p.team, p.src);
        for (int k = 0; k < 2; k++) g_parts.push_back({p.tx, p.ty, tz, (rndf() - 0.5f) * 2, (rndf() - 0.5f) * 2, 1, 0.2f, 0.2f, rgba(255, 220, 120)});
      }
      p.speed = -1;
    } else { p.x += dx / d * s; p.y += dy / d * s; p.z += (tz - p.z) * fminf(1, s / d); }
  }
  g_proj.erase(std::remove_if(g_proj.begin(), g_proj.end(), [](const Proj& p) { return p.speed < 0; }), g_proj.end());
  for (auto& t : g_tracers) t.t += dt;
  g_tracers.erase(std::remove_if(g_tracers.begin(), g_tracers.end(), [](const Tracer& t) { return t.t > 0.09f; }), g_tracers.end());
  // grenades in the air
  for (size_t k = 0; k < g_gren.size(); k++) {
    g_gren[k].t += dt;
    if (g_gren[k].t >= g_gren[k].dur) { Grenade g = g_gren[k]; g_gren[k].t = -1; grenadeBlast(g); }
  }
  g_gren.erase(std::remove_if(g_gren.begin(), g_gren.end(), [](const Grenade& g) { return g.t < 0; }), g_gren.end());
  for (auto& q : g_parts) { q.x += q.vx * dt; q.y += q.vy * dt; q.z += q.vz * dt; q.vz -= 6 * dt; if (q.z < 0) { q.z = 0; q.vx *= 0.5f; q.vy *= 0.5f; q.vz = 0; } q.life -= dt; }
  g_parts.erase(std::remove_if(g_parts.begin(), g_parts.end(), [](const Particle& p) { return p.life <= 0; }), g_parts.end());
  for (auto& d : g_decals) d.life -= dt;
  g_decals.erase(std::remove_if(g_decals.begin(), g_decals.end(), [](const Decal& d) { return d.life <= 0; }), g_decals.end());
  for (auto& c : g_corpses) c.t += dt;
  g_corpses.erase(std::remove_if(g_corpses.begin(), g_corpses.end(), [](const Corpse& c) { return c.t > 45; }), g_corpses.end());
  for (auto& m : g_markers) m.t += dt;
  g_markers.erase(std::remove_if(g_markers.begin(), g_markers.end(), [](const Marker& m) { return m.t > 0.6f; }), g_markers.end());
  // waves
  if (G.state == 0 && G.fortress >= 0 && U[G.fortress].alive) {
    G.nextWave -= dt;
    if (G.nextWave <= 0) { sendWave(); G.nextWave = 95 - fminf(35, G.wave * 4.0f); }
  }
  // end of game
  if (G.state == 0) {
    if (!U[G.fortress].alive) { G.state = 1; say("Victory!"); sfx(523, 1046, 1.0f, 0.3f, W_TRI); }
    else if (G.hero < 0 || !U[G.hero].alive) {
      // the player's man is down: back at the barracks after a few seconds, or the game is lost with it
      G.heroDeadT += dt;
      bool base = G.barracks >= 0 && U[G.barracks].alive;
      if (!base) { G.state = 2; say("Defeat"); sfx(220, 55, 1.5f, 0.3f, W_SQUARE); }
      else if (G.heroDeadT >= 4) { spawnHero(); say("Back on your feet"); sfx(440, 660, 0.2f, 0.15f, W_TRI); }
    }
  }
}
