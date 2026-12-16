// World drawing: ground tiles, decals, shadows and rings, then every standing thing (blocks, building cubes, units)
// sorted back to front by x+y, then shots, sparks, health bars and the pathing debug view.
#pragma once

static inline void w2s(float wx, float wy, float z, float& sx, float& sy) {
  sx = ((wx - wy) * 32 - g_camX) * g_zoom + VW * 0.5f;
  sy = ((wx + wy) * 16 - z * 32 - g_camY) * g_zoom + VIEW_H * 0.5f;
}
static inline void s2w(float sx, float sy, float& wx, float& wy) {
  float ix = (sx - VW * 0.5f) / g_zoom + g_camX, iy = (sy - VIEW_H * 0.5f) / g_zoom + g_camY;
  wx = (ix / 32 + iy / 16) * 0.5f; wy = (iy / 16 - ix / 32) * 0.5f;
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
  // keep the view centre on the map diamond, then snap to whole screen pixels
  float hx = 128 * 32.0f, cy = 128 * 16.0f;
  float nx = g_camX / hx, ny = (g_camY - cy) / cy;
  float s = fabsf(nx) + fabsf(ny);
  if (s > 1) { g_camX /= s; g_camY = cy + (g_camY - cy) / s; }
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
enum { DI_BLOCK, DI_UNIT, DI_FLAG, DI_CORPSE };

// a block stands on the lowest corner of its cell, so it never floats over a slope
static float cellBaseH(int cx, int cy) {
  return fminf(fminf(groundH((float)cx, (float)cy), groundH(cx + 1.0f, (float)cy)), fminf(groundH((float)cx, cy + 1.0f), groundH(cx + 1.0f, cy + 1.0f)));
}
static void drawBlockCube(int cx, int cy, int sheet, int tile, int layer, u32 tint) {
  float sx, sy; w2s((float)cx, (float)cy, cellBaseH(cx, cy), sx, sy);
  Spr s = g_sheet[sheet].tile(tile);
  spriteWH(s, sx - 32 * g_zoom, sy - 32 * g_zoom - layer * 32 * g_zoom, 64 * g_zoom, 64 * g_zoom, tint);
}
static int buildingLayers(const Unit& b, int cx, int cy) {
  if (b.type == UT_FORTRESS) return (cx == b.bx + 1 && cy == b.by + 1) ? 4 : 2;
  return 2;
}

static void drawUnitSprite(int id) {
  Unit& u = U[id];
  float sx, sy; w2g(u.x, u.y, 0, sx, sy);
  int dir = ((int)floorf(u.face / 0.785398f + 0.5f) % 8 + 8) % 8;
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
  const USpr& s = g_usp[c.team][c.type][c.boom ? ACT_EXPLODE : ACT_DIE][c.dir][fr];
  spriteWH(s.s, sx + s.ox * g_zoom, sy + s.oy * g_zoom, s.s.w * g_zoom, s.s.h * g_zoom, rgba(255, 255, 255, a));
}

static void drawFlag(int id) {
  Unit& b = U[id];
  int layers = b.type == UT_FORTRESS ? 4 : 2;
  float cx = b.type == UT_FORTRESS ? b.bx + 1.5f : b.bx + 1.0f, cy = b.type == UT_FORTRESS ? b.by + 1.5f : b.by + 1.0f;
  float sx, sy; w2s(cx, cy, layers * 1.0f + cellBaseH(b.bx, b.by), sx, sy);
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
  // hills lift ground that lies below the bottom of the screen into view: look further down
  int minx = (int)floorf(fminf(fminf(wx0, wx1), fminf(wx2, wx3))) - 3, maxx = (int)ceilf(fmaxf(fmaxf(wx0, wx1), fmaxf(wx2, wx3))) + 7;
  int miny = (int)floorf(fminf(fminf(wy0, wy1), fminf(wy2, wy3))) - 3, maxy = (int)ceilf(fmaxf(fmaxf(wy0, wy1), fmaxf(wy2, wy3))) + 7;
  if (minx < 0) minx = 0;
  if (miny < 0) miny = 0;
  if (maxx > MW - 1) maxx = MW - 1;
  if (maxy > MH - 1) maxy = MH - 1;
  float z = g_zoom;
  // ground: the smooth lit heightfield, a quad per quarter tile with a colour at every corner; open water shimmers
  {
    float u, v; whiteUV(u, v);
    int i0 = minx * TG, i1 = (maxx + 1) * TG, j0 = miny * TG, j1 = (maxy + 1) * TG;
    if (i1 > TVW - 1) i1 = TVW - 1;
    if (j1 > TVH - 1) j1 = TVH - 1;
    int cols = i1 - i0 + 1, rows = j1 - j0 + 1;
    static std::vector<float> PX, PY; static std::vector<u32> PC;
    PX.resize((size_t)cols * rows); PY.resize((size_t)cols * rows); PC.resize((size_t)cols * rows);
    auto vert = [&](int i, int j, int slot) {
      int k = j * TVW + i;
      float sx, sy; w2s(i / (float)TG, j / (float)TG, g_vh[k], sx, sy);
      u32 c = g_vc[k];
      if (g_vwet[k]) {
        float s = 1 + (g_vwet[k] / 255.0f) * 0.09f * sinf(G.time * 1.7f + (hash2(i, j, 5) & 1023) * 0.0061f + i * 0.31f + j * 0.17f);
        int r = (int)((c & 255) * s), g = (int)(((c >> 8) & 255) * s), b = (int)(((c >> 16) & 255) * s);
        c = rgba(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
      }
      PX[slot] = sx; PY[slot] = sy; PC[slot] = c;
    };
    for (int j = j0; j <= j1; j++)
      for (int i = i0; i <= i1; i++) vert(i, j, (j - j0) * cols + (i - i0));
    // back to front along the iso diagonals, so a hill in front covers what's behind it
    for (int s = 0; s <= (cols - 2) + (rows - 2); s++) {
      int qa = s - (rows - 2) > 0 ? s - (rows - 2) : 0, qb = s < cols - 2 ? s : cols - 2;
      for (int qi = qa; qi <= qb; qi++) {
        int qj = s - qi;
        int a = qj * cols + qi, b = a + 1, d = a + cols, c = d + 1;
        float mnx = fminf(fminf(PX[a], PX[b]), fminf(PX[c], PX[d])), mxx = fmaxf(fmaxf(PX[a], PX[b]), fmaxf(PX[c], PX[d]));
        float mny = fminf(fminf(PY[a], PY[b]), fminf(PY[c], PY[d])), mxy = fmaxf(fmaxf(PY[a], PY[b]), fmaxf(PY[c], PY[d]));
        if (mxx < 0 || mnx > VW || mxy < 0 || mny > VIEW_H) continue;
        pushV(PX[a], PY[a], u, v, PC[a], 1); pushV(PX[b], PY[b], u, v, PC[b], 1); pushV(PX[c], PY[c], u, v, PC[c], 1);
        pushV(PX[a], PY[a], u, v, PC[a], 1); pushV(PX[c], PY[c], u, v, PC[c], 1); pushV(PX[d], PY[d], u, v, PC[d], 1);
      }
    }
  }
  // debug: blocked / costly / crowded cells
  if (g_debug) {
    for (int cy = miny; cy <= maxy; cy++)
      for (int cx = minx; cx <= maxx; cx++) {
        if (!passable(cx, cy)) groundDiamond((float)cx, (float)cy, 1, 1, rgba(220, 40, 40, 70));
        else if (cellCost(cx, cy) > 1.05f) groundDiamond((float)cx, (float)cy, 1, 1, rgba(240, 200, 40, (int)(25 * cellCost(cx, cy))));
        if (g_penalty[cidx(cx, cy)] > 0) groundDiamond(cx + 0.3f, cy + 0.3f, 0.4f, 0.4f, rgba(200, 80, 255, 120));
      }
  }
  // decals
  for (auto& d : g_decals) {
    float sx, sy; w2g(d.x, d.y, 0, sx, sy);
    if (sx < -40 || sx > VW + 40 || sy < -40 || sy > VIEW_H + 40) continue;
    spriteWH(g_blood[d.v], sx - 13 * z, sy - 6 * z, 26 * z, 13 * z, rgba(255, 255, 255, (int)(fminf(1, d.life / 5) * 200)));
  }
  // shadows, selection rings
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& u = U[i];
    if (!u.alive || !isMobile(u)) continue;
    float sx, sy; w2g(u.x, u.y, 0, sx, sy);
    if (sx < -40 || sx > VW + 40 || sy < -60 || sy > VIEW_H + 40) continue;
    float r = urad(u);
    spriteWH(g_disc, sx - 45 * r * z, sy - 22.6f * r * z, 90 * r * z, 45.2f * r * z, rgba(0, 0, 0, 90));
    if (isSelected(i)) isoRing(u.x, u.y, r + 0.08f, u.team == 0 ? rgba(90, 255, 110) : rgba(255, 80, 70));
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
  // standing things, painter-sorted
  static std::vector<DrawItem> items;
  items.clear();
  for (int cy = miny; cy <= maxy; cy++)
    for (int cx = minx; cx <= maxx; cx++) {
      const Cell& c = M.c[cidx(cx, cy)];
      if (c.block == B_NONE || c.block == B_BOULDER) continue;  // boulders are crags in the heightfield
      float sx, sy; w2s((float)cx, (float)cy, cellBaseH(cx, cy), sx, sy);
      if (sx + 32 * z < 0 || sx - 32 * z > VW || sy - 140 * z > VIEW_H || sy + 32 * z < 0) continue;
      items.push_back({cx + cy + 1.0f, DI_BLOCK, cx, cy});
    }
  for (int i = 0; i < (int)U.size(); i++) {
    Unit& u = U[i];
    if (!u.alive) continue;
    if (UT[u.type].building) {
      float w = (float)UT[u.type].bw;
      items.push_back({u.bx + u.by + 2 * w + 0.02f, DI_FLAG, i, 0});
      continue;
    }
    float sx, sy; w2g(u.x, u.y, 0, sx, sy);
    if (sx < -40 || sx > VW + 40 || sy < -10 || sy > VIEW_H + 50) continue;
    items.push_back({u.x + u.y, DI_UNIT, i, 0});
  }
  for (int i = 0; i < (int)g_corpses.size(); i++) {
    const Corpse& c = g_corpses[i];
    float sx, sy; w2g(c.x, c.y, 0, sx, sy);
    if (sx < -60 || sx > VW + 60 || sy < -20 || sy > VIEW_H + 60) continue;
    items.push_back({c.x + c.y - 0.05f, DI_CORPSE, i, 0});
  }
  std::sort(items.begin(), items.end(), [](const DrawItem& a, const DrawItem& b) { return a.key < b.key; });
  for (auto& it : items) {
    if (it.kind == DI_UNIT) drawUnitSprite(it.a);
    else if (it.kind == DI_CORPSE) drawCorpse(it.a);
    else if (it.kind == DI_FLAG) drawFlag(it.a);
    else {
      const Cell& c = M.c[cidx(it.a, it.b)];
      if (c.block == B_BUILDING && c.building >= 0) {
        Unit& b = U[c.building];
        int L = buildingLayers(b, it.a, it.b);
        u32 tint = b.hitT > 0 ? rgba(255, 190, 190) : b.team == 1 ? rgba(255, 225, 215) : rgba(225, 235, 255);
        for (int l = 0; l < L; l++) {
          int tile = c.btile;
          if (l == L - 1 && b.type == UT_BARRACKS) tile = 1 + ((it.a + it.b) & 1) * 2;  // slab on top
          drawBlockCube(it.a, it.b, c.bsheet, tile, l, tint);
        }
      } else {
        u32 tint = 0xffffffffu;
        if (c.block == B_WALL) {
          float f = c.wallHp / 300.0f;
          tint = rgba((int)(170 + 50 * f), (int)(190 + 40 * f), 255);
        }
        if (c.block == B_CRATE) {
          // crates are half size: a 32x32 cube standing in the middle of its tile
          float sx, sy; w2s(it.a + 0.25f, it.b + 0.25f, cellBaseH(it.a, it.b), sx, sy);
          spriteWH(g_sheet[c.bsheet].tile(c.btile), sx - 16 * z, sy - 16 * z, 32 * z, 32 * z, tint);
        } else drawBlockCube(it.a, it.b, c.bsheet, c.btile, 0, tint);
      }
    }
  }
  // shots, sparks
  for (auto& p : g_proj) {
    float dx = p.tx - p.x, dy = p.ty - p.y, d = sqrtf(dx * dx + dy * dy) + 1e-4f;
    float ax, ay, bx, by;
    w2g(p.x, p.y, p.z, ax, ay); w2g(p.x - dx / d * 0.35f, p.y - dy / d * 0.35f, p.z, bx, by);
    line(ax, ay, bx, by, fmaxf(1, z), p.bolt ? rgba(200, 160, 110) : rgba(255, 240, 150));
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
    if (!u.alive) continue;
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
