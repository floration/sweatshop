// Simulation: units and buildings, orders (move, attack-move, attack, patrol, hold), tile-to-tile path following
// with tile slots (no unit collisions), combat, the enemy (guard camps and timed waves from the fortress), production.
#pragma once
#include <queue>

struct UType { const char* name; float hp, speed, range, sight, dmg, cd, radius; int cost; float buildTime; bool melee, building; int bw; };
static const UType UT[UT_COUNT] = {
    {"Trooper", 60, 2.4f, 4.5f, 7.5f, 9, 0.9f, 0.18f, 50, 5.0f, false, false, 0},
    {"Bruiser", 150, 2.4f, 2.6f, 6.5f, 20, 1.2f, 0.22f, 75, 7.0f, false, false, 0},
    {"Runner", 42, 2.4f, 3.2f, 8.5f, 6, 0.55f, 0.16f, 40, 4.0f, false, false, 0},
    {"Barracks", 1600, 0, 0, 8, 0, 0, 1.0f, 0, 0, false, true, 2},
    {"Fortress", 2600, 0, 6.5f, 9, 14, 1.3f, 1.5f, 0, 0, false, true, 3},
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
  float ix = (wx - wy) * 32, iy = (wx + wy) * 16;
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
// ---- tile slots: up to 5 soldiers per cell, centre first, then the four corners of an X ----
static const int SLOTS = 5;
static const float SLOT_OX[SLOTS] = {0, -0.27f, 0.27f, 0.27f, -0.27f}, SLOT_OY[SLOTS] = {0, -0.27f, -0.27f, 0.27f, 0.27f};
static inline P2 slotPos(int cell, int s) { return {cell % MW + 0.5f + SLOT_OX[s], cell / MW + 0.5f + SLOT_OY[s]}; }
static bool slotTaken(int cell, int s, int except, int exceptGroup = 0) {
  for (int i = 0; i < (int)U.size(); i++) {
    const Unit& o = U[i];
    if (i == except || !o.alive || o.resCell != cell || o.resSlot != s) continue;
    if (exceptGroup && o.group == exceptGroup) continue;
    return true;
  }
  return false;
}
// Stand on the closest free slot: in this cell if there's room, otherwise the nearest cell that has one.
static bool claimSlot(int id) {
  Unit& u = U[id];
  int comp = compOfPoint(u.x, u.y);
  int cx = (int)floorf(u.x), cy = (int)floorf(u.y);
  for (int r = 0; r < 8; r++) {
    float best = 1e9f; int bc = -1, bs = -1;
    for (int y = cy - r; y <= cy + r; y++)
      for (int x = cx - r; x <= cx + r; x++) {
        if (r > 0 && x != cx - r && x != cx + r && y != cy - r && y != cy + r) continue;
        if (!inMap(x, y) || !passable(x, y) || M.comp[cidx(x, y)] != comp) continue;
        int c = cidx(x, y);
        for (int s = 0; s < SLOTS; s++) {
          if (slotTaken(c, s, id)) continue;
          P2 p = slotPos(c, s);
          float d = hypotf(p.x - u.x, p.y - u.y) + s * 0.01f;
          if (d < best) { best = d; bc = c; bs = s; }
        }
      }
    if (bc >= 0) { u.resCell = bc; u.resSlot = bs; return true; }
  }
  return false;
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

// The first n free slots around the clicked cell: fill it (5), then spill into the closest cells. Cells the same
// distance from the click are taken on the side the group is coming from first (approach = walking distance field
// from where the group starts).
static void groupSlots(float tx, float ty, int comp, int n, int group, std::vector<std::pair<int, int>>& out, const std::vector<float>* approach = nullptr) {
  out.clear();
  int cx = (int)floorf(tx), cy = (int)floorf(ty);
  if (!(inMap(cx, cy) && passable(cx, cy) && M.comp[cidx(cx, cy)] == comp)) {
    int ox, oy;
    if (!nearestInComp(tx, ty, comp, ox, oy)) return;
    cx = ox; cy = oy; tx = cx + 0.5f; ty = cy + 0.5f;
  }
  struct C { int c; float d; };
  std::vector<C> cells;
  for (int r = 0; r < 10 && (int)out.size() < n; r++) {
    cells.clear();
    for (int y = cy - r; y <= cy + r; y++)
      for (int x = cx - r; x <= cx + r; x++) {
        if (r > 0 && x != cx - r && x != cx + r && y != cy - r && y != cy + r) continue;
        if (!inMap(x, y) || !passable(x, y) || M.comp[cidx(x, y)] != comp) continue;
        cells.push_back({cidx(x, y), hypotf(x + 0.5f - tx, y + 0.5f - ty) + (approach ? fminf((*approach)[cidx(x, y)], 5000.0f) * 1e-5f : 0.0f)});
      }
    std::sort(cells.begin(), cells.end(), [](const C& a, const C& b) { return a.d < b.d; });
    for (auto& c : cells)
      for (int s = 0; s < SLOTS && (int)out.size() < n; s++)
        if (!slotTaken(c.c, s, -1, group)) out.push_back({c.c, s});
  }
}

static void moveTo(int id, float x, float y) {
  Unit& u = U[id];
  if (u.resSlot >= 0) {  // walking off somewhere other than our slot gives it up
    P2 p = slotPos(u.resCell, u.resSlot);
    if (fabsf(p.x - x) > 0.01f || fabsf(p.y - y) > 0.01f) { u.resCell = -1; u.resSlot = -1; }
  }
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
    // tile to tile: through each cell centre, then the goal slot; leftover step carries round corners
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
    // standing still: settle onto a slot of the tile we're on (or the nearest one with room)
    u.claimT -= dt;
    if (u.resSlot < 0 && u.claimT <= 0) { u.claimT = 0.5f; claimSlot(id); }
    if (u.resSlot >= 0) {
      P2 p = slotPos(u.resCell, u.resSlot);
      float ex = p.x - u.x, ey = p.y - u.y, d = sqrtf(ex * ex + ey * ey), sd = isoLen(ex, ey);
      if (d > 2.5f) { u.resCell = -1; u.resSlot = -1; }  // knocked far off somehow: pick again
      else if (sd <= step) { u.x = p.x; u.y = p.y; }
      else { u.x += ex * step / sd; u.y += ey * step / sd; }
    }
  }
  float mx = u.x - x0, my = u.y - y0;
  u.vx = dt > 0 ? mx / dt : 0; u.vy = dt > 0 ? my / dt : 0;
  if (mx * mx + my * my > 1e-8f) {
    if (!u.hero && (u.moving || u.target < 0)) u.face = atan2f(my, mx);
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
    if (!u.alive || !isMobile(u)) continue;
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

static void fireAt(int id, int tid) {
  Unit& u = U[id];
  const UType& T = UT[u.type];
  u.cd = T.cd * (0.9f + rndf() * 0.2f); u.atkAnim = 0.22f; u.lastShot = G.time;
  if (T.melee) {
    damage(tid, T.dmg, u.team, id);
    sfxAt(u.x, u.y, 140, 60, 0.12f, 0.35f, W_NOISE);
  } else {
    float z = 2.2f, fx = u.x, fy = u.y;
    if (!UT[u.type].building) {
      // the shot leaves from the muzzle (locked to the 8 facings the sprite shows)
      float a = floorf(u.face / 0.785398f + 0.5f) * 0.785398f, f = g_muzzleF[u.type][u.prone];
      z = g_muzzleZ[u.type][u.prone]; fx = u.x + cosf(a) * f; fy = u.y + sinf(a) * f;
    }
    g_proj.push_back({fx, fy, z, U[tid].x, U[tid].y, tid, u.team, T.dmg, 16.0f, false, id});
    if (u.type == UT_RUNNER) sfxAt(u.x, u.y, 1400, 500, 0.06f, 0.14f, W_NOISE);
    else if (u.type == UT_BRUISER) sfxAt(u.x, u.y, 700, 120, 0.16f, 0.26f, W_NOISE);
    else sfxAt(u.x, u.y, 2200, 400, 0.09f, 0.18f, W_NOISE);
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
    if (u.cd <= 0) fireAt(id, tid);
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
static const float HERO_HP = 200, HERO_DMG = 12, HERO_CD = 0.32f, HERO_RANGE = 10, HERO_SHOT_SPEED = 18;
static const float HERO_TURN = 16.0f;  // radians per second: a half turn takes about a dozen frames
static inline float angDiff(float a, float b) { return angDiffF(a, b); }
static void heroShoot(int id, float aim) {
  Unit& u = U[id];
  u.cd = HERO_CD; u.atkAnim = 0.22f; u.lastShot = G.time;
  // the shot flies along the exact aim line from the man's centre; it starts just in front of him at muzzle height
  float c = cosf(aim), s = sinf(aim);
  Proj p = {u.x + c * 0.2f, u.y + s * 0.2f, g_muzzleZ[u.type][u.prone], 0, 0, -1, u.team, HERO_DMG, HERO_SHOT_SPEED, false, id};
  p.free = true; p.vx = c * HERO_SHOT_SPEED; p.vy = s * HERO_SHOT_SPEED; p.life = HERO_RANGE / HERO_SHOT_SPEED;
  g_proj.push_back(p);
  sfx(2200, 380, 0.09f, 0.2f, W_NOISE);
}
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

// Facing: towards what he's attacking (or throwing at) while it's in reach, and for a moment after; otherwise the
// way he runs. Turning takes a few frames and slows him down; running with his back or side to where he's going is
// slower too. An attack order doesn't stop a run: he shoots over his shoulder on the way. Given while standing (or
// as the last thing you clicked) he closes in until the target is in range.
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
    inRange = d <= HERO_RANGE - 0.3f;
    if (inRange) { aim = atan2f(ay - u.y, ax - u.x); aiming = true; }
    if (u.chase) {
      // close in, then stand and shoot
      u.repathT -= dt;
      if (d <= HERO_RANGE * 0.8f) { if (u.moving) stopMoving(u); }
      else if (!u.moving || u.repathT <= 0) { moveTo(id, ax, ay); u.repathT = 0.5f; }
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
  } else if (inRange && u.cd <= 0 && facingErr < 0.12f) heroShoot(id, aim);
}
// M1 on open ground: run there (an attack order stays on, so he keeps shooting on the way, but he stops chasing)
static void heroMove(float wx, float wy) {
  if (G.hero < 0 || !U[G.hero].alive) return;
  Unit& u = U[G.hero];
  u.orders.clear(); u.orderStarted = false; u.target = -1; u.resCell = -1; u.resSlot = -1; u.chase = false;
  moveTo(G.hero, wx, wy);
}
// M1 on an enemy: attack it. Already running somewhere: keep running and shoot it on the way. Standing: go get it.
static void heroAttack(int tid) {
  if (G.hero < 0 || !U[G.hero].alive || tid < 0) return;
  Unit& u = U[G.hero];
  u.atkTarget = tid;
  u.chase = !u.moving || u.chase;
  u.repathT = 0;
}
static void heroStop() {
  if (G.hero < 0 || !U[G.hero].alive) return;
  Unit& u = U[G.hero];
  stopMoving(u); u.orders.clear(); u.atkTarget = -1; u.chase = false; u.throwPending = false;
}
// a skill aimed at a spot (grenade): he turns, then throws
static bool heroThrow(float wx, float wy) {
  if (G.hero < 0 || !U[G.hero].alive) return false;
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
  // slots: the clicked tile takes 5 (centre, then the corners of an X), the rest spill into the closest tiles
  int comp = compOfPoint(from[0].x, from[0].y);
  int N = (int)mob.size();
  std::vector<int> startCell(N);
  for (int k = 0; k < N; k++) {
    int x = (int)floorf(from[k].x), y = (int)floorf(from[k].y);
    startCell[k] = inMap(x, y) ? cidx(x, y) : -1;
  }
  std::vector<float> approach;
  distField(startCell, approach);
  std::vector<std::pair<int, int>> slots;
  groupSlots(tx, ty, comp, N, group, slots, &approach);
  // Formation run: one route for the whole group (from the soldier nearest the middle) and every soldier follows it
  // at his own offset from that soldier, so they run as a loose block keeping their spacing instead of all
  // funnelling onto the same line of tile centres. Narrow spots squeeze the block sideways (and single file if they
  // must), and it opens back up after.
  std::vector<std::vector<P2>> run(N);
  std::vector<P2> endPt(from);
  auto okPt = [&](P2 a, P2 q) {
    int x = (int)floorf(q.x), y = (int)floorf(q.y);
    if (!inMap(x, y) || !passable(x, y) || M.comp[cidx(x, y)] != comp) return false;
    return circleFree(q.x, q.y, 0.24f) && walkLine(a.x, a.y, q.x, q.y, 0.23f);  // clear of walls by a soldier's width
  };
  if (N >= 2) {
    int lead = 0; float bd = 1e9f;
    for (int k = 0; k < N; k++) { float d = hypotf(from[k].x - cx, from[k].y - cy); if (d < bd) { bd = d; lead = k; } }
    std::vector<P2> L;
    if (findPath(from[lead].x, from[lead].y, tx, ty, 0.18f, L) && !L.empty()) {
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
  // Hand out the slots by where everyone ends up after the run: the total of squared distances from each
  // soldier's end point to his slot is made smallest, so the front of the block takes the deep spots and the back
  // the near ones, and nobody runs through the group.
  int S = (int)slots.size();
  std::vector<std::vector<float>> cost(N, std::vector<float>(S, 1e12f));
  for (int k = 0; k < N; k++)
    for (int s = 0; s < S; s++) {
      P2 p = slotPos(slots[s].first, slots[s].second);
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
    if (asg[k] >= 0) {
      const auto& sl = slots[asg[k]];
      P2 p = slotPos(sl.first, sl.second); gx = p.x; gy = p.y;
      if (!queue || u.orders.empty()) { u.resCell = sl.first; u.resSlot = sl.second; }
    }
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
  U.clear(); g_proj.clear(); g_gren.clear(); g_decals.clear(); g_corpses.clear(); g_parts.clear(); g_markers.clear(); g_pathQueue.clear();
  G = GameState();
  generateMap(seed);
  ensureConnected();
  G.barracks = spawnBuilding(UT_BARRACKS, 0, M.px, M.py);
  G.fortress = spawnBuilding(UT_FORTRESS, 1, M.ex, M.ey);
  computeComponents();
  buildTerrain();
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
  g_camX = (M.px + 2 - (M.py + 2)) * 32.0f; g_camY = (M.px + M.py + 6) * 16.0f - groundH(M.px + 3.0f, M.py + 3.0f) * 32;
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
  for (int i = 0; i < n; i++) if (U[i].alive) updateUnit(i, dt);
  processPathQueue(4.0);
  for (int i = 0; i < n; i++) U[i].remain = U[i].alive && U[i].moving && !U[i].path.empty() ? remainingPath(U[i]) : 0;
  for (int i = 0; i < n; i++) if (U[i].alive && isMobile(U[i])) steer(i, dt);
  collide(dt);
  // going prone: after shooting from the same spot for a moment; up again to move, or once the fight is over
  for (int i = 0; i < n; i++) {
    Unit& u = U[i];
    if (!u.alive || !isMobile(u)) continue;
    if (u.moving) { u.prone = false; u.stillFire = 0; continue; }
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
