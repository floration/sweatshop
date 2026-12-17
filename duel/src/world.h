// The test arena (Quake units, z up, floor at 0) and collision: every solid is an axis-aligned box, and moving boxes
// are swept against them with the Minkowski-expanded slab test, backed off a hair from whatever they hit.
#pragma once

struct Box { V3 mn, mx; float col[4]; float mat, tile; };
static std::vector<Box> gSolids;  // collide and draw
static std::vector<Box> gDeco;    // draw only (light strips)
struct Pad { V3 mn, mx; V3 vel; };
static std::vector<Pad> gPads;
struct Spawn { V3 p; float yaw; };
static std::vector<Spawn> gSpawns;
static std::vector<V3> gNav;  // places the bot wanders between

static const V3 PMIN = {-15, -15, -24}, PMAX = {15, 15, 32};
static const float VIEWH = 26;

static void solid(V3 mn, V3 mx, float r, float g, float b, float tile = 64, float mat = MAT_TILE) {
  Box x = {mn, mx, {r, g, b, 1}, mat, tile};
  gSolids.push_back(x);
}
static void deco(V3 mn, V3 mx, float r, float g, float b) {
  Box x = {mn, mx, {r, g, b, 1}, MAT_EMIT, 0};
  gDeco.push_back(x);
}
// stairs of 16-unit risers between x0..x1; up = +1 rises toward +x, -1 toward -x
static void stairsX(float x0, float x1, float y0, float y1, float top, int up) {
  int n = (int)(top / 16 + 0.5f);
  float run = (x1 - x0) / n;
  for (int k = 0; k < n; k++) {
    float h = 16.0f * (k + 1);
    float a = up > 0 ? x0 + run * k : x1 - run * (k + 1), b = a + run;
    solid({a, y0, 0}, {b, y1, h}, 0.42f, 0.40f, 0.37f, 16);
  }
}
static void stairsY(float y0, float y1, float x0, float x1, float top, int up) {
  int n = (int)(top / 16 + 0.5f);
  float run = (y1 - y0) / n;
  for (int k = 0; k < n; k++) {
    float h = 16.0f * (k + 1);
    float a = up > 0 ? y0 + run * k : y1 - run * (k + 1), b = a + run;
    solid({x0, a, 0}, {x1, b, h}, 0.42f, 0.40f, 0.37f, 16);
  }
}

static void buildArena() {
  gSolids.clear(); gDeco.clear(); gPads.clear(); gSpawns.clear(); gNav.clear();
  const float W = 1024, D = 768, H = 512;
  // shell
  solid({-W - 32, -D - 32, -32}, {W + 32, D + 32, 0}, 0.33f, 0.31f, 0.30f, 64);          // floor
  solid({-W - 32, -D - 32, H}, {W + 32, D + 32, H + 32}, 0.22f, 0.21f, 0.22f, 128);      // ceiling
  solid({-W - 32, -D - 32, 0}, {-W, D + 32, H}, 0.46f, 0.42f, 0.38f, 64);                // west
  solid({W, -D - 32, 0}, {W + 32, D + 32, H}, 0.46f, 0.42f, 0.38f, 64);                  // east
  solid({-W, -D - 32, 0}, {W, -D, H}, 0.44f, 0.41f, 0.38f, 64);                          // south
  solid({-W, D, 0}, {W, D + 32, H}, 0.44f, 0.41f, 0.38f, 64);                            // north
  // long ledges along the north and south walls, stairs at opposite ends
  solid({-640, 576, 0}, {640, 768, 160}, 0.40f, 0.37f, 0.34f, 32);
  solid({-640, -768, 0}, {640, -576, 160}, 0.40f, 0.37f, 0.34f, 32);
  solid({-640, 568, 152}, {640, 576, 160}, 0.70f, 0.45f, 0.20f, 8);   // orange trim on the ledge lips
  solid({-640, -576, 152}, {640, -568, 160}, 0.70f, 0.45f, 0.20f, 8);
  stairsX(640, 880, 576, 768, 160, -1);
  stairsX(-880, -640, -768, -576, 160, +1);
  // centre platform with stairs north and south
  solid({-128, -128, 0}, {128, 128, 64}, 0.38f, 0.36f, 0.40f, 32);
  stairsY(128, 224, -96, 96, 64, -1);
  stairsY(-224, -128, -96, 96, 64, +1);
  // two floating slabs either side of the centre (a running jump from the platform)
  solid({208, -64, 80}, {336, 64, 96}, 0.36f, 0.40f, 0.44f, 32);
  solid({-336, -64, 80}, {-208, 64, 96}, 0.36f, 0.40f, 0.44f, 32);
  // cover walls and two floor-to-ceiling pillars
  solid({-480, -320, 0}, {-448, -96, 160}, 0.48f, 0.44f, 0.40f, 32);
  solid({448, 96, 0}, {480, 320, 160}, 0.48f, 0.44f, 0.40f, 32);
  solid({-560, 300, 0}, {-496, 364, H}, 0.35f, 0.33f, 0.31f, 32);
  solid({496, -364, 0}, {560, -300, H}, 0.35f, 0.33f, 0.31f, 32);
  // high walkways on the short walls, reached by jump pads
  solid({-W, -256, 224}, {-896, 256, 240}, 0.40f, 0.38f, 0.36f, 32);
  solid({896, -256, 224}, {W, 256, 240}, 0.40f, 0.38f, 0.36f, 32);
  solid({-904, -256, 224}, {-896, 256, 240}, 0.70f, 0.45f, 0.20f, 8);
  solid({896, -256, 224}, {904, 256, 240}, 0.70f, 0.45f, 0.20f, 8);
  // jump pads
  gPads.push_back({{-792, -32, 0}, {-728, 32, 4}, {-140, 0, 800}});
  gPads.push_back({{728, -32, 0}, {792, 32, 4}, {140, 0, 800}});
  for (auto& p : gPads) solid(p.mn, p.mx, 0.95f, 0.55f, 0.15f, 0, MAT_EMIT);
  // light strips
  deco({-W, -D + 64, H - 40}, {-W + 4, D - 64, H - 32}, 1.0f, 0.86f, 0.62f);
  deco({W - 4, -D + 64, H - 40}, {W, D - 64, H - 32}, 1.0f, 0.86f, 0.62f);
  deco({-W + 64, D - 4, H - 40}, {W - 64, D, H - 32}, 1.0f, 0.86f, 0.62f);
  deco({-W + 64, -D, H - 40}, {W - 64, -D + 4, H - 32}, 1.0f, 0.86f, 0.62f);
  deco({-560, 512, H - 3}, {560, 528, H}, 0.9f, 0.92f, 1.0f);
  deco({-560, -528, H - 3}, {560, -512, H}, 0.9f, 0.92f, 1.0f);
  deco({-640, 572, 118}, {640, 576, 124}, 0.3f, 0.8f, 1.0f);
  deco({-640, -576, 118}, {640, -572, 124}, 0.3f, 0.8f, 1.0f);
  deco({-200, -200, H - 3}, {200, 200, H}, 0.9f, 0.92f, 1.0f);
  deco({-130, -130, 30}, {130, 130, 34}, 0.3f, 0.8f, 1.0f);
  // spawn points face the middle
  V3 sp[8] = {{950, 680, 25}, {-950, 680, 25}, {950, -680, 25}, {-950, -680, 25}, {0, 430, 25}, {0, -430, 25}, {-620, 0, 25}, {620, 0, 25}};
  for (auto p : sp) gSpawns.push_back({p, atan2f(-p.y, -p.x)});
  V3 nav[] = {{800, 400, 25}, {-800, 400, 25}, {800, -400, 25}, {-800, -400, 25}, {300, 420, 25}, {-300, 420, 25},
              {300, -420, 25}, {-300, -420, 25}, {600, 0, 25}, {-600, 0, 25}, {0, 0, 89}, {0, 680, 185}, {0, -680, 185},
              {-350, 650, 185}, {350, -650, 185}, {-300, 200, 25}, {300, -200, 25}};
  for (auto p : nav) gNav.push_back(p);
}

// ---- traces -------------------------------------------------------------------------------------------------------
struct Tr { float frac; V3 end; V3 n; int ent; };  // ent: -1 nothing, -2 world, >=0 player index

static const float DIST_EPS = 0.03125f;

// sweep point s along d against the box [bmn,bmx]; returns the entry fraction and face normal
static bool sweepBox(V3 s, V3 d, V3 bmn, V3 bmx, float& tHit, V3& nHit) {
  float te = -1e30f, tx = 1e30f; int axis = -1; float sgn = 0;
  for (int i = 0; i < 3; i++) {
    float si = comp(s, i), di = comp(d, i), lo = comp(bmn, i), hi = comp(bmx, i);
    if (fabsf(di) < 1e-12f) {
      if (si <= lo || si >= hi) return false;
      continue;
    }
    float t0 = (lo - si) / di, t1 = (hi - si) / di, sg = -1;
    if (di < 0) { float t = t0; t0 = t1; t1 = t; sg = 1; }
    if (t0 > te) { te = t0; axis = i; sgn = sg; }
    if (t1 < tx) tx = t1;
  }
  if (axis < 0 || te >= tx || tx <= 0 || te >= 1) return false;
  float dl = len(d);
  if (te < 0) {
    // already inside: only count it as a hit if we're (nearly) on the surface, otherwise let the mover escape
    if (te * dl < -1.0f) return false;
    te = 0;
  }
  nHit = {0, 0, 0}; setComp(nHit, axis, sgn);
  tHit = te;
  return true;
}

struct Player;
static bool playerBox(int i, V3& mn, V3& mx);  // defined with the players

// sweep a box [mn,mx] from s to e. ignore = player index to skip; players = also collide with player boxes
static Tr trace(V3 s, V3 e, V3 mn, V3 mx, int ignore, bool players) {
  Tr t; t.frac = 1; t.n = {0, 0, 0}; t.ent = -1;
  V3 d = e - s;
  float best = 1;
  for (auto& b : gSolids) {
    float th; V3 nh;
    if (sweepBox(s, d, b.mn - mx, b.mx - mn, th, nh) && th < best) { best = th; t.n = nh; t.ent = -2; }
  }
  if (players) {
    for (int i = 0; i < 2; i++) {
      if (i == ignore) continue;
      V3 pmn, pmx;
      if (!playerBox(i, pmn, pmx)) continue;
      float th; V3 nh;
      if (sweepBox(s, d, pmn - mx, pmx - mn, th, nh) && th < best) { best = th; t.n = nh; t.ent = i; }
    }
  }
  float dl = len(d);
  if (t.ent != -1 && dl > 0) best = maxf(0, best - DIST_EPS / dl);
  t.frac = t.ent == -1 ? 1 : best;
  t.end = s + d * t.frac;
  return t;
}
static Tr traceLine(V3 s, V3 e, int ignore, bool players) { return trace(s, e, {0, 0, 0}, {0, 0, 0}, ignore, players); }

static void drawArena() {
  for (auto& b : gSolids) boxM(gW, b.mn, b.mx, b.col, b.mat, b.tile);
  for (auto& b : gDeco) boxM(gW, b.mn, b.mx, b.col, b.mat, 0);
}
