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

// players are Quake 3 size x PSCALE (goochie: 1.25x): collision box, eye height, hit capsule and drawn model all
// grow; speeds, jumps, step height, weapons and the map stay Quake 3's
static const float PSCALE = 1.25f;
static const V3 PMIN = {-15 * PSCALE, -15 * PSCALE, -24 * PSCALE}, PMAX = {15 * PSCALE, 15 * PSCALE, 32 * PSCALE};
static const float VIEWH = 26 * PSCALE;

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

// ---- map brushes ----------------------------------------------------------------------------------------------------
// A loaded Quake 3 map collides the way Quake 3 does: convex brushes (sets of planes), and a box swept through one
// is the box's centre swept through the brush pushed out by the box's extent along each plane (CM_TraceThroughBrush).
// mask bit 0: blocks players (solid + playerclip), bit 1: blocks shots (solid only).
struct Plane { V3 n; float d; };
struct Brush { uint32_t p0, np, mask; V3 mn, mx; uint32_t nOrig; };  // nOrig: planes from the .map, the rest are bevels
static bool gBevels = true;  // selftest switches this off to show what the bevels fix
static std::vector<Plane> gPlanes;
static std::vector<Brush> gBrushes;
static bool gHaveMap = false;
static V3 gMapMn = {0, 0, 0}, gMapMx = {0, 0, 0};
struct Tele { V3 mn, mx, dest; float yaw; };
static std::vector<Tele> gTeles;
// weapon: a weapon_* entity (not an ammo_* box); gun: which of our guns it is (W_ index, -1 = by its type's group)
struct MapItem { int type; V3 p; bool weapon = false; int gun = -1; };
static std::vector<MapItem> gMapItems;
// broadphase: brushes binned on a 2D grid of 128-unit cells
static const float GCELL = 128;
static int gGW = 0, gGH = 0;
static std::vector<std::vector<uint32_t>> gGrid;
static std::vector<uint32_t> gStamp;
static uint32_t gStampN = 0;

static void gridBuild() {
  gGW = (int)ceilf((gMapMx.x - gMapMn.x) / GCELL) + 1;
  gGH = (int)ceilf((gMapMx.y - gMapMn.y) / GCELL) + 1;
  gGrid.assign((size_t)gGW * gGH, {});
  gStamp.assign(gBrushes.size(), 0);
  for (uint32_t i = 0; i < gBrushes.size(); i++) {
    const Brush& b = gBrushes[i];
    int x0 = (int)floorf((b.mn.x - gMapMn.x) / GCELL), x1 = (int)floorf((b.mx.x - gMapMn.x) / GCELL);
    int y0 = (int)floorf((b.mn.y - gMapMn.y) / GCELL), y1 = (int)floorf((b.mx.y - gMapMn.y) / GCELL);
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < gGH; y++)
      for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < gGW; x++) gGrid[(size_t)y * gGW + x].push_back(i);
  }
}

static const float SURF_EPS = 0.125f;  // SURFACE_CLIP_EPSILON
// Movers with a square footprint centred on their origin (players, the camera) collide with the world as an upright
// cylinder of radius = half that width: against a plane its nearest point sits r * |n.xy| in from the axis instead
// of at a box corner, so sloped and diagonal walls are met by a round body.
static bool cylShape(V3 mn, V3 mx) { return mx.x > 0 && mn.x == -mx.x && mn.y == -mx.y && mx.x == mx.y; }
static void traceBrush(const Brush& b, V3 s, V3 e, V3 mn, V3 mx, float& frac, V3& nrm, bool& allSolid) {
  float enter = -1, leave = 1;
  int clip = -1;
  bool getout = false, startout = false;
  bool cyl = cylShape(mn, mx);
  uint32_t npl = gBevels || !b.nOrig ? b.np : b.nOrig;
  for (uint32_t k = 0; k < npl; k++) {
    const Plane& p = gPlanes[b.p0 + k];
    float od;
    if (cyl) od = -mx.x * sqrtf(p.n.x * p.n.x + p.n.y * p.n.y) + (p.n.z < 0 ? mx.z : mn.z) * p.n.z;
    else { V3 ofs = {p.n.x < 0 ? mx.x : mn.x, p.n.y < 0 ? mx.y : mn.y, p.n.z < 0 ? mx.z : mn.z}; od = dot(ofs, p.n); }
    float dist = p.d - od;
    float d1 = dot(s, p.n) - dist, d2 = dot(e, p.n) - dist;
    if (d2 > 0) getout = true;
    if (d1 > 0) startout = true;
    if (d1 > 0 && (d2 >= SURF_EPS || d2 >= d1)) return;  // entirely in front of this plane: misses the brush
    if (d1 <= 0 && d2 <= 0) continue;
    if (d1 > d2) {
      float f = (d1 - SURF_EPS) / (d1 - d2);
      if (f < 0) f = 0;
      if (f > enter) { enter = f; clip = (int)k; }
    } else {
      float f = (d1 + SURF_EPS) / (d1 - d2);
      if (f > 1) f = 1;
      if (f < leave) leave = f;
    }
  }
  if (!startout) {  // started inside: only stuck if we also end inside (moving out is allowed)
    if (!getout) { allSolid = true; frac = 0; nrm = {0, 0, 1}; }
    return;
  }
  if (enter < leave && enter > -1 && enter < frac && clip >= 0) {
    frac = enter < 0 ? 0 : enter;
    nrm = gPlanes[b.p0 + clip].n;
  }
}
// sweep box [mn,mx] from s to e through every map brush matching mask
static float traceWorld(V3 s, V3 e, V3 mn, V3 mx, uint32_t mask, V3& nrm, bool& allSolid) {
  float frac = 1;
  allSolid = false;
  if (gBrushes.empty()) return 1;
  V3 lo = {minf(s.x, e.x) + mn.x - 1, minf(s.y, e.y) + mn.y - 1, minf(s.z, e.z) + mn.z - 1};
  V3 hi = {maxf(s.x, e.x) + mx.x + 1, maxf(s.y, e.y) + mx.y + 1, maxf(s.z, e.z) + mx.z + 1};
  int x0 = (int)floorf((lo.x - gMapMn.x) / GCELL), x1 = (int)floorf((hi.x - gMapMn.x) / GCELL);
  int y0 = (int)floorf((lo.y - gMapMn.y) / GCELL), y1 = (int)floorf((hi.y - gMapMn.y) / GCELL);
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 >= gGW) x1 = gGW - 1;
  if (y1 >= gGH) y1 = gGH - 1;
  if (++gStampN == 0) { std::fill(gStamp.begin(), gStamp.end(), 0); gStampN = 1; }
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
      for (uint32_t bi : gGrid[(size_t)y * gGW + x]) {
        if (gStamp[bi] == gStampN) continue;
        gStamp[bi] = gStampN;
        const Brush& b = gBrushes[bi];
        if (!(b.mask & mask)) continue;
        if (b.mn.x > hi.x || b.mx.x < lo.x || b.mn.y > hi.y || b.mx.y < lo.y || b.mn.z > hi.z || b.mx.z < lo.z) continue;
        traceBrush(b, s, e, mn, mx, frac, nrm, allSolid);
        if (allSolid) return 0;
      }
  return frac;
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
// sweep point s along d against an upright cylinder (centre c.xy, radius r, z from z0 to z1)
static bool sweepVCyl(V3 s, V3 d, float cx, float cy, float r, float z0, float z1, float& tHit, V3& nHit) {
  float ox = s.x - cx, oy = s.y - cy;
  float a = d.x * d.x + d.y * d.y, b = ox * d.x + oy * d.y, c = ox * ox + oy * oy - r * r;
  if (a < 1e-12f || c < 0) return false;  // moving straight up/down, or already inside the round part
  float h = b * b - a * c;
  if (h < 0) return false;
  float t = (-b - sqrtf(h)) / a;
  if (t < 0 || t >= 1) return false;
  float z = s.z + d.z * t;
  if (z <= z0 || z >= z1) return false;
  tHit = t;
  nHit = norm(V3{ox + d.x * t, oy + d.y * t, 0});
  return true;
}
// sweep an upright cylinder (radius r, z offsets zlo..zhi from its origin) from s along d against the box
// [bmn,bmx]: the Minkowski sum is the box grown by r along x, along y, and a rounded cylinder at each vertical edge
static bool sweepCylBox(V3 s, V3 d, V3 bmn, V3 bmx, float r, float zlo, float zhi, float& tHit, V3& nHit) {
  bool hit = false; float best = 2; V3 bn = {0, 0, 0};
  float th; V3 nh;
  V3 lo = {bmn.x - r, bmn.y, bmn.z - zhi}, hi = {bmx.x + r, bmx.y, bmx.z - zlo};
  if (sweepBox(s, d, lo, hi, th, nh) && th < best) { best = th; bn = nh; hit = true; }
  lo = {bmn.x, bmn.y - r, bmn.z - zhi}; hi = {bmx.x, bmx.y + r, bmx.z - zlo};
  if (sweepBox(s, d, lo, hi, th, nh) && th < best) { best = th; bn = nh; hit = true; }
  for (int k = 0; k < 4; k++) {
    float cx = k & 1 ? bmx.x : bmn.x, cy = k & 2 ? bmx.y : bmn.y;
    if (sweepVCyl(s, d, cx, cy, r, bmn.z - zhi, bmx.z - zlo, th, nh) && th < best) { best = th; bn = nh; hit = true; }
  }
  if (hit) { tHit = best; nHit = bn; }
  return hit;
}

struct Player;
static bool playerBox(int i, V3& mn, V3& mx);  // defined with the players
// Shots (point traces) and splash test players against a vertical capsule; player movement still uses the box.
// The capsule's size comes from the F1 debug menu: radius, total height, and a height offset of its bottom from the
// box bottom (crouching shrinks the height the same way the box shrinks).
static float gHitR = 14, gHitH = 56, gHitZ = 0;
static bool playerCapsule(int i, V3& a, V3& b, float& r);  // defined with the players: axis end points + radius
// first hit of segment s + d*t (t in 0..1) with the capsule [a,b] radius r
static bool segCapsule(V3 s, V3 d, V3 a, V3 b, float r, float& tHit, V3& nHit) {
  float L = len(d);
  if (L < 1e-6f) return false;
  V3 rd = d * (1.0f / L);
  V3 ba = b - a, oa = s - a;
  float baba = dot(ba, ba);
  auto closest = [&](V3 p) {
    float k = baba > 1e-6f ? clampf(dot(p - a, ba) / baba, 0, 1) : 0;
    return a + ba * k;
  };
  // already inside
  { V3 c = closest(s); if (len(s - c) < r) { tHit = 0; nHit = len(s - c) > 1e-4f ? norm(s - c) : rd * -1; return true; } }
  float best = 1e30f;
  // the round side
  float bard = dot(ba, rd), baoa = dot(ba, oa), rdoa = dot(rd, oa), oaoa = dot(oa, oa);
  float qa = baba - bard * bard, qb = baba * rdoa - baoa * bard, qc = baba * oaoa - baoa * baoa - r * r * baba;
  if (qa > 1e-6f) {
    float h = qb * qb - qa * qc;
    if (h >= 0) {
      float t = (-qb - sqrtf(h)) / qa, y = baoa + t * bard;
      if (t >= 0 && y > 0 && y < baba) best = t;
    }
  }
  // the two end caps
  for (int k = 0; k < 2; k++) {
    V3 oc = s - (k ? b : a);
    float hb = dot(rd, oc), hc = dot(oc, oc) - r * r, h = hb * hb - hc;
    if (h > 0) { float t = -hb - sqrtf(h); if (t >= 0 && t < best) best = t; }
  }
  if (best > L) return false;
  tHit = best / L;
  V3 p = s + rd * best;
  nHit = norm(p - closest(p));
  return true;
}

// sweep a box [mn,mx] from s to e. ignore = player index to skip; players = also collide with player boxes
static Tr trace(V3 s, V3 e, V3 mn, V3 mx, int ignore, bool players) {
  Tr t; t.frac = 1; t.n = {0, 0, 0}; t.ent = -1;
  V3 d = e - s;
  float best = 1;
  bool cyl = cylShape(mn, mx);
  for (auto& b : gSolids) {
    float th; V3 nh;
    bool h = cyl ? sweepCylBox(s, d, b.mn, b.mx, mx.x, mn.z, mx.z, th, nh) : sweepBox(s, d, b.mn - mx, b.mx - mn, th, nh);
    if (h && th < best) { best = th; t.n = nh; t.ent = -2; }
  }
  if (players) {
    bool shot = mn.x == 0 && mn.y == 0 && mn.z == 0 && mx.x == 0 && mx.y == 0 && mx.z == 0;
    for (int i = 0; i < 2; i++) {
      if (i == ignore) continue;
      float th; V3 nh;
      if (shot) {
        V3 ca, cb; float cr;
        if (!playerCapsule(i, ca, cb, cr)) continue;
        if (segCapsule(s, d, ca, cb, cr, th, nh) && th < best) { best = th; t.n = nh; t.ent = i; }
      } else {
        V3 pmn, pmx;
        if (!playerBox(i, pmn, pmx)) continue;
        if (sweepBox(s, d, pmn - mx, pmx - mn, th, nh) && th < best) { best = th; t.n = nh; t.ent = i; }
      }
    }
  }
  float dl = len(d);
  if (t.ent != -1 && dl > 0) best = maxf(0, best - DIST_EPS / dl);
  if (!gBrushes.empty()) {
    // a point trace is a shot (passes player clip), anything with size is a player moving
    bool point = mn.x == 0 && mn.y == 0 && mn.z == 0 && mx.x == 0 && mx.y == 0 && mx.z == 0;
    V3 bn = {0, 0, 1}; bool as;
    float bf = traceWorld(s, e, mn, mx, point ? 2u : 1u, bn, as);
    if ((as || bf < 1) && (t.ent == -1 || bf < best)) { best = bf; t.n = bn; t.ent = -2; }
  }
  t.frac = t.ent == -1 ? 1 : best;
  t.end = s + d * t.frac;
  return t;
}
static Tr traceLine(V3 s, V3 e, int ignore, bool players) { return trace(s, e, {0, 0, 0}, {0, 0, 0}, ignore, players); }
// would a box at p overlap anything solid for players?
static bool boxInSolid(V3 p, V3 mn, V3 mx) {
  V3 a = p + mn, b = p + mx;
  bool cyl = cylShape(mn, mx);
  for (auto& s : gSolids) {
    if (!(a.x < s.mx.x && b.x > s.mn.x && a.y < s.mx.y && b.y > s.mn.y && a.z < s.mx.z && b.z > s.mn.z)) continue;
    if (!cyl) return true;
    // round footprint: overlapping only if the box's nearest point is inside the circle
    float qx = clampf(p.x, s.mn.x, s.mx.x) - p.x, qy = clampf(p.y, s.mn.y, s.mx.y) - p.y;
    if (qx * qx + qy * qy < mx.x * mx.x) return true;
  }
  V3 n; bool as;
  traceWorld(p, p, mn, mx, 1, n, as);
  return as;
}
static bool boxesTouch(V3 amn, V3 amx, V3 bmn, V3 bmx) {
  return amn.x < bmx.x && amx.x > bmn.x && amn.y < bmx.y && amx.y > bmn.y && amn.z < bmx.z && amx.z > bmn.z;
}

static void drawArena() {
  for (auto& b : gSolids) boxM(gW, b.mn, b.mx, b.col, b.mat, b.tile);
  for (auto& b : gDeco) boxM(gW, b.mn, b.mx, b.col, b.mat, 0);
}
