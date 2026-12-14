// Tile maps: the Haven (hub), the Realm (a procedural island whose biomes get harder toward the volcanic centre)
// and dungeons (chains of rooms ending in a boss). Everything is generated from a seed so peers build identical maps.
#pragma once
#include "data.h"

enum { T_DEEP, T_WATER, T_SAND, T_GRASS, T_MARSH, T_FOREST, T_DESERT, T_SNOW, T_BAD, T_ASH, T_LAVA, T_FLOOR, T_WALL, T_VOID, NTILE };
enum { D_NONE, D_TREE, D_PINE, D_PALM, D_ROCK, D_CACTUS, D_DEAD, D_ICE, D_SPIRE, D_PILLAR, D_FLOWER, D_REED, D_BUSH, D_BONES, D_PEBBLE, D_TUFT };
static inline bool decoBlocks(int d) { return d >= D_TREE && d <= D_PILLAR; }
enum { Z_HAVEN, Z_REALM, Z_DUNGEON };
enum { B_BEACH, B_MEADOW, B_MARSH, B_FOREST, B_DESERT, B_TUNDRA, B_BAD, B_ASH, NBIOME };
static const char* BIOME_NAME[NBIOME] = {"The Shoreline", "The Meadows", "The Mirelands", "The Old Forest", "The Dunes", "Frostreach", "The Badlands", "The Ashlands"};
enum { DG_GROTTO, DG_BARROW, DG_FROST, DG_MAGMA, DG_KEEP, NDUNGEON };
static const char* DUNGEON_NAME[NDUNGEON] = {"Sunken Grotto", "Barrow Tomb", "Frost Hollow", "Magma Core", "Sovereign's Keep"};
static inline int dungeonForBiome(int b) { return b <= B_MARSH ? DG_GROTTO : b <= B_DESERT ? DG_BARROW : b <= B_BAD ? DG_FROST : DG_MAGMA; }
enum { PR_VAULT, PR_FOUNTAIN, PR_GATE, PR_STATUE, PR_BOOK, PR_POTVAULT, PR_BOARD };
struct Prop { int kind; V2 p; };

struct Map {
  int w = 0, h = 0, kind = 0, theme = 0;
  uint32_t seed = 0;
  std::vector<uint8_t> t, d, b, seen;
  V2 spawn{0, 0}, boss{0, 0}, center{0, 0};
  std::vector<V2> spawns;
  std::vector<Prop> props;
  // terrain height at each tile corner ((w+1) x (h+1)), built lazily for drawing only: gameplay stays flat
  mutable std::vector<float> vh; mutable uint32_t vhKey = 0;
  inline bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
  // which wall/floor texture set: 0-3 the dungeons, 4 the Haven, 5 the Sovereign's Keep
  inline int tile(int x, int y) const { return in(x, y) ? t[y * w + x] : T_VOID; }
  inline int deco(int x, int y) const { return in(x, y) ? d[y * w + x] : 0; }
  inline int biome(int x, int y) const { return in(x, y) ? b[y * w + x] : 0; }
  inline bool solid(int x, int y) const {
    if (!in(x, y)) return true;
    int tt = t[y * w + x];
    if (tt == T_DEEP || tt == T_WALL || tt == T_VOID) return true;
    return decoBlocks(d[y * w + x]);
  }
  inline bool shotSolid(int x, int y) const {
    if (!in(x, y)) return true;
    int tt = t[y * w + x];
    if (tt == T_WALL || tt == T_VOID) return true;
    return decoBlocks(d[y * w + x]);
  }
  void alloc(int W, int H, int fill) {
    w = W; h = H; t.assign(W * H, (uint8_t)fill); d.assign(W * H, 0); b.assign(W * H, 0); seen.assign(W * H, 0);
  }
};

// ---- the tilted 3D view ----
// Ground y is squashed by VIEW_SQ and height rises up the screen by VIEW_UP (both per tile size), like a steep
// isometric camera. Characters and shots float BODY_LIFT above the ground so their feet touch it.
static const float VIEW_SQ = 0.72f, VIEW_UP = 0.70f, BODY_LIFT = 0.6f, WATER_H = -0.22f, WALL_H = 1.15f;
static inline bool liquidT(int t) { return t == T_WATER || t == T_DEEP || t == T_LAVA; }
static void buildHeights(const Map& m) {
  int W = m.w + 1, H = m.h + 1;
  m.vh.assign((size_t)W * H, 0);
  // distance (in corners) to the nearest water, so land slopes gently down into lakes and the sea
  std::vector<float> dist((size_t)W * H, 99);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      bool liq = false;
      for (int dy = -1; dy <= 0; dy++) for (int dx = -1; dx <= 0; dx++) if (m.in(x + dx, y + dy) && liquidT(m.tile(x + dx, y + dy))) liq = true;
      if (liq) dist[(size_t)y * W + x] = 0;
    }
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < W * H; i++) {
      int j = pass ? W * H - 1 - i : i, x = j % W, y = j / W, s = pass ? 1 : -1;
      float& d = dist[j];
      if (x + s >= 0 && x + s < W) d = std::min(d, dist[j + s] + 1);
      if (y + s >= 0 && y + s < H) d = std::min(d, dist[j + s * W] + 1);
      if (x + s >= 0 && x + s < W && y + s >= 0 && y + s < H) d = std::min(d, dist[j + s * W + s] + 1.41f);
    }
  static const float BAMP[NBIOME] = {0.35f, 0.9f, 0.3f, 1.0f, 1.0f, 1.25f, 1.5f, 1.35f};
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      size_t j = (size_t)y * W + x;
      if (dist[j] == 0) { m.vh[j] = WATER_H; continue; }
      int bx = std::min(x, m.w - 1), by = std::min(y, m.h - 1);
      float n = fbm(x * 0.07f, y * 0.07f, m.seed ^ 0x51edu, 3), h;
      if (m.kind == Z_REALM) {
        // rolling hills and plateaus, flattened near water
        h = BAMP[m.biome(bx, by) % NBIOME] * smooth01((n - 0.38f) * 2.4f);
        h *= std::min(1.0f, dist[j] / 4.0f);
      } else h = (n - 0.5f) * 0.25f;   // dungeons and the Haven: just a gentle unevenness
      h += (hashf(x, y, m.seed ^ 0x77u) - 0.5f) * 0.06f;
      m.vh[j] = h;
    }
  m.vhKey = m.seed * 31u + m.w * 7919u + m.h * 131u + m.kind + 1;
}
static inline float vertH(const Map& m, int x, int y) {
  if (m.vh.size() != (size_t)(m.w + 1) * (m.h + 1) || m.vhKey != m.seed * 31u + m.w * 7919u + m.h * 131u + m.kind + 1) buildHeights(m);
  x = x < 0 ? 0 : x > m.w ? m.w : x; y = y < 0 ? 0 : y > m.h ? m.h : y;
  return m.vh[(size_t)y * (m.w + 1) + x];
}
static inline float groundH(const Map& m, V2 p) {
  int x = (int)floorf(p.x), y = (int)floorf(p.y);
  float fx = p.x - x, fy = p.y - y;
  float a = vertH(m, x, y), b = vertH(m, x + 1, y), c = vertH(m, x, y + 1), d = vertH(m, x + 1, y + 1);
  return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
}

static inline int themeTex(const Map& m) { return m.kind == Z_HAVEN ? 4 : m.theme == DG_KEEP ? 5 : (m.theme < 0 ? 0 : m.theme > 3 ? 3 : m.theme); }
static bool blockedAt(const Map& m, V2 p, float r) {
  int x0 = (int)floorf(p.x - r), x1 = (int)floorf(p.x + r), y0 = (int)floorf(p.y - r), y1 = (int)floorf(p.y + r);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
      if (m.solid(x, y)) {
        // trees and rocks are round-ish: test against a slightly inset tile
        float ins = m.deco(x, y) && m.tile(x, y) != T_WALL ? 0.12f : 0.0f;
        float cx = clampf(p.x, x + ins, x + 1 - ins), cy = clampf(p.y, y + ins, y + 1 - ins);
        float dx = p.x - cx, dy = p.y - cy;
        if (dx * dx + dy * dy < r * r) return true;
      }
  return false;
}
// can a shot travel straight from a to b? (walls, trees and rocks block; the end cells are not tested)
static bool losClear(const Map& m, V2 a, V2 b) {
  V2 d = b - a;
  float L = sqrtf(d.x * d.x + d.y * d.y);
  int n = (int)(L / 0.12f);
  int ax = (int)floorf(a.x), ay = (int)floorf(a.y), bx = (int)floorf(b.x), by = (int)floorf(b.y);
  for (int i = 1; i < n; i++) {
    float t = i / (float)n;
    int x = (int)floorf(a.x + d.x * t), y = (int)floorf(a.y + d.y * t);
    if ((x == ax && y == ay) || (x == bx && y == by)) continue;
    if (m.shotSolid(x, y)) return false;
  }
  return true;
}
// slide along walls: try full move, then each axis
static V2 moveCollide(const Map& m, V2 p, V2 d, float r) {
  V2 n = p + d;
  if (!blockedAt(m, n, r)) return n;
  V2 nx = {p.x + d.x, p.y};
  if (!blockedAt(m, nx, r)) p = nx;
  V2 ny = {p.x, p.y + d.y};
  if (!blockedAt(m, ny, r)) p = ny;
  return p;
}

// ---------------- realm ----------------
static const int REALM_N = 320;
static void genRealm(Map& m, uint32_t seed) {
  m.kind = Z_REALM; m.seed = seed; m.alloc(REALM_N, REALM_N, T_DEEP);
  const int N = REALM_N;
  float bestH = -9;
  std::vector<float> hm(N * N);
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      float nx = (x + 0.5f) / N * 2 - 1, ny = (y + 0.5f) / N * 2 - 1;
      float dd = sqrtf(nx * nx + ny * ny);
      float n = fbm(x * 0.017f, y * 0.017f, seed, 5);
      float h = 1.0f - dd * 1.1f + (n - 0.5f) * 0.5f;
      hm[y * N + x] = h;
      if (h > bestH && dd < 0.35f) { bestH = h; m.center = v2(x + 0.5f, y + 0.5f); }
    }
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      int i = y * N + x;
      float h = hm[i];
      float wet = fbm(x * 0.011f + 50, y * 0.011f + 50, seed ^ 0xABCDu, 4);
      int tt, bi;
      if (h < 0.06f) { tt = T_DEEP; bi = B_BEACH; }
      else if (h < 0.12f) { tt = T_WATER; bi = B_BEACH; }
      else if (h < 0.2f) { tt = T_SAND; bi = B_BEACH; }
      else if (h < 0.38f) { bi = wet > 0.5f ? B_MARSH : B_MEADOW; tt = bi == B_MARSH ? T_MARSH : T_GRASS; }
      else if (h < 0.56f) { bi = wet > 0.48f ? B_FOREST : B_DESERT; tt = bi == B_FOREST ? T_FOREST : T_DESERT; }
      else if (h < 0.74f) { bi = wet > 0.5f ? B_TUNDRA : B_BAD; tt = bi == B_TUNDRA ? T_SNOW : T_BAD; }
      else { bi = B_ASH; tt = T_ASH; }
      if (bi >= B_MEADOW && bi <= B_FOREST && fbm(x * 0.045f, y * 0.045f, seed ^ 77u, 3) > 0.7f) tt = T_WATER;
      if (bi == B_TUNDRA && fbm(x * 0.05f, y * 0.05f, seed ^ 91u, 3) > 0.72f) tt = T_WATER;
      if (bi == B_ASH && fbm(x * 0.06f, y * 0.06f, seed ^ 133u, 3) > 0.64f) tt = T_LAVA;
      m.t[i] = (uint8_t)tt; m.b[i] = (uint8_t)bi;
      if (tt == T_DEEP || tt == T_WATER || tt == T_LAVA) continue;
      float r = hashf(x, y, seed + 1);
      int dc = 0;
      switch (bi) {
        case B_BEACH: dc = r < .012f ? D_PALM : r < .035f ? D_PEBBLE : 0; break;
        case B_MEADOW: dc = r < .028f ? D_TREE : r < .05f ? D_BUSH : r < .12f ? D_FLOWER : r < .2f ? D_TUFT : 0; break;
        case B_MARSH: dc = r < .045f ? D_DEAD : r < .18f ? D_REED : r < .23f ? D_TUFT : 0; break;
        case B_FOREST: {
          float p = 0.04f + 0.24f * smooth01((fbm(x * 0.05f, y * 0.05f, seed ^ 55u, 3) - 0.35f) * 3);
          dc = r < p ? D_TREE : r < p + .04f ? D_BUSH : r < p + .12f ? D_TUFT : 0; break;
        }
        case B_DESERT: dc = r < .014f ? D_CACTUS : r < .024f ? D_ROCK : r < .034f ? D_BONES : r < .06f ? D_PEBBLE : 0; break;
        case B_TUNDRA: dc = r < .06f ? D_PINE : r < .074f ? D_ICE : r < .1f ? D_PEBBLE : 0; break;
        case B_BAD: dc = r < .04f ? D_ROCK : r < .055f ? D_SPIRE : r < .1f ? D_PEBBLE : 0; break;
        case B_ASH: dc = r < .022f ? D_SPIRE : r < .04f ? D_BONES : r < .07f ? D_PEBBLE : 0; break;
      }
      m.d[i] = (uint8_t)dc;
    }
  // spawn on the southern beach
  int sx = N / 2;
  m.spawn = v2(sx + 0.5f, N * 0.5f);
  for (int y = N - 1; y > N / 2; y--) {
    if (m.tile(sx, y) == T_SAND) { m.spawn = v2(sx + 0.5f, y - 1.5f); break; }
  }
  for (int y = -3; y <= 3; y++)
    for (int x = -3; x <= 3; x++) {
      int X = (int)m.spawn.x + x, Y = (int)m.spawn.y + y;
      if (m.in(X, Y)) { m.d[Y * N + X] = 0; if (m.t[Y * N + X] == T_DEEP) m.t[Y * N + X] = T_SAND; }
    }
  // keep the event arena around the summit clear
  for (int y = -6; y <= 6; y++)
    for (int x = -6; x <= 6; x++) {
      int X = (int)m.center.x + x, Y = (int)m.center.y + y;
      if (m.in(X, Y) && x * x + y * y < 36) { m.d[Y * N + X] = 0; if (m.t[Y * N + X] == T_LAVA) m.t[Y * N + X] = T_ASH; }
    }
}

// ---------------- haven ----------------
static void genHaven(Map& m) {
  m.kind = Z_HAVEN; m.seed = 1; m.alloc(36, 28, T_VOID);
  for (int y = 0; y < m.h; y++)
    for (int x = 0; x < m.w; x++) {
      int i = y * m.w + x;
      bool edge = x < 2 || y < 2 || x >= m.w - 2 || y >= m.h - 2;
      // octagon-ish hall
      int cx = abs(2 * x + 1 - m.w), cy = abs(2 * y + 1 - m.h);
      bool cut = cx + cy > (m.w + m.h) - 14;
      m.t[i] = (edge || cut) ? T_WALL : T_FLOOR;
      if (!edge && !cut && hashf(x, y, 9) < 0.05f) m.d[i] = D_FLOWER;
    }
  int pil[4][2] = {{9, 8}, {26, 8}, {9, 19}, {26, 19}};
  for (auto& p : pil) m.d[p[1] * m.w + p[0]] = D_PILLAR;
  m.props.push_back({PR_FOUNTAIN, v2(18, 14)});
  m.props.push_back({PR_VAULT, v2(6.5f, 14)});
  m.props.push_back({PR_GATE, v2(18, 4.5f)});
  m.props.push_back({PR_STATUE, v2(29.5f, 14)});
  m.props.push_back({PR_BOOK, v2(11.5f, 21.5f)});
  m.props.push_back({PR_POTVAULT, v2(24.5f, 21.5f)});
  m.props.push_back({PR_BOARD, v2(18, 23.6f)});
  for (auto& pr : m.props) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
    int X = (int)pr.p.x + x, Y = (int)pr.p.y + y; if (m.in(X, Y)) m.d[Y * m.w + X] = 0;
  }
  m.spawn = v2(18, 20);
}

// ---------------- dungeons ----------------
static void carve(Map& m, int x0, int y0, int x1, int y1) {
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (m.in(x, y)) { m.t[y * m.w + x] = T_FLOOR; m.d[y * m.w + x] = 0; }
}
// ---- shared dungeon tools ----
static void setT(Map& m, int x, int y, int t) { if (m.in(x, y) && x > 0 && y > 0 && x < m.w - 1 && y < m.h - 1) { m.t[y * m.w + x] = (uint8_t)t; m.d[y * m.w + x] = 0; } }
static void disk(Map& m, float cx, float cy, float r, int t) {
  for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++)
    for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      if (dx * dx + dy * dy <= r * r) setT(m, x, y, t);
    }
}
// lumpy blob: radius wobbles with angle, so caves don't look like circles
static void blob(Map& m, float cx, float cy, float r, int t, uint32_t s) {
  float ph[3] = {hashf(s, 1, 2) * 6.28f, hashf(s, 3, 4) * 6.28f, hashf(s, 5, 6) * 6.28f};
  for (int y = (int)(cy - r * 1.4f) - 1; y <= (int)(cy + r * 1.4f) + 1; y++)
    for (int x = (int)(cx - r * 1.4f) - 1; x <= (int)(cx + r * 1.4f) + 1; x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy, a = atan2f(dy, dx);
      float rr = r * (1 + 0.16f * sinf(a * 2 + ph[0]) + 0.1f * sinf(a * 3 + ph[1]) + 0.07f * sinf(a * 5 + ph[2]));
      if (dx * dx + dy * dy <= rr * rr) setT(m, x, y, t);
    }
}
// a winding tunnel: walk from a to b, drifting sideways, stamping disks
static void tunnel(Map& m, V2 a, V2 b, float r, float wiggle, Rng& rg, int t = T_FLOOR) {
  V2 p = a; float side = 0;
  for (int it = 0; it < 600; it++) {
    V2 d = b - p; float L = len(d);
    if (L < 1) break;
    V2 f = d * (1 / L), n = v2(-f.y, f.x);
    side = clampf(side + (rg.f() - 0.5f) * wiggle, -1, 1);
    p = p + f * 0.8f + n * (side * 0.6f);
    disk(m, p.x, p.y, r + (rg.f() - 0.5f) * 0.6f, t);
  }
  disk(m, b.x, b.y, r, t);
}
static void rectT(Map& m, int x0, int y0, int x1, int y1, int t) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) setT(m, x, y, t); }
static void putD(Map& m, int x, int y, int dc) { if (m.in(x, y) && m.t[y * m.w + x] == T_FLOOR) m.d[y * m.w + x] = (uint8_t)dc; }
static bool spawnable(const Map& m, V2 p) {
  int tt = m.tile((int)floorf(p.x), (int)floorf(p.y));
  return (tt == T_FLOOR || tt == T_SNOW) && !blockedAt(m, p, 0.45f);
}
// waypoints for the main route: a random walk across a coarse grid, start at the bottom
static int routeCells(Rng& r, int G, int want, int* cx, int* cy) {
  bool used[8][8] = {};
  int x = r.i(G), y = G - 1, n = 0;
  while (n < want) {
    used[x][y] = true; cx[n] = x; cy[n] = y; n++;
    int dirs[4][2] = {{1, 0}, {-1, 0}, {0, -1}, {0, 1}}, opts[4], no = 0;
    for (int k = 0; k < 4; k++) {
      int nx = x + dirs[k][0], ny = y + dirs[k][1];
      if (nx >= 0 && ny >= 0 && nx < G && ny < G && !used[nx][ny]) opts[no++] = k;
    }
    if (!no) break;
    int k = opts[r.i(no)];
    if (no > 1 && dirs[k][1] == 1 && r.f() < 0.7f) k = opts[r.i(no)];
    x += dirs[k][0]; y += dirs[k][1];
  }
  return n;
}
static void addSpawns(Map& m, Rng& r, V2 c, float rad, int cnt) {
  for (int k = 0, tries = 0; k < cnt && tries < 40; tries++) {
    V2 p = c + angv(r.f() * 6.283f) * (r.f() * rad);
    if (spawnable(m, p)) { m.spawns.push_back(p); k++; }
  }
}

// Sunken Grotto: a wet, organic cave. Lumpy caverns joined by winding tunnels, shallow pools that slow you,
// deep water you can shoot across but not wade, reeds and rocks; the Leviathan waits in a flooded lagoon.
static void genGrotto(Map& m, Rng& r, uint32_t seed) {
  const int G = 5, C = 21;
  int cx[16], cy[16]; int n = routeCells(r, G, 7 + r.i(3), cx, cy);
  V2 P[16];
  for (int i = 0; i < n; i++) P[i] = v2(cx[i] * C + C * 0.5f + (r.f() - 0.5f) * 6, cy[i] * C + C * 0.5f + (r.f() - 0.5f) * 6);
  for (int i = 0; i + 1 < n; i++) tunnel(m, P[i], P[i + 1], 1.7f, 0.9f, r);
  for (int i = 0; i < n; i++) {
    bool last = i == n - 1;
    float R = last ? 10.5f : 4.5f + r.f() * 3;
    blob(m, P[i].x, P[i].y, R, T_FLOOR, seed + i * 7);
    if (last) {
      // the lagoon: a ring of shallows around the boss's island, with deep pools in it
      for (int k = 0; k < 6; k++) { V2 q = P[i] + angv(k * 1.047f + r.f() * 0.4f) * 6.5f; blob(m, q.x, q.y, 2.2f, T_WATER, seed + 900 + k); }
      for (int k = 0; k < 3; k++) { V2 q = P[i] + angv(k * 2.094f + 0.5f) * 7.0f; disk(m, q.x, q.y, 1.2f, T_DEEP); }
    } else if (i > 0 && R > 5.5f && r.f() < 0.75f) {
      V2 q = P[i] + angv(r.f() * 6.283f) * (R * 0.35f);
      blob(m, q.x, q.y, R * 0.45f, T_WATER, seed + 300 + i);
      if (r.f() < 0.6f) disk(m, q.x, q.y, R * 0.18f, T_DEEP);
    }
  }
  // side grottos off the route
  for (int i = 1; i + 1 < n; i++) if (r.f() < 0.5f) {
    V2 q = P[i] + angv(r.f() * 6.283f) * (8 + r.f() * 4);
    q.x = clampf(q.x, 8, m.w - 8.0f); q.y = clampf(q.y, 8, m.h - 8.0f);
    tunnel(m, P[i], q, 1.3f, 1.2f, r); blob(m, q.x, q.y, 3.5f, T_FLOOR, seed + 500 + i);
    addSpawns(m, r, q, 2.5f, 2);
  }
  for (int y = 1; y < m.h - 1; y++) for (int x = 1; x < m.w - 1; x++) {
    int i = y * m.w + x; if (m.t[i] != T_FLOOR) continue;
    int wet = 0; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int t = m.t[i + dy * m.w + dx]; if (t == T_WATER || t == T_DEEP) wet++; }
    float h = hashf(x, y, seed);
    if (wet && h < 0.3f) m.d[i] = D_REED;
    else if (h < 0.012f) m.d[i] = D_ROCK;
    else if (h < 0.05f) m.d[i] = D_PEBBLE;
  }
  // fords: a guaranteed walkable line along the route, so a deep pool never blocks the way
  for (int i = 0; i + 1 < n; i++)
    for (int k = 0; k <= 200; k++) {
      V2 q = lerpv(P[i], P[i + 1], k / 200.0f);
      int x = (int)floorf(q.x), y = (int)floorf(q.y);
      if (m.tile(x, y) == T_DEEP || m.tile(x, y) == T_WALL) setT(m, x, y, T_WATER);
      if (m.in(x, y) && decoBlocks(m.d[y * m.w + x])) m.d[y * m.w + x] = 0;
    }
  m.spawn = P[0]; m.boss = P[n - 1];
  disk(m, P[0].x, P[0].y, 2.5f, T_FLOOR);
  for (int i = 1; i < n - 1; i++) addSpawns(m, r, P[i], 4, 3 + r.i(3));
  addSpawns(m, r, P[n - 1], 8, 2);
}

// Barrow Tomb: straight stone halls on a grid, crypts lined with pillar rows, burial niches, side crypts
// off the main hall, and a cross-shaped throne hall at the end.
static void genBarrow(Map& m, Rng& r) {
  const int G = 6, C = 18;
  int cx[16], cy[16]; int n = routeCells(r, G, 8 + r.i(3), cx, cy);
  auto ctr = [&](int i) { return v2(cx[i] * C + C / 2 + 0.5f, cy[i] * C + C / 2 + 0.5f); };
  // halls first (3 wide, right angles)
  for (int i = 0; i + 1 < n; i++) {
    int ax = cx[i] * C + C / 2, ay = cy[i] * C + C / 2, bx = cx[i + 1] * C + C / 2, by = cy[i + 1] * C + C / 2;
    rectT(m, std::min(ax, bx) - 1, ay - 1, std::max(ax, bx) + 1, ay + 1, T_FLOOR);
    rectT(m, bx - 1, std::min(ay, by) - 1, bx + 1, std::max(ay, by) + 1, T_FLOOR);
  }
  for (int i = 0; i < n; i++) {
    int X = cx[i] * C + C / 2, Y = cy[i] * C + C / 2;
    if (i == n - 1) {
      // throne hall: a cross with pillar colonnades
      rectT(m, X - 8, Y - 3, X + 8, Y + 3, T_FLOOR); rectT(m, X - 3, Y - 8, X + 3, Y + 8, T_FLOOR);
      rectT(m, X - 5, Y - 5, X + 5, Y + 5, T_FLOOR);
      for (int k = -4; k <= 4; k += 4) { putD(m, X + k, Y - 6, D_PILLAR); putD(m, X + k, Y + 6, D_PILLAR); putD(m, X - 6, Y + k, D_PILLAR); putD(m, X + 6, Y + k, D_PILLAR); }
      continue;
    }
    if (i == 0) { rectT(m, X - 3, Y - 3, X + 3, Y + 3, T_FLOOR); continue; }
    int w = 4 + r.i(3), h = 3 + r.i(3);
    if (r.f() < 0.5f) std::swap(w, h);
    rectT(m, X - w, Y - h, X + w, Y + h, T_FLOOR);
    // pillar rows along the long side
    if (w >= h) for (int x = X - w + 2; x <= X + w - 2; x += 3) { putD(m, x, Y - h + 1, D_PILLAR); putD(m, x, Y + h - 1, D_PILLAR); }
    else for (int y = Y - h + 2; y <= Y + h - 2; y += 3) { putD(m, X - w + 1, y, D_PILLAR); putD(m, X + w - 1, y, D_PILLAR); }
    // burial niches cut into the walls
    for (int k = 0; k < 6; k++) {
      int side = r.i(4), q;
      if (side < 2) { q = X - w + 1 + r.i(2 * w - 1); int yy = side ? Y + h + 1 : Y - h - 1; setT(m, q, yy, T_FLOOR); putD(m, q, yy, D_BONES); }
      else { q = Y - h + 1 + r.i(2 * h - 1); int xx = side == 3 ? X + w + 1 : X - w - 1; setT(m, xx, q, T_FLOOR); putD(m, xx, q, D_BONES); }
    }
    // a side crypt: a short dead-end hall to a small sealed room with a few guards
    if (r.f() < 0.55f) {
      int dir = r.i(4), dx = dir == 0 ? 1 : dir == 1 ? -1 : 0, dy = dir == 2 ? 1 : dir == 3 ? -1 : 0;
      int ex = X + dx * 9, ey = Y + dy * 9;
      if (ex > 6 && ey > 6 && ex < m.w - 6 && ey < m.h - 6 && m.tile(ex, ey) == T_WALL) {
        if (dx) rectT(m, std::min(X, ex), Y, std::max(X, ex), Y, T_FLOOR); else rectT(m, X, std::min(Y, ey), X, std::max(Y, ey), T_FLOOR);
        rectT(m, ex - 2, ey - 2, ex + 2, ey + 2, T_FLOOR);
        putD(m, ex - 2, ey - 2, D_BONES); putD(m, ex + 2, ey + 2, D_BONES);
        addSpawns(m, r, v2(ex + 0.5f, ey + 0.5f), 1.5f, 2);
      }
    }
  }
  for (int i = 0; i < m.w * m.h; i++) if (m.t[i] == T_FLOOR && !m.d[i] && hashf(i, 7, r.s) < 0.02f) m.d[i] = D_BONES;
  m.spawn = ctr(0); m.boss = ctr(n - 1);
  for (int i = 1; i < n - 1; i++) addSpawns(m, r, ctr(i), 4, 3 + r.i(3));
  addSpawns(m, r, ctr(n - 1), 6, 2);
}

// Frost Hollow: one huge cold cavern. Wide snowfields, ice spires for cover, glassy ice floor patches and deep
// crevasses you have to go around; the Rime Wyrm coils in an oval arena ringed by spires.
static void genFrost(Map& m, Rng& r, uint32_t seed) {
  const int G = 4, C = 27;
  int cx[16], cy[16]; int n = routeCells(r, G, 6 + r.i(2), cx, cy);
  V2 P[16];
  for (int i = 0; i < n; i++) P[i] = v2(cx[i] * C + C * 0.5f + (r.f() - 0.5f) * 8, cy[i] * C + C * 0.5f + (r.f() - 0.5f) * 8);
  for (int i = 0; i + 1 < n; i++) tunnel(m, P[i], P[i + 1], 3.6f, 0.5f, r, T_SNOW);
  for (int i = 0; i < n; i++) {
    bool last = i == n - 1;
    blob(m, P[i].x, P[i].y, last ? 12 : 7 + r.f() * 3, T_SNOW, seed + i * 11);
    if (!last && i > 0) {
      blob(m, P[i].x + (r.f() - 0.5f) * 4, P[i].y + (r.f() - 0.5f) * 4, 3 + r.f() * 2, T_FLOOR, seed + 40 + i);   // bare ice
      if (r.f() < 0.7f) {   // a crevasse across part of the cave
        V2 a = P[i] + angv(r.f() * 6.283f) * 3.5f, d = angv(r.f() * 6.283f);
        for (int k = -3; k <= 3; k++) disk(m, a.x + d.x * k, a.y + d.y * k, 0.9f, T_DEEP);
      }
    }
  }
  V2 B = P[n - 1];
  for (int k = 0; k < 10; k++) { V2 q = B + angv(k * 0.628f) * 8.5f; int x = (int)q.x, y = (int)q.y; if (m.tile(x, y) == T_SNOW) { m.t[y * m.w + x] = T_FLOOR; m.d[y * m.w + x] = D_ICE; } }
  for (int y = 1; y < m.h - 1; y++) for (int x = 1; x < m.w - 1; x++) {
    int i = y * m.w + x; if (m.t[i] != T_SNOW) continue;
    float h = hashf(x, y, seed ^ 77);
    if (h < 0.035f && len(v2(x + 0.5f, y + 0.5f) - B) > 6) { m.t[i] = T_FLOOR; m.d[i] = D_ICE; }
    else if (h < 0.06f) m.d[i] = D_PEBBLE;
  }
  // ice bridges: a guaranteed walkable line along the route, over any crevasse
  for (int i = 0; i + 1 < n; i++) tunnel(m, P[i], P[i + 1], 1.0f, 0, r, T_SNOW);
  m.spawn = P[0]; m.boss = B;
  disk(m, P[0].x, P[0].y, 2.5f, T_SNOW);
  for (int i = 1; i < n - 1; i++) addSpawns(m, r, P[i], 6, 4 + r.i(3));
  addSpawns(m, r, B, 9, 3);
}

// Magma Core: rock islands in a lava sea, joined by narrow bridges (lava burns, monsters won't cross it), vents
// of lava inside the islands, and a ring-shaped arena with a moat around the Forgeheart.
static void genMagma(Map& m, Rng& r, uint32_t seed) {
  const int G = 5, C = 21;
  int cx[16], cy[16]; int n = routeCells(r, G, 7 + r.i(2), cx, cy);
  V2 P[16];
  for (int i = 0; i < n; i++) P[i] = v2(cx[i] * C + C * 0.5f + (r.f() - 0.5f) * 5, cy[i] * C + C * 0.5f + (r.f() - 0.5f) * 5);
  // the lava sea around the whole route
  for (int i = 0; i < n; i++) blob(m, P[i].x, P[i].y, i == n - 1 ? 15 : 10, T_LAVA, seed + i * 3);
  for (int i = 0; i + 1 < n; i++) tunnel(m, P[i], P[i + 1], 4.5f, 0.3f, r, T_LAVA);
  // islands and bridges on top
  for (int i = 0; i + 1 < n; i++) tunnel(m, P[i], P[i + 1], 1.1f, 0.25f, r, T_FLOOR);
  for (int i = 0; i < n - 1; i++) {
    float R = 4 + r.f() * 2.5f;
    blob(m, P[i].x, P[i].y, R, T_FLOOR, seed + 100 + i);
    if (i > 0 && r.f() < 0.6f) { V2 q = P[i] + angv(r.f() * 6.283f) * (R * 0.4f); disk(m, q.x, q.y, 1.2f, T_LAVA); }   // a vent
    if (i > 0 && r.f() < 0.5f) { V2 q = P[i] + angv(r.f() * 6.283f) * (R * 0.6f); putD(m, (int)q.x, (int)q.y, D_SPIRE); }
  }
  V2 B = P[n - 1];
  disk(m, B.x, B.y, 11.5f, T_FLOOR);
  for (int y = (int)B.y - 9; y <= (int)B.y + 9; y++) for (int x = (int)B.x - 9; x <= (int)B.x + 9; x++) {
    float d = len(v2(x + 0.5f, y + 0.5f) - B);
    bool bridge = fabsf(x + 0.5f - B.x) < 1.2f || fabsf(y + 0.5f - B.y) < 1.2f;
    if (d > 6.2f && d < 8.0f && !bridge) setT(m, x, y, T_LAVA);
  }
  // re-lay the bridge into the arena so the moat can't cut it
  tunnel(m, P[n - 2], B, 1.1f, 0.2f, r, T_FLOOR);
  for (int y = 1; y < m.h - 1; y++) for (int x = 1; x < m.w - 1; x++) {
    int i = y * m.w + x; if (m.t[i] != T_FLOOR || m.d[i]) continue;
    float h = hashf(x, y, seed ^ 31);
    if (h < 0.03f) m.d[i] = D_PEBBLE; else if (h < 0.045f) m.d[i] = D_BONES;
  }
  m.spawn = P[0]; m.boss = B;
  disk(m, P[0].x, P[0].y, 2.5f, T_FLOOR);
  for (int i = 1; i < n - 1; i++) addSpawns(m, r, P[i], 4, 3 + r.i(2));
  addSpawns(m, r, B, 5, 2);
}

// The Sovereign's Keep (final dungeon, opened by winning realm events): a fixed-plan castle. A pillared
// courtyard behind the gate, a gate passage into a walled ring corridor with a tower at each corner, and the
// throne hall in the middle, entered only from the far (north) side, so you have to fight your way around.
static void genKeep(Map& m, Rng& r, uint32_t seed) {
  const int cx = 54;
  // courtyard
  rectT(m, 32, 78, 76, 98, T_FLOOR);
  for (int y = 81; y <= 95; y += 4) { putD(m, 37, y, D_PILLAR); putD(m, 71, y, D_PILLAR); }
  for (int x = 42; x <= 66; x += 6) if (x != cx) { putD(m, x, 84, D_SPIRE); putD(m, x, 92, D_SPIRE); }
  rectT(m, cx - 2, 98, cx + 2, 102, T_FLOOR);   // the gate
  // gate passage into the ring
  rectT(m, cx - 1, 64, cx + 1, 78, T_FLOOR);
  // ring corridor (4 wide) around the inner keep
  rectT(m, 18, 18, 90, 66, T_FLOOR);
  rectT(m, 23, 23, 85, 61, T_WALL);
  // corner towers
  int TX[4] = {18, 90, 18, 90}, TY[4] = {18, 18, 66, 66};
  for (int k = 0; k < 4; k++) { disk(m, TX[k] + 0.5f, TY[k] + 0.5f, 6.0f, T_FLOOR); putD(m, TX[k], TY[k], D_PILLAR); }
  // wall pillars along the ring
  for (int x = 28; x <= 80; x += 8) { putD(m, x, 19, D_PILLAR); putD(m, x, 65, D_PILLAR); }
  for (int y = 28; y <= 56; y += 8) { putD(m, 19, y, D_PILLAR); putD(m, 89, y, D_PILLAR); }
  // throne hall, entered from the north side of the ring
  rectT(m, 30, 30, 78, 57, T_FLOOR);
  rectT(m, cx - 1, 22, cx + 1, 30, T_FLOOR);
  // void pits and colonnades in the hall
  int PX[4] = {36, 72, 36, 72}, PY[4] = {36, 36, 52, 52};
  for (int k = 0; k < 4; k++) disk(m, PX[k] + 0.5f, PY[k] + 0.5f, 2.2f, T_VOID);
  for (int x = 40; x <= 68; x += 7) { putD(m, x, 32, D_PILLAR); putD(m, x, 55, D_PILLAR); }
  // floor rubble
  for (int y = 1; y < m.h - 1; y++) for (int x = 1; x < m.w - 1; x++) {
    int i = y * m.w + x; if (m.t[i] != T_FLOOR || m.d[i]) continue;
    float h = hashf(x, y, seed ^ 55);
    if (h < 0.02f) m.d[i] = D_PEBBLE; else if (h < 0.03f) m.d[i] = D_BONES;
  }
  m.spawn = v2(cx + 0.5f, 100.5f);
  m.boss = v2(cx + 0.5f, 44.5f);
  addSpawns(m, r, v2(cx + 0.5f, 88.5f), 10, 8);
  addSpawns(m, r, v2(cx + 0.5f, 70.5f), 2, 2);
  // along the ring: both sides, and the north stretch before the hall
  for (int k = 0; k < 5; k++) {
    float y = 60 - k * 9.0f;
    addSpawns(m, r, v2(20.5f, y + 0.5f), 1.5f, 2);
    addSpawns(m, r, v2(88.5f, y + 0.5f), 1.5f, 2);
  }
  for (int k = 0; k < 5; k++) addSpawns(m, r, v2(28.5f + k * 13, 20.5f), 1.5f, 2);
  for (int k = 0; k < 4; k++) addSpawns(m, r, v2(TX[k] + 0.5f, TY[k] + 0.5f), 4, 3);
  addSpawns(m, r, v2(cx + 0.5f, 40.5f), 9, 4);
}

static void genOldDungeon(Map& m, int type, uint32_t seed);
static void genDungeon(Map& m, int type, uint32_t seed) {
  m.kind = Z_DUNGEON; m.theme = type; m.seed = seed; m.alloc(108, 108, T_WALL);
  Rng r(seed);
  switch (type) {
    case DG_GROTTO: genGrotto(m, r, seed); return;
    case DG_BARROW: genBarrow(m, r); return;
    case DG_FROST: genFrost(m, r, seed); return;
    case DG_MAGMA: genMagma(m, r, seed); return;
    case DG_KEEP: genKeep(m, r, seed); return;
  }
  genOldDungeon(m, type, seed);
}
static void genOldDungeon(Map& m, int type, uint32_t seed) {
  const int G = 6, C = 18;
  m.kind = Z_DUNGEON; m.theme = type; m.seed = seed; m.alloc(G * C, G * C, T_WALL);
  Rng r(seed);
  bool used[G][G] = {};
  int cx[12], cy[12], sz[12], n = 0;
  int x = r.i(G), y = G - 1;
  int want = 7 + r.i(3);
  while (n < want) {
    used[x][y] = true; cx[n] = x; cy[n] = y; n++;
    int dirs[4][2] = {{1, 0}, {-1, 0}, {0, -1}, {0, 1}}, opts[4], no = 0;
    for (int k = 0; k < 4; k++) {
      int nx = x + dirs[k][0], ny = y + dirs[k][1];
      if (nx >= 0 && ny >= 0 && nx < G && ny < G && !used[nx][ny]) opts[no++] = k;
    }
    if (!no) break;
    int k = opts[r.i(no)];
    if (no > 1 && dirs[k][1] == 1 && r.f() < 0.7f) k = opts[r.i(no)];  // prefer moving away from the start
    x += dirs[k][0]; y += dirs[k][1];
  }
  for (int i = 0; i < n; i++) {
    int s = i == n - 1 ? 16 : 8 + r.i(6);
    sz[i] = s;
    int X0 = cx[i] * C + (C - s) / 2, Y0 = cy[i] * C + (C - s) / 2;
    carve(m, X0, Y0, X0 + s - 1, Y0 + s - 1);
    if (s >= 12) {
      int o = s / 4;
      int pts[4][2] = {{X0 + o, Y0 + o}, {X0 + s - 1 - o, Y0 + o}, {X0 + o, Y0 + s - 1 - o}, {X0 + s - 1 - o, Y0 + s - 1 - o}};
      for (auto& p : pts) m.d[p[1] * m.w + p[0]] = D_PILLAR;
    }
  }
  for (int i = 0; i + 1 < n; i++) {
    int ax = cx[i] * C + C / 2, ay = cy[i] * C + C / 2, bx = cx[i + 1] * C + C / 2, by = cy[i + 1] * C + C / 2;
    carve(m, std::min(ax, bx) - 1, ay - 1, std::max(ax, bx) + 1, ay + 1);
    carve(m, bx - 1, std::min(ay, by) - 1, bx + 1, std::max(ay, by) + 1);
  }
  for (int i = 0; i < m.w * m.h; i++) if (m.t[i] == T_FLOOR && !m.d[i] && hashf(i, 3, seed) < 0.025f) m.d[i] = D_BONES;
  m.spawn = v2(cx[0] * C + C / 2 + 0.5f, cy[0] * C + C / 2 + 0.5f);
  m.boss = v2(cx[n - 1] * C + C / 2 + 0.5f, cy[n - 1] * C + C / 2 + 0.5f);
  for (int i = 1; i < n; i++) {
    int s = sz[i], cnt = i == n - 1 ? 2 : 3 + r.i(3);
    for (int k = 0; k < cnt; k++) {
      V2 p = v2(cx[i] * C + C / 2 + (r.f() - 0.5f) * (s - 3) + 0.5f, cy[i] * C + C / 2 + (r.f() - 0.5f) * (s - 3) + 0.5f);
      if (!blockedAt(m, p, 0.4f)) m.spawns.push_back(p);
    }
  }
}

// ---------------- colours ----------------
static Col tileColor(const Map& m, int tt, int x, int y) {
  float v = (hashf(x, y, 4242) - 0.5f) * 0.07f;
  Col c;
  if (m.kind == Z_DUNGEON || m.kind == Z_HAVEN) {
    static const Col FL[6] = {rgba(.2f, .34f, .4f), rgba(.36f, .33f, .29f), rgba(.56f, .66f, .76f), rgba(.26f, .16f, .13f), rgba(.52f, .48f, .42f), rgba(.24f, .2f, .3f)};
    static const Col WL[6] = {rgba(.07f, .15f, .2f), rgba(.15f, .13f, .12f), rgba(.2f, .3f, .46f), rgba(.13f, .06f, .05f), rgba(.24f, .21f, .27f), rgba(.09f, .06f, .13f)};
    int th = themeTex(m);
    if (tt == T_WALL || tt == T_FLOOR || tt == T_VOID) {
      if (tt == T_WALL) c = WL[th];
      else if (tt == T_FLOOR) { c = FL[th]; if (((x + y) & 1) == 0) v -= 0.025f; }
      else c = rgba(0, 0, 0);
      return rgba(clampf(c.r + v, 0, 1), clampf(c.g + v, 0, 1), clampf(c.b + v, 0, 1));
    }
  }
  switch (tt) {
    case T_DEEP: c = rgba(.1f, .22f, .42f); break;
    case T_WATER: c = rgba(.2f, .42f, .66f); break;
    case T_SAND: c = rgba(.87f, .79f, .56f); break;
    case T_GRASS: c = rgba(.38f, .64f, .3f); break;
    case T_MARSH: c = rgba(.3f, .4f, .26f); break;
    case T_FOREST: c = rgba(.2f, .43f, .21f); break;
    case T_DESERT: c = rgba(.89f, .71f, .42f); break;
    case T_SNOW: c = rgba(.87f, .91f, .96f); break;
    case T_BAD: c = rgba(.67f, .39f, .27f); break;
    case T_ASH: c = rgba(.29f, .26f, .27f); break;
    case T_LAVA: c = rgba(1, .42f, .1f); break;
    default: c = rgba(0, 0, 0); break;
  }
  return rgba(clampf(c.r + v, 0, 1), clampf(c.g + v, 0, 1), clampf(c.b + v, 0, 1));
}
