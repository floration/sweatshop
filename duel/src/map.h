// The arena map: goochie's Quake 3 .map (resource 107), parsed and built at startup by mapLoadText. The older
// Aerowalk .bsm path (resources 103/104 from tools/export_map.py) is kept below but no longer built in. Also builds
// the practice bot's walking graph over the map.
#pragma once

static bool gWorldDepth = false;   // F1 debug menu: draw the map as its z-buffer (depth as grey); off so the concrete shows
static int gDistFog = 0;           // F1 debug menu: distance fog thickness, 0-100 (goochie's default: off)
static int gVolFog = 0;            // F1 debug menu: volumetric fog amount, 0-100 (goochie's default: off)
// flat colours (F1 WORLD): every vertex of the map mesh remembers its surface class (0 floor, 1 wall,
// 2 ceiling, 255 additive), so the mesh can be recoloured live. The only shading is the ambient occlusion lightmap
// (see mapBuildMesh); no light is baked.
static std::vector<uint8_t> gMapVClass;
// flat on: mode 6 (flat colour in vN x AO); off: mode 7 (concrete x AO). ao 0..1 = how strongly the occlusion
// darkens (rides in vC.z)
static void mapRecolour(bool flat, const float cols[3][3], float ao) {
  Vtx* v = rendererMapVerts();
  if (!v || gMapVClass.empty()) return;
  rendererWaitIdle();
  for (size_t i = 0; i < gMapVClass.size(); i++) {
    if (gMapVClass[i] == 255) continue;
    float layer = v[i].c[3] - floorf(v[i].c[3] / 256 + 0.001f) * 256;
    v[i].c[2] = ao;
    if (flat) {
      const float* c = cols[gMapVClass[i]];
      v[i].n[0] = c[0]; v[i].n[1] = c[1]; v[i].n[2] = c[2];
      v[i].c[3] = 6 * 256 + layer;
    } else {
      v[i].n[0] = v[i].n[1] = v[i].n[2] = 1;
      v[i].c[3] = 7 * 256 + layer;
    }
  }
}
// texture layers with box-filtered mip chains, uploaded as the map's texture array
static void mapUploadLayers(uint32_t w, uint32_t nLayers, std::vector<uint8_t> px) {
  std::vector<std::vector<uint8_t>> levels;
  levels.push_back(std::move(px));
  uint32_t lw = w;
  while (lw > 1) {
    uint32_t nw = lw / 2;
    const std::vector<uint8_t>& s = levels.back();
    std::vector<uint8_t> o((size_t)nw * nw * 4 * nLayers);
    for (uint32_t l = 0; l < nLayers; l++) {
      const uint8_t* sl = &s[(size_t)l * lw * lw * 4];
      uint8_t* ol = &o[(size_t)l * nw * nw * 4];
      for (uint32_t y = 0; y < nw; y++)
        for (uint32_t x = 0; x < nw; x++)
          for (int c = 0; c < 4; c++) {
            int sum = sl[((2 * y) * lw + 2 * x) * 4 + c] + sl[((2 * y) * lw + 2 * x + 1) * 4 + c] +
                      sl[((2 * y + 1) * lw + 2 * x) * 4 + c] + sl[((2 * y + 1) * lw + 2 * x + 1) * 4 + c];
            ol[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
          }
    }
    levels.push_back(std::move(o));
    lw = nw;
  }
  rendererMapTexture(w, w, nLayers, levels);
}

// ---- seamless concrete (made here, no image file) -------------------------------------------------------------------
// Periodic value noise: the lattice wraps every `per` cells, so the whole texture tiles with no seam.
static float cnHash(int x, int y, int s) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
static float cnNoise(float x, float y, int per, int s) {
  int x0 = (int)floorf(x), y0 = (int)floorf(y);
  float fx = x - x0, fy = y - y0;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  auto g = [&](int a, int b) { return cnHash(((a % per) + per) % per, ((b % per) + per) % per, s); };
  float a = g(x0, y0), b = g(x0 + 1, y0), c = g(x0, y0 + 1), d = g(x0 + 1, y0 + 1);
  return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}
// layer 0: concrete; layer 1: the teleporter shimmer
static std::vector<uint8_t> concreteLayers(uint32_t W) {
  std::vector<uint8_t> px((size_t)W * W * 4 * 2);
  std::vector<float> v((size_t)W * W);
  for (uint32_t y = 0; y < W; y++)
    for (uint32_t x = 0; x < W; x++) {
      float u = (float)x / W, w = (float)y / W;
      float f = 0, amp = 0.5f;
      for (int o = 0, per = 4; o < 7; o++, per *= 2, amp *= 0.55f) f += amp * cnNoise(u * per, w * per, per, o);
      float blot = cnNoise(u * 3, w * 3, 3, 11);                       // large, soft water stains
      float grit = cnHash(x, y, 7);                                     // per-texel aggregate speckle
      float c = 0.50f + (f - 0.5f) * 0.32f - (blot - 0.5f) * 0.10f + (grit - 0.5f) * 0.07f;
      v[(size_t)y * W + x] = c;
    }
  // air pockets: small dark pits with a faint lit rim, wrapped across the edges
  for (int k = 0; k < (int)(W * W / 900); k++) {
    float cx = cnHash(k, 1, 21) * W, cy = cnHash(k, 2, 21) * W, r = 0.8f + cnHash(k, 3, 21) * cnHash(k, 4, 21) * 3.2f;
    for (int dy = -5; dy <= 5; dy++)
      for (int dx = -5; dx <= 5; dx++) {
        float dd = sqrtf((float)(dx * dx + dy * dy)) / r;
        if (dd > 1.4f) continue;
        int px_ = (((int)cx + dx) % (int)W + W) % W, py = (((int)cy + dy) % (int)W + W) % W;
        float& c = v[(size_t)py * W + px_];
        if (dd < 1) c -= 0.22f * (1 - dd * dd);
        else c += 0.03f * (1.4f - dd) / 0.4f * (dy < 0 ? 1 : -0.5f);
      }
  }
  for (size_t i = 0; i < (size_t)W * W; i++) {
    float c = v[i] < 0 ? 0 : v[i] > 1 ? 1 : v[i];
    px[i * 4 + 0] = (uint8_t)(c * 255 * 1.00f);
    px[i * 4 + 1] = (uint8_t)(c * 255 * 0.98f);
    px[i * 4 + 2] = (uint8_t)(c * 255 * 0.95f);
    px[i * 4 + 3] = 255;
  }
  uint8_t* t = &px[(size_t)W * W * 4];
  for (uint32_t y = 0; y < W; y++)
    for (uint32_t x = 0; x < W; x++) {
      float u = (float)x / W, w = (float)y / W;
      float f = 0.6f * cnNoise(u * 4, w * 4, 4, 31) + 0.4f * cnNoise(u * 16, w * 16, 16, 32);
      size_t i = ((size_t)y * W + x) * 4;
      t[i + 0] = (uint8_t)(10 + f * 30); t[i + 1] = (uint8_t)(40 + f * 70); t[i + 2] = (uint8_t)(60 + f * 70); t[i + 3] = 255;
    }
  return px;
}

// ---- the arena from a Quake 3 .map (brushes as plane triples), read at startup -------------------------------------
// goochie's map (uploads/acidwdm2_converted.map, "unbalanced by acid") is baked in as text and turned into collision
// brushes, a mesh with world-aligned concrete UVs and vertex lighting (ambient occlusion), items, spawns and teleporters.
struct MapFace { V3 n; float d; bool draw; };
// coll: the brush stops players and shots (a BSP brush of water / fog, or a decorative patch, doesn't)
struct MapBrush { std::vector<MapFace> f; bool coll = true; };
struct MapEnt { std::vector<std::pair<std::string, std::string>> kv; std::vector<MapBrush> b;
  std::string get(const char* k) const { for (auto& p : kv) if (p.first == k) return p.second; return ""; } };
static V3 vmin(V3 a, V3 b) { return {minf(a.x, b.x), minf(a.y, b.y), minf(a.z, b.z)}; }
static V3 vmax(V3 a, V3 b) { return {maxf(a.x, b.x), maxf(a.y, b.y), maxf(a.z, b.z)}; }
static V3 vecOf(const std::string& s) { V3 v = {0, 0, 0}; sscanf(s.c_str(), "%f %f %f", &v.x, &v.y, &v.z); return v; }
// keep the part of a convex polygon behind the plane (dot(n,p) <= d)
static void clipPoly(std::vector<V3>& poly, V3 n, float d) {
  std::vector<V3> out;
  size_t m = poly.size();
  for (size_t i = 0; i < m; i++) {
    V3 a = poly[i], b = poly[(i + 1) % m];
    float da = dot(n, a) - d, db = dot(n, b) - d;
    if (da <= 0) out.push_back(a);
    if ((da < 0 && db > 0) || (da > 0 && db < 0)) out.push_back(a + (b - a) * (da / (da - db)));
  }
  poly.swap(out);
}
static std::vector<V3> brushFacePoly(const MapBrush& b, size_t i) {
  V3 n = b.f[i].n;
  V3 up = fabsf(n.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0};
  V3 r = norm(cross(up, n)); up = cross(n, r);
  V3 c = n * b.f[i].d;
  const float S = 65536;
  std::vector<V3> poly = {c - r * S - up * S, c + r * S - up * S, c + r * S + up * S, c - r * S + up * S};
  for (size_t j = 0; j < b.f.size() && poly.size() >= 3; j++) {
    if (j == i) continue;
    if (dot(b.f[j].n, n) > 0.9999f && fabsf(b.f[j].d - b.f[i].d) < 0.01f) { if (j < i) poly.clear(); continue; }
    clipPoly(poly, b.f[j].n, b.f[j].d + 0.01f);
  }
  return poly;
}
// ---- the drawn mesh and its ambient occlusion lightmap --------------------------------------------------------------
// No light is baked, only soft ambient occlusion, per texel in a lightmap (not per vertex): every face is cut into
// charts of up to AO_CELL units, each gets a block of lightmap texels on a world-aligned grid (AO_LUX units per
// texel, projected along the face's main axis), and every texel shoots AO_RAYS stratified cosine-weighted rays out
// to AO_RANGE. A hit darkens by (1 - distance / range), so occlusion fades in smoothly with distance. Texels that
// fall outside the face or inside another brush are filled from their neighbours, then the map is blurred twice
// (3x3 binomial) and sampled bilinearly: soft, smooth gradients into every corner and under every ledge.
// Neighbouring charts share the world grid and the per-texel ray jitter, so they agree along their seams.
struct MapFaceG { std::vector<V3> p; V3 n; bool add; };
static std::vector<MapFaceG> gMapFaces;
static float gAOLux = 4;                    // world units per lightmap texel (raised if the map needs too many)
static const float AO_RANGE = 96, AO_CELL = 256;
static const int AO_RAYS = 64, AO_PAD = 3, AO_LMW = 512;
static int gAOTexels = 0, gAOLayers = 0; static unsigned long gAOms = 0;static float vcomp(V3 v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
// a point ray against the visible brushes, safe to run from several threads at once (no shared scratch)
static float aoRay(V3 s, V3 e) {
  V3 lo = {minf(s.x, e.x) - 1, minf(s.y, e.y) - 1, minf(s.z, e.z) - 1}, hi = {maxf(s.x, e.x) + 1, maxf(s.y, e.y) + 1, maxf(s.z, e.z) + 1};
  int x0 = (int)floorf((lo.x - gMapMn.x) / GCELL), x1 = (int)floorf((hi.x - gMapMn.x) / GCELL);
  int y0 = (int)floorf((lo.y - gMapMn.y) / GCELL), y1 = (int)floorf((hi.y - gMapMn.y) / GCELL);
  x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0; x1 = x1 >= gGW ? gGW - 1 : x1; y1 = y1 >= gGH ? gGH - 1 : y1;
  float frac = 1; V3 nrm; bool as = false;
  const V3 z = {0, 0, 0};
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
      for (uint32_t bi : gGrid[(size_t)y * gGW + x]) {
        const Brush& b = gBrushes[bi];
        if (!(b.mask & 2)) continue;
        if (b.mn.x > hi.x || b.mx.x < lo.x || b.mn.y > hi.y || b.mx.y < lo.y || b.mn.z > hi.z || b.mx.z < lo.z) continue;
        traceBrush(b, s, e, z, z, frac, nrm, as);
        if (as) return 0;
      }
  return frac;
}
static bool aoInSolid(V3 p) {
  for (auto& b : gBrushes) {
    if (!(b.mask & 2) || p.x < b.mn.x || p.x > b.mx.x || p.y < b.mn.y || p.y > b.mx.y || p.z < b.mn.z || p.z > b.mx.z) continue;
    bool in = true;
    for (uint32_t k = 0; k < b.nOrig && in; k++) if (dot(gPlanes[b.p0 + k].n, p) - gPlanes[b.p0 + k].d > -0.05f) in = false;
    if (in) return true;
  }
  return false;
}
struct AOChart { int face, ax, a0, a1; float U0, W0, d; int w, h, lx, ly, layer; size_t off; std::vector<V3> poly; };
struct AOJob { std::vector<AOChart>* charts; std::vector<float>* ao; std::vector<uint8_t>* ok; volatile LONG next; };
static uint32_t aoHash(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h; }
static DWORD WINAPI aoWorker(LPVOID arg) {
  AOJob& J = *(AOJob*)arg;
  for (;;) {
    LONG ci = InterlockedIncrement(&J.next) - 1;
    if (ci >= (LONG)J.charts->size()) return 0;
    AOChart& c = (*J.charts)[ci];
    const MapFaceG& f = gMapFaces[c.face];
    V3 n = f.n;
    V3 t1 = norm(cross(fabsf(n.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0}, n)), t2 = cross(n, t1);
    for (int j = 0; j < c.h; j++)
      for (int i = 0; i < c.w; i++) {
        float u = c.U0 + (i + 0.5f) * gAOLux, w = c.W0 + (j + 0.5f) * gAOLux;
        V3 p = {0, 0, 0};
        if (c.a0 == 0) p.x = u; else if (c.a0 == 1) p.y = u; else p.z = u;
        if (c.a1 == 0) p.x = w; else if (c.a1 == 1) p.y = w; else p.z = w;
        float third = (c.d - vcomp(n, c.a0) * u - vcomp(n, c.a1) * w) / vcomp(n, c.ax);
        if (c.ax == 0) p.x = third; else if (c.ax == 1) p.y = third; else p.z = third;
        size_t o = c.off + (size_t)j * c.w + i;
        // inside the whole face (not just this chart) and not buried in another brush?
        bool pos = false, neg = false;
        for (size_t k = 0, m = f.p.size(); k < m; k++) {
          float s = dot(cross(f.p[(k + 1) % m] - f.p[k], p - f.p[k]), n);
          if (s > 0.01f) pos = true; else if (s < -0.01f) neg = true;
        }
        bool inside = !(pos && neg);
        if (!inside || aoInSolid(p + n * 0.5f)) { (*J.ok)[o] = 0; continue; }
        (*J.ok)[o] = 1;
        V3 s = p + n * 0.75f;
        uint32_t seed = aoHash((uint32_t)lroundf(p.x * 4) * 73856093u ^ (uint32_t)lroundf(p.y * 4) * 19349663u ^ (uint32_t)lroundf(p.z * 4) * 83492791u);
        float occ = 0;
        for (int k = 0; k < AO_RAYS; k++) {
          uint32_t h1 = aoHash(seed + k * 2u + 1), h2 = aoHash(seed ^ (k * 2654435761u));
          float r1 = ((k & 7) + (h1 & 0xffff) / 65536.0f) / 8, r2 = ((k >> 3) + (h2 & 0xffff) / 65536.0f) / 8;
          float r = sqrtf(r1), ph = r2 * 6.2831853f;
          V3 dir = t1 * (r * cosf(ph)) + t2 * (r * sinf(ph)) + n * sqrtf(1 - r1);
          float fr = aoRay(s, s + dir * AO_RANGE);
          if (fr < 1) occ += 1 - fr;
        }
        float a = 1 - occ / AO_RAYS;
        (*J.ao)[o] = a * a;  // squared: open surfaces stay near white, corners and contact go properly dark
      }
  }
}
static void mapBuildMesh(bool upload) {
  DWORD tStart = GetTickCount();
  const float TEX = 1.0f / 256;  // one concrete tile per 256 units
  auto axisV = [](int a) { return a == 0 ? V3{1, 0, 0} : a == 1 ? V3{0, 1, 0} : V3{0, 0, 1}; };
  // charts: every face cut on a world grid of AO_CELL units, each piece with its own block of texels
  std::vector<AOChart> charts;
  for (gAOLux = 4;; gAOLux *= 1.25f) {
    charts.clear();
    size_t texels = 0;
    for (size_t fi = 0; fi < gMapFaces.size(); fi++) {
      const MapFaceG& f = gMapFaces[fi];
      if (f.add) continue;
      V3 n = f.n;
      int ax = fabsf(n.x) > fabsf(n.y) ? (fabsf(n.x) > fabsf(n.z) ? 0 : 2) : (fabsf(n.y) > fabsf(n.z) ? 1 : 2);
      int a0 = ax == 0 ? 1 : 0, a1 = ax == 2 ? 1 : 2;
      float u0 = 1e9f, u1 = -1e9f, w0 = 1e9f, w1 = -1e9f;
      for (auto& p : f.p) { u0 = minf(u0, vcomp(p, a0)); u1 = maxf(u1, vcomp(p, a0)); w0 = minf(w0, vcomp(p, a1)); w1 = maxf(w1, vcomp(p, a1)); }
      int cu0 = (int)floorf(u0 / AO_CELL), cu1 = (int)ceilf(u1 / AO_CELL), cw0 = (int)floorf(w0 / AO_CELL), cw1 = (int)ceilf(w1 / AO_CELL);
      for (int i = cu0; i < cu1; i++) {
        std::vector<V3> strip = f.p;
        clipPoly(strip, axisV(a0), (i + 1) * AO_CELL);
        clipPoly(strip, axisV(a0) * -1, -i * AO_CELL);
        if (strip.size() < 3) continue;
        for (int j = cw0; j < cw1; j++) {
          std::vector<V3> cell = strip;
          clipPoly(cell, axisV(a1), (j + 1) * AO_CELL);
          clipPoly(cell, axisV(a1) * -1, -j * AO_CELL);
          if (cell.size() < 3) continue;
          AOChart c = {};
          c.face = (int)fi; c.ax = ax; c.a0 = a0; c.a1 = a1; c.d = dot(n, f.p[0]); c.poly = cell;
          float cu_0 = 1e9f, cu_1 = -1e9f, cw_0 = 1e9f, cw_1 = -1e9f;
          for (auto& p : cell) { cu_0 = minf(cu_0, vcomp(p, a0)); cu_1 = maxf(cu_1, vcomp(p, a0)); cw_0 = minf(cw_0, vcomp(p, a1)); cw_1 = maxf(cw_1, vcomp(p, a1)); }
          float L = gAOLux;
          c.U0 = (floorf(cu_0 / L) - AO_PAD) * L; c.W0 = (floorf(cw_0 / L) - AO_PAD) * L;
          c.w = (int)(ceilf(cu_1 / L) + AO_PAD - floorf(cu_0 / L) + AO_PAD);
          c.h = (int)(ceilf(cw_1 / L) + AO_PAD - floorf(cw_0 / L) + AO_PAD);
          texels += (size_t)c.w * c.h;
          charts.push_back(std::move(c));
        }
      }
    }
    if (texels <= 4000000 || gAOLux > 32) { gAOTexels = (int)texels; break; }
  }
  // shelf-pack the charts into 512 x 512 layers, tallest first
  std::vector<int> order(charts.size());
  for (size_t i = 0; i < order.size(); i++) order[i] = (int)i;
  std::sort(order.begin(), order.end(), [&](int a, int b) { return charts[a].h > charts[b].h; });
  int layer = 0, x = 0, y = 0, shelf = 0;
  for (int ci : order) {
    AOChart& c = charts[ci];
    if (x + c.w > AO_LMW) { x = 0; y += shelf; shelf = 0; }
    if (y + c.h > AO_LMW) { layer++; x = 0; y = 0; shelf = 0; }
    c.lx = x; c.ly = y; c.layer = layer;
    x += c.w; shelf = std::max(shelf, c.h);
  }
  gAOLayers = layer + 1;
  size_t total = 0;
  for (auto& c : charts) { c.off = total; total += (size_t)c.w * c.h; }
  // bake on every core
  std::vector<float> ao(total, 1.0f);
  std::vector<uint8_t> ok(total, 0);
  AOJob job = {&charts, &ao, &ok, 0};
  SYSTEM_INFO si; GetSystemInfo(&si);
  int nt = (int)si.dwNumberOfProcessors;
  nt = nt < 1 ? 1 : nt > 64 ? 64 : nt;
  std::vector<HANDLE> th;
  for (int i = 0; i < nt; i++) { HANDLE h = CreateThread(nullptr, 0, aoWorker, &job, 0, nullptr); if (h) th.push_back(h); }
  if (th.empty()) aoWorker(&job);
  for (HANDLE h : th) { WaitForSingleObject(h, INFINITE); CloseHandle(h); }
  // fill the unusable texels from their neighbours, then blur twice (within each chart)
  for (auto& c : charts) {
    float* a = &ao[c.off]; uint8_t* k = &ok[c.off];
    for (int pass = 0; pass < AO_PAD + 2; pass++) {
      std::vector<uint8_t> nk(k, k + (size_t)c.w * c.h);
      for (int j = 0; j < c.h; j++)
        for (int i = 0; i < c.w; i++) {
          if (k[j * c.w + i]) continue;
          float s = 0; int m = 0;
          for (int dj = -1; dj <= 1; dj++)
            for (int di = -1; di <= 1; di++) {
              int ii = i + di, jj = j + dj;
              if (ii < 0 || jj < 0 || ii >= c.w || jj >= c.h || !k[jj * c.w + ii]) continue;
              s += a[jj * c.w + ii]; m++;
            }
          if (m) { a[j * c.w + i] = s / m; nk[j * c.w + i] = 2; }
        }
      memcpy(k, nk.data(), nk.size());
    }
    std::vector<float> tmp((size_t)c.w * c.h);
    for (int pass = 0; pass < 2; pass++) {
      for (int j = 0; j < c.h; j++)
        for (int i = 0; i < c.w; i++) {
          float s = 0, wsum = 0;
          for (int dj = -1; dj <= 1; dj++)
            for (int di = -1; di <= 1; di++) {
              int ii = std::min(std::max(i + di, 0), c.w - 1), jj = std::min(std::max(j + dj, 0), c.h - 1);
              float wt = (float)((di ? 1 : 2) * (dj ? 1 : 2));
              s += a[jj * c.w + ii] * wt; wsum += wt;
            }
          tmp[(size_t)j * c.w + i] = s / wsum;
        }
      memcpy(a, tmp.data(), tmp.size() * sizeof(float));
    }
  }
  gAOms = GetTickCount() - tStart;
  if (!upload) return;
  // the texture array: concrete, teleporter shimmer, then the AO layers
  const int BASE = 2;
  std::vector<uint8_t> px = concreteLayers(AO_LMW);
  px.resize((size_t)AO_LMW * AO_LMW * 4 * (BASE + gAOLayers), 255);
  for (auto& c : charts) {
    uint8_t* L = &px[(size_t)AO_LMW * AO_LMW * 4 * (BASE + c.layer)];
    for (int j = 0; j < c.h; j++)
      for (int i = 0; i < c.w; i++) {
        uint8_t v = (uint8_t)lroundf(clampf(ao[c.off + (size_t)j * c.w + i], 0, 1) * 255);
        uint8_t* q = &L[((size_t)(c.ly + j) * AO_LMW + c.lx + i) * 4];
        q[0] = q[1] = q[2] = v; q[3] = 255;
      }
  }
  // the mesh: one polygon per chart (lightmap coords from the chart) and each additive face whole
  std::vector<Vtx> verts; std::vector<uint32_t> idx, add;
  gMapVClass.clear();
  auto uvOf = [&](V3 p, int ax) -> std::pair<float, float> {
    if (ax == 0) return {p.y * TEX, -p.z * TEX};
    if (ax == 1) return {p.x * TEX, -p.z * TEX};
    return {p.x * TEX, p.y * TEX};
  };
  for (auto& c : charts) {
    V3 n = gMapFaces[c.face].n;
    uint32_t base = (uint32_t)verts.size();
    for (auto& p : c.poly) {
      Vtx v = {};
      v.p[0] = p.x; v.p[1] = p.y; v.p[2] = p.z;
      auto uv = uvOf(p, c.ax);
      v.uv[0] = uv.first; v.uv[1] = uv.second;
      v.c[0] = (c.lx + (vcomp(p, c.a0) - c.U0) / gAOLux) / AO_LMW;
      v.c[1] = (c.ly + (vcomp(p, c.a1) - c.W0) / gAOLux) / AO_LMW;
      v.c[2] = 1;  // AO strength (mapRecolour sets it)
      v.c[3] = 7 * 256 + (float)(BASE + c.layer);
      v.n[0] = v.n[1] = v.n[2] = 1;
      gMapVClass.push_back(n.z > 0.7f ? 0 : n.z < -0.7f ? 2 : 1);
      verts.push_back(v);
    }
    for (uint32_t i = 2; i < c.poly.size(); i++) { idx.push_back(base); idx.push_back(base + i - 1); idx.push_back(base + i); }
  }
  for (auto& f : gMapFaces) {
    if (!f.add) continue;
    V3 n = f.n;
    int ax = fabsf(n.x) > fabsf(n.y) ? (fabsf(n.x) > fabsf(n.z) ? 0 : 2) : (fabsf(n.y) > fabsf(n.z) ? 1 : 2);
    uint32_t base = (uint32_t)verts.size();
    for (auto& p : f.p) {
      Vtx v = {};
      v.p[0] = p.x; v.p[1] = p.y; v.p[2] = p.z;
      auto uv = uvOf(p, ax);
      v.uv[0] = uv.first * 2; v.uv[1] = uv.second * 2;
      v.n[0] = v.n[1] = v.n[2] = 1;
      v.c[2] = 1; v.c[3] = 2 * 256;
      gMapVClass.push_back(255);
      verts.push_back(v);
    }
    for (uint32_t i = 2; i < f.p.size(); i++) { add.push_back(base); add.push_back(base + i - 1); add.push_back(base + i); }
  }
  uint32_t nOpaque = (uint32_t)idx.size();
  idx.insert(idx.end(), add.begin(), add.end());
  mapUploadLayers(AO_LMW, BASE + gAOLayers, std::move(px));
  rendererMapMesh(verts.data(), (uint32_t)verts.size(), idx.data(), nOpaque, (uint32_t)add.size());
}
// tool textures: never drawn
static bool texHidden(std::string t) {
  for (auto& ch : t) ch = (char)tolower(ch);
  return t.find("discard") != std::string::npos || t.find("trigger") != std::string::npos || t.find("clip") != std::string::npos ||
         t.find("nodraw") != std::string::npos || t.find("caulk") != std::string::npos || t.find("skip") != std::string::npos ||
         t.find("hint") != std::string::npos;
}
static bool parseMapText(const char* src, size_t srcLen, std::vector<MapEnt>& ents) {
  std::string all(src, srcLen);
  size_t pos = 0;
  int depth = 0;
  while (pos < all.size()) {
    size_t e = all.find('\n', pos);
    if (e == std::string::npos) e = all.size();
    std::string ln = all.substr(pos, e - pos);
    pos = e + 1;
    size_t a = ln.find_first_not_of(" \t\r");
    if (a == std::string::npos) continue;
    ln = ln.substr(a);
    if (ln.compare(0, 2, "//") == 0) continue;
    if (ln[0] == '{') {
      depth++;
      if (depth == 1) ents.emplace_back();
      else if (depth == 2 && !ents.empty()) ents.back().b.emplace_back();
    } else if (ln[0] == '}') {
      depth--;
    } else if (ln[0] == '"' && depth == 1 && !ents.empty()) {
      size_t k1 = ln.find('"', 1), v0 = ln.find('"', k1 + 1), v1 = ln.find('"', v0 + 1);
      if (k1 == std::string::npos || v0 == std::string::npos || v1 == std::string::npos) continue;
      ents.back().kv.push_back({ln.substr(1, k1 - 1), ln.substr(v0 + 1, v1 - v0 - 1)});
    } else if (ln[0] == '(' && depth == 2 && !ents.empty() && !ents.back().b.empty()) {
      float q[9]; char tex[256] = {0};
      if (sscanf(ln.c_str(), "( %f %f %f ) ( %f %f %f ) ( %f %f %f ) %255s", &q[0], &q[1], &q[2], &q[3], &q[4], &q[5], &q[6], &q[7], &q[8], tex) < 10) continue;
      V3 p0 = {q[0], q[1], q[2]}, p1 = {q[3], q[4], q[5]}, p2 = {q[6], q[7], q[8]};
      V3 n = cross(p2 - p0, p1 - p0);
      float l = len(n);
      if (l < 1e-6f) continue;
      n = n * (1.0f / l);
      ents.back().b.back().f.push_back({n, dot(n, p0), !texHidden(tex)});
    }
  }
  return !ents.empty();
}
static bool mapBuildEnts(std::vector<MapEnt>& ents, bool gpu);
static bool mapLoadText(const uint8_t* d, size_t n, bool gpu) {
  std::vector<MapEnt> ents;
  if (!parseMapText((const char*)d, n, ents)) return false;
  return mapBuildEnts(ents, gpu);
}
static bool mapBuildEnts(std::vector<MapEnt>& ents, bool gpu) {
  gPlanes.clear(); gBrushes.clear(); gSpawns.clear(); gMapItems.clear(); gPads.clear(); gTeles.clear();
  struct Face { std::vector<V3> p; V3 n; bool add; };
  std::vector<Face> faces;
  V3 lo = {1e9f, 1e9f, 1e9f}, hi = {-1e9f, -1e9f, -1e9f};
  std::vector<std::pair<std::string, std::pair<V3, V3>>> triggers;  // target, bounds
  for (auto& e : ents) {
    std::string cl = e.get("classname");
    bool trig = cl.compare(0, 8, "trigger_") == 0;
    // a func_plat rests lowered by its height, which here puts it under the floor: left out
    bool solid = cl == "worldspawn" || (cl.compare(0, 5, "func_") == 0 && cl != "func_plat");
    for (auto& b : e.b) {
      V3 bmn = {1e9f, 1e9f, 1e9f}, bmx = {-1e9f, -1e9f, -1e9f};
      bool any = false;
      std::vector<std::vector<V3>> polys(b.f.size());
      for (size_t i = 0; i < b.f.size(); i++) {
        std::vector<V3> poly = brushFacePoly(b, i);
        polys[i] = poly;
        if (poly.size() < 3) continue;
        any = true;
        for (auto& p : poly) { bmn = vmin(bmn, p); bmx = vmax(bmx, p); }
        // (a BSP's bevel sides come out as slivers: left out)
        float area = 0;
        for (size_t k = 2; k < poly.size(); k++) area += len(cross(poly[k - 1] - poly[0], poly[k] - poly[0])) * 0.5f;
        if (area < 0.5f) continue;
        if (solid && b.f[i].draw) faces.push_back({poly, b.f[i].n, false});
        if (trig && cl == "trigger_teleport") faces.push_back({poly, b.f[i].n, true});
      }
      if (!any) continue;
      if (solid && b.coll) {
        Brush br = {(uint32_t)gPlanes.size(), 0, 3u, bmn, bmx, (uint32_t)b.f.size()};
        for (auto& f : b.f) gPlanes.push_back({f.n, f.d});
        // bevels (what q3map2 adds when compiling a BSP): extra planes that just touch the brush, so pushing the
        // planes out by the player's size doesn't turn sharp corners into long invisible spikes. Without them
        // the spike of a diagonal brush's acute corner pokes out of the wall it meets: you snag in the corner.
        auto have = [&](V3 n) {
          for (uint32_t k = br.p0; k < gPlanes.size(); k++) if (dot(gPlanes[k].n, n) > 0.9999f) return true;
          return false;
        };
        auto support = [&](V3 n) {
          float d = -1e30f;
          for (auto& pl : polys) for (auto& v : pl) d = maxf(d, dot(v, n));
          return d;
        };
        // axial bevels: the brush's bounding box
        for (int a = 0; a < 3; a++)
          for (int sg = -1; sg <= 1; sg += 2) {
            V3 n = {0, 0, 0}; setComp(n, a, (float)sg);
            if (!have(n)) gPlanes.push_back({n, support(n)});
          }
        // vertical-edge bevels: where two steep faces meet, a plane halfway between them (rounds the corner
        // for the player's upright cylinder)
        auto shares = [&](size_t i, size_t j) {
          int c = 0;
          for (auto& u : polys[i]) for (auto& v : polys[j]) if (len(u - v) < 0.1f) { c++; break; }
          return c >= 2;
        };
        for (size_t i = 0; i < b.f.size(); i++)
          for (size_t j = i + 1; j < b.f.size(); j++) {
            V3 ni = b.f[i].n, nj = b.f[j].n;
            if (fabsf(ni.z) > 0.3f || fabsf(nj.z) > 0.3f || dot(ni, nj) > 0.99f || dot(ni, nj) < -0.99f) continue;
            if (polys[i].size() < 3 || polys[j].size() < 3 || !shares(i, j)) continue;
            V3 n = norm(ni + nj);
            if (!have(n)) gPlanes.push_back({n, support(n)});
          }
        br.np = (uint32_t)gPlanes.size() - br.p0;
        gBrushes.push_back(br);
        lo = vmin(lo, bmn); hi = vmax(hi, bmx);
      }
      if (trig) triggers.push_back({cl + "|" + e.get("target"), {bmn, bmx}});
    }
  }
  if (gBrushes.empty()) return false;
  gMapMn = lo - V3{64, 64, 64}; gMapMx = hi + V3{64, 64, 64};
  gridBuild();
  // entities
  struct ItemName { const char* n; int t; };
  static const ItemName IT[] = {
      {"item_health", 0}, {"item_health_medium", 0}, {"item_health_large", 0}, {"item_health_mega", 1}, {"item_health_small", 7},
      {"item_armor_body", 2}, {"item_armor_ra", 2}, {"item_armor_combat", 3}, {"item_armor_ya", 3}, {"item_armor_jacket", 8},
      {"item_armor_ga", 8}, {"item_armor_shard", 9},
      {"weapon_railgun", 4}, {"weapon_lightning", 4}, {"weapon_electrobolt", 4}, {"weapon_lasergun", 4}, {"ammo_slugs", 4},
      {"ammo_lightning", 4}, {"ammo_electrobolt", 4}, {"ammo_lasergun", 4},
      {"weapon_rocketlauncher", 5}, {"weapon_grenadelauncher", 5}, {"ammo_rockets", 5}, {"ammo_grenades", 5},
      {"ammo_rocketlauncher", 5}, {"ammo_grenadelauncher", 5},
      {"weapon_shotgun", 6}, {"weapon_plasmagun", 6}, {"weapon_riotgun", 6}, {"ammo_shells", 6}, {"ammo_cells", 6},
      {"ammo_plasmagun", 6}, {"ammo_riotgun", 6}};
  for (auto& e : ents) {
    std::string cl = e.get("classname");
    if (cl == "info_player_deathmatch" || cl == "info_player_start") {
      V3 o = vecOf(e.get("origin"));
      // settle the spawn onto the floor below it
      Tr t = trace(o + V3{0, 0, 16}, o - V3{0, 0, 128}, PMIN, PMAX, -1, false);
      if (t.frac < 1 && t.frac > 0) o = t.end + V3{0, 0, 1};
      // our player is 1.25x a Quake 3 one: a spawn tucked against a wall or under a ledge can leave the box stuck.
      // Then the nearest free spot (rings out to 48 units, up to 24 up) is used, settled onto the floor again.
      if (boxInSolid(o, PMIN, PMAX)) {
        bool moved = false;
        for (float r = 4; r <= 48 && !moved; r += 4)
          for (float up = 0; up <= 24 && !moved; up += 8)
            for (int k = 0; k < 16 && !moved; k++) {
              V3 q = o + V3{cosf(k * 0.3927f) * r, sinf(k * 0.3927f) * r, up};
              if (boxInSolid(q, PMIN, PMAX)) continue;
              Tr d2 = trace(q, q - V3{0, 0, 64}, PMIN, PMAX, -1, false);
              if (d2.frac >= 1 || boxInSolid(d2.end + V3{0, 0, 1}, PMIN, PMAX)) continue;
              o = d2.end + V3{0, 0, 1}; moved = true;
            }
      }
      gSpawns.push_back({o, (float)atof(e.get("angle").c_str()) * 3.14159265f / 180});
    }
    for (auto& it : IT)
      if (cl == it.n) {
        bool wpn = cl.compare(0, 7, "weapon_") == 0;
        // each weapon entity is one of our guns (0 laser, 1 rail, 2 rocket, 3 plasma, 4 shotgun: game.h W_ order)
        int gun = -1;
        if (wpn) {
          if (cl == "weapon_lightning" || cl == "weapon_lasergun") gun = 0;
          else if (cl == "weapon_railgun" || cl == "weapon_electrobolt") gun = 1;
          else if (cl == "weapon_rocketlauncher" || cl == "weapon_grenadelauncher") gun = 2;
          else if (cl == "weapon_plasmagun") gun = 3;
          else gun = 4;  // shotgun / riotgun
        }
        gMapItems.push_back({it.t, vecOf(e.get("origin")), wpn, gun});
        break;
      }
  }
  // jump pads: trigger_push aimed at a target_position, the launch speed worked out as Quake 3 does (AimAtTarget)
  for (auto& tg : triggers) {
    size_t bar = tg.first.find('|');
    if (tg.first.compare(0, bar, "trigger_push") != 0) continue;
    std::string target = tg.first.substr(bar + 1);
    for (auto& e : ents)
      if (!target.empty() && e.get("targetname") == target) {
        V3 o = (tg.second.first + tg.second.second) * 0.5f, dst = vecOf(e.get("origin"));
        float hgt = dst.z - o.z;
        if (hgt < 1) hgt = 1;
        const float G = 800;  // (game.h GRAV)
        float time = sqrtf(hgt / (0.5f * G));
        V3 dir = dst - o; dir.z = 0;
        V3 vel = dir * (1.0f / time);
        vel.z = time * G;
        gPads.push_back({tg.second.first, tg.second.second, vel});
        break;
      }
  }
  for (auto& tg : triggers) {
    size_t bar = tg.first.find('|');
    if (tg.first.compare(0, bar, "trigger_teleport") != 0) continue;
    std::string target = tg.first.substr(bar + 1);
    for (auto& e : ents)
      if (e.get("targetname") == target) {
        V3 dst = vecOf(e.get("origin"));
        Tr t = trace(dst + V3{0, 0, 16}, dst - V3{0, 0, 128}, PMIN, PMAX, -1, false);
        if (t.frac < 1 && t.frac > 0) dst = t.end + V3{0, 0, 1};
        gTeles.push_back({tg.second.first, tg.second.second, dst, (float)atof(e.get("angle").c_str()) * 3.14159265f / 180});
        break;
      }
  }
  if (gSpawns.empty()) return false;
  gMapFaces.clear();
  for (auto& f : faces) gMapFaces.push_back({f.p, f.n, f.add});
  gSolids.clear();
  if (gpu) mapBuildMesh(true); gDeco.clear(); gNav.clear();
  gHaveMap = true;
  for (auto& it : gMapItems) {
    Tr t = traceLine(it.p, it.p - V3{0, 0, 256}, -1, false);
    if (t.ent != -1) it.p = t.end;
  }
  return true;
}

// ---- compiled maps: Quake 3 IBSP and Warfork / Qfusion FBSP (q3map2's RBSP layout) ----------------------------------
// Read back into the same shape as a .map (entities from the entity lump, each brush entity's brushes from its model,
// sides from the planes) and built by mapBuildEnts like one. What a .map doesn't have: curved patches, tessellated
// (4 x 4 quads per 3 x 3 control block) and turned into one thin prism brush per triangle, so they're drawn, lit and
// collide like brushes; and misc_model triangle soups, drawn only. Brushes are solid when their contents are
// (CONTENTS_SOLID or PLAYERCLIP); a side is drawn when the brush is solid and its shader isn't nodraw / a tool texture.
static int gBspPatches = 0, gBspPatchTris = 0, gBspSoupTris = 0;
static MapBrush triBrush(V3 a, V3 b, V3 c, bool coll) {
  MapBrush br; br.coll = coll;
  V3 n = cross(b - a, c - a);
  if (len(n) < 1e-3f) return br;
  n = norm(n);
  float d = dot(n, a);
  br.f.push_back({n, d, true});
  br.f.push_back({n * -1, -d + 4, false});  // 4 units thick
  V3 p[3] = {a, b, c};
  for (int k = 0; k < 3; k++) {
    V3 en = norm(cross(p[(k + 1) % 3] - p[k], n));
    br.f.push_back({en, dot(en, p[k]), false});
  }
  return br;
}
static bool bspToEnts(const uint8_t* d, size_t n, std::vector<MapEnt>& ents) {
  gBspPatches = gBspPatchTris = gBspSoupTris = 0;
  if (n < 8 + 18 * 8) return false;
  bool ib = !memcmp(d, "IBSP", 4), rb = !memcmp(d, "FBSP", 4) || !memcmp(d, "RBSP", 4);
  if (!ib && !rb) return false;
  struct L { const uint8_t* p; size_t n; };
  auto lump = [&](int i) -> L {
    int32_t o, l; memcpy(&o, d + 8 + i * 8, 4); memcpy(&l, d + 12 + i * 8, 4);
    if (o < 0 || l < 0 || (size_t)o + (size_t)l > n) return {nullptr, 0};
    return {d + o, (size_t)l};
  };
  L le = lump(0), lsh = lump(1), lpl = lump(2), lmo = lump(7), lbr = lump(8), lbs = lump(9), ldv = lump(10), lsu = lump(13);
  if (!le.p || !lsh.p || !lpl.p || !lmo.p || !lbr.p || !lbs.p) return false;
  auto I32 = [](const uint8_t* p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; };
  auto F32 = [](const uint8_t* p, size_t o) { float v; memcpy(&v, p + o, 4); return v; };
  size_t nSh = lsh.n / 72, nPl = lpl.n / 16, nMo = lmo.n / 40, nBr = lbr.n / 12;
  size_t sideSz = ib ? 8 : 12;  // (RBSP sides carry a surface number too)
  size_t nBs = lbs.n / sideSz;
  size_t dvSz = ib ? 44 : 80, dvN = ib ? 32 : 52, suSz = ib ? 104 : 148, suPW = ib ? 96 : 140;
  size_t nDv = ldv.p ? ldv.n / dvSz : 0, nSu = lsu.p ? lsu.n / suSz : 0;
  auto shName = [&](int s) { if (s < 0 || (size_t)s >= nSh) return std::string(); char nm[65]; memcpy(nm, lsh.p + s * 72, 64); nm[64] = 0; return std::string(nm); };
  auto shSurf = [&](int s) { return s >= 0 && (size_t)s < nSh ? I32(lsh.p, s * 72 + 64) : 0; };
  auto shCont = [&](int s) { return s >= 0 && (size_t)s < nSh ? I32(lsh.p, s * 72 + 68) : 0; };
  if (!parseMapText((const char*)le.p, strnlen((const char*)le.p, le.n), ents)) return false;
  auto modelBrushes = [&](int mi, MapEnt& e) {
    if (mi < 0 || (size_t)mi >= nMo) return;
    int fb = I32(lmo.p, mi * 40 + 32), nb = I32(lmo.p, mi * 40 + 36);
    for (int bi = fb; bi < fb + nb; bi++) {
      if (bi < 0 || (size_t)bi >= nBr) continue;
      int fs = I32(lbr.p, bi * 12), ns = I32(lbr.p, bi * 12 + 4), sh = I32(lbr.p, bi * 12 + 8);
      int cont = shCont(sh);
      MapBrush br;
      br.coll = (cont & (1 | 0x10000)) != 0;
      for (int si = fs; si < fs + ns; si++) {
        if (si < 0 || (size_t)si >= nBs) continue;
        int pl = I32(lbs.p, si * sideSz), ssh = I32(lbs.p, si * sideSz + 4);
        if (pl < 0 || (size_t)pl >= nPl) continue;
        V3 nn = {F32(lpl.p, pl * 16), F32(lpl.p, pl * 16 + 4), F32(lpl.p, pl * 16 + 8)};
        float dd = F32(lpl.p, pl * 16 + 12);
        bool draw = (cont & 1) && !(shSurf(ssh) & (0x80 | 0x100 | 0x200)) && !texHidden(shName(ssh));
        br.f.push_back({nn, dd, draw});
      }
      if (br.f.size() >= 4) e.b.push_back(br);
    }
  };
  MapEnt* world = nullptr;
  for (auto& e : ents) {
    std::string cl = e.get("classname"), m = e.get("model");
    if (cl == "worldspawn") { world = &e; modelBrushes(0, e); }
    else if (!m.empty() && m[0] == '*') modelBrushes(atoi(m.c_str() + 1), e);
  }
  if (!world) return false;
  // the world model's patches and triangle soups
  if (nSu && nDv) {
    int fsu = I32(lmo.p, 24), nsu = I32(lmo.p, 28);
    auto DV = [&](int i) { return V3{F32(ldv.p, i * dvSz), F32(ldv.p, i * dvSz + 4), F32(ldv.p, i * dvSz + 8)}; };
    auto DN = [&](int i) { return V3{F32(ldv.p, i * dvSz + dvN), F32(ldv.p, i * dvSz + dvN + 4), F32(ldv.p, i * dvSz + dvN + 8)}; };
    const int LV = 4;
    for (int s = fsu; s < fsu + nsu; s++) {
      if (s < 0 || (size_t)s >= nSu) continue;
      const uint8_t* S = lsu.p + (size_t)s * suSz;
      int sh = I32(S, 0), type = I32(S, 8), fv = I32(S, 12), nv = I32(S, 16), fi = I32(S, 20), ni = I32(S, 24);
      if (fv < 0 || nv <= 0 || (size_t)(fv + nv) > nDv) continue;
      bool draw = !(shSurf(sh) & 0x80) && !texHidden(shName(sh)) && !(shSurf(sh) & 0x4);
      bool coll = (shCont(sh) & (1 | 0x10000)) != 0;
      if (type == 2) {  // patch
        int W = I32(S, suPW), H = I32(S, suPW + 4);
        if (W < 3 || H < 3 || W * H > nv || !(W & 1) || !(H & 1)) continue;
        if (!draw && !coll) continue;
        gBspPatches++;
        int GW = (W - 1) / 2 * LV + 1, GH = (H - 1) / 2 * LV + 1;
        std::vector<V3> gp((size_t)GW * GH), gn((size_t)GW * GH);
        for (int py = 0; py + 2 < H; py += 2)
          for (int px = 0; px + 2 < W; px += 2)
            for (int j = 0; j <= LV; j++)
              for (int i = 0; i <= LV; i++) {
                float u = (float)i / LV, v = (float)j / LV;
                float bu[3] = {(1 - u) * (1 - u), 2 * u * (1 - u), u * u}, bv[3] = {(1 - v) * (1 - v), 2 * v * (1 - v), v * v};
                V3 p = {0, 0, 0}, q = {0, 0, 0};
                for (int b = 0; b < 3; b++)
                  for (int a = 0; a < 3; a++) {
                    int ci = fv + (py + b) * W + px + a;
                    p += DV(ci) * (bu[a] * bv[b]); q += DN(ci) * (bu[a] * bv[b]);
                  }
                size_t g = (size_t)(py / 2 * LV + j) * GW + px / 2 * LV + i;
                gp[g] = p; gn[g] = q;
              }
        for (int j = 0; j + 1 < GH; j++)
          for (int i = 0; i + 1 < GW; i++) {
            size_t a = (size_t)j * GW + i, b = a + 1, c = a + GW + 1, dd = a + GW;
            size_t tri[2][3] = {{a, b, c}, {a, c, dd}};
            for (auto& t : tri) {
              V3 A = gp[t[0]], B = gp[t[1]], C = gp[t[2]];
              V3 nn = cross(B - A, C - A);
              if (len(nn) < 1e-3f) continue;
              if (dot(nn, gn[t[0]] + gn[t[1]] + gn[t[2]]) < 0) std::swap(B, C);
              MapBrush br = triBrush(A, B, C, coll);
              if (br.f.empty()) continue;
              br.f[0].draw = draw;
              world->b.push_back(br);
              gBspPatchTris++;
            }
          }
      } else if (type == 3 && draw && ldv.p) {  // triangle soup (misc_model): drawn only
        L lix = lump(11);
        if (!lix.p) continue;
        size_t nIx = lix.n / 4;
        for (int k = 0; k + 2 < ni; k += 3) {
          if (fi < 0 || (size_t)(fi + k + 2) >= nIx) break;
          int ia = I32(lix.p, (size_t)(fi + k) * 4), ibb = I32(lix.p, (size_t)(fi + k + 1) * 4), ic = I32(lix.p, (size_t)(fi + k + 2) * 4);
          if (ia < 0 || ibb < 0 || ic < 0 || ia >= nv || ibb >= nv || ic >= nv) continue;
          V3 A = DV(fv + ia), B = DV(fv + ibb), C = DV(fv + ic);
          if (dot(cross(B - A, C - A), DN(fv + ia) + DN(fv + ibb) + DN(fv + ic)) < 0) std::swap(B, C);  // face the normals
          MapBrush br = triBrush(A, B, C, coll);
          if (br.f.empty()) continue;
          world->b.push_back(br);
          gBspSoupTris++;
        }
      }
    }
  }
  return true;
}

// the levels (F1 LEVEL): goochie's "unbalanced by acid" .map and his three jh_ Warfork maps
struct Level { const char* name; int res; };
// (the JH BLUE / GREEN / RED Warfork BSPs, 111-113, were removed again to keep the exe under 8 MB)
static const Level LEVELS[] = {{"ACID", 107}};
static const int NLEVELS = (int)(sizeof LEVELS / sizeof LEVELS[0]);
static int gLevel = 0;

static bool mapLoad(bool gpu = true) {
  const uint8_t* d; size_t n;
  if (gLevel < 0 || gLevel >= NLEVELS) gLevel = 0;
  if (loadResource(LEVELS[gLevel].res, d, n) && n > 16) {
    if (!memcmp(d, "IBSP", 4) || !memcmp(d, "FBSP", 4) || !memcmp(d, "RBSP", 4)) {
      std::vector<MapEnt> ents;
      return bspToEnts(d, n, ents) && mapBuildEnts(ents, gpu);
    }
    return mapLoadText(d, n, gpu);
  }
  if (loadResource(107, d, n) && n > 16) return mapLoadText(d, n, gpu);
  if (!loadResource(103, d, n) || n < 40 || memcmp(d, "DBSP", 4)) return false;
  const uint8_t* p = d + 4;
  const uint8_t* end = d + n;
  auto rd = [&](void* dst, size_t bytes) -> bool {
    if ((size_t)(end - p) < bytes) return false;
    memcpy(dst, p, bytes); p += bytes; return true;
  };
  uint32_t ver; float b[6]; uint32_t cnt[4];
  if (!rd(&ver, 4) || ver != 1 || !rd(b, 24) || !rd(cnt, 16)) return false;
  gMapMn = {b[0], b[1], b[2]}; gMapMx = {b[3], b[4], b[5]};
  uint32_t nv = cnt[0], nOpaque = cnt[1], nAdd = cnt[2], nLayers = cnt[3];
  std::vector<Vtx> verts(nv);
  std::vector<uint32_t> idx(nOpaque + nAdd);
  if (!rd(verts.data(), nv * sizeof(Vtx)) || !rd(idx.data(), idx.size() * 4)) return false;
  for (auto& i : idx) if (i >= nv) i = 0;
  uint32_t nb;
  if (!rd(&nb, 4)) return false;
  gPlanes.clear(); gBrushes.clear();
  for (uint32_t i = 0; i < nb; i++) {
    uint32_t h[2]; float bb[6];
    if (!rd(h, 8) || !rd(bb, 24)) return false;
    Brush br = {(uint32_t)gPlanes.size(), h[1], h[0], {bb[0], bb[1], bb[2]}, {bb[3], bb[4], bb[5]}};
    for (uint32_t k = 0; k < h[1]; k++) {
      float pl[4];
      if (!rd(pl, 16)) return false;
      gPlanes.push_back({{pl[0], pl[1], pl[2]}, pl[3]});
    }
    gBrushes.push_back(br);
  }
  uint32_t ns, ni, np, nt;
  if (!rd(&ns, 4)) return false;
  gSpawns.clear();
  for (uint32_t i = 0; i < ns; i++) { float s[4]; if (!rd(s, 16)) return false; gSpawns.push_back({{s[0], s[1], s[2]}, s[3]}); }
  if (!rd(&ni, 4)) return false;
  gMapItems.clear();
  for (uint32_t i = 0; i < ni; i++) {
    int32_t t; float o[3];
    if (!rd(&t, 4) || !rd(o, 12)) return false;
    gMapItems.push_back({t, {o[0], o[1], o[2]}, true});  // (this format doesn't tell weapons from ammo)
  }
  if (!rd(&np, 4)) return false;
  gPads.clear();
  for (uint32_t i = 0; i < np; i++) { float q[9]; if (!rd(q, 36)) return false; gPads.push_back({{q[0], q[1], q[2]}, {q[3], q[4], q[5]}, {q[6], q[7], q[8]}}); }
  if (!rd(&nt, 4)) return false;
  gTeles.clear();
  for (uint32_t i = 0; i < nt; i++) {
    float q[10];
    if (!rd(q, 40)) return false;
    gTeles.push_back({{q[0], q[1], q[2]}, {q[3], q[4], q[5]}, {q[6], q[7], q[8]}, q[9]});
  }
  if (gSpawns.empty()) return false;
  if (gpu) {
  // textures: one tall JPEG, cut into layers, each with its own box-filtered mip chain
  uint32_t w, h; std::vector<uint8_t> px;
  if (!loadResource(104, d, n) || !decodeImage(d, n, w, h, px) || w != 256 || h != 256 * nLayers) return false;
  std::vector<std::vector<uint8_t>> levels;
  levels.push_back(px);
  uint32_t lw = w;
  while (lw > 1) {
    uint32_t nw = lw / 2;
    const std::vector<uint8_t>& s = levels.back();
    std::vector<uint8_t> o((size_t)nw * nw * 4 * nLayers);
    for (uint32_t l = 0; l < nLayers; l++) {
      const uint8_t* sl = &s[(size_t)l * lw * lw * 4];
      uint8_t* ol = &o[(size_t)l * nw * nw * 4];
      for (uint32_t y = 0; y < nw; y++)
        for (uint32_t x = 0; x < nw; x++)
          for (int c = 0; c < 4; c++) {
            int sum = sl[((2 * y) * lw + 2 * x) * 4 + c] + sl[((2 * y) * lw + 2 * x + 1) * 4 + c] +
                      sl[((2 * y + 1) * lw + 2 * x) * 4 + c] + sl[((2 * y + 1) * lw + 2 * x + 1) * 4 + c];
            ol[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
          }
    }
    levels.push_back(std::move(o));
    lw = nw;
  }
  rendererMapTexture(w, w, nLayers, levels);
  rendererMapMesh(verts.data(), nv, idx.data(), nOpaque, nAdd);
  }
  gridBuild();
  gDeco.clear(); gNav.clear();
  gHaveMap = true;
  // items sit on the floor below where the mapper put them (Quake 3 drops them too)
  for (auto& it : gMapItems) {
    Tr t = traceLine(it.p, it.p - V3{0, 0, 256}, -1, false);
    if (t.ent != -1) it.p = t.end;
  }
  return true;
}

// ---- the bot's walking graph -------------------------------------------------------------------------------------
// Nodes are standing spots on a 32-unit grid (every floor level in each column), linked to neighbours the player box
// can walk, step or drop to. Jump pads and teleporters become one-way links to where they send you.
struct NavNode { V3 p; std::vector<int> e; std::vector<uint8_t> jump; };  // jump[k]: link k needs a running jump
static std::vector<NavNode> gNodes;
static void navLink(int a, int b, bool jump) { gNodes[a].e.push_back(b); gNodes[a].jump.push_back(jump ? 1 : 0); }
static bool navHas(int a, int b) { for (int x : gNodes[a].e) if (x == b) return true; return false; }
static bool navIsJump(int a, int b) {
  for (size_t k = 0; k < gNodes[a].e.size(); k++) if (gNodes[a].e[k] == b) return gNodes[a].jump[k] != 0;
  return false;
}

static Tr traceP(V3 s, V3 e) { return trace(s, e, PMIN, PMAX, -1, false); }

static int nearestNode(V3 p, float maxD = 1e9f) {
  int best = -1; float bd = maxD * maxD;
  for (int i = 0; i < (int)gNodes.size(); i++) {
    V3 d = gNodes[i].p - p; d.z *= 2;  // prefer the same floor
    float dd = dot(d, d);
    if (dd < bd) { bd = dd; best = i; }
  }
  return best;
}

static void navBuild() {
  gNodes.clear();
  const float STEP = 32;
  int nx = (int)((gMapMx.x - gMapMn.x) / STEP), ny = (int)((gMapMx.y - gMapMn.y) / STEP);
  if (nx <= 0 || ny <= 0) return;
  std::vector<std::vector<int>> cols((size_t)nx * ny);
  for (int iy = 0; iy < ny; iy++)
    for (int ix = 0; ix < nx; ix++) {
      float x = gMapMn.x + (ix + 0.5f) * STEP, y = gMapMn.y + (iy + 0.5f) * STEP;
      V3 s = {x, y, gMapMx.z - 1}, e = {x, y, gMapMn.z + 1};
      for (int k = 0; k < 10; k++) {
        V3 nrm; bool as;
        float f = traceWorld(s, e, {0, 0, 0}, {0, 0, 0}, 1, nrm, as);
        if (as || f >= 1) break;
        V3 hit = s + (e - s) * f;
        if (nrm.z >= 0.7f) {
          // drop the player box onto it: on slopes and stair ramps it rests higher than on a flat floor
          for (float up : {40.0f, 20.0f, 4.0f}) {
            V3 o = hit + V3{0, 0, -PMIN.z + up};
            if (boxInSolid(o, PMIN, PMAX)) continue;
            Tr t = traceP(o, hit + V3{0, 0, -PMIN.z - 24});
            if (t.ent != -1 && t.n.z >= 0.7f && fabsf(t.end.z - (hit.z - PMIN.z)) < 24) {
              std::vector<int>& col = cols[(size_t)iy * nx + ix];
              bool dup = false;
              for (int c : col) if (fabsf(gNodes[c].p.z - t.end.z) < 8) dup = true;  // clip ramp over steps: same spot twice
              if (!dup) { col.push_back((int)gNodes.size()); gNodes.push_back({t.end, {}, {}}); }
            }
            break;
          }
        }
        s = hit - V3{0, 0, 1};
      }
    }
  // walk / step / drop links between neighbouring columns
  for (int iy = 0; iy < ny; iy++)
    for (int ix = 0; ix < nx; ix++)
      for (int a : cols[(size_t)iy * nx + ix])
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            int jx = ix + dx, jy = iy + dy;
            if (jx < 0 || jy < 0 || jx >= nx || jy >= ny) continue;
            for (int b : cols[(size_t)jy * nx + jx]) {
              V3 A = gNodes[a].p, B = gNodes[b].p;
              float dz = B.z - A.z;
              if (dz > 18 || dz < -640) continue;
              float top = maxf(A.z, B.z) + 18;
              V3 a1 = {A.x, A.y, top}, b1 = {B.x, B.y, top};
              if (traceP(A, a1).ent != -1 || traceP(a1, b1).ent != -1) continue;
              Tr dn = traceP(b1, B - V3{0, 0, 4});
              if (fabsf(dn.end.z - B.z) > 3) continue;
              navLink(a, b, false);
            }
          }
  // jump pads: simulate the launch to find where it lands
  for (auto& pad : gPads) {
    V3 p = {(pad.mn.x + pad.mx.x) * 0.5f, (pad.mn.y + pad.mx.y) * 0.5f, pad.mn.z - PMIN.z + 1};
    V3 v = pad.vel;
    for (int k = 0; k < 400; k++) {
      v.z -= 800.0f / 100;
      Tr t = traceP(p, p + v * 0.01f);
      p = t.end;
      if (t.ent != -1) {
        if (t.n.z > 0.7f) break;
        v = v - t.n * dot(v, t.n);
      }
    }
    int land = nearestNode(p, 96);
    if (land < 0) continue;
    for (auto& nd : gNodes)
      if (boxesTouch(nd.p + PMIN, nd.p + PMAX, pad.mn, pad.mx)) { nd.e.assign(1, land); nd.jump.assign(1, 0); }
  }
  // teleporters
  for (auto& tp : gTeles) {
    Tr t = traceP(tp.dest + V3{0, 0, 1}, tp.dest - V3{0, 0, 256});
    int land = nearestNode(t.end, 96);
    if (land < 0) continue;
    for (auto& nd : gNodes)
      if (boxesTouch(nd.p + PMIN, nd.p + PMAX, tp.mn, tp.mx)) { nd.e.assign(1, land); nd.jump.assign(1, 0); }
  }
}
static bool navInTrigger(V3 p) {
  for (auto& pad : gPads) if (boxesTouch(p + PMIN, p + PMAX, pad.mn, pad.mx)) return true;
  for (auto& tp : gTeles) if (boxesTouch(p + PMIN, p + PMAX, tp.mn, tp.mx)) return true;
  return false;
}

// cheapest node path from a to b (Dijkstra), empty when unreachable
static std::vector<int> navPath(int a, int b) {
  std::vector<int> out;
  if (a < 0 || b < 0) return out;
  int N = (int)gNodes.size();
  std::vector<float> dist(N, 1e30f);
  std::vector<int> prev(N, -1);
  typedef std::pair<float, int> QE;
  std::vector<QE> heap;
  auto cmp = [](const QE& x, const QE& y) { return x.first > y.first; };
  dist[a] = 0; heap.push_back({0, a});
  while (!heap.empty()) {
    std::pop_heap(heap.begin(), heap.end(), cmp);
    QE q = heap.back(); heap.pop_back();
    if (q.first > dist[q.second]) continue;
    if (q.second == b) break;
    const NavNode& cur = gNodes[q.second];
    for (size_t k = 0; k < cur.e.size(); k++) {
      int nb = cur.e[k];
      float c = q.first + len(gNodes[nb].p - cur.p) + 1 + (cur.jump[k] ? 48.0f : 0.0f);
      if (c < dist[nb]) { dist[nb] = c; prev[nb] = q.second; heap.push_back({c, nb}); std::push_heap(heap.begin(), heap.end(), cmp); }
    }
  }
  if (prev[b] < 0 && a != b) return out;
  for (int c = b; c >= 0; c = prev[c]) out.push_back(c);
  std::reverse(out.begin(), out.end());
  return out;
}
