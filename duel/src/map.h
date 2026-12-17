// The arena map: Aerowalk (a Quake 3 duel map), converted from its .bsp by tools/export_map.py and baked into the exe
// as two resources: the geometry/collision/entity file and a JPEG strip of 256x256 texture layers (surface
// textures, then the baked lightmaps). Also builds the practice bot's walking graph over the map.
#pragma once

static int gMapMatcapLayer = -1;   // texture-array layer of the world matcap, -1 if none
static bool gWorldMatcap = true;   // F1 debug menu: matcap shading on the map
static bool mapLoad(bool gpu = true) {
  const uint8_t* d; size_t n;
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
    gMapItems.push_back({t, {o[0], o[1], o[2]}});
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
  // the world matcap rides along as one extra layer at the end (resampled to 256x256)
  {
    const uint8_t* md; size_t mn; uint32_t mw, mh; std::vector<uint8_t> mpx;
    if (loadResource(107, md, mn) && decodeImage(md, mn, mw, mh, mpx)) {
      std::vector<uint8_t> m = resampleRGBA(mpx, mw, mh, 256, 256);
      px.insert(px.end(), m.begin(), m.end());
      gMapMatcapLayer = (int)nLayers;
      nLayers++;
    }
  }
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
  gSolids.clear(); gDeco.clear(); gNav.clear();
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
