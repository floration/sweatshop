// World drawing: ground tiles, decals, shadows and rings, then every standing thing (blocks, building cubes, units)
// sorted back to front by x+y, then shots, sparks, health bars and the pathing debug view.
#pragma once

static inline void w2s(float wx, float wy, float z, float& sx, float& sy) {
  float ix, iy; isoOf(wx, wy, z, ix, iy);
  sx = (ix - g_camX) * g_zoom + VW * 0.5f;
  sy = (iy - g_camY) * g_zoom + VIEW_H * 0.5f;
}
static inline void iso2w(float ix, float iy, float& wx, float& wy) {
  float rx = (ix / 32 + iy / 16) * 0.5f - MW * 0.5f, ry = (iy / 16 - ix / 32) * 0.5f - MH * 0.5f;
  wx = rx * g_yc + ry * g_ys + MW * 0.5f; wy = -rx * g_ys + ry * g_yc + MH * 0.5f;
}
static inline void s2w(float sx, float sy, float& wx, float& wy) {
  iso2w((sx - VW * 0.5f) / g_zoom + g_camX, (sy - VIEW_H * 0.5f) / g_zoom + g_camY, wx, wy);
}
// a point on (or z above) the terrain
static inline void w2g(float wx, float wy, float z, float& sx, float& sy) { w2s(wx, wy, groundH(wx, wy) + z, sx, sy); }
// the terrain point under a screen pixel (walks up the slope a few times; exact enough for clicks)
static inline void s2wg(float sx, float sy, float& wx, float& wy) {
  float h = 0;
  for (int k = 0; k < 6; k++) {
    s2w(sx, sy + h * 32 * g_zoom, wx, wy);
    float nh = groundH(wx, wy);
    if (fabsf(nh - h) < 0.01f) break;
    h = h + (nh - h) * 0.7f;
  }
}
static void clampCamera() {
  // keep the view centre over the map (whichever way the camera faces), then snap to whole screen pixels
  float wx, wy; iso2w(g_camX, g_camY, wx, wy);
  float cx = fmaxf(0, fminf((float)MW, wx)), cy = fmaxf(0, fminf((float)MH, wy));
  if (cx != wx || cy != wy) isoOf(cx, cy, 0, g_camX, g_camY);
  g_camX = floorf(g_camX * g_zoom + 0.5f) / g_zoom; g_camY = floorf(g_camY * g_zoom + 0.5f) / g_zoom;
}

static void groundDiamond(float wx, float wy, float w, float h, u32 col) {
  float x0, y0, x1, y1, x2, y2, x3, y3;
  w2g(wx, wy, 0, x0, y0); w2g(wx + w, wy, 0, x1, y1); w2g(wx + w, wy + h, 0, x2, y2); w2g(wx, wy + h, 0, x3, y3);
  tri(x0, y0, x1, y1, x2, y2, col); tri(x0, y0, x2, y2, x3, y3, col);
}
static void diamondOutline(float wx, float wy, float w, float h, u32 col) {
  float x0, y0, x1, y1, x2, y2, x3, y3;
  w2g(wx, wy, 0, x0, y0); w2g(wx + w, wy, 0, x1, y1); w2g(wx + w, wy + h, 0, x2, y2); w2g(wx, wy + h, 0, x3, y3);
  line(x0, y0, x1, y1, 1, col); line(x1, y1, x2, y2, 1, col); line(x2, y2, x3, y3, 1, col); line(x3, y3, x0, y0, 1, col);
}
static void isoRing(float wx, float wy, float r, u32 col) {
  float px = 0, py = 0;
  for (int i = 0; i <= 20; i++) {
    float a = i / 20.0f * 6.2831853f, sx, sy;
    w2g(wx + cosf(a) * r, wy + sinf(a) * r, 0, sx, sy);
    if (i) line(px, py, sx, sy, 1, col);
    px = sx; py = sy;
  }
}

static bool g_debug = false;
static std::vector<int> g_sel;
static inline bool isSelected(int id) { for (int s : g_sel) if (s == id) return true; return false; }

struct DrawItem { float key; int kind, a, b; };
enum { DI_BLOCK, DI_UNIT, DI_FLAG, DI_CORPSE, DI_DECAL };

// a block stands on the lowest corner of its cell, so it never floats over a slope
static float cellBaseH(int cx, int cy) {
  return fminf(fminf(groundH((float)cx, (float)cy), groundH(cx + 1.0f, (float)cy)), fminf(groundH((float)cx, cy + 1.0f), groundH(cx + 1.0f, cy + 1.0f)));
}
static inline u32 shadeCol(u32 c, float k) {
  auto f = [&](int v) { int x = (int)(v * k); return x < 0 ? 0 : x > 255 ? 255 : x; };
  return rgba(f(c & 255), f((c >> 8) & 255), f((c >> 16) & 255), (c >> 24) & 255);
}
// A solid box standing on the ground (walls, crates, ruins, building blocks). Real geometry, so it turns with the
// camera: the top, plus whichever sides face the viewer, lit from the same sun as the terrain, edges picked out.
static void drawBox(float x0, float y0, float x1, float y1, float zb, float zt, u32 col, bool edges = true) {
  float ax[4] = {x0, x1, x1, x0}, ay[4] = {y0, y0, y1, y1};
  float bsx[4], bsy[4], tsx[4], tsy[4];
  for (int k = 0; k < 4; k++) { w2s(ax[k], ay[k], zb, bsx[k], bsy[k]); w2s(ax[k], ay[k], zt, tsx[k], tsy[k]); }
  // side k runs corner k -> k+1; outward normals: -y, +x, +y, -x
  static const float NX[4] = {0, 1, 0, -1}, NY[4] = {-1, 0, 1, 0};
  float gx = g_yc + g_ys, gy = g_yc - g_ys;  // which way is "towards the viewer" in the world
  const float LX = -0.9f, LY = -0.44f;
  for (int k = 0; k < 4; k++) {
    if (NX[k] * gx + NY[k] * gy <= 0.001f) continue;
    int j = (k + 1) & 3;
    u32 c = shadeCol(col, 0.70f + 0.2f * (NX[k] * LX + NY[k] * LY));
    tri(bsx[k], bsy[k], bsx[j], bsy[j], tsx[j], tsy[j], c); tri(bsx[k], bsy[k], tsx[j], tsy[j], tsx[k], tsy[k], c);
  }
  tri(tsx[0], tsy[0], tsx[1], tsy[1], tsx[2], tsy[2], col); tri(tsx[0], tsy[0], tsx[2], tsy[2], tsx[3], tsy[3], col);
  if (edges) {
    u32 e = shadeCol(col, 0.55f);
    for (int k = 0; k < 4; k++) { int j = (k + 1) & 3; line(tsx[k], tsy[k], tsx[j], tsy[j], 1, e); }
  }
}
static int buildingLayers(const Unit& b, int cx, int cy) {
  if (b.type == UT_FORTRESS) return (cx == b.bx + 1 && cy == b.by + 1) ? 4 : 2;
  return 2;
}

static void drawUnitSprite(int id) {
  Unit& u = U[id];
  float sx, sy; w2g(u.x, u.y, 0, sx, sy);
  int dir = ((int)floorf((u.face + g_yaw) / 0.785398f + 0.5f) % 8 + 8) % 8;  // facing as seen by the turned camera
  if (u.falling) {
    // ragdoll: the falling pose, spun about its middle, wherever the physics has him (in the air or on the rocks)
    w2s(u.x, u.y, u.fz, sx, sy);
    const USpr& s = g_usp[u.team][u.type][ACT_DIE][dir][1];
    float z = g_zoom, w = s.s.w * z, h = s.s.h * z;
    float cx = sx + s.ox * z + w * 0.5f, cy = sy + s.oy * z + h * 0.5f;
    float c = cosf(u.spin), sn = sinf(u.spin);
    float px[4] = {-w / 2, w / 2, w / 2, -w / 2}, py[4] = {-h / 2, -h / 2, h / 2, h / 2};
    float uu[4] = {s.s.u0, s.s.u1, s.s.u1, s.s.u0}, vv[4] = {s.s.v0, s.s.v0, s.s.v1, s.s.v1};
    float X[4], Y[4];
    for (int k = 0; k < 4; k++) { X[k] = cx + px[k] * c - py[k] * sn; Y[k] = cy + px[k] * sn + py[k] * c; }
    u32 tint = u.hitT > 0 ? rgba(255, 150, 150) : 0xffffffffu;
    pushV(X[0], Y[0], uu[0], vv[0], tint, 0); pushV(X[1], Y[1], uu[1], vv[1], tint, 0); pushV(X[2], Y[2], uu[2], vv[2], tint, 0);
    pushV(X[0], Y[0], uu[0], vv[0], tint, 0); pushV(X[2], Y[2], uu[2], vv[2], tint, 0); pushV(X[3], Y[3], uu[3], vv[3], tint, 0);
    return;
  }
  float sp = sqrtf(u.vx * u.vx + u.vy * u.vy);
  int act = ACT_IDLE, fr = 0;
  bool flash = u.atkAnim > 0.13f;
  if (sp > 0.3f && flash && u.hero) { act = ACT_FIRE; fr = 1; }  // a shot on the run shows the muzzle flash pose for a moment
  else if (sp > 0.3f) { act = ACT_RUN; fr = (((int)floorf(u.walkT * 1.6f)) % 6 + 6) % 6; }
  else if (u.prone) { act = ACT_PRONE; fr = flash; }
  else if (G.time - u.lastShot < 1.6f) { act = ACT_FIRE; fr = flash; }
  else fr = ((int)(G.time * 0.8f + id * 0.37f)) & 1;
  u32 tint = u.hitT > 0 ? rgba(255, 150, 150) : 0xffffffffu;
  const USpr& s = g_usp[u.team][u.type][act][dir][fr];
  spriteWH(s.s, sx + s.ox * g_zoom, sy + s.oy * g_zoom, s.s.w * g_zoom, s.s.h * g_zoom, tint);
}

static void drawCorpse(int i) {
  const Corpse& c = g_corpses[i];
  float sx, sy; w2g(c.x, c.y, 0, sx, sy);
  int fr = (int)(c.t / 0.1f); if (fr > 5) fr = 5;
  int a = c.t > 40 ? (int)(255 * (45 - c.t) / 5) : 255;
  int dir = (c.dir + (int)floorf(g_yaw / 0.785398f + 0.5f)) & 7;
  const USpr& s = g_usp[c.team][c.type][c.boom ? ACT_EXPLODE : ACT_DIE][dir][fr];
  spriteWH(s.s, sx + s.ox * g_zoom, sy + s.oy * g_zoom, s.s.w * g_zoom, s.s.h * g_zoom, rgba(255, 255, 255, a));
}

static void drawFlag(int id) {
  Unit& b = U[id];
  int layers = b.type == UT_FORTRESS ? 4 : 2;
  float cx = b.type == UT_FORTRESS ? b.bx + 1.5f : b.bx + 1.0f, cy = b.type == UT_FORTRESS ? b.by + 1.5f : b.by + 1.0f;
  float sx, sy; w2s(cx, cy, layers * 0.9f + cellBaseH(b.bx, b.by), sx, sy);
  float h = 22 * g_zoom;
  line(sx, sy, sx, sy - h, fmaxf(1, g_zoom), rgba(60, 50, 40));
  float wave = sinf(G.time * 5 + id) * 2 * g_zoom;
  u32 c = TEAM_COL[b.team];
  tri(sx, sy - h, sx + 14 * g_zoom, sy - h + 3 * g_zoom + wave, sx, sy - h + 8 * g_zoom, c);
}

static void drawHealthBar(float sx, float sy, float frac, int team, float w = 14) {
  w = floorf(w);
  float x = floorf(sx - w / 2), y = floorf(sy);
  rect(x - 1, y - 1, w + 2, 4, rgba(10, 10, 14, 200));
  u32 c = frac > 0.6f ? rgba(90, 220, 90) : frac > 0.3f ? rgba(240, 200, 60) : rgba(230, 60, 50);
  if (team == 1) c = frac > 0.3f ? rgba(230, 80, 60) : rgba(150, 40, 30);
  rect(x, y, floorf(w * fmaxf(0, frac)), 2, c);
}

static void drawWorld() {
  float wx0, wy0, wx1, wy1, wx2, wy2, wx3, wy3;
  s2w(0, 0, wx0, wy0); s2w((float)VW, 0, wx1, wy1); s2w(0, (float)VIEW_H, wx2, wy2); s2w((float)VW, (float)VIEW_H, wx3, wy3);
  // hills lift ground that lies below the bottom of the screen into view: look a few cells further out
  int mg = 4 + (int)ceilf(g_maxH);  // a mountain this high can rise into view from that many cells off screen
  int minx = (int)floorf(fminf(fminf(wx0, wx1), fminf(wx2, wx3))) - mg, maxx = (int)ceilf(fmaxf(fmaxf(wx0, wx1), fmaxf(wx2, wx3))) + mg;
  int miny = (int)floorf(fminf(fminf(wy0, wy1), fminf(wy2, wy3))) - mg, maxy = (int)ceilf(fmaxf(fmaxf(wy0, wy1), fmaxf(wy2, wy3))) + mg;
  if (minx < 0) minx = 0;
  if (miny < 0) miny = 0;
  if (maxx > MW - 1) maxx = MW - 1;
  if (maxy > MH - 1) maxy = MH - 1;
  float z = g_zoom;
  // ground: the smooth lit heightfield, a quad per quarter tile with a colour at every corner; open water shimmers.
  // The quads are sorted back to front here but drawn further down, interleaved with the standing things (boxes,
  // soldiers), so a hill in front of a crate or a man covers it and one behind doesn't.
  static std::vector<int> order;
  static std::vector<float> PX, PY, PH; static std::vector<u32> PC;
  static std::vector<float> okey;  // depth of each quad in `order`
  int cols = 0;
  float tu, tv; whiteUV(tu, tv);
  order.clear(); okey.clear();
  {
    float u = tu, v = tv; (void)u; (void)v;
    int i0 = minx * TG, i1 = (maxx + 1) * TG, j0 = miny * TG, j1 = (maxy + 1) * TG;
    if (i1 > TVW - 1) i1 = TVW - 1;
    if (j1 > TVH - 1) j1 = TVH - 1;
    cols = i1 - i0 + 1; int rows = j1 - j0 + 1;
    PX.resize((size_t)cols * rows); PY.resize((size_t)cols * rows); PC.resize((size_t)cols * rows); PH.resize((size_t)cols * rows);
    auto vert = [&](int i, int j, int slot) {
      int k = j * TVW + i;
      float sx, sy; w2s(i / (float)TG, j / (float)TG, g_vh[k], sx, sy);
      u32 c = g_vc[k];
      if (g_vwet[k]) {
        float s = 1 + (g_vwet[k] / 255.0f) * 0.09f * sinf(G.time * 1.7f + (hash2(i, j, 5) & 1023) * 0.0061f + i * 0.31f + j * 0.17f);
        int r = (int)((c & 255) * s), g = (int)(((c >> 8) & 255) * s), b = (int)(((c >> 16) & 255) * s);
        c = rgba(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
      }
      PX[slot] = sx; PY[slot] = sy; PC[slot] = c; PH[slot] = g_vh[k];
    };
    for (int j = j0; j <= j1; j++)
      for (int i = i0; i <= i1; i++) vert(i, j, (j - j0) * cols + (i - i0));
    // back to front (bucketed by depth, whichever way the camera faces), so a hill in front covers what's behind it
    static std::vector<int> qs, bucket;
    static std::vector<float> qk;
    qs.clear(); qk.clear();
    float dmin = 1e9f, dmax = -1e9f;
    const float hv = 0.5f / TG;
    for (int qj = 0; qj < rows - 1; qj++)
      for (int qi = 0; qi < cols - 1; qi++) {
        int a = qj * cols + qi, b = a + 1, d = a + cols, c = d + 1;
        float mnx = fminf(fminf(PX[a], PX[b]), fminf(PX[c], PX[d])), mxx = fmaxf(fmaxf(PX[a], PX[b]), fmaxf(PX[c], PX[d]));
        float mny = fminf(fminf(PY[a], PY[b]), fminf(PY[c], PY[d])), mxy = fmaxf(fmaxf(PY[a], PY[b]), fmaxf(PY[c], PY[d]));
        if (mxx < 0 || mnx > VW || mxy < 0 || mny > VIEW_H) continue;
        qs.push_back(a);
        float dd = depthOf((i0 + qi) / (float)TG + hv, (j0 + qj) / (float)TG + hv);  // the quad's middle, same measure as the props
        qk.push_back(dd);
        dmin = fminf(dmin, dd); dmax = fmaxf(dmax, dd);
      }
    if (!qs.empty()) {
      const float BPU = 16;  // sort bins per depth unit
      int nb = (int)((dmax - dmin) * BPU) + 2;
      bucket.assign(nb + 1, 0); order.resize(qs.size()); okey.resize(qs.size());
      auto bin = [&](size_t q) { return (int)((qk[q] - dmin) * BPU); };
      for (size_t q = 0; q < qs.size(); q++) bucket[bin(q) + 1]++;
      for (int k = 0; k < nb; k++) bucket[k + 1] += bucket[k];
      for (size_t q = 0; q < qs.size(); q++) { int p = bucket[bin(q)]++; order[p] = qs[q]; okey[p] = qk[q]; }
    }
  }
  auto drawQuad = [&](int a) {
    int b = a + 1, d = a + cols, c = d + 1;
    float u = tu, v = tv;
    // split along the diagonal whose ends are closest in height, so cliff edges run straight instead of zigzagging
    if (fabsf(PH[a] - PH[c]) <= fabsf(PH[b] - PH[d])) {
      pushV(PX[a], PY[a], u, v, PC[a], 1); pushV(PX[b], PY[b], u, v, PC[b], 1); pushV(PX[c], PY[c], u, v, PC[c], 1);
      pushV(PX[a], PY[a], u, v, PC[a], 1); pushV(PX[c], PY[c], u, v, PC[c], 1); pushV(PX[d], PY[d], u, v, PC[d], 1);
    } else {
      pushV(PX[a], PY[a], u, v, PC[a], 1); pushV(PX[b], PY[b], u, v, PC[b], 1); pushV(PX[d], PY[d], u, v, PC[d], 1);
      pushV(PX[b], PY[b], u, v, PC[b], 1); pushV(PX[c], PY[c], u, v, PC[c], 1); pushV(PX[d], PY[d], u, v, PC[d], 1);
    }
  };
  // standing things, painter-sorted together with the ground quads
  static std::vector<DrawItem> items;
  items.clear();
  float reach = 0.5f * (fabsf(g_yc + g_ys) + fabsf(g_yc - g_ys));  // centre-to-front-corner depth of a 1x1 cell
  for (int cy = miny; cy <= maxy; cy++)
    for (int cx = minx; cx <= maxx; cx++) {
      const Cell& c = M.c[cidx(cx, cy)];
      if (c.block == B_NONE || c.block == B_BOULDER) continue;  // boulders are crags in the heightfield
      float sx, sy; w2s((float)cx, (float)cy, cellBaseH(cx, cy), sx, sy);
      if (sx + 32 * z < 0 || sx - 32 * z > VW || sy - 140 * z > VIEW_H || sy + 32 * z < 0) continue;
      // after all the ground of its own cell (its front corner), before anything further forward
      items.push_back({depthOf(cx + 0.5f, cy + 0.5f) + reach + 0.01f, DI_BLOCK, cx, cy});
    }
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& u = U[i];
    if (!u.alive) continue;
    if (UT[u.type].building) {
      float w = (float)UT[u.type].bw;
      items.push_back({depthOf(u.bx + w * 0.5f, u.by + w * 0.5f) + reach * w + 0.02f, DI_FLAG, i, 0});
      continue;
    }
    float sx, sy; w2g(u.x, u.y, 0, sx, sy);
    if (sx < -40 || sx > VW + 40 || sy < -10 || sy > VIEW_H + 50) continue;
    // a man stands on the ground just round his feet: draw him after it (his shadow too), but before ground further forward
    float k = u.falling ? depthOf(u.x, u.y) + 0.5f : depthOf(u.x, u.y) + 0.45f;
    items.push_back({k, DI_UNIT, i, 0});
  }
  for (int i = 0; i < (int)g_corpses.size(); i++) {
    const Corpse& c = g_corpses[i];
    float sx, sy; w2g(c.x, c.y, 0, sx, sy);
    if (sx < -60 || sx > VW + 60 || sy < -20 || sy > VIEW_H + 60) continue;
    items.push_back({depthOf(c.x, c.y) + 0.4f, DI_CORPSE, i, 0});
  }
  for (int i = 0; i < (int)g_decals.size(); i++) {
    auto& d = g_decals[i];
    float sx, sy; w2g(d.x, d.y, 0, sx, sy);
    if (sx < -40 || sx > VW + 40 || sy < -40 || sy > VIEW_H + 40) continue;
    items.push_back({depthOf(d.x, d.y) + 0.35f, DI_DECAL, i, 0});
  }
  std::sort(items.begin(), items.end(), [](const DrawItem& a, const DrawItem& b) { return a.key < b.key; });
  size_t qn = 0;
  for (size_t ii = 0; ii <= items.size(); ii++) {
    // all the ground behind this item first
    float lim = ii < items.size() ? items[ii].key : 1e30f;
    while (qn < order.size() && okey[qn] <= lim) drawQuad(order[qn++]);
    if (ii == items.size()) break;
    auto& it = items[ii];
    if (it.kind == DI_UNIT) {
      Unit& u = U[it.a];
      if (!u.falling) {
        float sx, sy; w2g(u.x, u.y, 0, sx, sy);
        float r = urad(u);
        spriteWH(g_disc, sx - 45 * r * z, sy - 22.6f * r * z, 90 * r * z, 45.2f * r * z, rgba(0, 0, 0, 90));
        if (isSelected(it.a)) isoRing(u.x, u.y, r + 0.08f, u.team == 0 ? rgba(90, 255, 110) : rgba(255, 80, 70));
      }
      drawUnitSprite(it.a);
    } else if (it.kind == DI_DECAL) {
      auto& d = g_decals[it.a];
      float sx, sy; w2g(d.x, d.y, 0, sx, sy);
      spriteWH(g_blood[d.v], sx - 13 * z, sy - 6 * z, 26 * z, 13 * z, rgba(255, 255, 255, (int)(fminf(1, d.life / 5) * 200)));
    } else if (it.kind == DI_CORPSE) drawCorpse(it.a);
    else if (it.kind == DI_FLAG) drawFlag(it.a);
    else {
      const Cell& c = M.c[cidx(it.a, it.b)];
      float x = (float)it.a, y = (float)it.b, h0 = cellBaseH(it.a, it.b);
      uint32_t hs = hash2(it.a, it.b, 77);
      if (c.block == B_BUILDING && c.building >= 0) {
        Unit& b = U[c.building];
        int L = buildingLayers(b, it.a, it.b);
        u32 col = b.hitT > 0 ? rgba(210, 120, 110) : b.team == 1 ? rgba(150, 104, 92) : rgba(108, 122, 150);
        drawBox(x, y, x + 1, y + 1, h0, h0 + L * 0.9f, col);
      } else if (c.block == B_WALL) {
        float f = c.wallHp / 300.0f;
        drawBox(x, y, x + 1, y + 1, h0, h0 + 0.5f + 0.4f * fmaxf(0.3f, f), rgba((int)(118 + 40 * f), (int)(120 + 40 * f), (int)(128 + 44 * f)));
      } else if (c.block == B_CRATE) {
        // half-size crates in the middle of the tile, with a darker lid band
        float s = 0.25f;
        drawBox(x + s, y + s, x + 1 - s, y + 1 - s, h0, h0 + 0.5f, rgba(150 + (hs & 15), 104, 58));
        drawBox(x + s + 0.04f, y + s + 0.04f, x + 1 - s - 0.04f, y + 1 - s - 0.04f, h0 + 0.5f, h0 + 0.53f, rgba(118, 80, 44), false);
      } else {
        // ruins: broken stone stumps of uneven height
        float top = 0.45f + (hs & 255) / 255.0f * 0.8f;
        drawBox(x + 0.04f, y + 0.04f, x + 0.96f, y + 0.96f, h0, h0 + top, rgba(160 + (hs >> 8 & 15), 148, 124));
      }
    }
  }
  // debug: blocked / costly / crowded cells
  if (g_debug) {
    for (int cy = miny; cy <= maxy; cy++)
      for (int cx = minx; cx <= maxx; cx++) {
        if (!passable(cx, cy)) groundDiamond((float)cx, (float)cy, 1, 1, rgba(220, 40, 40, 70));
        else if (steepCell(cx, cy)) groundDiamond((float)cx, (float)cy, 1, 1, rgba(255, 140, 30, 80));
        else if (cellCost(cx, cy) > 1.05f) groundDiamond((float)cx, (float)cy, 1, 1, rgba(240, 200, 40, (int)(25 * cellCost(cx, cy))));
        if (g_penalty[cidx(cx, cy)] > 0) groundDiamond(cx + 0.3f, cy + 0.3f, 0.4f, 0.4f, rgba(200, 80, 255, 120));
      }
  }
  for (int id : g_sel) {
    Unit& b = U[id];
    if (b.alive && UT[b.type].building) {
      float w = (float)UT[b.type].bw;
      diamondOutline(b.bx - 0.1f, b.by - 0.1f, w + 0.2f, w + 0.2f, b.team == 0 ? rgba(90, 255, 110) : rgba(255, 80, 70));
      if (b.team == 0 && b.hasRally) {
        float rx, ry, bx, by; w2g(b.rallyX, b.rallyY, 0, rx, ry); w2g(b.x, b.y, 0, bx, by);
        line(bx, by, rx, ry, 1, rgba(90, 255, 110, 120));
        line(rx, ry, rx, ry - 12 * z, 1, rgba(200, 200, 200));
        tri(rx, ry - 12 * z, rx + 7 * z, ry - 10 * z, rx, ry - 7 * z, rgba(90, 255, 110));
      }
    }
  }
  for (auto& m : g_markers) {
    float k = m.t / 0.6f;
    isoRing(m.x, m.y, 0.6f * (1 - k) + 0.1f, withAlpha(m.col, 1 - k));
  }
  // shots, sparks
  for (auto& p : g_proj) {
    float dx = p.tx - p.x, dy = p.ty - p.y, d = sqrtf(dx * dx + dy * dy) + 1e-4f;
    float ax, ay, bx, by;
    w2g(p.x, p.y, p.z, ax, ay); w2g(p.x - dx / d * 0.35f, p.y - dy / d * 0.35f, p.z, bx, by);
    line(ax, ay, bx, by, fmaxf(1, z), p.bolt ? rgba(200, 160, 110) : rgba(255, 240, 150));
  }
  // hitscan tracers: one thin line, muzzle to target, fading out over a few frames
  for (auto& t : g_tracers) {
    float ax, ay, bx, by;
    w2g(t.x0, t.y0, t.z0, ax, ay); w2g(t.x1, t.y1, t.z1, bx, by);
    float k = 1 - t.t / 0.09f;
    line(ax, ay, bx, by, 1, t.team == 0 ? rgba(255, 245, 170, (int)(255 * k)) : rgba(255, 190, 140, (int)(230 * k)));
  }
  for (auto& q : g_parts) {
    float sx, sy; w2g(q.x, q.y, q.z, sx, sy);
    float s = fmaxf(1, 2 * z);
    rect(sx - s / 2, sy - s / 2, s, s, withAlpha(q.col, fminf(1, q.life / q.max * 2)));
  }
  // grenades: a dark lump on a high arc, its shadow on the ground
  for (auto& g : g_gren) {
    float k = g.t / g.dur, x = g.x0 + (g.x1 - g.x0) * k, y = g.y0 + (g.y1 - g.y0) * k;
    float arc = 4 * k * (1 - k) * (0.8f + hypotf(g.x1 - g.x0, g.y1 - g.y0) * 0.12f);
    float sx, sy, hx, hy; w2g(x, y, 0, sx, sy); w2g(x, y, 0.4f + arc, hx, hy);
    rect(sx - 1.5f * z, sy - 0.75f * z, 3 * z, 1.5f * z, rgba(0, 0, 0, 90));
    float s = fmaxf(2, 3 * z);
    rect(hx - s / 2, hy - s / 2, s, s, rgba(40, 52, 34));
    rect(hx - s / 2, hy - s / 2, fmaxf(1, z), fmaxf(1, z), rgba(150, 170, 120));
  }
  // what your man is attacking
  if (G.hero >= 0 && U[G.hero].alive && U[G.hero].atkTarget >= 0) {
    Unit& t = U[U[G.hero].atkTarget];
    if (t.alive && !UT[t.type].building) {
      float a = G.time * 3;
      float r = urad(t) + 0.16f;
      for (int k = 0; k < 4; k++) {
        float a0 = a + k * 1.5708f, ax, ay, bx, by;
        w2g(t.x + cosf(a0) * r, t.y + sinf(a0) * r, 0, ax, ay); w2g(t.x + cosf(a0 + 0.7f) * r, t.y + sinf(a0 + 0.7f) * r, 0, bx, by);
        line(ax, ay, bx, by, 1, rgba(255, 80, 60));
      }
    }
  }
  // health bars
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& u = U[i];
    if (!u.alive || u.falling) continue;
    bool sel = isSelected(i);
    if (!sel && u.hp >= u.maxHp && G.time - u.lastHurt > 3) continue;
    float frac = u.hp / u.maxHp;
    if (UT[u.type].building) {
      float w = (float)UT[u.type].bw, sx, sy;
      w2s(u.bx + w * 0.5f, u.by + w * 0.5f, (u.type == UT_FORTRESS ? 4.4f : 2.4f) + cellBaseH(u.bx, u.by), sx, sy);
      drawHealthBar(sx, sy - 6, frac, u.team, 40);
    } else {
      float sx, sy; w2g(u.x, u.y, 0, sx, sy);
      drawHealthBar(sx, sy - (u.prone ? 9 : 19) * z * TYPE_SCALE[u.type] - 3, frac, u.team, z >= 2 ? 16 : z >= 1 ? 10 : 8);
    }
  }
  // pathing debug: routes, goals, search stats
  if (g_debug) {
    for (int i = 0; i < (int)U.size(); i++) {
      Unit& u = U[i];
      if (!u.alive || !isMobile(u) || !u.moving) continue;
      if (!g_sel.empty() && !isSelected(i)) continue;
      float px, py; w2g(u.x, u.y, 0, px, py);
      for (size_t k = u.pi; k < u.path.size(); k++) {
        float sx, sy; w2g(u.path[k].x, u.path[k].y, 0, sx, sy);
        line(px, py, sx, sy, 1, u.team == 0 ? rgba(80, 230, 255, 200) : rgba(255, 120, 90, 200));
        rect(sx - 1, sy - 1, 3, 3, rgba(255, 255, 255));
        px = sx; py = sy;
      }
      float gx, gy; w2g(u.gx, u.gy, 0, gx, gy);
      line(gx - 3, gy - 3, gx + 3, gy + 3, 1, rgba(255, 255, 80)); line(gx - 3, gy + 3, gx + 3, gy - 3, 1, rgba(255, 255, 80));
    }
  }
}
