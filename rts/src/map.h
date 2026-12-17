// The 128x128 grid map: terrain per cell (drawn with the overworld tiles), blocking things on cells (ruin walls,
// boulders, crates, player walls, buildings), movement cost per cell, and connected regions for the pathfinder.
#pragma once
#include <queue>

static const int MW = 128, MH = 128, MN = MW * MH;
enum Terr : uint8_t { T_GRASS, T_DIRT, T_SAND, T_ROCKY, T_FOREST, T_SHALLOW, T_WATER, T_DEEP };
enum Block : uint8_t { B_NONE, B_RUIN, B_BOULDER, B_CRATE, B_WALL, B_BUILDING };

struct Cell {
  uint8_t terr = T_GRASS, sheet = SH_T1, tile = 0;
  uint8_t block = B_NONE, bsheet = 0, btile = 0;
  int16_t wallHp = 0;
  int16_t building = -1;  // unit index of the building standing here
};

struct Map {
  Cell c[MN];
  uint32_t seed = 1;
  int version = 0;  // bumps whenever passability changes
  int comp[MN];     // connected region id (-1 for blocked)
  int compVersion = -1;
  int px = 14, py = 14, ex = 112, ey = 112;  // player barracks, enemy fortress (top-left cells)
};
static Map M;

// Smooth terrain (Comanche / Delta Force style heightfield): a height per cell from the generator, blurred onto a
// vertex grid 4 per tile, lit by slope and coloured by ground type with noise. Water surfaces sit flat at 0.
static const int TG = 4, TVW = MW * TG + 1, TVH = MH * TG + 1;
static float g_elev[MN];               // per cell, in height units (1 unit = 32 px up on screen)
static float g_vh[TVW * TVH];          // height at each terrain vertex (0.25 cells apart)
static uint32_t g_vc[TVW * TVH];       // lit colour at each vertex
static uint8_t g_vwet[TVW * TVH];      // 0 land .. 255 open water (shimmer)
static float g_slope[MN];              // steepest slope in each cell, height units per cell
static float g_maxH = 0;               // highest point on the map
static const float STEEP = 1.5f;       // cells steeper than this are cliffs: routes avoid them, and you fall off them
static inline bool steepCell(int x, int y) { return x >= 0 && y >= 0 && x < MW && y < MH && g_slope[y * MW + x] > STEEP; }
// slope of the ground at a point (height units per cell)
static inline float slopeAt(float wx, float wy, float* gxo = 0, float* gyo = 0);
static inline float groundH(float wx, float wy) {
  float fx = wx * TG, fy = wy * TG;
  if (fx < 0) fx = 0; if (fy < 0) fy = 0;
  if (fx > TVW - 1.001f) fx = TVW - 1.001f; if (fy > TVH - 1.001f) fy = TVH - 1.001f;
  int ix = (int)fx, iy = (int)fy; float tx = fx - ix, ty = fy - iy;
  const float* r0 = g_vh + iy * TVW + ix; const float* r1 = r0 + TVW;
  return (r0[0] * (1 - tx) + r0[1] * tx) * (1 - ty) + (r1[0] * (1 - tx) + r1[1] * tx) * ty;
}
static inline float slopeAt(float wx, float wy, float* gxo, float* gyo) {
  const float e = 0.15f;
  float gx = (groundH(wx + e, wy) - groundH(wx - e, wy)) / (2 * e), gy = (groundH(wx, wy + e) - groundH(wx, wy - e)) / (2 * e);
  if (gxo) { *gxo = gx; *gyo = gy; }
  return sqrtf(gx * gx + gy * gy);
}
static inline bool inMap(int x, int y) { return x >= 0 && y >= 0 && x < MW && y < MH; }
// Camera yaw (M2 drag turns it). The view stays the same top-down iso pitch; the world turns about the map centre.
static float g_yaw = 0, g_yc = 1, g_ys = 0;
static inline void setYaw(float a) {
  a = fmodf(a, 6.2831853f); if (a < 0) a += 6.2831853f;
  g_yaw = a; g_yc = cosf(a); g_ys = sinf(a);
}
static inline void yawRot(float dx, float dy, float& rx, float& ry) { rx = dx * g_yc - dy * g_ys; ry = dx * g_ys + dy * g_yc; }
// world point to unscrolled iso pixels (before camera and zoom)
static inline void isoOf(float wx, float wy, float z, float& ix, float& iy) {
  float rx, ry; yawRot(wx - MW * 0.5f, wy - MH * 0.5f, rx, ry);
  ix = (rx - ry) * 32; iy = (rx + ry + MW) * 16 - z * 32;
}
// how far "into the screen" a point is: bigger is nearer the viewer (painter's order)
static inline float depthOf(float wx, float wy) { float rx, ry; yawRot(wx - MW * 0.5f, wy - MH * 0.5f, rx, ry); return rx + ry; }
static inline int cidx(int x, int y) { return y * MW + x; }
static inline bool passable(int x, int y) {
  if (!inMap(x, y)) return false;
  const Cell& c = M.c[cidx(x, y)];
  return c.block == B_NONE && c.terr != T_WATER && c.terr != T_DEEP;
}
// Soldiers walk at one constant speed on any ground, so every walkable cell costs the same: routes are the
// shortest walk.
static inline float cellCost(int x, int y) { (void)x; (void)y; return 1.0f; }

static void computeComponents() {
  if (M.compVersion == M.version) return;
  static int stack[MN];
  for (int i = 0; i < MN; i++) M.comp[i] = -1;
  int id = 0;
  for (int i = 0; i < MN; i++) {
    if (M.comp[i] >= 0 || !passable(i % MW, i / MW)) continue;
    int sp = 0; stack[sp++] = i; M.comp[i] = id;
    while (sp) {
      int k = stack[--sp], x = k % MW, y = k / MW;
      static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
      for (int d = 0; d < 4; d++) {
        int nx = x + DX[d], ny = y + DY[d];
        if (!passable(nx, ny)) continue;
        int j = cidx(nx, ny);
        if (M.comp[j] < 0) { M.comp[j] = id; stack[sp++] = j; }
      }
    }
    id++;
  }
  M.compVersion = M.version;
}
static inline int compAt(int x, int y) { computeComponents(); return inMap(x, y) ? M.comp[cidx(x, y)] : -1; }

// ---------------------------------------------------------------- generation ----------------------------------------------------------------
static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rndu() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float rndf() { return (rndu() & 0xffffff) / 16777216.0f; }
static inline int rndi(int n) { return n > 0 ? (int)(rndu() % (uint32_t)n) : 0; }
static inline uint32_t hash2(int x, int y, uint32_t s) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
static float vnoise(float x, float y, uint32_t s) {
  int xi = (int)floorf(x), yi = (int)floorf(y);
  float fx = x - xi, fy = y - yi;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  auto h = [&](int a, int b) { return (hash2(a, b, s) & 0xffff) / 65535.0f; };
  float a = h(xi, yi), b = h(xi + 1, yi), c = h(xi, yi + 1), d = h(xi + 1, yi + 1);
  return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float fbm(float x, float y, uint32_t s) {
  float v = 0, a = 0.5f, t = 0;
  for (int o = 0; o < 4; o++) { v += vnoise(x, y, s + o * 101) * a; t += a; x *= 2.03f; y *= 2.03f; a *= 0.5f; }
  return v / t;
}

static void setTerr(int x, int y, uint8_t t) {
  Cell& c = M.c[cidx(x, y)];
  c.terr = t;
  uint32_t h = hash2(x, y, M.seed * 7 + 3);
  switch (t) {
    case T_GRASS: {
      static const uint8_t g1[] = {3, 4, 9, 10, 0, 1};
      if ((h >> 8) % 7 == 0) { c.sheet = SH_T2; c.tile = (h >> 12) % 2 ? 8 : 14; }
      else { c.sheet = SH_T1; c.tile = g1[(h >> 4) % 6]; }
      break;
    }
    case T_DIRT: { static const uint8_t d1[] = {5, 7, 2, 11}; c.sheet = SH_T1; c.tile = d1[(h >> 4) % 4]; break; }
    case T_SAND: c.sheet = SH_T2; c.tile = (h >> 5) % 3 == 0 ? 6 : 17; break;
    case T_ROCKY: { static const uint8_t r3[] = {3, 4, 5, 9, 10}; c.sheet = SH_T3; c.tile = r3[(h >> 4) % 5]; break; }
    case T_FOREST: c.sheet = SH_FOREST; c.tile = (h >> 4) % 15; break;
    case T_SHALLOW: c.sheet = SH_WATER; c.tile = 12 + (h >> 4) % 2; break;
    case T_WATER: c.sheet = SH_WATER; c.tile = (h >> 4) % 2 ? 0 : 3; break;
    case T_DEEP: c.sheet = SH_WATER; c.tile = (h >> 4) % 2 ? 1 : 4; break;
  }
}
static void setBlock(int x, int y, uint8_t b) {
  Cell& c = M.c[cidx(x, y)];
  c.block = b;
  uint32_t h = hash2(x, y, M.seed * 13 + 5);
  if (b == B_RUIN || b == B_WALL) { c.bsheet = SH_BRICK; static const uint8_t t[] = {0, 2, 4, 6, 16, 18, 20, 22}; c.btile = t[(h >> 4) % 8]; }
  else if (b == B_BOULDER) { c.bsheet = SH_STONE; static const uint8_t t[] = {16, 18, 20, 22, 0, 2}; c.btile = t[(h >> 4) % 6]; }
  else if (b == B_CRATE) { c.bsheet = SH_CRATES; c.btile = (h >> 4) % 24; }
  if (b == B_WALL) c.wallHp = 300;
  M.version++;
}

static float distToBase(int x, int y) {
  float a = hypotf(x - (M.px + 1.0f), y - (M.py + 1.0f)), b = hypotf(x - (M.ex + 1.5f), y - (M.ey + 1.5f));
  return fminf(a, b);
}

static void ruinBox(int x0, int y0, int w, int h, float decay) {
  for (int y = y0; y <= y0 + h; y++)
    for (int x = x0; x <= x0 + w; x++) {
      if (!inMap(x, y)) continue;
      bool edge = x == x0 || x == x0 + w || y == y0 || y == y0 + h;
      if (M.c[cidx(x, y)].terr >= T_SHALLOW) setTerr(x, y, T_DIRT);
      if (!edge) { if (rndf() < 0.5f) setTerr(x, y, T_DIRT); continue; }
      if (rndf() < decay) continue;
      setBlock(x, y, B_RUIN);
    }
  // doorways on two or three sides
  int doors = 2 + rndi(2);
  for (int d = 0; d < doors; d++) {
    int side = rndi(4), k;
    for (int t = 0; t < 2; t++) {
      if (side < 2) { k = x0 + 1 + rndi(w - 2); int y = side == 0 ? y0 : y0 + h; for (int q = 0; q < 2; q++) if (inMap(k + q, y)) M.c[cidx(k + q, y)].block = B_NONE; }
      else { k = y0 + 1 + rndi(h - 2); int x = side == 2 ? x0 : x0 + w; for (int q = 0; q < 2; q++) if (inMap(x, k + q)) M.c[cidx(x, k + q)].block = B_NONE; }
      break;
    }
  }
  // an inner wall with a gap
  if (w > 6 && rndf() < 0.7f) {
    int ix = x0 + w / 2, gap = y0 + 1 + rndi(h - 2);
    for (int y = y0 + 1; y < y0 + h; y++) if (y != gap && y != gap + 1 && inMap(ix, y)) setBlock(ix, y, B_RUIN);
  }
}

static void generateMap(uint32_t seed) {
  M = Map();
  M.seed = seed; g_rng = seed * 2654435761u + 7; if (!g_rng) g_rng = 1;
  M.px = 12 + rndi(4); M.py = 12 + rndi(4); M.ex = 110 + rndi(4); M.ey = 110 + rndi(4);
  float ox = rndf() * 1000, oy = rndf() * 1000;
  for (int y = 0; y < MH; y++)
    for (int x = 0; x < MW; x++) {
      float h = fbm(x / 34.0f + ox, y / 34.0f + oy, seed);
      float m = fbm(x / 22.0f + oy, y / 22.0f + ox, seed + 77);
      float edge = fminf(fminf(x, y), fminf(MW - 1 - x, MH - 1 - y));
      if (edge < 6) h -= (6 - edge) * 0.03f;
      float db = distToBase(x, y);
      if (db < 16) h = h + (0.52f - h) * (1 - db / 16);
      uint8_t t;
      if (h < 0.3f) t = T_DEEP;
      else if (h < 0.35f) t = T_WATER;
      else if (h < 0.38f) t = T_SAND;
      else if (h > 0.68f) t = T_ROCKY;
      else if (m > 0.6f && db > 12) t = T_FOREST;
      else if (m < 0.34f) t = T_DIRT;
      else t = T_GRASS;
      setTerr(x, y, t);
      g_elev[cidx(x, y)] = (h - 0.35f) * 6.0f;
      if (t == T_ROCKY && h > 0.73f && (hash2(x, y, seed + 9) & 255) < 150 && db > 14) setBlock(x, y, B_BOULDER);
    }
  // a river running corner to corner across the middle with a few shallow fords
  {
    float a0 = rndf() * 0.5f + 0.2f;
    float x = 0, y = MH * a0; bool vertical = rndu() & 1;
    if (vertical) { x = MW * a0; y = 0; }
    int fords = 0, step = 0, nextFord = 25 + rndi(15);
    while (inMap((int)x, (int)y)) {
      float ang = (vertical ? 1.5708f : 0.0f) + (vnoise(step * 0.05f, 3.3f, seed + 5) - 0.5f) * 2.2f;
      bool ford = step >= nextFord && step < nextFord + 3;
      if (step == nextFord + 3) { fords++; nextFord += 28 + rndi(18); }
      for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
          int cx = (int)x + dx, cy = (int)y + dy;
          if (!inMap(cx, cy) || distToBase(cx, cy) < 13) continue;
          Cell& c = M.c[cidx(cx, cy)];
          c.block = B_NONE;
          setTerr(cx, cy, ford ? T_SHALLOW : (dx == 0 && dy == 0 ? T_DEEP : T_WATER));
        }
      x += cosf(ang) * 0.7f; y += sinf(ang) * 0.7f; step++;
      if (step > 600) break;
    }
  }
  // ruins
  for (int i = 0; i < 9; i++) {
    int w = 6 + rndi(8), h = 5 + rndi(7);
    int x0 = 8 + rndi(MW - 16 - w), y0 = 8 + rndi(MH - 16 - h);
    bool ok = true;
    for (int y = y0 - 2; y <= y0 + h + 2 && ok; y++)
      for (int x = x0 - 2; x <= x0 + w + 2 && ok; x++)
        if (distToBase(x, y) < 14) ok = false;
    if (ok) ruinBox(x0, y0, w, h, 0.12f + rndf() * 0.2f);
  }
  // long broken walls that make chokepoints
  for (int i = 0; i < 5; i++) {
    int x = 10 + rndi(MW - 20), y = 10 + rndi(MH - 20), len = 12 + rndi(18), dir = rndi(4);
    int dx = dir == 0 ? 1 : dir == 1 ? 0 : dir == 2 ? 1 : 1, dy = dir == 0 ? 0 : dir == 1 ? 1 : dir == 2 ? 1 : -1;
    for (int k = 0; k < len; k++) {
      int cx = x + dx * k, cy = y + dy * k;
      if (!inMap(cx, cy) || distToBase(cx, cy) < 14) continue;
      if (k % 9 == 4 || k % 9 == 5) continue;
      if (M.c[cidx(cx, cy)].terr >= T_SHALLOW) continue;
      setBlock(cx, cy, B_RUIN);
      if (dx && dy && inMap(cx + dx, cy)) setBlock(cx + dx, cy, B_RUIN);  // diagonal walls need to be solid
    }
  }
  // crate stacks
  for (int i = 0; i < 26; i++) {
    int x = 4 + rndi(MW - 8), y = 4 + rndi(MH - 8);
    int n = 2 + rndi(5);
    for (int k = 0; k < n; k++) {
      int cx = x + rndi(3) - 1, cy = y + rndi(3) - 1;
      if (inMap(cx, cy) && passable(cx, cy) && distToBase(cx, cy) > 9) setBlock(cx, cy, B_CRATE);
    }
  }
  // base pads
  for (int y = M.py - 3; y <= M.py + 4; y++) for (int x = M.px - 3; x <= M.px + 4; x++) if (inMap(x, y)) { M.c[cidx(x, y)].block = B_NONE; setTerr(x, y, T_DIRT); }
  for (int y = M.ey - 3; y <= M.ey + 5; y++) for (int x = M.ex - 3; x <= M.ex + 5; x++) if (inMap(x, y)) { M.c[cidx(x, y)].block = B_NONE; setTerr(x, y, T_DIRT); }
  M.version++;
}

// Bakes the smooth terrain from the finished map: heights (rivers and lakes cut down below the flat water line,
// then blurred so banks and hills roll), and a lit colour per vertex.
static void buildTerrain() {
  // per-cell heights: water cells pushed below the waterline
  static float e[MN], t2[MN];
  for (int i = 0; i < MN; i++) {
    float v = g_elev[i];
    uint8_t t = M.c[i].terr;
    if (t == T_DEEP) v = fminf(v, -0.7f);
    else if (t == T_WATER) v = fminf(v, -0.4f);
    else if (t == T_SHALLOW) v = fminf(v, -0.12f);
    else v = fmaxf(v, 0.06f);
    // boulder fields are crags in the ground itself (still impassable), not cubes
    if (M.c[i].block == B_BOULDER) v += 1.1f + (hash2(i, 7, M.seed) & 255) / 255.0f * 0.9f;
    e[i] = v;
  }
  // blur twice (3x3), so banks and slopes roll instead of stepping
  for (int pass = 0; pass < 2; pass++) {
    for (int y = 0; y < MH; y++)
      for (int x = 0; x < MW; x++) {
        float s = 0, w = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx, ny = y + dy;
            if (!inMap(nx, ny)) continue;
            float k = (dx == 0 && dy == 0) ? 2.0f : 1.0f;
            s += e[cidx(nx, ny)] * k; w += k;
          }
        t2[cidx(x, y)] = s / w;
      }
    memcpy(e, t2, sizeof e);
  }
  // land stays above the waterline, water stays below it, whatever the blur did
  for (int i = 0; i < MN; i++) {
    uint8_t t = M.c[i].terr;
    bool wet = t == T_DEEP || t == T_WATER || t == T_SHALLOW;
    if (wet) e[i] = fminf(e[i], t == T_SHALLOW ? -0.08f : -0.25f);
    else e[i] = fmaxf(e[i], 0.04f);
  }
  // vertices: bilinear between cell centres, then the waterline cap
  static const float TC[8][3] = {{0.34f, 0.47f, 0.20f}, {0.47f, 0.38f, 0.25f}, {0.74f, 0.66f, 0.46f}, {0.52f, 0.50f, 0.46f},
                                 {0.17f, 0.31f, 0.13f}, {0.32f, 0.50f, 0.55f}, {0.17f, 0.34f, 0.52f}, {0.10f, 0.22f, 0.42f}};
  auto cellE = [&](int x, int y) { x = x < 0 ? 0 : x >= MW ? MW - 1 : x; y = y < 0 ? 0 : y >= MH ? MH - 1 : y; return e[cidx(x, y)]; };
  static float raw[TVW * TVH];
  for (int j = 0; j < TVH; j++)
    for (int i = 0; i < TVW; i++) {
      float fx = i / (float)TG - 0.5f, fy = j / (float)TG - 0.5f;
      int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
      float h = (cellE(x0, y0) * (1 - tx) + cellE(x0 + 1, y0) * tx) * (1 - ty) + (cellE(x0, y0 + 1) * (1 - tx) + cellE(x0 + 1, y0 + 1) * tx) * ty;
      raw[j * TVW + i] = h;
    }
  // Mountains: big terraced massifs on top of the rolling ground. Each terrace is a flat shelf; between shelves the
  // ground climbs in a sheer cliff, except where a ramp-noise opens a gentle slope up. Kept off the bases and away
  // from rivers and lakes, so there are still wide flats to fight on.
  static float wetD[MN];
  {
    static int q[MN]; int qh = 0, qt = 0;
    for (int i = 0; i < MN; i++) {
      uint8_t t = M.c[i].terr;
      if (t == T_WATER || t == T_DEEP || t == T_SHALLOW) { wetD[i] = 0; q[qt++] = i; } else wetD[i] = 1e9f;
    }
    while (qh < qt) {
      int c = q[qh++], x = c % MW, y = c / MW;
      const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
      for (int d = 0; d < 4; d++) {
        int nx = x + DX[d], ny = y + DY[d];
        if (!inMap(nx, ny)) continue;
        int n = cidx(nx, ny);
        if (wetD[n] > wetD[c] + 1) { wetD[n] = wetD[c] + 1; q[qt++] = n; }
      }
    }
  }
  auto sstep = [](float a, float b, float x) { float t = (x - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); };
  auto wetAt = [&](float wx, float wy) {
    float fx = wx - 0.5f, fy = wy - 0.5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
    auto w = [&](int x, int y) { x = x < 0 ? 0 : x >= MW ? MW - 1 : x; y = y < 0 ? 0 : y >= MH ? MH - 1 : y; return fminf(wetD[cidx(x, y)], 40.0f); };
    return (w(x0, y0) * (1 - tx) + w(x0 + 1, y0) * tx) * (1 - ty) + (w(x0, y0 + 1) * (1 - tx) + w(x0 + 1, y0 + 1) * tx) * ty;
  };
  auto mtnMask = [&](float wx, float wy) {
    float m = fbm(wx / 30.0f, wy / 30.0f, M.seed + 555);
    float mask = sstep(0.52f, 0.68f, m);
    float db = fminf(hypotf(wx - M.px - 1, wy - M.py - 1), hypotf(wx - M.ex - 1, wy - M.ey - 1));
    mask *= sstep(13.0f, 22.0f, db) * sstep(2.0f, 6.0f, wetAt(wx, wy));
    float edge = fminf(fminf(wx, wy), fminf(MW - wx, MH - wy));
    return mask * sstep(1.0f, 5.0f, edge);
  };
  // a pass through the mountains: the lowest walk from base to fortress gets a valley cut along it, so the two
  // sides are always joined by ground you can walk without climbing a cliff
  static float passD[MN];
  {
    static float D[MN]; static int par[MN];
    for (int i = 0; i < MN; i++) { D[i] = 1e9f; par[i] = -1; passD[i] = 1e9f; }
    struct HN { float d; int i; bool operator<(const HN& o) const { return d > o.d; } };
    std::priority_queue<HN> pq;
    int s = cidx(M.px + 1, M.py + 1), t = -1;
    D[s] = 0; pq.push({0, s});
    while (!pq.empty()) {
      HN n = pq.top(); pq.pop();
      if (n.d > D[n.i]) continue;
      int x = n.i % MW, y = n.i / MW;
      if (hypotf(x - M.ex - 1.0f, y - M.ey - 1.0f) < 3.6f) { t = n.i; break; }  // at the fortress
      for (int d = 0; d < 8; d++) {
        static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
        int nx = x + DX[d], ny = y + DY[d];
        if (!inMap(nx, ny)) continue;
        int j = cidx(nx, ny);
        if (!passable(nx, ny)) continue;
        float c = (d < 4 ? 1.0f : 1.414f) * (1 + mtnMask(nx + 0.5f, ny + 0.5f) * 12);
        if (n.d + c < D[j]) { D[j] = n.d + c; par[j] = n.i; pq.push({D[j], j}); }
      }
    }
    static int q[MN]; int qh = 0, qt = 0;
    for (int c = t; c >= 0; c = par[c]) { passD[c] = 0; q[qt++] = c; }
    while (qh < qt) {
      int c = q[qh++], x = c % MW, y = c / MW;
      for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
          int nx = x + dx, ny = y + dy;
          if (!inMap(nx, ny)) continue;
          int n = cidx(nx, ny);
          if (passD[n] > passD[c] + 1) { passD[n] = passD[c] + 1; q[qt++] = n; }
        }
    }
  }
  auto passAt = [&](float wx, float wy) {
    float fx = wx - 0.5f, fy = wy - 0.5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
    auto w = [&](int x, int y) { x = x < 0 ? 0 : x >= MW ? MW - 1 : x; y = y < 0 ? 0 : y >= MH ? MH - 1 : y; return fminf(passD[cidx(x, y)], 20.0f); };
    return (w(x0, y0) * (1 - tx) + w(x0 + 1, y0) * tx) * (1 - ty) + (w(x0, y0 + 1) * (1 - tx) + w(x0 + 1, y0 + 1) * tx) * ty;
  };
  // Canyon country (Grand Canyon style): winding canyons cut down through a raised mesa. Each canyon is a random
  // meandering line; the ground around it is lifted into a high flat plateau, and towards the line it steps down
  // in banded ledges and sheer walls to a flat canyon floor. Past the plateau the mesa ends in its own stepped cliffs.
  static float canD[MN], canW[MN];
  {
    for (int i = 0; i < MN; i++) { canD[i] = 1e9f; canW[i] = 3; }
    uint32_t rs = M.seed * 7919u + 13u;
    auto rnd = [&rs]() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs & 0xffffff) / (float)0xffffff; };
    struct HN { float d; int i; bool operator<(const HN& o) const { return d > o.d; } };
    std::priority_queue<HN> pq;
    int K = 6;
    for (int k = 0; k < K; k++) {
      float x = 12 + rnd() * (MW - 24), y = 12 + rnd() * (MH - 24), a = rnd() * 6.2832f;
      float w = 2.2f + rnd() * 2.6f;
      for (int dir = 0; dir < 2; dir++) {  // grow both ways from the seed point
        float px = x, py = y, pa = a + dir * 3.14159f;
        for (int s = 0; s < 120; s++) {
          pa += (fbm(px / 9.0f, py / 9.0f, M.seed + 300 + k) - 0.5f) * 0.9f;
          px += cosf(pa) * 0.7f; py += sinf(pa) * 0.7f;
          int cx = (int)floorf(px), cy = (int)floorf(py);
          if (!inMap(cx, cy)) break;
          int c = cidx(cx, cy);
          if (canD[c] > 0) { canD[c] = 0; canW[c] = w; pq.push({0, c}); }
        }
      }
    }
    while (!pq.empty()) {
      HN n = pq.top(); pq.pop();
      if (n.d > canD[n.i]) continue;
      int x = n.i % MW, y = n.i / MW;
      for (int d = 0; d < 8; d++) {
        static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
        int nx = x + DX[d], ny = y + DY[d];
        if (!inMap(nx, ny)) continue;
        int j = cidx(nx, ny);
        float nd = n.d + (d < 4 ? 1.0f : 1.414f);
        if (nd < canD[j]) { canD[j] = nd; canW[j] = canW[n.i]; pq.push({nd, j}); }
      }
    }
  }
  auto canAt = [&](float wx, float wy, float& w) {
    float fx = wx - 0.5f, fy = wy - 0.5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
    auto at = [&](int x, int y) { x = x < 0 ? 0 : x >= MW ? MW - 1 : x; y = y < 0 ? 0 : y >= MH ? MH - 1 : y; return cidx(x, y); };
    int a = at(x0, y0), b = at(x0 + 1, y0), c = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
    w = canW[a];
    return (fminf(canD[a], 60.0f) * (1 - tx) + fminf(canD[b], 60.0f) * tx) * (1 - ty) + (fminf(canD[c], 60.0f) * (1 - tx) + fminf(canD[d], 60.0f) * tx) * ty;
  };
  static float vcan[TVW * TVH];  // how much canyon-country colouring a vertex gets
  g_maxH = 0;
  for (int j = 0; j < TVH; j++)
    for (int i = 0; i < TVW; i++) {
      float h = raw[j * TVW + i];
      float v = fmaxf(h, 0.0f);  // water surfaces are flat at 0
      vcan[j * TVW + i] = 0;
      if (h >= 0) {
        float wx = i / (float)TG, wy = j / (float)TG;
        float keep = sstep(1.5f, 7.0f, passAt(wx, wy));
        float db = fminf(hypotf(wx - M.px - 1, wy - M.py - 1), hypotf(wx - M.ex - 1, wy - M.ey - 1));
        float edge = fminf(fminf(wx, wy), fminf(MW - wx, MH - wy));
        float area = sstep(13.0f, 22.0f, db) * sstep(2.0f, 6.0f, wetAt(wx, wy)) * sstep(1.0f, 5.0f, edge);
        // canyon + mesa profile by distance from the canyon line
        float cw, cd = canAt(wx, wy, cw);
        float floorR = cw * 0.45f, wallR = cw * 1.9f, rimR = wallR + 7.0f + cw, outR = rimR + 4.0f;
        float rn = fbm(wx / 9.0f, wy / 9.0f, M.seed + 91);
        float ramp = 0.12f + 0.6f * sstep(0.6f, 0.72f, rn);  // mostly sheer, here and there a way up
        float prof = 0;
        // here and there a long gentle trail up (walkable): a straight slope instead of the ledges
        float trail = sstep(0.62f, 0.7f, fbm(wx / 13.0f, wy / 13.0f, M.seed + 555));
        float lin = fminf(sstep(floorR, floorR + 9.0f, cd), 1 - sstep(rimR, rimR + 9.0f, cd));
        if (cd < floorR) prof = 0;
        else if (cd < wallR) {
          float s = (cd - floorR) / (wallR - floorR) * 3, fl = floorf(s), fr = s - fl;  // three ledges up the wall
          prof = (fl + sstep(1 - ramp, 1.0f, fr)) / 3;
        } else if (cd < rimR) prof = 1;
        else if (cd < outR) {
          float s = (1 - (cd - rimR) / (outR - rimR)) * 2, fl = floorf(s), fr = s - fl;  // the mesa's outer edge
          prof = (fl + sstep(1 - ramp, 1.0f, fr)) / 2;
        }
        prof += (lin - prof) * trail;
        float mesa = prof * 7.0f * area * keep;
        vcan[j * TVW + i] = (1 - sstep(rimR, rimR + 9.0f, cd)) * area * keep;
        float mask = mtnMask(wx, wy) * keep;
        float add = 0;
        if (mask > 0) {
          const float L = 2.2f;
          float s = mask * 7.5f / L, fl = floorf(s), fr = s - fl;
          float rn = fbm(wx / 11.0f, wy / 11.0f, M.seed + 77);
          float w = 0.1f + 0.65f * sstep(0.56f, 0.7f, rn);  // narrow: a cliff; wide: a walkable ramp
          add = (fl + sstep(1 - w, 1.0f, fr)) * L;
          add += (fbm(wx * 0.6f, wy * 0.6f, M.seed + 3) - 0.5f) * 0.35f * mask;
        }
        v += fmaxf(0.0f, fmaxf(add, mesa));
      }
      g_vh[j * TVW + i] = v;
      g_maxH = fmaxf(g_maxH, v);
    }
  // how steep each cell gets (height units per cell, steepest point in it): too steep and you fall
  for (int y = 0; y < MH; y++)
    for (int x = 0; x < MW; x++) {
      float mx = 0;
      for (int j = y * TG; j <= y * TG + TG; j++)
        for (int i = x * TG; i <= x * TG + TG; i++) {
          int il = i > 0 ? i - 1 : i, ir = i < TVW - 1 ? i + 1 : i, ju = j > 0 ? j - 1 : j, jd = j < TVH - 1 ? j + 1 : j;
          float gx = (g_vh[j * TVW + ir] - g_vh[j * TVW + il]) * TG / (ir - il), gy = (g_vh[jd * TVW + i] - g_vh[ju * TVW + i]) * TG / (jd - ju);
          mx = fmaxf(mx, sqrtf(gx * gx + gy * gy));
        }
      g_slope[cidx(x, y)] = mx;
      // nothing sits on a cliff face: ruins, crates and boulders there are gone
      Cell& c = M.c[cidx(x, y)];
      if (mx > STEEP && (c.block == B_RUIN || c.block == B_CRATE || c.block == B_BOULDER)) { c.block = B_NONE; M.version++; }
    }
  // colour and light
  const float LX = -0.62f, LY = -0.30f, LZ = 0.72f;
  for (int j = 0; j < TVH; j++)
    for (int i = 0; i < TVW; i++) {
      int k = j * TVW + i;
      float wx = i / (float)TG, wy = j / (float)TG;
      // ground type blended from the four cells around the vertex
      float fx = wx - 0.5f, fy = wy - 0.5f;
      int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
      float r = 0, g = 0, b = 0, wet = 0;
      for (int q = 0; q < 4; q++) {
        int cx = x0 + (q & 1), cy = y0 + (q >> 1);
        cx = cx < 0 ? 0 : cx >= MW ? MW - 1 : cx; cy = cy < 0 ? 0 : cy >= MH ? MH - 1 : cy;
        float w = ((q & 1) ? tx : 1 - tx) * ((q >> 1) ? ty : 1 - ty);
        const Cell& c = M.c[cidx(cx, cy)];
        uint8_t t = c.terr;
        if (c.block == B_RUIN || c.block == B_BUILDING) t = T_DIRT;
        if (c.block == B_BOULDER) t = T_ROCKY;
        r += TC[t][0] * w; g += TC[t][1] * w; b += TC[t][2] * w;
        if (t == T_WATER || t == T_DEEP) wet += w;
        else if (t == T_SHALLOW) wet += w * 0.6f;
      }
      float h = raw[k];
      bool water = h < -0.02f;
      if (water) {
        // depth tint under the flat surface
        float d = fminf(1.0f, -h / 0.7f);
        r = 0.30f - 0.18f * d; g = 0.50f - 0.26f * d; b = 0.58f - 0.14f * d;
      }
      // slope light from the upper left of the screen
      int il = i > 0 ? i - 1 : i, ir = i < TVW - 1 ? i + 1 : i, ju = j > 0 ? j - 1 : j, jd = j < TVH - 1 ? j + 1 : j;
      float dhx = (g_vh[j * TVW + ir] - g_vh[j * TVW + il]) / ((ir - il) / (float)TG);
      float dhy = (g_vh[jd * TVW + i] - g_vh[ju * TVW + i]) / ((jd - ju) / (float)TG);
      float nx = -dhx, ny = -dhy, nz = 1, nl = sqrtf(nx * nx + ny * ny + nz * nz);
      nx /= nl; ny /= nl; nz /= nl;
      float lit = fmaxf(0.0f, nx * LX + ny * LY + nz * LZ);
      float shade = water ? 0.92f : 0.42f + 0.78f * lit;
      // steep ground shows bare earth and rock
      float steep = fminf(1.0f, fmaxf(0.0f, (1 - nz) * 3.0f - 0.25f));
      float cv = vcan[k];
      if (!water && cv > 0) {
        // canyon country: dusty sandstone on the flats
        r += (0.70f - r) * cv * 0.8f; g += (0.50f - g) * cv * 0.8f; b += (0.31f - b) * cv * 0.8f;
      }
      if (!water) {
        // rock faces: grey-brown, or in canyon country red sandstone in horizontal bands by height
        float hv = g_vh[k];
        float band = 0.8f + 0.2f * sinf(hv * 4.3f + (fbm(wx * 0.2f, wy * 0.2f, M.seed + 17) - 0.5f) * 2) + (sinf(hv * 11.0f) > 0.7f ? 0.12f : 0.0f);
        float tr = 0.46f + (0.66f * band - 0.46f) * cv, tg = 0.40f + (0.34f * band - 0.40f) * cv, tb = 0.33f + (0.21f * band - 0.33f) * cv;
        r += (tr - r) * steep * 0.8f; g += (tg - g) * steep * 0.8f; b += (tb - b) * steep * 0.8f;
      }
      // grit: broad blotches and fine speckle, like a voxel colour map
      float n1 = fbm(wx * 0.35f, wy * 0.35f, M.seed + 911) - 0.5f;
      float n2 = ((hash2(i, j, M.seed + 31) & 255) / 255.0f - 0.5f);
      float grit = 1 + n1 * 0.35f + n2 * (water ? 0.03f : 0.12f);
      // a touch lighter up high
      float hl = 1 + fminf(0.15f, fmaxf(0.0f, h) * 0.05f);
      float m = shade * grit * hl;
      auto cl = [](float v) { int x = (int)(v * 255); return x < 0 ? 0 : x > 255 ? 255 : x; };
      g_vc[k] = rgba(cl(r * m), cl(g * m), cl(b * m));
      g_vwet[k] = (uint8_t)(water ? (wet > 0.5f ? 255 : 140) : 0);
    }
}

// Makes sure the two bases are joined: walks a cheap-ish route between them and clears whatever is in the way
// (water becomes a ford, ruins and boulders are knocked down).
static void ensureConnected() {
  computeComponents();
  int a = compAt(M.px + 3, M.py + 3), b = compAt(M.ex - 1, M.ey - 1);
  if (a >= 0 && a == b) return;
  int x = M.px + 3, y = M.py + 3, tx = M.ex - 1, ty = M.ey - 1;
  while (x != tx || y != ty) {
    if (x != tx && (y == ty || rndf() < 0.5f)) x += x < tx ? 1 : -1; else y += y < ty ? 1 : -1;
    for (int k = 0; k < 2; k++) {
      int cx = x + k, cy = y;
      if (!inMap(cx, cy)) continue;
      Cell& c = M.c[cidx(cx, cy)];
      if (c.block) c.block = B_NONE;
      if (c.terr == T_WATER || c.terr == T_DEEP) setTerr(cx, cy, T_SHALLOW);
    }
  }
  M.version++;
}
