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
enum { DG_GROTTO, DG_BARROW, DG_FROST, DG_MAGMA, NDUNGEON };
static const char* DUNGEON_NAME[NDUNGEON] = {"Sunken Grotto", "Barrow Tomb", "Frost Hollow", "Magma Core"};
static inline int dungeonForBiome(int b) { return b <= B_MARSH ? DG_GROTTO : b <= B_DESERT ? DG_BARROW : b <= B_BAD ? DG_FROST : DG_MAGMA; }
enum { PR_VAULT, PR_FOUNTAIN, PR_GATE, PR_STATUE };
struct Prop { int kind; V2 p; };

struct Map {
  int w = 0, h = 0, kind = 0, theme = 0;
  uint32_t seed = 0;
  std::vector<uint8_t> t, d, b, seen;
  V2 spawn{0, 0}, boss{0, 0}, center{0, 0};
  std::vector<V2> spawns;
  std::vector<Prop> props;
  inline bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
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
  for (auto& pr : m.props) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
    int X = (int)pr.p.x + x, Y = (int)pr.p.y + y; if (m.in(X, Y)) m.d[Y * m.w + X] = 0;
  }
  m.spawn = v2(18, 20);
}

// ---------------- dungeons ----------------
static void carve(Map& m, int x0, int y0, int x1, int y1) {
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (m.in(x, y)) { m.t[y * m.w + x] = T_FLOOR; m.d[y * m.w + x] = 0; }
}
static void genDungeon(Map& m, int type, uint32_t seed) {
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
    static const Col FL[5] = {rgba(.2f, .34f, .4f), rgba(.36f, .33f, .29f), rgba(.56f, .66f, .76f), rgba(.26f, .16f, .13f), rgba(.52f, .48f, .42f)};
    static const Col WL[5] = {rgba(.07f, .15f, .2f), rgba(.15f, .13f, .12f), rgba(.2f, .3f, .46f), rgba(.13f, .06f, .05f), rgba(.24f, .21f, .27f)};
    int th = m.kind == Z_HAVEN ? 4 : m.theme;
    if (tt == T_WALL) c = WL[th];
    else if (tt == T_FLOOR) { c = FL[th]; if (((x + y) & 1) == 0) v -= 0.025f; }
    else c = rgba(0, 0, 0);
    return rgba(clampf(c.r + v, 0, 1), clampf(c.g + v, 0, 1), clampf(c.b + v, 0, 1));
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
