// Quad heightmaps that subdivide themselves where spells need detail, on a map that wraps around at the edges.
// The map is TN x TN base cells of CS metres. Each cell owns its own (res+1)^2 grid of heights, res = 1, 2, 4 or 8.
// Spells ask for a minimum resolution; touched cells (plus a one-cell margin) are split first by bilinear
// interpolation (so nothing moves), then the spell moves the vertices. Edges stay crack-free: a new
// subdivision copies its edge from a finer neighbour, and when meshing a finer cell bends its edge onto a
// coarser neighbour's edge line. Cell indices wrap, so the last column is the first column's neighbour.
// Overground there is one layer (the ground) and a sea; underground there is a second layer, the ceiling,
// which is the same kind of heightmap seen from below. Where the two meet you have rock walls.
#pragma once
#include "draw.h"

static const int TN = 96;
static const float CS = 4.0f;
static const float WORLD = TN * CS;
static const int MAXRES = 8;
static const float NO_CEIL = 1e9f;

struct Cell {
  int res = 1;
  std::vector<float> h;
  std::vector<Vtx> v;  // cached mesh
  std::vector<uint32_t> idx;
  bool dirty = true;
  bool inQ = false;      // waiting in the simplify queue
  int lastEdit = -1000;  // simplify-frame of the last change
};
struct Layer {
  Cell c[TN * TN];
  bool ceil = false;
};
static Layer LF, LC;  // floor, ceiling
static bool g_cave = false;
static float g_sea = 0.0f;
static bool g_meshDirty = true;
static int g_subdivCount = 0;  // cells finer than their starting res, for the HUD
static int g_baseRes = 1;

static inline int wrapi(int i) { i %= TN; return i < 0 ? i + TN : i; }
static inline float wrapf(float x) { x = fmodf(x, WORLD); if (x < 0) x += WORLD; if (x >= WORLD) x -= WORLD; return x; }
static inline float wd(float d) { return d - WORLD * floorf(d / WORLD + 0.5f); }  // shortest wrapped difference
static inline V3 wdelta(V3 from, V3 to) { return v3(wd(to.x - from.x), to.y - from.y, wd(to.z - from.z)); }
static inline float wdist(V3 a, V3 b) { return len(wdelta(a, b)); }
static inline V3 wrapPos(V3 p) { return v3(wrapf(p.x), p.y, wrapf(p.z)); }

static inline Cell& cellOf(Layer& L, int cx, int cz) { return L.c[wrapi(cz) * TN + wrapi(cx)]; }

// lx, lz in [0,1] inside the cell
static float cellSample(const Cell& c, float lx, float lz) {
  float u = lx * c.res, v = lz * c.res;
  int i = clampi((int)u, 0, c.res - 1), j = clampi((int)v, 0, c.res - 1);
  float fu = clampf(u - i, 0, 1), fv = clampf(v - j, 0, 1);
  int s = c.res + 1;
  float a = c.h[j * s + i], b = c.h[j * s + i + 1], cc = c.h[(j + 1) * s + i], d = c.h[(j + 1) * s + i + 1];
  return lerpf(lerpf(a, b, fu), lerpf(cc, d, fu), fv);
}
static float layerAt(Layer& L, float x, float z) {
  x = wrapf(x); z = wrapf(z);
  int cx = std::min((int)(x / CS), TN - 1), cz = std::min((int)(z / CS), TN - 1);
  return cellSample(cellOf(L, cx, cz), x / CS - cx, z / CS - cz);
}
static float groundAt(float x, float z) { return layerAt(LF, x, z); }
static float ceilAt(float x, float z) { return g_cave ? layerAt(LC, x, z) : NO_CEIL; }
// what you float over: land or the sea surface
static float floorAt(float x, float z) { return std::max(groundAt(x, z), g_sea); }

static void markDirty(Layer& L, int cx, int cz) { cellOf(L, cx, cz).dirty = true; g_meshDirty = true; }

// ---- simplification: cells that spells split get merged back down once they settle ----
struct SimRef { Layer* L; int idx; };
static std::vector<SimRef> g_simQ;
static int g_simFrame = 0;
static int g_merged = 0;  // total merges, for the curious
static void queueSimplify(Layer& L, int cx, int cz) {
  Cell& c = cellOf(L, cx, cz);
  c.lastEdit = g_simFrame;
  if (!c.inQ) { c.inQ = true; g_simQ.push_back({&L, (int)(&c - L.c)}); }
}

static void subdivide(Layer& L, int cx, int cz, int nr) {
  Cell& c = cellOf(L, cx, cz);
  if (nr <= c.res) return;
  if (c.res <= g_baseRes && nr > g_baseRes) g_subdivCount++;
  queueSimplify(L, cx, cz);
  int s = nr + 1;
  std::vector<float> nh(s * s);
  for (int j = 0; j <= nr; j++)
    for (int i = 0; i <= nr; i++) nh[j * s + i] = cellSample(c, i / (float)nr, j / (float)nr);
  // copy shared edges from finer (or equal) neighbours so the seam matches exactly
  auto copyEdge = [&](int nx, int nz, int side) {
    const Cell& n = cellOf(L, nx, nz);
    if (&n == &c || n.res < nr) return;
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
  // fill the new grid's edges first, then swap it in
  copyEdge(cx - 1, cz, 0); copyEdge(cx + 1, cz, 1); copyEdge(cx, cz - 1, 2); copyEdge(cx, cz + 1, 3);
  c.res = nr; c.h.swap(nh);
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++) markDirty(L, cx + dx, cz + dz);
}

// Coordinates are unwrapped (near the edit centre); cells are found by wrapping.
// distFn(x,z): distance outside the shape (<= 0 inside). setFn(x,z,h): new height; must return h where distFn > 0.
template <class D, class F>
static void terrainEdit(Layer& L, float x0, float z0, float x1, float z1, int need, D distFn, F setFn) {
  int ax = (int)floorf(x0 / CS) - 2, bx = (int)floorf(x1 / CS) + 2;
  int az = (int)floorf(z0 / CS) - 2, bz = (int)floorf(z1 / CS) + 2;
  if (bx - ax >= TN) bx = ax + TN - 1;
  if (bz - az >= TN) bz = az + TN - 1;
  const float inside = CS * 0.75f;
  for (int cz = az; cz <= bz; cz++)
    for (int cx = ax; cx <= bx; cx++) {
      float d = distFn((cx + 0.5f) * CS, (cz + 0.5f) * CS);
      if (d <= inside + CS) subdivide(L, cx, cz, need);
    }
  for (int cz = az; cz <= bz; cz++)
    for (int cx = ax; cx <= bx; cx++) {
      float d = distFn((cx + 0.5f) * CS, (cz + 0.5f) * CS);
      if (d > inside) continue;
      Cell& c = cellOf(L, cx, cz);
      int s = c.res + 1;
      float step = CS / c.res;
      bool changed = false;
      for (int j = 0; j <= c.res; j++)
        for (int i = 0; i <= c.res; i++) {
          float& h = c.h[j * s + i];
          float nh = clampf(setFn(cx * CS + i * step, cz * CS + j * step, h), -80.0f, 120.0f);
          if (nh != h) { h = nh; changed = true; }
        }
      if (changed) {
        queueSimplify(L, cx, cz);
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) markDirty(L, cx + dx, cz + dz);
      }
    }
}

// Merge a cell down to half resolution while every vertex that would disappear sits close enough to the
// coarser surface: the bend it would remove is under SIMP_ANGLE degrees (or it is within a few centimetres).
static const float SIMP_ANGLE = 4.0f;
static float scorchAt(int layer, float x, float z);
static bool tryCoarsen(Layer& L, int idx) {
  Cell& c = L.c[idx];
  bool any = false;
  while (c.res > 1) {
    int r = c.res, hr = r / 2, s = r + 1, hs = hr + 1;
    float fineStep = CS / r;
    float tol = std::max(0.03f, tanf(SIMP_ANGLE * PI / 180) * fineStep);
    bool ok = true;
    for (int j = 0; j <= r && ok; j++)
      for (int i = 0; i <= r; i++) {
        if (!(i & 1) && !(j & 1)) continue;  // kept vertex
        int i0 = i / 2, j0 = j / 2, i1 = std::min(i0 + (i & 1), hr), j1 = std::min(j0 + (j & 1), hr);
        float a = c.h[(j0 * 2) * s + i0 * 2], b = c.h[(j0 * 2) * s + i1 * 2];
        float cc = c.h[(j1 * 2) * s + i0 * 2], d = c.h[(j1 * 2) * s + i1 * 2];
        float fu = (i & 1) ? 0.5f : 0.0f, fv = (j & 1) ? 0.5f : 0.0f;
        float interp = lerpf(lerpf(a, b, fu), lerpf(cc, d, fu), fv);
        if (fabsf(c.h[j * s + i] - interp) > tol) { ok = false; break; }
        // keep vertices that carry burn-mark detail
        float wx = (idx % TN) * CS, wz = (idx / TN) * CS;
        int ly = L.ceil ? 1 : 0;
        float sc = scorchAt(ly, wx + i * fineStep, wz + j * fineStep);
        float sa = scorchAt(ly, wx + i0 * 2 * fineStep, wz + j0 * 2 * fineStep), sb = scorchAt(ly, wx + i1 * 2 * fineStep, wz + j1 * 2 * fineStep);
        if (fabsf(sc - (sa + sb) * 0.5f) > 0.2f) { ok = false; break; }
      }
    if (!ok) break;
    std::vector<float> nh(hs * hs);
    for (int j = 0; j <= hr; j++)
      for (int i = 0; i <= hr; i++) nh[j * hs + i] = c.h[(j * 2) * s + i * 2];
    if (r > g_baseRes && hr <= g_baseRes) g_subdivCount = std::max(0, g_subdivCount - 1);
    c.h.swap(nh);
    c.res = hr;
    any = true;
    g_merged++;
  }
  if (any) {
    int cx = idx % TN, cz = idx / TN;
    for (int dz = -1; dz <= 1; dz++)
      for (int dx = -1; dx <= 1; dx++) markDirty(L, cx + dx, cz + dz);
  }
  return any;
}
// call once a frame: looks at up to `budget` queued cells and merges the ones that have been still for a bit
static void terrainSimplifyStep(int budget = 96) {
  g_simFrame++;
  static size_t cursor = 0;
  int n = std::min((int)g_simQ.size(), budget);
  for (int k = 0; k < n && !g_simQ.empty(); k++) {
    if (cursor >= g_simQ.size()) cursor = 0;
    SimRef q = g_simQ[cursor];
    Cell& c = q.L->c[q.idx];
    if (g_simFrame - c.lastEdit < 45) { cursor++; continue; }  // still being worked on
    tryCoarsen(*q.L, q.idx);
    c.inQ = false;
    g_simQ[cursor] = g_simQ.back(); g_simQ.pop_back();
  }
}
// at generation: merge everything flat enough straight away
static void simplifyAll(Layer& L) {
  for (int i = 0; i < TN * TN; i++) tryCoarsen(L, i);
}

// ---- scorch: a 1 m grid per layer of how burnt the ground is (0..255) ----
static const int SG = (int)WORLD;
static uint8_t g_scorch[2][SG * SG];
static float scorchAt(int layer, float x, float z) {
  x = wrapf(x); z = wrapf(z);
  int ix = (int)x, iz = (int)z;
  float fx = x - ix, fz = z - iz;
  auto g = [&](int a, int b) { return (float)g_scorch[layer][((b % SG + SG) % SG) * SG + ((a % SG + SG) % SG)]; };
  return lerpf(lerpf(g(ix, iz), g(ix + 1, iz), fx), lerpf(g(ix, iz + 1), g(ix + 1, iz + 1), fx), fz) / 255.0f;
}
// weightFn(x, z) -> 0..1 on unwrapped coordinates; burns only ever get darker
template <class F>
static void scorchPaint(int layer, float x0, float z0, float x1, float z1, F weightFn) {
  for (int z = (int)floorf(z0); z <= (int)ceilf(z1); z++)
    for (int x = (int)floorf(x0); x <= (int)ceilf(x1); x++) {
      float w = clampf(weightFn((float)x, (float)z), 0, 1);
      if (w <= 0) continue;
      uint8_t& v = g_scorch[layer][((z % SG + SG) % SG) * SG + ((x % SG + SG) % SG)];
      v = (uint8_t)std::max((int)v, (int)(w * 255));
    }
  Layer& L = layer ? LC : LF;
  for (int cz = (int)floorf(z0 / CS) - 1; cz <= (int)floorf(z1 / CS) + 1; cz++)
    for (int cx = (int)floorf(x0 / CS) - 1; cx <= (int)floorf(x1 / CS) + 1; cx++) markDirty(L, cx, cz);
}

// periodic noise so the generated land tiles seamlessly
static float pvnoise(float u, float v, int P, uint32_t s) {
  int ix = (int)floorf(u), iy = (int)floorf(v);
  float fx = u - ix, fy = v - iy;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  int x0 = ((ix % P) + P) % P, y0 = ((iy % P) + P) % P, x1 = (x0 + 1) % P, y1 = (y0 + 1) % P;
  float a = hashf(x0, y0, s), b = hashf(x1, y0, s), c = hashf(x0, y1, s), d = hashf(x1, y1, s);
  return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float pfbm(float x, float z, int P, uint32_t s, int oct = 4) {
  float sum = 0, amp = 0.5f, tot = 0;
  for (int i = 0; i < oct; i++) {
    float u = x / WORLD * P, v = z / WORLD * P;
    sum += pvnoise(u, v, P, s + i * 1013) * amp; tot += amp;
    P *= 2; amp *= 0.5f;
  }
  return sum / tot;
}

static Col terrainColorBase(bool ceil, float x, float y, float z, float ny, int cx, int cz);
// scorched by meteors and earthquakes: charcoal black, with flecks of still-glowing embers in the hottest part
static Col terrainColor(bool ceil, float x, float y, float z, float ny, int cx, int cz) {
  Col c = terrainColorBase(ceil, x, y, z, ny, cx, cz);
  float s = scorchAt(ceil ? 1 : 0, x, z);
  if (s <= 0.003f) return palSnap(c);
  float grain = pvnoise(x / WORLD * 128, z / WORLD * 128, 128, 77);
  Col ash = cmix(rgba(0.05f, 0.045f, 0.04f), rgba(0.16f, 0.14f, 0.12f), grain);
  c = cmix(c, ash, clampf(s * 1.15f, 0, 0.94f));
  float fleck = pvnoise(x / WORLD * 384, z / WORLD * 384, 384, 78);
  float ember = sstep(0.7f, 0.82f, fleck) * sstep(0.55f, 0.9f, s);
  c = cmix(c, rgba(1.0f, 0.36f, 0.06f), ember * 0.85f);
  return palSnap(c);
}
static Col terrainColorBase(bool ceil, float x, float y, float z, float ny, int cx, int cz) {
  float n = pvnoise(x / WORLD * 42, z / WORLD * 42, 42, 21) * 0.6f + pvnoise(x / WORLD * 192, z / WORLD * 192, 192, 22) * 0.4f;
  float k = ((cx + cz) & 1) ? 1.03f : 0.97f;  // faint per-cell checker, like a tiled landscape
  Col rock = cmix(rgba(0.46f, 0.40f, 0.36f), rgba(0.60f, 0.55f, 0.50f), n);
  Col dirt = rgba(0.45f, 0.32f, 0.20f);
  if (g_cave) {
    // floor and ceiling are the same rock: one palette for both
    (void)ceil;
    float any = fabsf(ny);
    Col flat = cmix(rgba(0.40f, 0.34f, 0.29f), rgba(0.52f, 0.45f, 0.38f), n);
    Col steepC = cmix(rgba(0.34f, 0.31f, 0.30f), rgba(0.46f, 0.42f, 0.40f), n);
    Col c = cmix(flat, steepC, clampf((0.85f - any) / 0.3f, 0, 1));
    // scorched black basalt near the lava, with a hot orange lip right at the edge
    c = cmix(c, rgba(0.15f, 0.11f, 0.10f), 1 - sstep(g_sea + 0.5f, g_sea + 5.0f, y));
    c = cmix(c, rgba(0.95f, 0.38f, 0.08f), 0.7f * (1 - sstep(g_sea - 0.2f, g_sea + 0.9f, y)));
    // glowing mineral veins
    float vein = pvnoise(x / WORLD * 96, z / WORLD * 96, 96, 31);
    if (vein > 0.82f) c = cmix(c, rgba(0.9f, 0.5f, 1.0f), (vein - 0.82f) * 4);
    return cmul(c, k);
  }
  Col grass = cmix(rgba(0.30f, 0.52f, 0.18f), rgba(0.46f, 0.62f, 0.24f), n);
  Col sand = rgba(0.86f, 0.77f, 0.52f);
  Col snow = rgba(0.95f, 0.96f, 1.0f);
  Col c;
  float sea = g_sea;
  // the sea is opaque, so anything below it is never seen: it's just beach colour
  if (y < sea + 1.4f) c = sand;
  else c = cmix(sand, grass, clampf((y - sea - 1.4f) / 1.5f, 0, 1));
  if (y > 20) c = cmix(c, cmix(rock, snow, clampf((y - 26) / 4, 0, 1)), clampf((y - 20) / 4, 0, 1));
  float steep = clampf((0.9f - ny) / 0.35f, 0, 1);
  c = cmix(c, cmix(dirt, rock, clampf((0.7f - ny) / 0.25f, 0, 1)), steep);
  return cmul(c, k);
}

static void buildCellMesh(Layer& L, int cx, int cz) {
  Cell& c = cellOf(L, cx, cz);
  c.dirty = false;
  int r = c.res, s = r + 1;
  float step = CS / r;
  c.v.resize(s * s);
  Cell& nl = cellOf(L, cx - 1, cz); Cell& nr = cellOf(L, cx + 1, cz);
  Cell& nu = cellOf(L, cx, cz - 1); Cell& nd = cellOf(L, cx, cz + 1);
  for (int j = 0; j <= r; j++)
    for (int i = 0; i <= r; i++) {
      float x = cx * CS + i * step, z = cz * CS + j * step;
      float y = c.h[j * s + i];
      // bend our edge onto a coarser neighbour's straight edge so no cracks open
      float lz = j / (float)r, lx = i / (float)r;
      if (i == 0 && nl.res < r) y = cellSample(nl, 1, lz);
      else if (i == r && nr.res < r) y = cellSample(nr, 0, lz);
      if (j == 0 && nu.res < r) y = cellSample(nu, lx, 1);
      else if (j == r && nd.res < r) y = cellSample(nd, lx, 0);
      float e = std::max(step, 0.5f);
      V3 n = norm(v3(layerAt(L, x - e, z) - layerAt(L, x + e, z), 2 * e, layerAt(L, x, z - e) - layerAt(L, x, z + e)));
      Col col = terrainColor(L.ceil, x, y, z, n.y, cx, cz);
      if (L.ceil) n = -n;  // the ceiling faces down
      c.v[j * s + i] = {{x, y, z}, {n.x, n.y, n.z}, {-1, -1}, {col.r, col.g, col.b, 1}};
    }
  c.idx.clear();
  for (int j = 0; j < r; j++)
    for (int i = 0; i < r; i++) {
      uint32_t a = j * s + i, b = a + 1, d = a + s, e = d + 1;
      c.idx.push_back(a); c.idx.push_back(d); c.idx.push_back(b);
      c.idx.push_back(b); c.idx.push_back(d); c.idx.push_back(e);
    }
}

static const size_t TV_CAP = 1000000, TI_CAP = 4000000;
static void appendLayer(Layer& L) {
  for (int cz = 0; cz < TN; cz++)
    for (int cx = 0; cx < TN; cx++) {
      Cell& c = cellOf(L, cx, cz);
      if (c.dirty) buildCellMesh(L, cx, cz);
      if (TV.size() + c.v.size() > TV_CAP || TI.size() + c.idx.size() > TI_CAP) continue;
      uint32_t base = (uint32_t)TV.size();
      TV.insert(TV.end(), c.v.begin(), c.v.end());
      for (uint32_t i : c.idx) TI.push_back(base + i);
    }
}
static void rebuildTerrainMesh() {
  if (!g_meshDirty) return;
  g_meshDirty = false;
  TV.clear(); TI.clear();
  appendLayer(LF);
  if (g_cave) appendLayer(LC);
  g_terrainVersion++;
}

// raycast against floor, sea and ceiling. layer: 0 floor/sea, 1 ceiling
static bool solidAt(V3 p) { return p.y <= floorAt(p.x, p.z) || p.y >= ceilAt(p.x, p.z); }
static bool terrainRay(V3 o, V3 d, float maxD, V3& hit, int* layer = 0) {
  float t = 0, stepL = 0.5f;
  for (; t < maxD; t += stepL) {
    V3 p = o + d * t;
    if (solidAt(p)) {
      float a = std::max(0.0f, t - stepL), b = t;
      for (int k = 0; k < 10; k++) {
        float m = (a + b) * 0.5f;
        if (solidAt(o + d * m)) b = m; else a = m;
      }
      hit = o + d * b;
      if (layer) {
        float fl = floorAt(hit.x, hit.z), ce = ceilAt(hit.x, hit.z);
        *layer = fabsf(hit.y - ce) < fabsf(hit.y - fl) ? 1 : 0;
      }
      return true;
    }
    if (t > 40) stepL = 1.0f;
  }
  return false;
}

// ---- generation ----
static void fillLayer(Layer& L, int res, bool ceil, float (*fn)(float, float, void*), void* ud) {
  L.ceil = ceil;
  for (int cz = 0; cz < TN; cz++)
    for (int cx = 0; cx < TN; cx++) {
      Cell& c = cellOf(L, cx, cz);
      c.res = res;
      int s = res + 1;
      c.h.assign(s * s, 0);
      float step = CS / res;
      for (int j = 0; j <= res; j++)
        for (int i = 0; i <= res; i++) {
          // evaluate on wrapped coords so the far edge equals the near edge exactly
          float x = wrapf(cx * CS + i * step), z = wrapf(cz * CS + j * step);
          c.h[j * s + i] = fn(x, z, ud);
        }
      c.dirty = true;
    }
}

struct GenInfo { uint32_t seed; std::vector<V3> towers; };

static float overgroundFn(float x, float z, void* ud) {
  uint32_t seed = ((GenInfo*)ud)->seed;
  float n = pfbm(x, z, 3, seed, 5);
  float ridge = 1 - fabsf(pfbm(x, z, 5, seed + 77, 3) * 2 - 1);
  return (n - 0.42f) * 70 + ridge * ridge * 18 - 4;
}

static float segDist(float px, float pz, V3 a, V3 b) {
  // wrapped: measure from a, toward b's nearest image
  V3 ab = wdelta(a, b);
  float ax = wd(px - a.x), az = wd(pz - a.z);
  float L2 = ab.x * ab.x + ab.z * ab.z;
  float t = L2 > 0 ? clampf((ax * ab.x + az * ab.z) / L2, 0, 1) : 0;
  return len2d(ax - ab.x * t, az - ab.z * t);
}
// how open the cave is at a point, 0 = solid rock, 1 = wide open
static float caveOpen(float x, float z, GenInfo* g) {
  // big halls joined by wide tunnels; the rock in between still meets in walls and pillars
  float chamber = sstep(0.44f, 0.56f, pfbm(x, z, 6, g->seed + 5, 3));
  float r1 = 1 - fabsf(pfbm(x, z, 4, g->seed + 9, 3) * 2 - 1);
  float r2 = 1 - fabsf(pfbm(x, z, 5, g->seed + 13, 3) * 2 - 1);
  float tunnels = std::max(sstep(0.82f, 0.9f, r1), sstep(0.85f, 0.92f, r2));
  float paths = 0, rooms = 0;
  size_t n = g->towers.size();
  for (size_t i = 0; i < n; i++) {
    V3 t = g->towers[i];
    rooms = std::max(rooms, 1 - sstep(24, 32, len2d(wd(x - t.x), wd(z - t.z))));
    paths = std::max(paths, 1 - sstep(6, 10, segDist(x, z, t, g->towers[(i + 1) % n])));
    paths = std::max(paths, 1 - sstep(6, 10, segDist(x, z, t, g->towers[(i + n / 2) % n])));
  }
  return std::max(std::max(chamber, tunnels), std::max(paths, rooms));
}
static float caveBase(float x, float z, GenInfo* g) { return (pfbm(x, z, 3, g->seed + 1, 3) - 0.5f) * 12; }
// keep lava away from the castle rooms
static float nearTower(float x, float z, GenInfo* g) {
  float m = 0;
  for (V3 t : g->towers) m = std::max(m, 1 - sstep(24, 34, len2d(wd(x - t.x), wd(z - t.z))));
  return m;
}
// 0..1 lava lake / lava river masks (the floor sinks under the lava level there)
static float caveLake(float x, float z, GenInfo* g) {
  return sstep(0.54f, 0.62f, pfbm(x, z, 4, g->seed + 41, 3)) * (1 - nearTower(x, z, g));
}
static float caveRiver(float x, float z, GenInfo* g) {
  float r = 1 - fabsf(pfbm(x, z, 3, g->seed + 57, 3) * 2 - 1);
  float r2 = 1 - fabsf(pfbm(x, z, 4, g->seed + 63, 3) * 2 - 1);
  return std::max(sstep(0.93f, 0.97f, r), sstep(0.95f, 0.98f, r2)) * (1 - nearTower(x, z, g));
}
static float caveGap(float x, float z, GenInfo* g, float o) { return o * (26 + 18 * pfbm(x, z, 8, g->seed + 3, 2)); }
static float caveFloorFn(float x, float z, void* ud) {
  GenInfo* g = (GenInfo*)ud;
  float o = caveOpen(x, z, g);
  float bumps = (pfbm(x, z, 24, g->seed + 4, 2) - 0.5f) * 2.5f;
  float h = caveBase(x, z, g) + 1.0f - caveGap(x, z, g, o) * 0.22f + bumps * o;
  // lakes in the open halls, rivers wherever they run (they cut their own canyons through the rock)
  float lake = caveLake(x, z, g) * sstep(0.3f, 0.7f, o), river = caveRiver(x, z, g);
  h = lerpf(h, std::min(h, g_sea - 3.0f), lake);
  h = lerpf(h, std::min(h, g_sea - 2.0f), river);
  return h;
}
static float caveCeilFn(float x, float z, void* ud) {
  GenInfo* g = (GenInfo*)ud;
  float o = caveOpen(x, z, g);
  float drips = (pfbm(x, z, 32, g->seed + 6, 2) - 0.5f) * 6;
  float h = caveBase(x, z, g) - 1.0f + caveGap(x, z, g, o) * 0.78f + drips * o;
  // a lava river's canyon has room to fly along it
  float river = caveRiver(x, z, g);
  h = lerpf(h, std::max(h, g_sea + 13.0f), river);
  return h;
}

static void terrainGenerate(uint32_t seed, bool cave, const std::vector<V3>& towers) {
  GenInfo g = {seed, towers};
  g_cave = cave;
  g_sea = cave ? -5.0f : 0.0f;  // underground the "sea" is a lava lake
  g_baseRes = cave ? 2 : 1;
  for (auto& q : g_simQ) q.L->c[q.idx].inQ = false;
  g_simQ.clear();
  memset(g_scorch, 0, sizeof g_scorch);
  if (cave) {
    fillLayer(LF, 2, false, caveFloorFn, &g);
    fillLayer(LC, 2, true, caveCeilFn, &g);
    // the generator samples the cave at 2 m; flat stretches don't need that
    simplifyAll(LF); simplifyAll(LC);
  } else {
    fillLayer(LF, 1, false, overgroundFn, &g);
    LC.ceil = true;
  }
  g_subdivCount = 0;
  g_meshDirty = true;
}

// flatten a square pad (used under towers at the start); underground also opens the room above it
static void flattenPad(float cxw, float czw, float radius, float hgt) {
  float reach = radius + 10 + CS;
  int ax = (int)floorf((cxw - reach) / CS), bx = (int)floorf((cxw + reach) / CS);
  int az = (int)floorf((czw - reach) / CS), bz = (int)floorf((czw + reach) / CS);
  for (int pass = 0; pass < (g_cave ? 2 : 1); pass++) {
    Layer& L = pass ? LC : LF;
    for (int cz = az; cz <= bz; cz++)
      for (int cx = ax; cx <= bx; cx++) {
        Cell& c = cellOf(L, cx, cz);
        int s = c.res + 1;
        float step = CS / c.res;
        for (int j = 0; j <= c.res; j++)
          for (int i = 0; i <= c.res; i++) {
            float x = cx * CS + i * step, z = cz * CS + j * step;
            float d = std::max(fabsf(x - cxw), fabsf(z - czw));
            float w = 1 - sstep(radius, radius + 10, d);
            float& h = c.h[j * s + i];
            if (pass == 0) h = lerpf(h, hgt, w);
            else h = std::max(h, lerpf(h, hgt + 26, w));
          }
        markDirty(L, cx, cz);
      }
  }
}
