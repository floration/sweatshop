// Quad heightmap that subdivides itself where spells need detail.
// The map is TN x TN base cells of CS metres. Each cell owns its own (res+1)^2 grid of heights, res = 1, 2, 4 or 8.
// Spells ask for a minimum resolution; touched cells (plus a one-cell margin) are split first by bilinear
// interpolation (so nothing moves), then the spell moves the vertices. Edges stay crack-free: a new
// subdivision copies its edge from a finer neighbour, and when meshing a finer cell bends its edge onto a
// coarser neighbour's edge line.
#pragma once
#include "draw.h"

static const int TN = 96;
static const float CS = 4.0f;
static const float WORLD = TN * CS;
static const float SEA = 0.0f;
static const int MAXRES = 8;

struct Cell {
  int res = 1;
  std::vector<float> h;
  // cached mesh
  std::vector<Vtx> v;
  std::vector<uint32_t> idx;
  bool dirty = true;
};
static Cell G[TN * TN];
static bool g_meshDirty = true;
static int g_subdivCount = 0;  // cells finer than res 1, for the HUD

static inline Cell& cellAt(int cx, int cz) { return G[cz * TN + cx]; }
static inline float cellH(const Cell& c, int i, int j) { return c.h[j * (c.res + 1) + i]; }

// lx, lz in [0,1] inside the cell
static float cellSample(const Cell& c, float lx, float lz) {
  float u = lx * c.res, v = lz * c.res;
  int i = clampi((int)u, 0, c.res - 1), j = clampi((int)v, 0, c.res - 1);
  float fu = clampf(u - i, 0, 1), fv = clampf(v - j, 0, 1);
  int s = c.res + 1;
  float a = c.h[j * s + i], b = c.h[j * s + i + 1], cc = c.h[(j + 1) * s + i], d = c.h[(j + 1) * s + i + 1];
  return lerpf(lerpf(a, b, fu), lerpf(cc, d, fu), fv);
}
static float groundAt(float x, float z) {
  x = clampf(x, 0, WORLD - 0.001f); z = clampf(z, 0, WORLD - 0.001f);
  int cx = (int)(x / CS), cz = (int)(z / CS);
  return cellSample(cellAt(cx, cz), x / CS - cx, z / CS - cz);
}
// what you float over: land or the sea surface
static float floorAt(float x, float z) { return std::max(groundAt(x, z), SEA); }

static void markDirty(int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= TN || cz >= TN) return;
  cellAt(cx, cz).dirty = true; g_meshDirty = true;
}

static void subdivide(int cx, int cz, int nr) {
  Cell& c = cellAt(cx, cz);
  if (nr <= c.res) return;
  if (c.res == 1) g_subdivCount++;
  int s = nr + 1;
  std::vector<float> nh(s * s);
  for (int j = 0; j <= nr; j++)
    for (int i = 0; i <= nr; i++) nh[j * s + i] = cellSample(c, i / (float)nr, j / (float)nr);
  // copy shared edges from finer (or equal) neighbours so the seam matches exactly
  auto copyEdge = [&](int nx, int nz, int side) {
    if (nx < 0 || nz < 0 || nx >= TN || nz >= TN) return;
    const Cell& n = cellAt(nx, nz);
    if (n.res < nr) return;
    int k = n.res / nr, ns = n.res + 1;
    for (int t = 0; t <= nr; t++) {
      int tt = t * k;
      switch (side) {
        case 0: nh[t * s + 0] = n.h[tt * ns + n.res]; break;   // our left = their right
        case 1: nh[t * s + nr] = n.h[tt * ns + 0]; break;      // our right = their left
        case 2: nh[0 * s + t] = n.h[n.res * ns + tt]; break;   // our top (z-) = their bottom
        case 3: nh[nr * s + t] = n.h[0 * ns + tt]; break;      // our bottom (z+) = their top
      }
    }
  };
  // fill the new grid's edges first, then swap it in (nh must still be the new, larger grid here)
  copyEdge(cx - 1, cz, 0); copyEdge(cx + 1, cz, 1); copyEdge(cx, cz - 1, 2); copyEdge(cx, cz + 1, 3);
  c.res = nr; c.h.swap(nh);
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++) markDirty(cx + dx, cz + dz);
}

// distFn(x,z): distance outside the shape (<= 0 inside). deltaFn(x,z): height change; must be 0 where distFn > 0.
template <class D, class F>
static void terrainEdit(float x0, float z0, float x1, float z1, int need, D distFn, F deltaFn) {
  int ax = clampi((int)floorf(x0 / CS) - 2, 0, TN - 1), bx = clampi((int)floorf(x1 / CS) + 2, 0, TN - 1);
  int az = clampi((int)floorf(z0 / CS) - 2, 0, TN - 1), bz = clampi((int)floorf(z1 / CS) + 2, 0, TN - 1);
  const float inside = CS * 0.75f;
  // pass 1: subdivide everything the edit can reach, plus a margin
  for (int cz = az; cz <= bz; cz++)
    for (int cx = ax; cx <= bx; cx++) {
      float d = distFn((cx + 0.5f) * CS, (cz + 0.5f) * CS);
      if (d <= inside + CS) subdivide(cx, cz, need);
    }
  // pass 2: move the vertices
  for (int cz = az; cz <= bz; cz++)
    for (int cx = ax; cx <= bx; cx++) {
      float d = distFn((cx + 0.5f) * CS, (cz + 0.5f) * CS);
      if (d > inside) continue;
      Cell& c = cellAt(cx, cz);
      int s = c.res + 1;
      float step = CS / c.res;
      bool changed = false;
      for (int j = 0; j <= c.res; j++)
        for (int i = 0; i <= c.res; i++) {
          float dh = deltaFn(cx * CS + i * step, cz * CS + j * step);
          if (dh != 0) { float& h = c.h[j * s + i]; h = clampf(h + dh, -30.0f, 60.0f); changed = true; }
        }
      if (changed)
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) markDirty(cx + dx, cz + dz);
    }
}

static Col terrainColor(float x, float y, float z, float ny, int cx, int cz) {
  float n = vnoise(x * 0.11f, z * 0.11f, 21) * 0.6f + vnoise(x * 0.5f, z * 0.5f, 22) * 0.4f;
  Col grass = cmix(rgba(0.30f, 0.52f, 0.18f), rgba(0.46f, 0.62f, 0.24f), n);
  Col sand = rgba(0.86f, 0.77f, 0.52f);
  Col wet = rgba(0.50f, 0.45f, 0.33f);
  Col rock = cmix(rgba(0.46f, 0.40f, 0.36f), rgba(0.60f, 0.55f, 0.50f), n);
  Col dirt = rgba(0.45f, 0.32f, 0.20f);
  Col snow = rgba(0.95f, 0.96f, 1.0f);
  Col c;
  if (y < SEA - 0.5f) c = cmix(wet, rgba(0.25f, 0.3f, 0.3f), clampf((SEA - y) / 12, 0, 1));
  else if (y < SEA + 1.4f) c = sand;
  else c = cmix(sand, grass, clampf((y - SEA - 1.4f) / 1.5f, 0, 1));
  if (y > 20) c = cmix(c, cmix(rock, snow, clampf((y - 26) / 4, 0, 1)), clampf((y - 20) / 4, 0, 1));
  // slopes turn to dirt then rock
  float steep = clampf((0.9f - ny) / 0.35f, 0, 1);
  c = cmix(c, cmix(dirt, rock, clampf((0.7f - ny) / 0.25f, 0, 1)), steep);
  // faint per-cell checker, like a tiled landscape
  float k = ((cx + cz) & 1) ? 1.03f : 0.97f;
  return cmul(c, k);
}

static void buildCellMesh(int cx, int cz) {
  Cell& c = cellAt(cx, cz);
  c.dirty = false;
  int r = c.res, s = r + 1;
  float step = CS / r;
  c.v.resize(s * s);
  int nres[4] = {cx > 0 ? cellAt(cx - 1, cz).res : 99, cx < TN - 1 ? cellAt(cx + 1, cz).res : 99,
                 cz > 0 ? cellAt(cx, cz - 1).res : 99, cz < TN - 1 ? cellAt(cx, cz + 1).res : 99};
  for (int j = 0; j <= r; j++)
    for (int i = 0; i <= r; i++) {
      float x = cx * CS + i * step, z = cz * CS + j * step;
      float y = c.h[j * s + i];
      // bend our edge onto a coarser neighbour's straight edge so no cracks open
      float lz = j / (float)r, lx = i / (float)r;
      if (i == 0 && nres[0] < r) y = cellSample(cellAt(cx - 1, cz), 1, lz);
      else if (i == r && nres[1] < r) y = cellSample(cellAt(cx + 1, cz), 0, lz);
      if (j == 0 && nres[2] < r) y = cellSample(cellAt(cx, cz - 1), lx, 1);
      else if (j == r && nres[3] < r) y = cellSample(cellAt(cx, cz + 1), lx, 0);
      float e = std::max(step, 0.5f);
      V3 n = norm(v3(groundAt(x - e, z) - groundAt(x + e, z), 2 * e, groundAt(x, z - e) - groundAt(x, z + e)));
      Col col = terrainColor(x, y, z, n.y, cx, cz);
      Vtx& vt = c.v[j * s + i];
      vt = {{x, y, z}, {n.x, n.y, n.z}, {-1, -1}, {col.r, col.g, col.b, 1}};
    }
  c.idx.clear();
  for (int j = 0; j < r; j++)
    for (int i = 0; i < r; i++) {
      uint32_t a = j * s + i, b = a + 1, d = a + s, e = d + 1;
      c.idx.push_back(a); c.idx.push_back(d); c.idx.push_back(b);
      c.idx.push_back(b); c.idx.push_back(d); c.idx.push_back(e);
    }
}

static void rebuildTerrainMesh() {
  if (!g_meshDirty) return;
  g_meshDirty = false;
  TV.clear(); TI.clear();
  for (int cz = 0; cz < TN; cz++)
    for (int cx = 0; cx < TN; cx++) {
      Cell& c = cellAt(cx, cz);
      if (c.dirty) buildCellMesh(cx, cz);
      uint32_t base = (uint32_t)TV.size();
      TV.insert(TV.end(), c.v.begin(), c.v.end());
      for (uint32_t i : c.idx) TI.push_back(base + i);
    }
  g_terrainVersion++;
}

// raycast against land and sea; returns false if nothing within maxD
static bool terrainRay(V3 o, V3 d, float maxD, V3& hit) {
  float t = 0, stepL = 0.6f;
  V3 prev = o;
  for (; t < maxD; t += stepL) {
    V3 p = o + d * t;
    if (p.x < -50 || p.z < -50 || p.x > WORLD + 50 || p.z > WORLD + 50) return false;
    if (p.y <= floorAt(p.x, p.z)) {
      // refine
      float a = t - stepL, b = t;
      for (int k = 0; k < 10; k++) {
        float m = (a + b) * 0.5f;
        V3 q = o + d * m;
        if (q.y <= floorAt(q.x, q.z)) b = m; else a = m;
      }
      hit = o + d * b;
      return true;
    }
    prev = p;
    if (t > 40) stepL = 1.0f;
  }
  return false;
}

static void terrainGenerate(uint32_t seed) {
  // corner heights, then every cell starts at res 1
  std::vector<float> H((TN + 1) * (TN + 1));
  for (int j = 0; j <= TN; j++)
    for (int i = 0; i <= TN; i++) {
      float x = i * CS, z = j * CS;
      float n = fbm(x * 0.008f, z * 0.008f, seed, 5);
      float ridge = 1 - fabsf(fbm(x * 0.012f, z * 0.012f, seed + 77, 3) * 2 - 1);
      float h = (n - 0.42f) * 70 + ridge * ridge * 18 - 4;
      // shallow sea around the edges
      float ex = std::min(x, WORLD - x), ez = std::min(z, WORLD - z), e = std::min(ex, ez);
      h = lerpf(-8.0f, h, sstep(0, 60, e));
      H[j * (TN + 1) + i] = h;
    }
  for (int cz = 0; cz < TN; cz++)
    for (int cx = 0; cx < TN; cx++) {
      Cell& c = cellAt(cx, cz);
      c.res = 1;
      c.h = {H[cz * (TN + 1) + cx], H[cz * (TN + 1) + cx + 1], H[(cz + 1) * (TN + 1) + cx], H[(cz + 1) * (TN + 1) + cx + 1]};
      c.dirty = true;
    }
  g_subdivCount = 0;
  g_meshDirty = true;
}

// flatten a square pad (used under towers at the start)
static void flattenPad(float cxw, float czw, float radius, float hgt) {
  // covers the whole taper so every shared corner gets the same treatment (no seams)
  float reach = radius + 10 + CS;
  int ax = clampi((int)((cxw - reach) / CS), 0, TN - 1), bx = clampi((int)((cxw + reach) / CS), 0, TN - 1);
  int az = clampi((int)((czw - reach) / CS), 0, TN - 1), bz = clampi((int)((czw + reach) / CS), 0, TN - 1);
  for (int cz = az; cz <= bz; cz++)
    for (int cx = ax; cx <= bx; cx++) {
      Cell& c = cellAt(cx, cz);
      int s = c.res + 1;
      float step = CS / c.res;
      for (int j = 0; j <= c.res; j++)
        for (int i = 0; i <= c.res; i++) {
          float x = cx * CS + i * step, z = cz * CS + j * step;
          float d = std::max(fabsf(x - cxw), fabsf(z - czw));
          float w = 1 - sstep(radius, radius + 10, d);
          c.h[j * s + i] = lerpf(c.h[j * s + i], hgt, w);
        }
      markDirty(cx, cz);
    }
}
