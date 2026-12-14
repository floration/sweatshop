// Drawing: tiles, decorations, characters, monsters, bullets, and all of the UI (side panel, tooltips, menus).
// The world is made only of pixel sprites (see sprites.h); the UI is immediate mode: the functions that draw a
// button or slot also report clicks on it.
#pragma once
#include "sprites.h"

static float TS = 60;           // tile size in px this frame
static V2 CAM = {0, 0};         // world point at the centre of the view
static float VIEWW = 1200;      // width of the world view (the side panel covers the rest)
static float CAMR = 0;          // view rotation: the world turns, sprites stay upright
static const Map* PMAP = nullptr;  // map whose heightmap the view stands on
static float CAMH = 0;             // ground height under the camera
// tilted 3D view: rotate around the camera, squash ground depth, lift by height (see VIEW_SQ / VIEW_UP)
static inline V2 proj(V2 p, float h) {
  V2 d = rot(p - CAM, -CAMR);
  return v2(VIEWW * 0.5f + d.x * TS, g_H * 0.5f + d.y * TS * VIEW_SQ - (h - CAMH) * TS * VIEW_UP);
}
static inline float gH(V2 p) { return PMAP ? groundH(*PMAP, p) : 0; }
static inline V2 w2sG(V2 p) { return proj(p, gH(p)); }               // on the ground
static inline V2 w2s(V2 p) { return proj(p, gH(p) + BODY_LIFT); }    // body height: characters, shots, effects
static inline float depthOf(V2 p) { return rot(p - CAM, -CAMR).y; }  // bigger = nearer the viewer
static inline V2 tileC(int x, int y) { return w2s(v2(x + 0.5f, y + 0.5f)); }
// tiles that can be on screen
static void viewTiles(float vw, int& x0, int& x1, int& y0, int& y1) {
  float hx = vw * 0.5f / TS, hy = g_H * 0.5f / (TS * VIEW_SQ) + 2.5f;
  if (CAMR != 0) hx = hy = sqrtf(hx * hx + hy * hy);
  x0 = (int)floorf(CAM.x - hx) - 1; x1 = (int)floorf(CAM.x + hx) + 1;
  y0 = (int)floorf(CAM.y - hy) - 1; y1 = (int)floorf(CAM.y + hy) + 2;
}
static inline float US() { return g_H / 900.0f; }

// gradient quad: per-corner colours (tl, tr, br, bl)
static void gradQ(float x, float y, float w, float h, Col tl, Col tr, Col br, Col bl) {
  pushV(x, y, 0, 0, tl, 0, 0, 0, 0); pushV(x + w, y, 0, 0, tr, 0, 0, 0, 0); pushV(x + w, y + h, 0, 0, br, 0, 0, 0, 0);
  pushV(x, y, 0, 0, tl, 0, 0, 0, 0); pushV(x + w, y + h, 0, 0, br, 0, 0, 0, 0); pushV(x, y + h, 0, 0, bl, 0, 0, 0, 0);
}
static void vignette(float x0, float w, float amt) {
  float e = g_H * 0.28f; Col k = rgba(0, 0, 0, amt), z = rgba(0, 0, 0, 0);
  gradQ(x0, 0, w, e, k, k, z, z); gradQ(x0, g_H - e, w, e, z, z, k, k);
  gradQ(x0, 0, e, g_H, k, z, z, k); gradQ(x0 + w - e, 0, e, g_H, z, k, k, z);
}
static inline Col legendGlow(float t) { return mixc(rgba(1, .55f, .1f), rgba(1, 1, .75f), 0.5f + 0.5f * sinf(t * 5)); }

// ---------------- tiles ----------------
static int decoSprite(const Map& m, int x, int y, int dc) {
  int b = m.biome(x, y);
  switch (dc) {
    case D_TREE: return S.tree[b == B_FOREST ? 1 : b == B_MARSH ? 2 : 0];
    case D_PINE: return S.pine;
    case D_PALM: return S.palm;
    case D_ROCK: return S.rock[b == B_BAD ? 1 : b == B_ASH ? 2 : 0];
    case D_CACTUS: return S.cactus;
    case D_DEAD: return S.dead;
    case D_ICE: return S.ice;
    case D_SPIRE: return S.spire[b == B_ASH ? 0 : 1];
    case D_PILLAR: return S.pillar;
    case D_FLOWER: return S.flower[hash3(x, y, 5) % 3];
    case D_REED: return S.reed;
    case D_BUSH: return S.bush[b == B_FOREST ? 1 : b == B_MARSH ? 2 : 0];
    case D_BONES: return S.bones;
    case D_PEBBLE: return S.pebble;
    case D_TUFT: return S.tuft;
  }
  return -1;
}
// small ground decorations: billboards standing on the ground point (gx, gy)
static void drawFlatDeco(const Map& m, int x, int y, int dc, float gx, float gy, float s) {
  uint32_t h = hash3(x, y, 77);
  float px = s / 8 * 0.75f, ox = ((h & 255) / 255.0f - 0.5f) * 0.3f * s;
  sprDraw(decoSprite(m, x, y, dc), gx + ox, gy - 3.5f * px, px, rgba(1, 1, 1), 0, (h >> 20) & 1);
}
// trees, rocks, pillars...: billboards standing on the ground point (cx, gy)
static void drawTallDeco(const Map& m, int x, int y, int dc, float cx, float gy, float s) {
  uint32_t h = hash3(x, y, 91);
  float px = s / 8 * (dc == D_PILLAR ? 1.0f : 1.18f + ((h >> 8) & 255) / 255.0f * 0.2f);
  cx += ((h & 255) / 255.0f - 0.5f) * 0.12f * s;
  Col tint = rgba(1, 1, 1);
  if (dc == D_PILLAR && m.kind == Z_DUNGEON) tint = mixc(rgba(1, 1, 1), mulc(tileColor(m, T_FLOOR, x, y), 1.8f), 0.6f);
  float bottom = gy + px * 0.5f;
  sprOut(decoSprite(m, x, y, dc), cx, bottom - 4 * px, px, tint, 0, dc != D_PILLAR && ((h >> 20) & 1), rgba(0, 0, 0, .9f));
}
static int tileSprite(const Map& m, int tt, int x, int y, float t) {
  int v = hash3(x, y, 99) & 3;
  if (m.kind != Z_REALM && tt > T_LAVA) {
    int th = themeTex(m);
    if (tt == T_WALL) return S.dwall[th][v & 1];
    return S.dfloor[th][v];
  }
  if (tt > T_LAVA) return S.dfloor[4][v];
  if (tt == T_WATER || tt == T_DEEP || tt == T_LAVA) v = (v + (int)(t * (tt == T_LAVA ? 1.2f : 1.6f) + hashf(x, y, 5) * 4)) & 3;
  return S.tile[tt][v];
}
// light comes from the north-west, high up; flat ground = 1
static float slopeShade(const float* h) {
  float dx = ((h[1] + h[2]) - (h[0] + h[3])) * 0.5f, dy = ((h[3] + h[2]) - (h[0] + h[1])) * 0.5f;
  float nl = (0.5f * dx + 0.6f * dy + 0.8f) / sqrtf(dx * dx + dy * dy + 1);
  return clampf(0.3f + 0.7f * nl / 0.8f, 0.5f, 1.25f);
}
// The ground is a heightmap: every tile is a quad whose four corners sit at their own heights, drawn back to
// front. Small decorations stand on it as billboards. Walls are separate 3D boxes (drawWall), sorted in with
// the characters.
static void drawGround(const Map& m, float vx0, float vw, bool title = false) {
  PMAP = &m;
  float s = TS, px = s / 8;
  int x0, x1, y0, y1;
  viewTiles(vw, x0, x1, y0, y1);
  float t = (float)g.time;
  struct GQ { float d; int x, y; };
  static std::vector<GQ> gq; gq.clear();
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      int tt = m.tile(x, y);
      if (tt == T_VOID || tt == T_WALL) continue;
      V2 c = proj(v2(x + 0.5f, y + 0.5f), CAMH);
      if (c.x < -2 * s || c.x > vw + 2 * s || c.y < -3 * s || c.y > g_H + 3 * s) continue;
      gq.push_back({depthOf(v2(x + 0.5f, y + 0.5f)), x, y});
    }
  std::sort(gq.begin(), gq.end(), [](const GQ& a, const GQ& b) { return a.d < b.d; });
  for (auto& q : gq) {
    int x = q.x, y = q.y, tt = m.tile(x, y);
    int cx[4] = {x, x + 1, x + 1, x}, cy[4] = {y, y, y + 1, y + 1};
    float xy[8], hc[4];
    for (int k = 0; k < 4; k++) {
      hc[k] = vertH(m, cx[k], cy[k]);
      V2 p = proj(v2((float)cx[k], (float)cy[k]), hc[k]); xy[k * 2] = p.x; xy[k * 2 + 1] = p.y;
    }
    float k = (0.95f + hashf(x, y, 4242) * 0.09f) * slopeShade(hc);
    sprQuad(tileSprite(m, tt, x, y, t), xy, rgba(k, k, k));
    if (tt == T_WATER || tt == T_DEEP) {
      // pixel foam along the shore
      static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      float fa = 0.45f + 0.2f * sinf(t * 2 + x * 0.7f + y);
      for (auto& d : D4) {
        int nt = m.tile(x + d[0], y + d[1]);
        if (nt == T_WATER || nt == T_DEEP || nt == T_VOID) continue;
        float ex = x + 0.5f + d[0] * (0.5f - 1 / 16.0f), ey = y + 0.5f + d[1] * (0.5f - 1 / 16.0f);
        V2 a = proj(v2(ex - d[1] * 0.5f, ey - d[0] * 0.5f), WATER_H), b = proj(v2(ex + d[1] * 0.5f, ey + d[0] * 0.5f), WATER_H);
        capS(a.x, a.y, b.x, b.y, px * 0.5f, rgba(.92f, .97f, 1, fa));
      }
    }
    V2 gp = w2sG(v2(x + 0.5f, y + 0.5f));
    if (tt == T_LAVA && ((x + y) & 1)) softS(gp.x, gp.y, s * 1.1f, rgba(1, .4f, .1f, 0.16f), true, VIEW_SQ);
    int dc = m.deco(x, y);
    if (dc && !decoBlocks(dc)) drawFlatDeco(m, x, y, dc, gp.x, gp.y, s);
  }
  (void)vx0; (void)title;
}
// a wall tile is a real box: brick sides on the faces you can see, the top a shade lighter
static void drawWall(const Map& m, int x, int y) {
  int th = themeTex(m), v = hash3(x, y, 3) & 1;
  int cx[4] = {x, x + 1, x + 1, x}, cy[4] = {y, y, y + 1, y + 1};
  V2 bot[4], top[4];
  for (int k = 0; k < 4; k++) {
    float h = vertH(m, cx[k], cy[k]);
    bot[k] = proj(v2((float)cx[k], (float)cy[k]), h); top[k] = proj(v2((float)cx[k], (float)cy[k]), h + WALL_H);
  }
  bool nearFloor = false;
  for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int nt = m.tile(x + dx, y + dy); if (nt != T_WALL && nt != T_VOID) nearFloor = true; }
  // edges in corner order: north, east, south, west
  static const int NX[4] = {0, 1, 0, -1}, NY[4] = {-1, 0, 1, 0};
  for (int e = 0; e < 4; e++) {
    if (m.tile(x + NX[e], y + NY[e]) == T_WALL) continue;
    V2 n = rot(v2((float)NX[e], (float)NY[e]), -CAMR);
    if (n.y <= 0.001f) continue;   // faces away from the camera
    int a = e, b = (e + 1) & 3;
    if (top[a].x > top[b].x) std::swap(a, b);   // a = screen left
    float xy[8] = {top[a].x, top[a].y, top[b].x, top[b].y, bot[b].x, bot[b].y, bot[a].x, bot[a].y};
    float lit = clampf(0.72f - 0.3f * (NX[e] * 0.6f + NY[e] * 0.8f), 0.45f, 1.0f) * (nearFloor ? 1 : 0.6f);
    sprQuad(S.dface[th][v], xy, rgba(lit, lit, lit));
  }
  float xy[8] = {top[0].x, top[0].y, top[1].x, top[1].y, top[2].x, top[2].y, top[3].x, top[3].y};
  float k = nearFloor ? 1.08f : 0.6f;
  sprQuad(S.dwall[th][v], xy, rgba(k, k, k));
}

// ---------------- characters ----------------
static void drawCharacter(V2 sp, int cls, float aim, float s, float al, int wrar, float walk, bool hurt) {
  float px = s / 8 * 0.95f;
  bool flip = cosf(aim) < 0;
  int frame = walk > 0 ? ((int)(walk * 7) & 1) : 0;
  float bob = frame ? -px * 0.6f : 0;
  softS(sp.x, sp.y + px * 3.6f, px * 3.4f, rgba(0, 0, 0, .35f * al), false, 0.4f);
  Col tint = withA(hurt ? rgba(1, .55f, .55f) : rgba(1, 1, 1), al);
  sprOut(S.cls[cls % NCLASS][clampi(wrar, 0, NRAR - 1)][frame], sp.x, sp.y - px * 0.5f + bob, px, tint, 0, flip, rgba(0, 0, 0, 1));
}
static void drawPet(V2 sp, int species, float s, float t) {
  float px = s / 8 * 0.62f;
  float bob = sinf(t * 5) * px * 0.6f;
  softS(sp.x, sp.y + px * 3, px * 2.6f, rgba(0, 0, 0, .3f), false, 0.4f);
  if (species == 1 || species == 3) softS(sp.x, sp.y - px + bob, px * 6, withA(PET_COL[species % NPET], 0.25f));
  sprOut(S.pet[species % NPET], sp.x, sp.y - px + bob, px, rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
}

static void drawEnemy(const Enemy& e, float s, float t) {
  const EnemyDef& d = ED[e.type];
  V2 sp = w2s(e.p);
  int id = S.enemy[e.type];
  float tiles = enemyDrawTiles(e.type), sz = tiles * s, px = sz / g_spr[id].w;
  if (sz > s) sp.y -= (sz - s) * 0.45f;   // big monsters stand on the ground too
  bool flip = cosf(e.face - CAMR) < 0;
  bool floaty = d.shape == SH_WISP || d.shape == SH_BIRD || d.shape == SH_EYE;
  float bob = sinf(t * (floaty ? 4.0f : 7.0f) + e.id) * px * (floaty ? 1.0f : 0.4f);
  softS(sp.x, sp.y + sz * 0.42f, sz * 0.42f, rgba(0, 0, 0, .35f), false, 0.4f);
  if (d.boss) softS(sp.x, sp.y, sz * 1.3f, withA(d.col, 0.16f + 0.06f * sinf(t * 3)));
  bool elite = isElite(e.id, e.type);
  if (elite) {
    softS(sp.x, sp.y, sz * 1.5f, rgba(1, .75f, .2f, 0.22f + 0.08f * sinf(t * 4 + e.id)));
    for (int k = 0; k < 3; k++) { float a = t * 2.5f + k * 2.09f + e.id; sqS(sp.x + cosf(a) * sz * 0.6f, sp.y + sinf(a) * sz * 0.25f, s * 0.035f, rgba(1, .85f, .3f), true); }
    textS(sp.x, sp.y - sz * 0.5f - s * 0.42f, "ELITE", s * 0.2f, rgba(1, .82f, .3f), 1);
  }
  if (d.shape == SH_WISP) softS(sp.x, sp.y + bob, sz * 1.2f, withA(d.col, 0.3f));
  Col tint = rgba(1, 1, 1);
  if (e.stun > 0) tint = rgba(.6f, .7f, 1);
  sprOut(id, sp.x, sp.y + bob, px, tint, 0, flip, elite ? rgba(1, .75f, .15f, 1) : rgba(0, 0, 0, 1));
  if (e.flash > 0) sprDraw(id, sp.x, sp.y + bob, px, rgba(1, 1, 1, .85f), 0, flip, M_SIL);
  if (d.boss) {
    float cpx = s / 8 * 0.55f;
    sprOut(S.crown, sp.x, sp.y + bob - sz * 0.5f - cpx * 2, cpx, rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
  }
  if (e.stun > 0) for (int k = 0; k < 3; k++) { float a = t * 4 + k * 2.1f; sqS(sp.x + cosf(a) * sz * 0.35f, sp.y - sz * 0.55f + sinf(a) * sz * 0.1f, s * 0.03f, rgba(.7f, .8f, 1)); }
  // every monster always shows its health bar (like players do); bosses get a thicker one with phase marks
  {
    float w = d.boss ? std::max(sz * 0.8f, s * 1.2f) : std::max(sz, s * 0.6f), bh = s * (d.boss ? 0.1f : 0.07f);
    float hy = sp.y + sz * 0.5f + s * 0.08f, f = clampf(e.hp / std::max(1.0f, e.maxhp), 0, 1);
    if (elite || d.boss) rectF(sp.x - w * 0.5f - s * 0.015f, hy - s * 0.015f, w + s * 0.03f, bh + s * 0.03f, d.boss ? rgba(.5f, .3f, .15f, .9f) : rgba(1, .75f, .2f, .9f));
    rectF(sp.x - w * 0.5f, hy, w, bh, rgba(0, 0, 0, .65f));
    Col hc = f > 0.5f ? rgba(.9f, .25f, .25f) : f > 0.25f ? rgba(.95f, .45f, .15f) : rgba(1, .15f, .1f);
    rectF(sp.x - w * 0.5f, hy, w * f, bh, hc);
    if (d.boss) for (int k = 0; k < 2; k++) rectF(sp.x - w * 0.5f + w * BOSS_PHASE_AT[k] - s * 0.01f, hy, s * 0.02f, bh, rgba(1, 1, 1, .8f));
  }
  // boss phase change: shielded and roaring for a moment
  if (e.roarT > 0) {
    float k = e.roarT / BOSS_ROAR_T;
    ringS(sp.x, sp.y, sz * (0.75f + 0.25f * (1 - k)), s * 0.05f, rgba(1, .85f, .4f, 0.4f + 0.5f * k), 0.3f, true);
    softS(sp.x, sp.y, sz * 1.1f, rgba(1, .6f, .2f, 0.25f * k));
  }
}

static int bagBest(const Bag& b) {
  int best = 0;
  for (int k = 0; k < 8; k++) if (b.it[k].kind) best = std::max(best, (int)b.it[k].rar);
  return best;
}
static Col bagCol(const Bag& b) {
  static const Col BC[NRAR] = {rgba(.55f, .4f, .25f), rgba(.3f, .7f, .35f), rgba(.3f, .5f, .95f), rgba(.65f, .35f, .9f), rgba(1, .6f, .15f)};
  return BC[bagBest(b)];
}
static void drawBag(const Bag& b, float s, float t) {
  V2 sp = w2s(b.p);
  float px = s / 8 * 0.8f;
  if (b.grave) {
    softS(sp.x, sp.y + s * 0.3f, s * 0.35f, rgba(0, 0, 0, .35f), false, 0.45f);
    sprOut(S.grave, sp.x, sp.y - px, px * 1.1f, rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
    textS(sp.x, sp.y - s * 0.95f, "Your grave", s * 0.22f, rgba(.8f, .8f, .9f), 1);
    return;
  }
  int best = bagBest(b);
  float bob = sinf(t * 3 + b.p.x) * px * 0.5f;
  if (best >= R_LEGEND) {
    // a pillar of light you can see from across the screen
    Col gc = legendGlow(t);
    float bw = s * (0.45f + 0.08f * sinf(t * 4)), top = sp.y - s * 7;
    gradQ(sp.x - bw * 0.5f, top, bw, sp.y - top, withA(gc, 0), withA(gc, 0), withA(gc, .45f), withA(gc, .45f));
    gradQ(sp.x - bw * 0.15f, top, bw * 0.3f, sp.y - top, rgba(1, 1, .9f, 0), rgba(1, 1, .9f, 0), rgba(1, 1, .9f, .6f), rgba(1, 1, .9f, .6f));
    softS(sp.x, sp.y, s * 1.6f, withA(gc, 0.45f));
    for (int k = 0; k < 5; k++) {
      float a = t * 1.8f + k * 2 * PI / 5, r = s * 0.65f;
      sprDraw(S.spark, sp.x + cosf(a) * r, sp.y + sinf(a) * r * 0.5f - s * 0.2f, px * 0.7f, withA(gc, 0.6f + 0.4f * sinf(t * 7 + k)), 0, false, M_SPR, true);
    }
    softS(sp.x, sp.y + s * 0.3f, s * 0.35f, rgba(0, 0, 0, .35f), false, 0.45f);
    sprOut(S.chest, sp.x, sp.y + bob, px * 1.1f, rgba(1, 1, 1), 0, false, gc, std::max(1.5f, px * 0.3f));
    return;
  }
  if (best >= R_RARE) softS(sp.x, sp.y, s * (0.6f + best * 0.15f), withA(RCOL[best], 0.35f + 0.1f * sinf(t * 4)));
  softS(sp.x, sp.y + s * 0.3f, s * 0.3f, rgba(0, 0, 0, .35f), false, 0.45f);
  sprOut(S.bag[best], sp.x, sp.y + bob, px, rgba(1, 1, 1), 0, false, best >= R_EPIC ? RCOL[best] : rgba(0, 0, 0, 1));
}
static Col portalCol(const Portal& p) {
  static const Col PC[NDUNGEON] = {rgba(.3f, .8f, .9f), rgba(.7f, .6f, .4f), rgba(.6f, .85f, 1), rgba(1, .45f, .15f), rgba(.75f, .35f, 1)};
  return p.kind == 1 ? rgba(.6f, .5f, 1) : PC[p.dtype % NDUNGEON];
}
static void drawPortal(const Portal& p, float s, float t) {
  V2 sp = w2s(p.p);
  Col c = portalCol(p);
  softS(sp.x, sp.y, s * 1.4f, withA(c, 0.35f));
  sprOut(S.portal, sp.x, sp.y, s / 8 * 1.1f, c, 0, ((int)(t * 5)) & 1, rgba(0, 0, 0, 1));
  for (int k = 0; k < 6; k++) {
    float a = t * 2.5f + k * PI / 3, r = s * (0.15f + 0.35f * fmodf(t * 0.7f + k * 0.17f, 1.0f));
    sqS(sp.x + cosf(a) * r, sp.y + sinf(a) * r, s * 0.03f, withA(c, 0.9f), true);
  }
  char b[64];
  if (p.kind == 1) snprintf(b, sizeof b, "Exit to the Realm");
  else snprintf(b, sizeof b, "%s  %ds", DUNGEON_NAME[p.dtype % NDUNGEON], (int)p.life);
  textS(sp.x, sp.y - s * 1.0f, b, s * 0.24f, rgba(1, 1, 1, .9f), 1);
}
static void drawProp(const Map& m, const Prop& pr, float s, float t) {
  V2 sp = w2s(pr.p);
  switch (pr.kind) {
    case PR_FOUNTAIN:
      softS(sp.x, sp.y, s * 2.2f, rgba(.3f, .6f, 1, .2f));
      sprOut(S.fountain, sp.x, sp.y - s * 0.3f, s * 2.8f / 16, rgba(1, 1, 1), 0, ((int)(t * 2)) & 1, rgba(0, 0, 0, 1));
      for (int k = 0; k < 4; k++) { float a = t * 3 + k * 1.6f; sqS(sp.x + cosf(a) * s * 0.2f, sp.y - s * 1.1f + fmodf(t + k * 0.25f, 1.0f) * s * 0.6f, s * 0.04f, rgba(.8f, .95f, 1, .8f), true); }
      textS(sp.x, sp.y - s * 2.0f, "Fountain - restores you", s * 0.24f, rgba(.8f, .9f, 1, .8f), 1);
      break;
    case PR_VAULT:
      softS(sp.x, sp.y + s * 0.4f, s * 0.7f, rgba(0, 0, 0, .4f), false, 0.45f);
      sprOut(S.vault, sp.x, sp.y, s * 1.4f / 8, rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
      textS(sp.x, sp.y - s * 1.0f, "Vault  [G]", s * 0.26f, rgba(1, .9f, .6f), 1);
      break;
    case PR_GATE: {
      Col c = rgba(.55f, .4f, 1);
      softS(sp.x, sp.y - s * 0.4f, s * 2.6f, withA(c, 0.3f + 0.1f * sinf(t * 2)));
      sprOut(S.gate, sp.x, sp.y - s * 0.6f, s * 3.0f / 16, rgba(1, 1, 1), 0, ((int)(t * 3)) & 1, rgba(0, 0, 0, 1));
      for (int k = 0; k < 8; k++) { float a = t * 1.5f + k * 0.8f, r = s * 0.9f * fmodf(t * 0.5f + k * 0.13f, 1.0f); sqS(sp.x + cosf(a) * r, sp.y - s * 0.6f + sinf(a) * r, s * 0.035f, rgba(.9f, .85f, 1), true); }
      textS(sp.x, sp.y - s * 2.6f, "THE REALM  [G]", s * 0.32f, rgba(.9f, .85f, 1), 1);
      break;
    }
    case PR_STATUE: {
      softS(sp.x, sp.y + s * 0.35f, s * 0.7f, rgba(0, 0, 0, .4f), false, 0.45f);
      rectF(sp.x - s * 0.5f, sp.y - s * 0.05f, s * 1.0f, s * 0.4f, rgba(.6f, .58f, .55f));
      rectF(sp.x - s * 0.5f, sp.y - s * 0.05f, s * 1.0f, s * 0.08f, rgba(.75f, .73f, .7f));
      drawCharacter(v2(sp.x, sp.y - s * 0.6f), (int)(t * 0.2f) % NCLASS, -PI / 2 + 0.6f, s * 1.4f, 1, R_LEGEND, 0, false);
      char b[64]; snprintf(b, sizeof b, "Hall of Fame  [G]  %d fame to spend", (int)g.sv.fameBank);
      textS(sp.x, sp.y - s * 1.9f, b, s * 0.24f, rgba(1, .85f, .4f), 1);
      softS(sp.x, sp.y - s * 0.6f, s * 1.6f, rgba(1, .75f, .3f, .12f + .05f * sinf(t * 3)));
      break;
    }
    case PR_BOOK: {
      // a lectern with an open book, pages glowing faintly
      softS(sp.x, sp.y + s * 0.4f, s * 0.6f, rgba(0, 0, 0, .4f), false, 0.45f);
      softS(sp.x, sp.y - s * 0.55f, s * 1.1f, rgba(.6f, .8f, 1, .14f + .05f * sinf(t * 2)));
      rectF(sp.x - s * 0.08f, sp.y - s * 0.35f, s * 0.16f, s * 0.7f, rgba(.38f, .24f, .14f));
      rectF(sp.x - s * 0.3f, sp.y + s * 0.28f, s * 0.6f, s * 0.12f, rgba(.3f, .19f, .11f));
      rectF(sp.x - s * 0.48f, sp.y - s * 0.62f, s * 0.96f, s * 0.3f, rgba(.45f, .28f, .16f));
      rectF(sp.x - s * 0.44f, sp.y - s * 0.72f, s * 0.42f, s * 0.3f, rgba(.95f, .92f, .82f));
      rectF(sp.x + s * 0.02f, sp.y - s * 0.72f, s * 0.42f, s * 0.3f, rgba(.9f, .87f, .76f));
      for (int k = 0; k < 3; k++) {
        rectF(sp.x - s * 0.38f, sp.y - s * (0.66f - k * 0.07f), s * 0.3f, s * 0.025f, rgba(.4f, .35f, .3f, .7f));
        rectF(sp.x + s * 0.08f, sp.y - s * (0.66f - k * 0.07f), s * 0.3f, s * 0.025f, rgba(.4f, .35f, .3f, .7f));
      }
      for (int k = 0; k < 3; k++) { float a = t * 1.3f + k * 2.1f; sqS(sp.x + cosf(a) * s * 0.5f, sp.y - s * 0.9f + sinf(a * 1.3f) * s * 0.15f, s * 0.03f, rgba(.7f, .85f, 1, .8f), true); }
      textS(sp.x, sp.y - s * 1.3f, "Compendium  [G]", s * 0.24f, rgba(.75f, .88f, 1), 1);
      break;
    }
    case PR_BOARD: {
      // a notice board on two posts with pinned papers; glows when a bounty is ready to claim
      bool ready = false; for (int k = 0; k < 3; k++) if (g.sv.bounty[k].done) ready = true;
      softS(sp.x, sp.y + s * 0.4f, s * 0.9f, rgba(0, 0, 0, .4f), false, 0.45f);
      if (ready) softS(sp.x, sp.y - s * 0.5f, s * 1.4f, rgba(1, .8f, .3f, .25f + .1f * sinf(t * 4)));
      rectF(sp.x - s * 0.62f, sp.y - s * 0.4f, s * 0.1f, s * 0.8f, rgba(.35f, .22f, .12f));
      rectF(sp.x + s * 0.52f, sp.y - s * 0.4f, s * 0.1f, s * 0.8f, rgba(.35f, .22f, .12f));
      rectF(sp.x - s * 0.72f, sp.y - s * 1.05f, s * 1.44f, s * 0.75f, rgba(.5f, .33f, .18f));
      rectF(sp.x - s * 0.66f, sp.y - s * 0.99f, s * 1.32f, s * 0.63f, rgba(.42f, .27f, .14f));
      for (int k = 0; k < 3; k++) {
        float px = sp.x - s * 0.46f + k * s * 0.46f, py = sp.y - s * 0.68f + (k == 1 ? -s * 0.05f : 0);
        bool dn = g.sv.bounty[k].done;
        rectF(px - s * 0.17f, py - s * 0.22f, s * 0.34f, s * 0.42f, dn ? rgba(1, .9f, .6f) : rgba(.92f, .88f, .76f));
        for (int l = 0; l < 3; l++) rectF(px - s * 0.12f, py - s * (0.12f - l * 0.1f), s * 0.24f, s * 0.025f, rgba(.4f, .35f, .3f, .7f));
        sqS(px, py - s * 0.2f, s * 0.035f, rgba(.8f, .2f, .2f));
      }
      textS(sp.x, sp.y - s * 1.4f, ready ? "Bounties  [G]  - reward ready!" : "Bounties  [G]", s * 0.24f, ready ? rgba(1, .85f, .4f) : rgba(.95f, .85f, .7f), 1);
      break;
    }
    case PR_POTVAULT: {
      // a wooden shelf lined with stat potions (one per stat you have stored)
      softS(sp.x, sp.y + s * 0.4f, s * 0.8f, rgba(0, 0, 0, .4f), false, 0.45f);
      rectF(sp.x - s * 0.62f, sp.y - s * 0.9f, s * 1.24f, s * 1.3f, rgba(.36f, .23f, .13f));
      rectF(sp.x - s * 0.55f, sp.y - s * 0.83f, s * 1.1f, s * 1.16f, rgba(.2f, .13f, .08f));
      for (int r = 0; r < 2; r++) rectF(sp.x - s * 0.58f, sp.y - s * (0.28f - r * 0.6f), s * 1.16f, s * 0.07f, rgba(.45f, .3f, .17f));
      for (int k = 0; k < NSTAT; k++) {
        float px = sp.x - s * 0.42f + (k % 4) * s * 0.28f, py = sp.y - s * (0.48f - (k / 4) * 0.6f);
        Item it = makeStatPot(k);
        float a = g.sv.potVault[k] ? 1.0f : 0.25f;
        if (g.sv.potVault[k]) softS(px, py, s * 0.18f, withA(STATCOL[k], 0.35f + 0.1f * sinf(t * 3 + k)));
        int id = itemSprite(it); sprDraw(id, px, py, s * 0.26f / 8, rgba(a, a, a, 1));
      }
      int tot = 0; for (int k = 0; k < NSTAT; k++) tot += g.sv.potVault[k];
      char b[64]; snprintf(b, sizeof b, "Potion Vault  [G]  %d stored", tot);
      textS(sp.x, sp.y - s * 1.3f, b, s * 0.24f, rgba(.85f, .75f, 1), 1);
      break;
    }
  }
  (void)m;
}

// ---------------- hazards, shots, effects ----------------
static void drawHazardsGround(float s, float t) {
  for (auto& h : g.hz) {
    if (h.zone != g.zone) continue;
    V2 sp = w2sG(h.p);   // area markers lie on the ground, squashed like it
    const float Q = VIEW_SQ;
    switch (h.type) {
      case HZ_LOB: case HZ_BLAST: {
        float k = clampf(h.t / std::max(0.01f, h.delay), 0, 1), R = h.r * s;
        Col warn = mixc(rgba(1, .25f, .15f), rgba(1, .9f, .3f), 0.5f + 0.5f * sinf(t * 18));
        if (h.pool) warn = mixc(h.col, rgba(1, 1, 1), 0.2f);
        discE(sp.x, sp.y, R * k, Q, withA(warn, 0.22f));
        ringS(sp.x, sp.y, R, std::max(2.0f, s * 0.04f), withA(warn, 0.75f), 0, false, Q);
        if (h.type == HZ_BLAST && k > 0.45f) {
          // whatever is coming drops out of the sky
          float f = (k - 0.45f) / 0.55f;
          sprOut(S.proj[h.proj % NPJ], sp.x, sp.y - (1 - f) * s * 4, s / 8 * 0.75f, h.col, pjAims(h.proj) ? PI / 2 : t * 10, false, rgba(0, 0, 0, .8f));
        }
        break;
      }
      case HZ_POOL: {
        float fade = clampf(h.life, 0, 1), R = h.r * s;
        discE(sp.x, sp.y, R, Q, withA(h.col, 0.32f * fade));
        discE(sp.x, sp.y, R * 0.7f, Q, withA(mulc(h.col, 0.7f), 0.3f * fade));
        ringS(sp.x, sp.y, R, std::max(2.0f, s * 0.035f), withA(mixc(h.col, rgba(1, 1, 1), 0.3f), 0.6f * fade), 0, false, Q);
        break;
      }
      case HZ_NOVA: {
        float rad = h.t * h.spd * s, th = h.r * s * 2;
        Col c = withA(h.col, 0.85f * (1 - 0.5f * (h.t * h.spd / h.len)));
        V2 bp = w2s(h.p);   // the wave travels at body height, where it hits you
        if (!h.n) { ringS(bp.x, bp.y, rad, th, c, s * 0.15f, false, Q); break; }
        float half = 0.85f / std::max(h.t * h.spd, 1.0f);
        for (int k = 0; k < h.n; k++) {
          float a0 = h.ang - CAMR + k * 2 * PI / h.n + half, a1 = h.ang - CAMR + (k + 1) * 2 * PI / h.n - half;
          if (a1 > a0) arcS(bp.x, bp.y, rad, a0, a1, th, c, s * 0.12f, Q);
        }
        break;
      }
      case HZ_BEAM: {
        V2 a = w2s(h.from), b = w2s(h.from + angv(h.ang) * h.len);
        if (h.t < h.delay) {
          float k = h.t / h.delay;
          Col c = mixc(rgba(1, .2f, .2f), rgba(1, 1, 1), ((int)(t * 14)) & 1 ? 0.5f : 0.0f);
          capS(a.x, a.y, b.x, b.y, std::max(1.0f, h.r * s * k), withA(c, 0.2f + 0.3f * k));
          capS(a.x, a.y, b.x, b.y, 1.0f, withA(c, 0.8f));
        } else {
          float k = 1 - (h.t - h.delay) / 0.35f;
          capS(a.x, a.y, b.x, b.y, h.r * s * 1.6f, withA(h.col, 0.35f * k), s * 0.3f, true);
          capS(a.x, a.y, b.x, b.y, h.r * s, withA(h.col, 0.95f * k), s * 0.15f);
          capS(a.x, a.y, b.x, b.y, h.r * s * 0.45f, rgba(1, 1, 1, k));
        }
        break;
      }
    }
  }
  for (auto& b : g.pbl) {
    V2 sp = w2sG(b.p);
    float k = clampf(b.t / std::max(0.01f, b.delay), 0, 1);
    ringS(sp.x, sp.y, b.r * s, std::max(1.5f, s * 0.03f), withA(b.col, 0.55f), 0, false, VIEW_SQ);
    discE(sp.x, sp.y, b.r * s * k, VIEW_SQ, withA(b.col, 0.15f));
  }
}
static void drawHazardsAir(float s, float t) {
  for (auto& h : g.hz) {
    if (h.zone != g.zone || h.type != HZ_LOB) continue;
    float k = clampf(h.t / std::max(0.01f, h.delay), 0, 1);
    V2 gp = lerpv(h.from, h.p, k), sp = w2s(gp);
    float lift = sinf(k * PI) * s * 2.2f;
    softS(sp.x, sp.y + s * 0.1f, s * 0.25f, rgba(0, 0, 0, .35f), false, 0.5f);
    sprOut(S.proj[h.proj % NPJ], sp.x, sp.y - lift, s / 8 * 0.85f, h.col, t * 8, false, rgba(0, 0, 0, .9f));
  }
  for (auto& b : g.pbl) {
    if (!b.fall) continue;
    float k = clampf(b.t / std::max(0.01f, b.delay), 0, 1);
    V2 sp = w2s(b.p);
    float drop = (1 - k) * s * 5;
    sprDraw(S.proj[b.proj % NPJ], sp.x + drop * 0.35f, sp.y - drop, s / 8 * 0.8f, withA(b.col, 0.5f), PI * 0.65f, false, M_SPR, true);
    sprDraw(S.proj[b.proj % NPJ], sp.x + drop * 0.3f, sp.y - drop, s / 8 * 0.7f, b.col, PI * 0.65f);
  }
  for (auto& z : g.zaps) {
    V2 a = w2s(z.a), b = w2s(z.b), prev = a;
    float k = z.life / 0.25f;
    for (int i = 1; i <= 5; i++) {
      V2 q = lerpv(a, b, i / 5.0f);
      if (i < 5) { V2 n = norm(v2(-(b.y - a.y), b.x - a.x)); q = q + n * ((hashf(i, (int)(t * 30), 7) - 0.5f) * s * 0.5f); }
      capS(prev.x, prev.y, q.x, q.y, s * 0.04f, withA(z.col, k), s * 0.1f, true);
      capS(prev.x, prev.y, q.x, q.y, s * 0.015f, rgba(1, 1, 1, k));
      prev = q;
    }
  }
}
static void drawShot(const Bullet& b, float s, bool enemy) {
  V2 sp = w2s(b.p);
  int id = S.proj[b.proj % NPJ];
  float px = s * (enemy ? 0.34f + b.r * 1.7f : 0.28f + b.r * 1.6f) / 8;
  float ang = pjAims(b.proj) ? angOf(b.v) - CAMR : pjSpins(b.proj) ? b.t * 12 : 0;
  float al = b.kind == 2 ? 0.45f : 1;
  if (!enemy && b.kind == 1) {
    int trail = (b.fx & (FX_EXPLODE | FX_HOMING | FX_CRIT | FX_BIG | FX_BOOMER)) ? 3 : 1;
    for (int k = 1; k <= trail; k++) {
      V2 q = w2s(b.p - b.v * (0.022f * k));
      sprDraw(id, q.x, q.y, px, withA(b.col, 0.4f / k), ang, false, M_SPR, true);
    }
    if (b.fx & (FX_EXPLODE | FX_HOMING | FX_BIG)) softS(sp.x, sp.y, px * 7, withA(b.col, 0.35f));
  }
  if (enemy) softS(sp.x, sp.y, px * 6, withA(b.col, 0.22f));
  sprOut(id, sp.x, sp.y, px, withA(b.col, al), ang, false, rgba(0, 0, 0, enemy ? .85f : .6f), std::max(1.0f, px * 0.18f));
  if (b.slow) ringS(sp.x, sp.y, px * 4.5f, std::max(1.0f, px * 0.3f), rgba(.4f, .6f, 1, .8f));
}

// ---------------- world ----------------
struct DrawItem { float y; int kind, a, b; };
static void drawWorld() {
  Map* m = mapOf(g.zone);
  if (!m) { PMAP = nullptr; return; }
  VL = &VW;
  TS = tileSize(); CAM = g.cam; VIEWW = viewW(); CAMR = g.camRot;
  PMAP = m; CAMH = groundH(*m, g.cam);
  if (g.shakeT > 0 && !g.sv.optShake) CAM = CAM + v2(frange(-1, 1), frange(-1, 1)) * (g.shakeT * 0.25f);
  float s = TS, t = (float)g.time;
  drawGround(*m, 0, VIEWW);
  drawHazardsGround(s, t);
  std::vector<DrawItem> di;
  int x0, x1, y0, y1;
  viewTiles(VIEWW, x0, x1, y0, y1);
  // painter's order by depth into the view (back to front), so walls, trees and characters overlap properly
  // however the camera is turned
  auto SY = [&](V2 p) { return depthOf(p); };
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    int tt = m->tile(x, y);
    V2 c = v2(x + 0.5f, y + 0.5f);
    if (tt == T_WALL) {
      V2 sp = proj(c, CAMH);
      if (sp.x > -2 * s && sp.x < VIEWW + 2 * s && sp.y > -3 * s && sp.y < g_H + 3 * s) di.push_back({SY(c), 9, x, y});
      continue;
    }
    int dc = m->deco(x, y);
    if (dc && decoBlocks(dc)) di.push_back({SY(c), 0, x, y});
  }
  for (int i = 0; i < (int)g.en.size(); i++) if (g.en[i].zone == g.zone && !g.en[i].dead) di.push_back({SY(g.en[i].p), 1, i, 0});
  if (g.me.alive && g.deadT <= 0) di.push_back({SY(g.pos), 2, 0, 0});
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone && !(g.rp[i].flags & 4)) di.push_back({SY(g.rp[i].p), 3, i, 0});
  for (int i = 0; i < (int)g.bags.size(); i++) if (g.bags[i].zone == g.zone) di.push_back({SY(g.bags[i].p) - 0.2f, 4, i, 0});
  for (int i = 0; i < (int)g.portals.size(); i++) if (g.portals[i].zone == g.zone) di.push_back({SY(g.portals[i].p) - 0.3f, 5, i, 0});
  for (int i = 0; i < (int)m->props.size(); i++) di.push_back({SY(m->props[i].p), 6, i, 0});
  if (g.me.pet.has && g.me.alive && g.deadT <= 0) di.push_back({SY(g.petP), 7, 0, 0});
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone && g.rp[i].pet < NPET) di.push_back({SY(g.rp[i].petP), 8, i, 0});
  std::sort(di.begin(), di.end(), [](const DrawItem& a, const DrawItem& b) { return a.y < b.y; });
  for (auto& d : di) {
    switch (d.kind) {
      case 0: { V2 c = w2sG(v2(d.a + 0.5f, d.b + 0.5f)); drawTallDeco(*m, d.a, d.b, m->deco(d.a, d.b), c.x, c.y, s); break; }
      case 9: drawWall(*m, d.a, d.b); break;
      case 1: drawEnemy(g.en[d.a], s, t); break;
      case 2: {
        V2 sp = w2s(g.pos);
        float al = g.cloakT > 0 ? 0.35f : 1;
        if (g.berserkT > 0) softS(sp.x, sp.y, s * 0.9f, rgba(1, .3f, .2f, .35f));
        if (hasUniq("Phoenix Mantle")) { softS(sp.x, sp.y, s * 2.0f, rgba(1, .45f, .1f, .16f + .05f * sinf(t * 5))); ringS(sp.x, sp.y, s * 1.9f, s * 0.03f, rgba(1, .5f, .15f, .25f)); }
        if (hasUniq("Shadowweave")) {
          // afterimages trail behind you
          for (int k = 1; k <= 2; k++) {
            V2 q = w2s(g.pos - v2(cosf(g.aim), sinf(g.aim)) * (0.12f * k));
            sprDraw(S.cls[g.me.cls][g.me.eq[0].kind ? g.me.eq[0].rar : 0][0], q.x, q.y - s / 8 * 0.5f, s / 8 * 0.95f, rgba(.5f, .3f, .9f, .25f / k), 0, cosf(g.aim - CAMR) < 0, M_SIL);
          }
        }
        if (g.invulnT > 0) ringS(sp.x, sp.y, s * 0.6f, s * 0.05f, legendGlow(t), s * 0.1f);
        Item w = g.me.eq[0];
        drawCharacter(sp, g.me.cls, g.aim - CAMR, s, al, w.kind ? w.rar : 0, g.walkT, g.hurtT > 0);
        if (hasUniq("Starwoven Robe")) for (int k = 0; k < 3; k++) {
          V2 q = w2s(g.pos + angv(t * 2.6f + k * 2 * PI / 3) * 1.35f);
          softS(q.x, q.y, s * 0.45f, rgba(1, .85f, .4f, .35f));
          sprOut(S.proj[PJ_STAR], q.x, q.y, s / 8 * 0.6f, rgba(1, .9f, .5f), t * 6, false, rgba(0, 0, 0, .7f));
        }
        break;
      }
      case 3: {
        RPlayer& p = g.rp[d.a];
        V2 sp = w2s(p.p);
        drawCharacter(sp, p.cls, p.aim - CAMR, s, (p.flags & 2) ? 0.35f : 1, p.wrar, (float)g.time * (len2(p.b - p.a) > 1e-5f ? 1 : 0), false);
        char b[40]; snprintf(b, sizeof b, "%s  Lv%d", p.name, p.level);
        textS(sp.x, sp.y - s * 0.95f, b, s * 0.22f, rgba(1, .95f, .6f), 1);
        rectF(sp.x - s * 0.3f, sp.y + s * 0.45f, s * 0.6f, s * 0.06f, rgba(0, 0, 0, .6f));
        rectF(sp.x - s * 0.3f, sp.y + s * 0.45f, s * 0.6f * p.hpf, s * 0.06f, rgba(.3f, .9f, .4f));
        break;
      }
      case 4: drawBag(g.bags[d.a], s, t); break;
      case 5: drawPortal(g.portals[d.a], s, t); break;
      case 6: drawProp(*m, m->props[d.a], s, t); break;
      case 7: drawPet(w2s(g.petP), g.me.pet.species, s, t); break;
      case 8: drawPet(w2s(g.rp[d.a].petP), g.rp[d.a].pet, s, t + d.a); break;
    }
  }
  // a wall between you and the camera: show your silhouette through it
  if (g.me.alive && g.deadT <= 0) {
    bool hidden = false;
    float pd = depthOf(g.pos);
    int gx = (int)floorf(g.pos.x), gy = (int)floorf(g.pos.y);
    for (int y = gy - 2; y <= gy + 2 && !hidden; y++) for (int x = gx - 2; x <= gx + 2; x++) {
      if (m->tile(x, y) != T_WALL) continue;
      V2 c = v2(x + 0.5f, y + 0.5f);
      if (depthOf(c) > pd + 0.3f && fabsf(proj(c, 0).x - proj(g.pos, 0).x) < s * 0.9f) { hidden = true; break; }
    }
    if (hidden) {
      V2 sp = w2s(g.pos);
      Item w = g.me.eq[0];
      sprDraw(S.cls[g.me.cls][w.kind ? w.rar : 0][0], sp.x, sp.y - s / 8 * 0.95f * 0.5f, s / 8 * 0.95f, rgba(.75f, .7f, 1, .45f), 0, cosf(g.aim - CAMR) < 0, M_SIL);
    }
  }
  for (auto& b : g.pb) drawShot(b, s, false);
  for (auto& b : g.eb) drawShot(b, s, true);
  drawHazardsAir(s, t);
  for (auto& p : g.parts) {
    if (p.zone != g.zone) continue;
    V2 sp = w2s(p.p);
    float k = p.life / p.max;
    sqS(sp.x, sp.y, std::max(1.0f, p.r * s * (0.4f + 0.6f * k)), withA(p.c, k), p.add);
  }
  for (auto& p : g.pops) {
    if (p.zone != g.zone) continue;
    V2 sp = w2s(p.p);
    float k = p.t < 0.1f ? p.t / 0.1f : 1, a = p.t > 0.7f ? 1 - (p.t - 0.7f) / 0.4f : 1;
    textS(sp.x, sp.y, p.s, p.size * s * (0.8f + 0.2f * k), withA(p.c, a), 1);
  }
  vignette(0, VIEWW, m->kind == Z_DUNGEON ? 0.75f : 0.35f);
  if (g.hurtT > 0) {
    float e = g_H * 0.25f; Col r = rgba(.7f, 0, 0, g.hurtT * 1.6f), z = rgba(.7f, 0, 0, 0);
    gradQ(0, 0, e, g_H, r, z, z, r); gradQ(VIEWW - e, 0, e, g_H, z, r, r, z);
  }
  if (g.me.alive && g.me.hp < maxHp() * 0.3f) {
    float k = 0.25f + 0.15f * sinf(t * 6);
    Col r = rgba(.6f, 0, 0, k), z = rgba(.6f, 0, 0, 0);
    float e = g_H * 0.2f;
    gradQ(0, 0, VIEWW, e, r, r, z, z); gradQ(0, g_H - e, VIEWW, e, z, z, r, r);
  }
}

// ---------------- item icons + tooltips ----------------
static void drawItemIcon(const Item& it, float cx, float cy, float s) {
  if (!it.kind) return;
  int id = itemSprite(it);
  if (id < 0) return;
  float t = (float)g.time, px = s / 8 * 0.95f;
  Col rc = RCOL[it.rar % NRAR];
  if (it.uniq) {
    Col gc = legendGlow(t);
    softS(cx, cy, s * 0.95f, withA(gc, 0.3f + 0.12f * sinf(t * 4)));
    sprOut(id, cx, cy, px, rgba(1, 1, 1), 0, false, gc, std::max(1.5f, px * 0.3f));
    for (int k = 0; k < 2; k++) {
      float a = t * 2.2f + k * PI, r = s * 0.48f;
      sprDraw(S.spark, cx + cosf(a) * r, cy + sinf(a) * r, px * 0.6f, withA(rgba(1, .95f, .7f), 0.5f + 0.5f * sinf(t * 6 + k * 2)), 0, false, M_SPR, true);
    }
  } else {
    if (it.rar >= R_RARE && it.kind <= K_RING) softS(cx, cy, s * 0.75f, withA(rc, 0.18f + 0.07f * it.rar));
    sprOut(id, cx, cy, px, rgba(1, 1, 1), 0, false, it.rar == R_EPIC && it.kind <= K_RING ? mulc(rc, 0.8f) : rgba(0, 0, 0, .9f));
  }
  float r = s * 0.5f;
  if (it.kind <= K_RING && !it.uniq) {
    char b[8]; snprintf(b, sizeof b, "T%d", it.tier);
    text(cx + r * 0.95f, cy + r * 0.45f, b, r * 0.42f, rgba(1, 1, 1, .85f), 2);
  } else if (it.uniq) text(cx + r * 0.95f, cy + r * 0.45f, "UT", r * 0.42f, legendGlow(t), 2);
}

static void itemLines(const Item& it, std::vector<std::pair<std::string, Col>>& L) {
  char b[128]; Col gr = rgba(.8f, .8f, .82f), gn = rgba(.5f, 1, .55f), rd = rgba(1, .45f, .4f), gold = rgba(1, .75f, .3f);
  itemName(it, b, sizeof b); L.push_back({b, it.uniq ? legendGlow((float)g.time) : RCOL[it.rar % NRAR]});
  if (it.kind <= K_RING) {
    const char* kn = it.kind == K_WEAPON ? WEAPON_N[it.sub] : it.kind == K_ABILITY ? ABIL_N[it.sub] : it.kind == K_ARMOR ? ARMOR_N[it.sub] : "Ring";
    if (it.uniq) snprintf(b, sizeof b, "Legendary %s  -  one of a kind", kn);
    else snprintf(b, sizeof b, "%s %s  -  Tier %d", RAR_N[it.rar], kn, it.tier);
    L.push_back({b, gr});
  }
  switch (it.kind) {
    case K_WEAPON: {
      WeaponStats w = weaponStats(it);
      snprintf(b, sizeof b, "Damage: %d - %d", (int)w.dmin, (int)w.dmax); L.push_back({b, rgba(1, 1, 1)});
      if (w.shots > 1) { snprintf(b, sizeof b, "Shots: %d", w.shots); L.push_back({b, gr}); }
      snprintf(b, sizeof b, "Range: %.1f   Rate: %d%%", w.range, (int)(w.rate * 100)); L.push_back({b, gr});
      std::string fx;
      if (w.fx & FX_PIERCE) fx += "Piercing  ";
      if (w.fx & FX_WAVE) fx += "Waving  ";
      if (w.fx & FX_HOMING) fx += "Homing  ";
      if (w.fx & FX_BOOMER) fx += "Returns  ";
      if (w.fx & FX_LIFESTEAL) fx += "Lifesteal  ";
      if (w.fx & FX_EXPLODE) fx += "Explodes  ";
      if (w.fx & FX_CRIT) fx += "Crits  ";
      if (!fx.empty()) L.push_back({fx, rgba(.6f, .85f, 1)});
      if (g.me.eq[0].kind && it.sub == g.me.cls && &it != &g.me.eq[0]) {
        WeaponStats e = weaponStats(g.me.eq[0]);
        float a = (w.dmin + w.dmax) * 0.5f * w.shots * w.rate, bq = (e.dmin + e.dmax) * 0.5f * e.shots * e.rate;
        int dlt = (int)(a - bq);
        snprintf(b, sizeof b, "vs equipped: %+d damage per volley", dlt); L.push_back({b, dlt >= 0 ? gn : rd});
      }
      break;
    }
    case K_ABILITY: {
      float t = it.tier; bool u = it.uniq != 0;
      snprintf(b, sizeof b, "MP cost: %d", (int)abilityCost(it)); L.push_back({b, rgba(.5f, .7f, 1)});
      switch (it.sub) {
        case 0: snprintf(b, sizeof b, "Bash: %d bolts of %d, stun %.1fs", u ? 12 : 8, (int)(40 + 20 * t), 1.5f + 0.25f * t); break;
        case 1: snprintf(b, sizeof b, "Fires %d piercing bolt%s of %d", u ? 3 : 1, u ? "s" : "", (int)(90 + 45 * t)); break;
        case 2: snprintf(b, sizeof b, "Burst of %d bolts of %d at the cursor", u ? 32 : 20, (int)(35 + 16 * t)); break;
        case 3: snprintf(b, sizeof b, "Invisible for %.1fs", 3 + 0.5f * t + (u ? 2 : 0)); break;
        case 4: snprintf(b, sizeof b, "Heals %d to you and allies nearby", (int)((70 + 35 * t) * (u ? 1.5f : 1))); break;
        default: snprintf(b, sizeof b, "Frenzy %.1fs: +35%% rate, +25%% speed", 4 + 0.5f * t); break;
      }
      L.push_back({b, rgba(1, 1, 1)});
      break;
    }
    default: break;
  }
  if (it.kind == K_ARMOR || it.kind == K_RING || it.kind == K_WEAPON || it.kind == K_ABILITY) {
    int bo[NSTAT] = {0}; itemBonus(it, bo);
    std::string s;
    for (int k = 0; k < NSTAT; k++) if (bo[k]) { snprintf(b, sizeof b, "%+d %s  ", bo[k], STATN[k]); s += b; }
    if (!s.empty()) L.push_back({s, gn});
    // stat change if you swapped this in for what you're wearing
    int sl = itemSlotFor(it);
    if (g.state == ST_PLAY && sl >= 0 && &it != &g.me.eq[sl] && canEquip(g.me.cls, it)) {
      if (!g.me.eq[sl].kind) L.push_back({"vs equipped: slot is empty", gn});
      else {
        int eb[NSTAT] = {0}; itemBonus(g.me.eq[sl], eb);
        std::string up, dn;
        for (int k = 0; k < NSTAT; k++) {
          int d = bo[k] - eb[k]; if (!d) continue;
          snprintf(b, sizeof b, "%+d %s  ", d, STATN[k]); (d > 0 ? up : dn) += b;
        }
        if (up.empty() && dn.empty()) L.push_back({"vs equipped: same stats", gr});
        else {
          if (!up.empty()) L.push_back({"vs equipped: " + up, gn});
          if (!dn.empty()) L.push_back({(up.empty() ? "vs equipped: " : "             ") + dn, rd});
        }
        if (it.kind == K_ABILITY && it.tier != g.me.eq[sl].tier) {
          snprintf(b, sizeof b, "vs equipped: tier %+d", (int)it.tier - (int)g.me.eq[sl].tier); L.push_back({b, it.tier > g.me.eq[sl].tier ? gn : rd});
        }
      }
    }
  }
  if (it.uniq) {
    L.push_back({std::string("* ") + UNIQ[it.uniq - 1].desc, gold});
    L.push_back({std::string("\"") + UNIQ[it.uniq - 1].lore + "\"", rgba(.75f, .65f, .5f)});
  }
  if (it.kind == K_STATPOT) {
    snprintf(b, sizeof b, "Drink: permanently +%d %s", it.sub <= S_MP ? 5 : 1, STATLONG[it.sub]); L.push_back({b, rgba(1, 1, 1)});
    snprintf(b, sizeof b, "Your %s: %d / %d", STATN[it.sub], g.me.base[it.sub], CLASSES[g.me.cls].cap[it.sub]); L.push_back({b, gr});
  }
  if (it.kind == K_EGG) {
    snprintf(b, sizeof b, "%s: %s", PET_N[it.sub], PET_D[it.sub]); L.push_back({b, rgba(1, 1, 1)});
    snprintf(b, sizeof b, "Starts at Lv %d, max Lv %d. Click to hatch.", 1 + it.rar * 5, PET_MAXLV[it.rar]); L.push_back({b, gr});
  }
  if (it.kind == K_HPPOT) L.push_back({"Heals 100 HP. Click to put it in your belt.", gr});
  if (it.kind == K_MPPOT) L.push_back({"Restores 100 MP. Click to put it in your belt.", gr});
  if (it.kind <= K_RING && !canEquip(g.me.cls, it)) { snprintf(b, sizeof b, "Not usable by a %s", CLASSES[g.me.cls].name); L.push_back({b, rd}); }
}
static void drawTooltip(const Item& it, float mx, float my, const char* hint) {
  std::vector<std::pair<std::string, Col>> L;
  itemLines(it, L);
  if (hint && hint[0]) L.push_back({hint, rgba(.6f, .6f, .65f)});
  float u = US(), fs = 15 * u, lh = 20 * u, w = 0;
  float icon = it.uniq ? 56 * u : 0;
  for (size_t i = 0; i < L.size(); i++) w = std::max(w, textW(L[i].first.c_str(), i == 0 ? fs * 1.25f : fs));
  w = std::max(w + 24 * u, icon + 30 * u);
  float h = L.size() * lh + 18 * u + 6 * u + icon;
  float x = mx - w - 16 * u, y = my + 10 * u;
  if (x < 4) x = mx + 20 * u;
  if (y + h > g_H - 4) y = g_H - 4 - h;
  Col edge = it.uniq ? legendGlow((float)g.time) : RCOL[it.rar % NRAR];
  if (it.uniq) softS(x + w * 0.5f, y + h * 0.5f, std::max(w, h) * 0.8f, withA(edge, 0.18f));
  panel(x, y, w, h, rgba(.07f, .07f, .1f, .96f), edge, 6 * u);
  float ty = y + 10 * u;
  if (it.uniq) { drawItemIcon(it, x + w * 0.5f, ty + icon * 0.45f, icon * 0.8f); ty += icon; }
  for (size_t i = 0; i < L.size(); i++) {
    text(x + 12 * u, ty, L[i].first.c_str(), i == 0 ? fs * 1.25f : fs, L[i].second, 0, (i == 0 && it.uniq) ? 0.35f : 0);
    ty += i == 0 ? lh * 1.25f : lh;
  }
}

// ---------------- UI widgets ----------------
static bool inRect(V2 m, float x, float y, float w, float h) { return m.x >= x && m.y >= y && m.x < x + w && m.y < y + h; }
static bool button(const Input& in, float x, float y, float w, float h, const char* label, bool enabled = true, Col accent = rgba(.55f, .45f, 1)) {
  bool hot = enabled && inRect(in.mouse, x, y, w, h);
  float u = US();
  panel(x, y, w, h, hot ? mixc(rgba(.14f, .13f, .2f), accent, 0.35f) : rgba(.12f, .12f, .17f, .95f), enabled ? withA(accent, hot ? 1 : 0.6f) : rgba(.3f, .3f, .35f), 8 * u);
  text(x + w * 0.5f, y + h * 0.5f - 11 * u, label, 20 * u, enabled ? rgba(1, 1, 1) : rgba(.5f, .5f, .55f), 1);
  if (hot && in.lClick) { sfx(600, 700, 0.05f, 0.1f, W_SINE); return true; }
  return false;
}
struct SlotHit { bool hover, click, rclick; };
static const Item* g_tipItem = nullptr; static float g_tipX, g_tipY; static const char* g_tipHint = "";
static SlotHit slot(const Input& in, float x, float y, float sz, const Item& it, const char* hint, Col edge = rgba(.3f, .3f, .38f)) {
  float u = US();
  bool hov = inRect(in.mouse, x, y, sz, sz);
  Col bg = hov ? rgba(.2f, .2f, .27f) : rgba(.13f, .13f, .18f);
  Col ec = it.kind ? mixc(edge, RCOL[it.rar % NRAR], it.rar >= R_UNCOMMON ? 0.8f : 0.2f) : edge;
  if (it.uniq) { ec = legendGlow((float)g.time); bg = mixc(bg, rgba(.3f, .2f, .05f), 0.5f); }
  panel(x, y, sz, sz, bg, ec, 6 * u);
  drawItemIcon(it, x + sz * 0.5f, y + sz * 0.5f, sz * 0.72f);
  // green arrow = better than what you're wearing; red corner = your class can't use it
  if (g.state == ST_PLAY && it.kind && it.kind <= K_RING) {
    if (!canEquip(g.me.cls, it)) tri(x + sz - 2 * u, y + 2 * u, x + sz - 2 * u, y + sz * 0.3f, x + sz * 0.7f, y + 2 * u, rgba(.85f, .25f, .2f, .85f));
    else if (isUpgrade(it)) {
      float ax = x + sz - 9 * u, ay = y + 6 * u + sinf((float)g.time * 5) * 1.5f * u, a = 6 * u;
      tri(ax, ay, ax + a, ay + a, ax - a, ay + a, rgba(.35f, 1, .45f));
      rectF(ax - a * 0.4f, ay + a, a * 0.8f, a * 0.8f, rgba(.35f, 1, .45f));
    }
  }
  if (hov && it.kind) { g_tipItem = &it; g_tipX = in.mouse.x; g_tipY = in.mouse.y; g_tipHint = hint; }
  return {hov, hov && in.lClick, hov && in.rClick};
}
static void bar(float x, float y, float w, float h, float f, Col c, const char* label) {
  float u = US();
  panel(x, y, w, h, rgba(.05f, .05f, .07f), rgba(0, 0, 0, 0), h * 0.3f);
  if (f > 0.001f) panel(x, y, std::max(h * 0.6f, w * clampf(f, 0, 1)), h, c, rgba(0, 0, 0, 0), h * 0.3f);
  text(x + w * 0.5f, y + h * 0.5f - 8 * u, label, 15 * u, rgba(1, 1, 1), 1);
}

// ---------------- minimap / map ----------------
static Col miniCol(const Map& m, int x, int y) {
  int tt = m.tile(x, y);
  Col c = tileColor(m, tt, x, y);
  if (decoBlocks(m.deco(x, y)) && tt != T_WALL) c = mulc(c, 0.7f);
  if (tt == T_WALL) c = mixc(c, rgba(1, 1, 1), 0.15f);
  return c;
}
static void drawMinimap(float x, float y, float w, float h) {
  Map* m = mapOf(g.zone);
  panel(x, y, w, h, rgba(.04f, .04f, .06f), rgba(.3f, .3f, .38f), 6);
  if (!m) return;
  // the minimap turns with the view, centred on you
  int span = m->kind == Z_HAVEN ? 40 : 64;
  float px = w / span;
  V2 mc = v2(x + w * 0.5f, y + h * 0.5f);
  auto mp = [&](V2 p) { V2 d = rot(p - g.pos, -CAMR); return mc + d * px; };
  auto inside = [&](V2 s) { return s.x > x && s.y > y && s.x < x + w && s.y < y + h; };
  int R = (int)(sqrtf(w * w + h * h) * 0.5f / px) + 1, gx = (int)floorf(g.pos.x), gy = (int)floorf(g.pos.y);
  float cell = CAMR != 0 ? px * 1.42f : px + 0.5f;
  for (int ty = gy - R; ty <= gy + R; ty++)
    for (int tx = gx - R; tx <= gx + R; tx++) {
      if (!m->in(tx, ty) || m->tile(tx, ty) == T_VOID) continue;
      if (m->kind != Z_HAVEN && !m->seen[ty * m->w + tx]) continue;
      V2 s = mp(v2(tx + 0.5f, ty + 0.5f));
      if (s.x - cell * 0.5f < x || s.y - cell * 0.5f < y || s.x + cell * 0.5f > x + w || s.y + cell * 0.5f > y + h) continue;
      rectF(s.x - cell * 0.5f, s.y - cell * 0.5f, cell, cell, miniCol(*m, tx, ty));
    }
  {
    // compass: N always points to the map's north
    V2 n = mc + rot(v2(0, -1), -CAMR) * (std::min(w, h) * 0.5f - 9);
    discS(n.x, n.y, 8, rgba(0, 0, 0, .6f));
    text(n.x, n.y - 7, "N", 13, rgba(1, .85f, .5f), 1);
  }
  for (auto& e : g.en) if (e.zone == g.zone) {
    V2 s = mp(e.p); if (!inside(s)) continue;
    bool el = isElite(e.id, e.type);
    if (el) ringS(s.x, s.y, 3.5f, 1.2f, rgba(1, .85f, .3f));
    rectF(s.x - 1.5f, s.y - 1.5f, ED[e.type].boss ? 5 : 3, ED[e.type].boss ? 5 : 3, ED[e.type].boss ? rgba(1, .6f, .1f) : el ? rgba(1, .8f, .25f) : rgba(1, .25f, .2f));
  }
  for (auto& b : g.bags) if (b.zone == g.zone) { V2 s = mp(b.p); if (inside(s)) { Col c = bagBest(b) >= R_LEGEND ? legendGlow((float)g.time) : bagCol(b); rectF(s.x - 2, s.y - 2, 4, 4, c); } }
  for (auto& p : g.portals) if (p.zone == g.zone) { V2 s = mp(p.p); if (inside(s)) ringS(s.x, s.y, 3, 1.5f, portalCol(p)); }
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone) { V2 s = mp(g.rp[i].p); if (inside(s)) rectF(s.x - 2, s.y - 2, 4, 4, rgba(1, .9f, .3f)); }
  V2 me = mp(g.pos);
  rectF(me.x - 2.5f, me.y - 2.5f, 5, 5, rgba(1, 1, 1));
  if (g.questOn) {
    V2 q = mp(g.questP);
    if (inside(q)) ringS(q.x, q.y, 5, 1.5f, rgba(1, .7f, .2f));
  }
  if (g.revType >= 0 && g.zone == 1) {
    V2 q = mp(g.revP);
    if (inside(q)) ringS(q.x, q.y, 6 + sinf((float)g.time * 5) * 1.5f, 1.8f, rgba(.8f, .45f, 1));
  }
}
static void drawFullMap() {
  Map* m = mapOf(g.zone);
  if (!m) return;
  float u = US();
  float sz = std::min(VIEWW, g_H) * 0.86f, x = (VIEWW - sz) * 0.5f, y = (g_H - sz) * 0.5f;
  panel(x - 8 * u, y - 8 * u, sz + 16 * u, sz + 16 * u, rgba(.03f, .03f, .05f, .95f), rgba(.4f, .35f, .6f), 10 * u);
  int N = std::max(m->w, m->h), cell = std::max(1, N / 110);
  float px = sz / N;
  for (int j = 0; j < m->h; j += cell)
    for (int i = 0; i < m->w; i += cell) {
      bool seen = m->kind == Z_HAVEN;
      for (int b = 0; b < cell && !seen; b++) for (int a = 0; a < cell && !seen; a++) if (m->in(i + a, j + b) && m->seen[(j + b) * m->w + i + a]) seen = true;
      if (!seen || m->tile(i, j) == T_VOID) continue;
      rectF(x + i * px, y + j * px, px * cell + 0.5f, px * cell + 0.5f, miniCol(*m, i, j));
    }
  auto mp = [&](V2 p) { return v2(x + p.x * px, y + p.y * px); };
  for (auto& b : g.bags) if (b.zone == g.zone && b.grave) { V2 s = mp(b.p); text(s.x, s.y - 10 * u, "grave", 13 * u, rgba(.85f, .85f, .95f), 1); discS(s.x, s.y, 3 * u, rgba(.85f, .85f, .95f)); }
  for (auto& b : g.bags) if (b.zone == g.zone && !b.grave && bagBest(b) >= R_LEGEND) { V2 s = mp(b.p); ringS(s.x, s.y, 6 * u, 2 * u, legendGlow((float)g.time)); }
  for (auto& p : g.portals) if (p.zone == g.zone) { V2 s = mp(p.p); ringS(s.x, s.y, 5 * u, 2 * u, portalCol(p)); }
  if (g.questOn) { V2 q = mp(g.questP); ringS(q.x, q.y, 7 * u, 2 * u, rgba(1, .7f, .2f)); text(q.x, q.y - 22 * u, ED[g.questType % NED].name, 14 * u, rgba(1, .75f, .3f), 1); }
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone) { V2 s = mp(g.rp[i].p); discS(s.x, s.y, 4 * u, rgba(1, .9f, .3f)); }
  V2 me = mp(g.pos);
  discS(me.x, me.y, 5 * u, rgba(1, 1, 1), 4 * u);
  if (m->kind == Z_REALM) {
    V2 c = mp(m->center);
    ringS(c.x, c.y, 6 * u, 1.5f * u, rgba(1, .4f, .2f, .6f));
  }
  if (m->kind == Z_REALM && g.revType >= 0) {
    V2 q = mp(g.revP);
    ringS(q.x, q.y, 9 * u, 2.5f * u, rgba(.8f, .45f, 1));
    text(q.x, q.y + 12 * u, REV_NAME[g.revType % NREV], 14 * u, rgba(.85f, .6f, 1), 1);
  }
  text(x + sz * 0.5f, y + sz + 14 * u, "M to close", 16 * u, rgba(.7f, .7f, .75f), 1);
}

// ---------------- compendium (the book in the Haven) ----------------
static void bookRect(float& x, float& y, float& w, float& h) {
  float u = US();
  w = std::min(VIEWW - 20 * u, 1060 * u); h = std::min(g_H - 30 * u, 650 * u);
  x = (VIEWW - w) * 0.5f; y = (g_H - h) * 0.5f;
}
static const char* regionName(int t) {
  const EnemyDef& d = ED[t];
  if (d.boss == 3) return "The Ashlands summit (world event)";
  if (d.boss == 4) return "The Realm (realm event)";
  if (d.group >= 10) return DUNGEON_NAME[(d.group - 10) % NDUNGEON];
  return BIOME_NAME[clampi(d.group, 0, NBIOME - 1)];
}
static int popc(uint32_t v) { int n = 0; while (v) { v &= v - 1; n++; } return n; }
static void drawBook(const Input& in) {
  float u = US(), t = (float)g.time, x, y, w, h;
  bookRect(x, y, w, h);
  const SaveData& sv = g.sv;
  panel(x, y, w, h, rgba(.09f, .07f, .06f, .97f), rgba(.75f, .6f, .4f), 12 * u);
  rectF(x + w * 0.5f - 1 * u, y + 12 * u, 2 * u, 40 * u, rgba(.5f, .4f, .3f, .5f));
  text(x + w * 0.5f, y + 12 * u, "The Compendium", 30 * u, rgba(1, .9f, .7f), 1);
  // ---- counts per tab ----
  int nMon = 0, nBoss = 0, sMon = 0, sBoss = 0;
  for (int e = 0; e < NED; e++) { bool s = bit64(sv.seenE, e); if (ED[e].boss) { nBoss++; sBoss += s; } else { nMon++; sMon += s; } }
  int capW = TIERCAP[K_WEAPON] + 1, capA = TIERCAP[K_ABILITY] + 1, capR = TIERCAP[K_RING] + 1;
  int sWA = 0, sAR = 0;
  for (int k = 0; k < 6; k++) { sWA += popc(sv.wpnF[k] & ((1u << capW) - 1)); sAR += popc(sv.abiF[k] & ((1u << capA) - 1)); }
  for (int k = 0; k < 3; k++) sWA += popc(sv.armF[k] & ((1u << capW) - 1));
  for (int k = 0; k < NSTAT; k++) sAR += popc(sv.ringF[k] & ((1u << capR) - 1));
  int nWA = 9 * capW, nAR = 6 * capA + NSTAT * capR;
  int sLeg = popc(sv.uniqF & ((1u << NUNIQ) - 1)) + popc(sv.potF);
  for (int k = 0; k < NPET; k++) sLeg += popc(sv.petF[k] & 31);
  int nLeg = NUNIQ + NPET * NRAR + NSTAT;
  int sWorld = popc(sv.biomeF) + popc(sv.dgF & 31), nWorld = NBIOME + NDUNGEON;
  int got = sMon + sBoss + sWA + sAR + sLeg + sWorld, all = nMon + nBoss + nWA + nAR + nLeg + nWorld;
  char b[160];
  snprintf(b, sizeof b, "%d / %d discovered  (%d%%)", got, all, all ? got * 100 / all : 0);
  text(x + w * 0.5f, y + 48 * u, b, 15 * u, rgba(.85f, .78f, .65f), 1);
  // ---- tabs ----
  static const char* TABN[6] = {"Monsters", "Bosses", "Weapons & Armor", "Abilities & Rings", "Legends & Pets", "World"};
  int tabS[6] = {sMon, sBoss, sWA, sAR, sLeg, sWorld}, tabN[6] = {nMon, nBoss, nWA, nAR, nLeg, nWorld};
  float tw = (w - 40 * u) / 6, ty = y + 76 * u;
  for (int k = 0; k < 6; k++) {
    snprintf(b, sizeof b, "%s %d/%d", TABN[k], tabS[k], tabN[k]);
    bool on = g.bookTab == k, hot = inRect(in.mouse, x + 20 * u + k * tw, ty, tw - 6 * u, 34 * u);
    panel(x + 20 * u + k * tw, ty, tw - 6 * u, 34 * u, on ? rgba(.3f, .22f, .14f) : hot ? rgba(.18f, .14f, .1f) : rgba(.12f, .1f, .08f),
          on ? rgba(1, .85f, .5f) : rgba(.45f, .36f, .26f), 6 * u);
    float fs = std::min(14 * u, (tw - 14 * u) / std::max(1.0f, textW(b, 1)));
    text(x + 20 * u + k * tw + (tw - 6 * u) * 0.5f, ty + 17 * u - fs * 0.6f, b, fs, tabS[k] == tabN[k] ? rgba(1, .85f, .4f) : rgba(.92f, .88f, .8f), 1);
    if (hot && in.lClick) { g.bookTab = k; g.bookSel = -1; sfx(500, 650, 0.05f, 0.08f, W_SINE); }
  }
  float cx0 = x + 20 * u, cy0 = ty + 50 * u, cw = w - 40 * u, chh = h - (cy0 - y) - 142 * u;
  float dy = y + h - 130 * u;  // detail strip
  panel(x + 20 * u, dy, w - 40 * u, 114 * u, rgba(.06f, .05f, .04f, .9f), rgba(.35f, .28f, .2f), 8 * u);
  // "1 in N" for a per-kill chance
  auto oneIn = [](float p, char* o, int cap) {
    if (p <= 0) snprintf(o, cap, "never");
    else if (p >= 0.5f) snprintf(o, cap, "%d%%", (int)(p * 100 + 0.5f));
    else { float n = 1 / p; snprintf(o, cap, "1 in %d", n < 100 ? (int)(n + 0.5f) : n < 1000 ? (int)(n / 10 + 0.5f) * 10 : (int)(n / 100 + 0.5f) * 100); }
  };
  static Item tipItem;
  auto unknownIcon = [&](int spr, float cx, float cy, float size) {
    if (spr < 0) return;
    float px = size / std::max(1, g_spr[spr].w);
    sprDraw(spr, cx, cy, px, rgba(.02f, .02f, .03f, .85f), 0, false, M_SIL);
    text(cx, cy - size * 0.22f, "?", size * 0.42f, rgba(.6f, .55f, .45f, .8f), 1);
  };
  auto cellBox = [&](float cx, float cy, float s, bool known, bool hot, Col edge) {
    panel(cx, cy, s, s, hot ? rgba(.2f, .16f, .12f) : known ? rgba(.13f, .11f, .09f) : rgba(.07f, .06f, .05f),
          hot ? rgba(1, .9f, .6f) : edge, 6 * u);
  };
  int tab = g.bookTab;
  if (tab == 0 || tab == 1) {
    bool bosses = tab == 1;
    float cs = bosses ? 104 * u : 66 * u, gp = 8 * u;
    int cols = std::max(1, (int)((cw + gp) / (cs + gp)));
    {
      int cnt = 0; for (int e = 0; e < NED; e++) if ((ED[e].boss != 0) == bosses) cnt++;
      while (cs > 40 * u && ((cnt + cols - 1) / cols) * (cs + gp) > chh) { cs -= 4 * u; cols = std::max(1, (int)((cw + gp) / (cs + gp))); }
    }
    float gx = cx0 + (cw - (cols * (cs + gp) - gp)) * 0.5f;
    int i = 0;
    for (int e = 0; e < NED; e++) {
      if ((ED[e].boss != 0) != bosses) continue;
      float px = gx + (i % cols) * (cs + gp), py = cy0 + (i / cols) * (cs + gp); i++;
      bool seen = bit64(sv.seenE, e), killed = bit64(sv.killE, e), hot = inRect(in.mouse, px, py, cs, cs);
      if (hot) g.bookSel = e;
      cellBox(px, py, cs, seen, hot || g.bookSel == e, killed ? rgba(.7f, .55f, .3f) : rgba(.3f, .25f, .2f));
      int id = S.enemy[e]; float spx = cs * 0.72f / std::max(1, g_spr[id].w);
      if (seen) {
        if (ED[e].boss) softS(px + cs * 0.5f, py + cs * 0.5f, cs * 0.5f, withA(ED[e].col, 0.2f));
        sprOut(id, px + cs * 0.5f, py + cs * 0.5f + sinf(t * 3 + e) * spx * 0.4f, spx, rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
        if (killed) text(px + cs - 6 * u, py + 3 * u, "+", 14 * u, rgba(1, .8f, .35f), 2);
      } else unknownIcon(id, px + cs * 0.5f, py + cs * 0.5f, cs * 0.72f);
    }
    int e = g.bookSel;
    if (e >= 0 && e < NED && (ED[e].boss != 0) == bosses) {
      const EnemyDef& d = ED[e];
      bool seen = bit64(sv.seenE, e), killed = bit64(sv.killE, e);
      float ix = x + 40 * u;
      if (seen) { int id = S.enemy[e]; sprOut(id, ix + 30 * u, dy + 46 * u, 56 * u / std::max(1, g_spr[id].w), rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1)); }
      else unknownIcon(S.enemy[e], ix + 30 * u, dy + 46 * u, 56 * u);
      float tx = ix + 80 * u;
      text(tx, dy + 10 * u, seen ? d.name : "???", 22 * u, seen ? (d.boss ? rgba(1, .8f, .4f) : rgba(1, 1, 1)) : rgba(.6f, .6f, .6f));
      snprintf(b, sizeof b, "Found in: %s     Threat level %d", regionName(e), d.level + 1);
      text(tx, dy + 40 * u, b, 14 * u, rgba(.8f, .75f, .65f));
      if (seen) {
        static const char* PATN[] = {"aimed volleys", "bullet rings", "spirals", "scatter shots", "lobbed bombs", "ground blasts", "shockwaves", "lasers", "toxic pools", "summons"};
        char at[96] = ""; int na = 0;
        for (int k = 0; k < NATK; k++) {
          if (!d.a[k].n && d.a[k].pat == 0) continue;
          bool dup = false; for (int j = 0; j < k; j++) if ((d.a[j].n || d.a[j].pat) && d.a[j].pat == d.a[k].pat) dup = true;
          if (dup || d.a[k].pat > P_SUMMON) continue;
          snprintf(at + strlen(at), sizeof at - strlen(at), "%s%s", na++ ? ", " : "", PATN[d.a[k].pat]);
        }
        snprintf(b, sizeof b, "HP %d   Attacks: %s", (int)enemyMaxHp(e), na ? at : "none");
        text(tx, dy + 62 * u, b, 14 * u, rgba(.7f, .7f, .75f));
        // legendary drop table with odds per kill
        int cand[NUNIQ], nc = legendsFor(e, cand);
        std::string L = "Legendaries: ";
        if (!nc) L += "none";
        if (nc && anyLegendSrc(regionBoss(e))) {
          char ch[24]; oneIn(legendChance(e, cand[0]), ch, sizeof ch);
          char one[96]; snprintf(one, sizeof one, "any of the %d (%s each)", nc, ch);
          L += one; nc = -nc;
        }
        for (int i = 0; i < nc; i++) {
          char ch[24]; oneIn(legendChance(e, cand[i]), ch, sizeof ch);
          char one[80]; snprintf(one, sizeof one, "%s%s (%s)", i ? ",  " : "", UNIQ[cand[i]].name, ch);
          L += one;
        }
        if (!d.boss && nc) L += "  - its boss drops them far more often";
        text(tx, dy + 86 * u, L.c_str(), 14 * u, nc ? rgba(1, .72f, .3f) : rgba(.55f, .55f, .55f));
      } else text(tx, dy + 62 * u, "Not yet encountered.", 14 * u, rgba(.55f, .55f, .55f));
      text(x + w - 40 * u, dy + 12 * u, killed ? "Defeated" : seen ? "Seen" : "Undiscovered", 16 * u,
           killed ? rgba(1, .8f, .35f) : seen ? rgba(.7f, .85f, 1) : rgba(.5f, .5f, .5f), 2);
    } else text(x + w * 0.5f, dy + 36 * u, "Hover an entry. Monsters are recorded when you see them, and marked + once slain.", 15 * u, rgba(.6f, .55f, .5f), 1);
  } else if (tab == 2 || tab == 3) {
    // rows of item bases by tier
    struct Row { int kind, sub; uint16_t mask; int n; };
    Row rows[16]; int nr = 0;
    if (tab == 2) {
      for (int k = 0; k < 6; k++) rows[nr++] = {K_WEAPON, k, sv.wpnF[k], capW};
      for (int k = 0; k < 3; k++) rows[nr++] = {K_ARMOR, k, sv.armF[k], capW};
    } else {
      for (int k = 0; k < 6; k++) rows[nr++] = {K_ABILITY, k, sv.abiF[k], capA};
      for (int k = 0; k < NSTAT; k++) rows[nr++] = {K_RING, k, sv.ringF[k], capR};
    }
    float rh = std::min(44 * u, chh / nr), cs = rh - 4 * u, lw = 130 * u;
    int hovR = -1, hovT = -1;
    for (int r = 0; r < nr; r++) {
      float ry = cy0 + r * rh;
      const Row& R = rows[r];
      const char* nm = R.kind == K_WEAPON ? WEAPON_N[R.sub] : R.kind == K_ARMOR ? ARMOR_N[R.sub] : R.kind == K_ABILITY ? ABIL_N[R.sub] : STATLONG[R.sub];
      snprintf(b, sizeof b, "%s%s  %d/%d", R.kind == K_RING ? "Ring: " : "", nm, popc(R.mask & ((1u << R.n) - 1)), R.n);
      text(cx0, ry + rh * 0.5f - 8 * u, b, std::min(15 * u, rh * 0.42f), rgba(.9f, .85f, .75f));
      for (int tr = 0; tr < R.n; tr++) {
        float px = cx0 + lw + tr * (cs + 4 * u);
        bool known = (R.mask >> tr) & 1, hot = inRect(in.mouse, px, ry, cs, cs);
        cellBox(px, ry, cs, known, hot, known ? rgba(.5f, .42f, .3f) : rgba(.25f, .2f, .16f));
        Item it = {}; it.kind = (uint8_t)R.kind; it.sub = (uint8_t)R.sub; it.tier = (uint8_t)tr;
        if (known) drawItemIcon(it, px + cs * 0.5f, ry + cs * 0.5f, cs * 0.78f);
        else unknownIcon(itemSprite(it), px + cs * 0.5f, ry + cs * 0.5f, cs * 0.72f);
        if (hot) { hovR = r; hovT = tr; if (known) { tipItem = it; g_tipItem = &tipItem; g_tipX = in.mouse.x; g_tipY = in.mouse.y; g_tipHint = ""; } }
      }
    }
    if (hovR >= 0) {
      Item it = {}; it.kind = (uint8_t)rows[hovR].kind; it.sub = (uint8_t)rows[hovR].sub; it.tier = (uint8_t)hovT;
      bool known = (rows[hovR].mask >> hovT) & 1;
      itemName(it, b, sizeof b);
      text(x + 40 * u, dy + 14 * u, known ? b : "???", 22 * u, known ? rgba(1, 1, 1) : rgba(.6f, .6f, .6f));
      char s2[96]; snprintf(s2, sizeof s2, "Tier %d %s", hovT + 1, known ? "- found" : "- not found yet (deeper biomes and dungeons drop higher tiers)");
      text(x + 40 * u, dy + 50 * u, s2, 14 * u, rgba(.75f, .7f, .62f));
    } else text(x + w * 0.5f, dy + 36 * u, "Every item base and tier you have picked up. Tiers rise left to right.", 15 * u, rgba(.6f, .55f, .5f), 1);
  } else if (tab == 4) {
    // legendaries
    text(cx0, cy0 - 4 * u, "Legendaries", 17 * u, rgba(1, .8f, .45f));
    float cs = 64 * u, gp = 8 * u; int cols = std::max(1, (int)((cw + gp) / (cs + gp)));
    int hovU = -1;
    for (int k = 0; k < NUNIQ; k++) {
      float px = cx0 + (k % cols) * (cs + gp), py = cy0 + 22 * u + (k / cols) * (cs + gp);
      bool known = (sv.uniqF >> k) & 1, hot = inRect(in.mouse, px, py, cs, cs);
      cellBox(px, py, cs, known, hot, known ? legendGlow(t) : rgba(.25f, .2f, .16f));
      Item it = {}; it.kind = UNIQ[k].kind; it.sub = UNIQ[k].sub == 255 ? 0 : UNIQ[k].sub; it.tier = (uint8_t)TIERCAP[it.kind]; it.rar = R_LEGEND; it.uniq = (uint8_t)(k + 1);
      if (known) drawItemIcon(it, px + cs * 0.5f, py + cs * 0.5f, cs * 0.78f);
      else unknownIcon(itemSprite(it), px + cs * 0.5f, py + cs * 0.5f, cs * 0.72f);
      if (hot) { hovU = k; if (known) { tipItem = it; g_tipItem = &tipItem; g_tipX = in.mouse.x; g_tipY = in.mouse.y; g_tipHint = ""; } }
    }
    int urows = (NUNIQ + cols - 1) / cols;
    float py0 = cy0 + 22 * u + urows * (cs + gp) + 14 * u;
    // pets: species x rarity
    text(cx0, py0, "Pets", 17 * u, rgba(.6f, 1, .7f));
    float ps = 50 * u; int hovP = -1;
    for (int sp = 0; sp < NPET; sp++)
      for (int r = 0; r < NRAR; r++) {
        float px = cx0 + (sp * NRAR + r) * (ps + 4 * u) + sp * 14 * u, py = py0 + 24 * u;
        bool known = (sv.petF[sp] >> r) & 1, hot = inRect(in.mouse, px, py, ps, ps);
        cellBox(px, py, ps, known, hot, known ? RCOL[r] : rgba(.25f, .2f, .16f));
        int id = S.pet[sp]; float spx = ps * 0.7f / std::max(1, g_spr[id].w);
        if (known) sprOut(id, px + ps * 0.5f, py + ps * 0.5f, spx, rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
        else unknownIcon(id, px + ps * 0.5f, py + ps * 0.5f, ps * 0.7f);
        if (hot) hovP = sp * NRAR + r;
      }
    // stat potions
    float sy = py0 + 24 * u + ps + 18 * u;
    text(cx0, sy, "Stat potions", 17 * u, rgba(.75f, .7f, 1));
    int hovS = -1;
    for (int k = 0; k < NSTAT; k++) {
      float px = cx0 + k * (ps + 6 * u), py = sy + 24 * u;
      bool known = (sv.potF >> k) & 1, hot = inRect(in.mouse, px, py, ps, ps);
      cellBox(px, py, ps, known, hot, known ? STATCOL[k] : rgba(.25f, .2f, .16f));
      Item it = {}; it.kind = K_STATPOT; it.sub = (uint8_t)k;
      if (known) drawItemIcon(it, px + ps * 0.5f, py + ps * 0.5f, ps * 0.78f);
      else unknownIcon(itemSprite(it), px + ps * 0.5f, py + ps * 0.5f, ps * 0.72f);
      if (hot) { hovS = k; if (known) { tipItem = it; g_tipItem = &tipItem; g_tipX = in.mouse.x; g_tipY = in.mouse.y; g_tipHint = ""; } }
    }
    if (hovU >= 0) {
      bool known = (sv.uniqF >> hovU) & 1;
      text(x + 40 * u, dy + 12 * u, known ? UNIQ[hovU].name : "???", 22 * u, known ? rgba(1, .7f, .2f) : rgba(.6f, .6f, .6f));
      const char* kn = UNIQ[hovU].kind == K_WEAPON ? WEAPON_N[UNIQ[hovU].sub] : UNIQ[hovU].kind == K_ABILITY ? ABIL_N[UNIQ[hovU].sub] : UNIQ[hovU].kind == K_ARMOR ? ARMOR_N[UNIQ[hovU].sub] : "Ring";
      snprintf(b, sizeof b, "Legendary %s%s%s", kn, known ? " - " : "", known ? UNIQ[hovU].desc : "");
      text(x + 40 * u, dy + 40 * u, b, 14 * u, rgba(.8f, .75f, .65f));
      // where it drops: its bosses, then the regular monsters of those bosses' lands
      std::string S = "Drops from: ", R;
      int nb = 0;
      for (int k = 0; k < 3; k++) {
        int bs = UNIQ_SRC[hovU][k]; if (bs < 0) continue;
        char ch[24]; oneIn(legendChance(bs, hovU), ch, sizeof ch);
        char one[96]; snprintf(one, sizeof one, "%s%s (%s)", nb++ ? ",  " : "", ED[bs].name, ch);
        S += one;
        if (k == 2 || UNIQ_SRC[hovU][k + 1] < 0) S += ",  any realm event champion,  the Hollow Sovereign";
        if (ED[bs].boss != 3) {
          int mob = -1; for (int e = 0; e < NED; e++) if (!ED[e].boss && ED[e].group == ED[bs].group) { mob = e; break; }
          if (mob >= 0) {
            char c2[24]; oneIn(legendChance(mob, hovU), c2, sizeof c2);
            snprintf(one, sizeof one, "%s%s monsters (%s each)", R.empty() ? "" : ",  ", regionName(bs), c2);
            R += one;
          }
        }
      }
      text(x + 40 * u, dy + 62 * u, S.c_str(), 14 * u, rgba(1, .72f, .3f));
      if (!R.empty()) text(x + 40 * u, dy + 84 * u, ("Rarely from: " + R).c_str(), 13 * u, rgba(.75f, .62f, .4f));
    } else if (hovP >= 0) {
      int sp = hovP / NRAR, r = hovP % NRAR; bool known = (sv.petF[sp] >> r) & 1;
      snprintf(b, sizeof b, "%s %s", RAR_N[r], known ? PET_N[sp] : "???");
      text(x + 40 * u, dy + 12 * u, b, 22 * u, known ? RCOL[r] : rgba(.6f, .6f, .6f));
      snprintf(b, sizeof b, "%s.  Max level %d.  Hatch a %s egg to record it.", known ? PET_D[sp] : "Unknown pet", PET_MAXLV[r], RAR_N[r]);
      text(x + 40 * u, dy + 48 * u, b, 14 * u, rgba(.8f, .75f, .65f));
    } else if (hovS >= 0) {
      bool known = (sv.potF >> hovS) & 1;
      snprintf(b, sizeof b, "Potion of %s", STATLONG[hovS]);
      text(x + 40 * u, dy + 12 * u, known ? b : "???", 22 * u, known ? STATCOL[hovS] : rgba(.6f, .6f, .6f));
      text(x + 40 * u, dy + 48 * u, "Dropped by bosses. Drink to raise a stat permanently.", 14 * u, rgba(.8f, .75f, .65f));
    } else text(x + w * 0.5f, dy + 36 * u, "Legendaries you've held, pets you've hatched, and stat potions you've found.", 15 * u, rgba(.6f, .55f, .5f), 1);
  } else {
    // world: biomes and dungeons with their bosses
    float colw = cw * 0.5f - 10 * u, rh = std::min(46 * u, chh / (NBIOME + 1));
    text(cx0, cy0 - 4 * u, "Realm biomes", 17 * u, rgba(.7f, .9f, .6f));
    text(cx0 + colw + 20 * u, cy0 - 4 * u, "Dungeons", 17 * u, rgba(.75f, .7f, 1));
    for (int bi = 0; bi < NBIOME + NDUNGEON; bi++) {
      bool dg = bi >= NBIOME; int k = dg ? bi - NBIOME : bi;
      float px = dg ? cx0 + colw + 20 * u : cx0, py = cy0 + 22 * u + k * rh;
      bool known = dg ? (sv.dgF >> k) & 1 : (sv.biomeF >> k) & 1;
      int boss = -1; for (int e = 0; e < NED; e++) if (ED[e].boss == (dg ? 2 : 1) && ED[e].group == (dg ? 10 + k : k)) boss = e;
      bool bk = boss >= 0 && bit64(sv.killE, boss), bs = boss >= 0 && bit64(sv.seenE, boss);
      panel(px, py, colw, rh - 6 * u, known ? rgba(.13f, .11f, .09f) : rgba(.07f, .06f, .05f), bk ? rgba(.8f, .6f, .3f) : rgba(.3f, .25f, .2f), 6 * u);
      if (boss >= 0) {
        int id = S.enemy[boss]; float s2 = rh - 14 * u;
        if (bs) sprOut(id, px + 8 * u + s2 * 0.5f, py + (rh - 6 * u) * 0.5f, s2 / std::max(1, g_spr[id].w), rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
        else unknownIcon(id, px + 8 * u + s2 * 0.5f, py + (rh - 6 * u) * 0.5f, s2);
      }
      float fs = std::min(16 * u, rh * 0.36f);
      text(px + rh + 10 * u, py + 4 * u, known ? (dg ? DUNGEON_NAME[k] : BIOME_NAME[k]) : "??? (unvisited)", fs, known ? rgba(1, 1, 1) : rgba(.55f, .55f, .55f));
      snprintf(b, sizeof b, "%s: %s", dg ? "Keeper" : "Warden", bs ? ED[boss].name : "???");
      text(px + rh + 10 * u, py + 6 * u + fs * 1.15f, b, fs * 0.8f, rgba(.75f, .7f, .62f));
      text(px + colw - 12 * u, py + (rh - 6 * u) * 0.5f - fs * 0.6f, bk ? (dg ? "Cleared" : "Slain") : known ? "Visited" : "", fs * 0.85f,
           bk ? rgba(1, .8f, .35f) : rgba(.7f, .85f, 1), 2);
    }
    // world event
    int ev = EVENT_BOSS; float py = cy0 + 22 * u + NDUNGEON * rh + 10 * u, px = cx0 + colw + 20 * u;
    bool es = bit64(sv.seenE, ev), ek = bit64(sv.killE, ev);
    panel(px, py, colw, rh + 8 * u, rgba(.15f, .1f, .05f), ek ? legendGlow(t) : rgba(.45f, .3f, .15f), 6 * u);
    text(px + 14 * u, py + 6 * u, "World event", 13 * u, rgba(1, .7f, .3f));
    text(px + 14 * u, py + 24 * u, es ? ED[ev].name : "??? - something stirs on the Ashlands summit", 15 * u, es ? rgba(1, .9f, .6f) : rgba(.6f, .6f, .6f));
    if (ek) text(px + colw - 12 * u, py + 10 * u, "Extinguished", 14 * u, rgba(1, .8f, .35f), 2);
    // realm events and the Keep
    {
      float py2 = py + rh + 16 * u;
      panel(px, py2, colw, rh + 8 * u, rgba(.11f, .07f, .15f), sv.keepsOpened ? rgba(.75f, .4f, 1) : rgba(.35f, .25f, .45f), 6 * u);
      snprintf(b, sizeof b, "Realm events won: %u     Keeps opened: %u", sv.eventsWon, sv.keepsOpened);
      text(px + 14 * u, py2 + 6 * u, b, 13 * u, rgba(.85f, .7f, 1));
      char s2[96]; int o = snprintf(s2, sizeof s2, "Seals:");
      for (int k = 0; k < NREV; k++) o += snprintf(s2 + o, sizeof s2 - o, "  %s %d/%d", REV_SHORT[k], std::min<int>(sv.keepSeals[k], KEEP_NEED), KEEP_NEED);
      text(px + 14 * u, py2 + 24 * u, s2, 13 * u, rgba(.75f, .7f, .8f));
    }
    snprintf(b, sizeof b, "Lifetime kills: %u     Deaths: %d", sv.lifeKills, sv.deaths);
    text(x + w * 0.5f, dy + 36 * u, b, 16 * u, rgba(.75f, .7f, .62f), 1);
  }
  text(x + w - 20 * u, y + 16 * u, "G / Esc to close", 13 * u, rgba(.6f, .55f, .5f), 2);
}

// ---------------- death recap: what hit you in your last seconds ----------------
static void drawRecap(float cx, float y, float a) {
  float u = US();
  int n = 0;
  for (int k = 0; k < g.recapN; k++) if (g.recap[k].at >= g.deathTime - 8) n++;
  if (!n) return;
  float w = 380 * u, h = 34 * u + n * 22 * u;
  panel(cx - w * 0.5f, y, w, h, rgba(0, 0, 0, .7f * a), rgba(1, .4f, .35f, .6f * a), 8 * u);
  text(cx, y + 8 * u, "Your last seconds", 15 * u, rgba(1, .75f, .7f, a), 1);
  float ly = y + 30 * u;
  for (int k = n - 1; k >= 0; k--) {   // oldest first
    const Game::Hurt& H = g.recap[k];
    char b[96]; snprintf(b, sizeof b, "%.1fs before:  %s", (float)(g.deathTime - H.at), H.by);
    text(cx - w * 0.5f + 16 * u, ly, b, 14 * u, rgba(.85f, .85f, .9f, a));
    snprintf(b, sizeof b, "-%d", (int)(H.dmg + 0.5f));
    text(cx + w * 0.5f - 16 * u, ly, b, 14 * u, rgba(1, .45f, .4f, a), 2);
    ly += 22 * u;
  }
}

// ---------------- bounty board window ----------------
static void boardRect(float& x, float& y, float& w, float& h) {
  float u = US();
  w = std::min(VIEWW - 20 * u, 760 * u); h = 430 * u;
  x = (VIEWW - w) * 0.5f; y = (g_H - h) * 0.5f;
}
static void drawBoard(const Input& in) {
  float u = US(), t = (float)g.time, x, y, w, h;
  boardRect(x, y, w, h);
  panel(x, y, w, h, rgba(.1f, .07f, .05f, .97f), rgba(.8f, .6f, .35f), 12 * u);
  text(x + w * 0.5f, y + 14 * u, "Bounty Board", 28 * u, rgba(1, .88f, .65f), 1);
  char b[128];
  snprintf(b, sizeof b, "Jobs scale to your level. Rewards: fame plus an item from the target's loot table.   Completed: %u", g.sv.bountiesDone);
  text(x + w * 0.5f, y + 50 * u, b, 13 * u, rgba(.7f, .65f, .58f), 1);
  static const char* KN[3] = {"HUNT", "WARDEN", "DELVE"};
  for (int k = 0; k < 3; k++) {
    Bounty& B = g.sv.bounty[k];
    float cy = y + 80 * u + k * 104 * u, cx = x + 20 * u, cw = w - 40 * u, ch = 94 * u;
    panel(cx, cy, cw, ch, B.done ? rgba(.22f, .17f, .08f) : rgba(.15f, .11f, .08f), B.done ? legendGlow(t) : rgba(.45f, .34f, .22f), 8 * u);
    if (!B.need) { text(cx + cw * 0.5f, cy + 36 * u, "(empty)", 16 * u, rgba(.5f, .5f, .5f), 1); continue; }
    int id = S.enemy[B.target % NED];
    sprOut(id, cx + 46 * u, cy + ch * 0.5f, 60 * u / std::max(1, g_spr[id].w), rgba(1, 1, 1), 0, false, rgba(0, 0, 0, 1));
    text(cx + 92 * u, cy + 10 * u, KN[B.kind % 3], 12 * u, rgba(.9f, .6f, .3f));
    bountyText(B, b, sizeof b);
    text(cx + 92 * u, cy + 26 * u, b, 17 * u, rgba(1, 1, 1));
    float pw = cw - 92 * u - 200 * u;
    rectF(cx + 92 * u, cy + 58 * u, pw, 10 * u, rgba(0, 0, 0, .5f));
    rectF(cx + 92 * u, cy + 58 * u, pw * clampf(B.have / (float)std::max<int>(1, B.need), 0, 1), 10 * u, B.done ? rgba(1, .8f, .3f) : rgba(.5f, .8f, .4f));
    snprintf(b, sizeof b, "%d / %d     +%d fame%s", B.have, B.need, B.fame, B.kind == 2 ? " + stat potion" : "");
    text(cx + 92 * u, cy + 72 * u, b, 12 * u, rgba(.75f, .7f, .62f));
    float bx = cx + cw - 190 * u;
    if (B.done) { if (button(in, bx, cy + 22 * u, 176 * u, 50 * u, "Claim reward", true, rgba(1, .8f, .3f))) claimBounty(k); }
    else if (button(in, bx, cy + 28 * u, 176 * u, 36 * u, "New job (3 fame)", g.sv.fameBank >= 3, rgba(.6f, .5f, .4f))) rerollBounty(k);
  }
  text(x + w * 0.5f, y + h - 28 * u, "Bounties are shared by all your heroes; progress shows on the left of the screen.", 12 * u, rgba(.6f, .58f, .52f), 1);
}

// ---------------- potion vault window ----------------
static void potRect(float& x, float& y, float& w, float& h) {
  float u = US();
  w = std::min(VIEWW - 20 * u, 820 * u); h = 450 * u;
  x = (VIEWW - w) * 0.5f; y = (g_H - h) * 0.5f;
}
static void drawPotVault(const Input& in) {
  float u = US(), t = (float)g.time, x, y, w, h;
  potRect(x, y, w, h);
  panel(x, y, w, h, rgba(.07f, .06f, .1f, .97f), rgba(.7f, .55f, 1), 12 * u);
  text(x + w * 0.5f, y + 14 * u, "Potion Vault", 28 * u, rgba(.9f, .8f, 1), 1);
  text(x + w * 0.5f, y + 50 * u, "Shared by all heroes. Stat potions you click while maxed land here automatically.", 13 * u, rgba(.65f, .65f, .72f), 1);
  int nInv = 0; for (int i = 0; i < INV_N; i++) if (g.me.inv[i].kind == K_STATPOT) nInv++;
  char b[96];
  snprintf(b, sizeof b, "Deposit %d from inventory", nInv);
  if (button(in, x + 20 * u, y + 12 * u, 200 * u, 30 * u, b, nInv > 0)) potDepositAll();
  float cw = (w - 40 * u - 3 * 10 * u) / 4, ch = 150 * u;
  for (int s = 0; s < NSTAT; s++) {
    float cx = x + 20 * u + (s % 4) * (cw + 10 * u), cy = y + 80 * u + (s / 4) * (ch + 10 * u);
    int n = g.sv.potVault[s]; bool mx = statMaxed(s);
    panel(cx, cy, cw, ch, rgba(.11f, .1f, .16f), n ? withA(STATCOL[s], .8f) : rgba(.28f, .26f, .36f), 8 * u);
    Item it = makeStatPot(s);
    if (n) softS(cx + 34 * u, cy + 36 * u, 30 * u, withA(STATCOL[s], 0.25f + 0.1f * sinf(t * 3 + s)));
    drawItemIcon(it, cx + 34 * u, cy + 36 * u, 40 * u);
    text(cx + 64 * u, cy + 12 * u, STATLONG[s], 16 * u, rgba(1, 1, 1));
    snprintf(b, sizeof b, "x%d", n);
    text(cx + 64 * u, cy + 34 * u, b, 20 * u, n ? rgba(1, .9f, .6f) : rgba(.5f, .5f, .55f));
    snprintf(b, sizeof b, "You: %d / %d%s", g.me.base[s], CLASSES[g.me.cls].cap[s], mx ? "  MAX" : "");
    text(cx + 12 * u, cy + 70 * u, b, 12 * u, mx ? rgba(1, .8f, .3f) : rgba(.7f, .7f, .78f));
    float bw = (cw - 30 * u) / 2;
    if (button(in, cx + 10 * u, cy + 96 * u, bw, 22 * u, "Drink", n > 0 && !mx)) potDrink(s);
    if (button(in, cx + 20 * u + bw, cy + 96 * u, bw, 22 * u, "Take", n > 0)) potTake(s);
    if (button(in, cx + 10 * u, cy + 122 * u, cw - 20 * u, 22 * u, "Drink to max", n > 0 && !mx)) potDrinkMax(s);
  }
  text(x + w * 0.5f, y + h - 28 * u, "While this is open, clicking a stat potion in your inventory stores it.", 13 * u, rgba(.6f, .6f, .68f), 1);
}

// ---------------- fame shrine window ----------------
static void shopRect(float& x, float& y, float& w, float& h) {
  float u = US();
  w = std::min(VIEWW - 20 * u, 860 * u); h = 520 * u;
  x = (VIEWW - w) * 0.5f; y = (g_H - h) * 0.5f;
}
static void drawShop(const Input& in) {
  float u = US(), t = (float)g.time, x, y, w, h;
  shopRect(x, y, w, h);
  panel(x, y, w, h, rgba(.07f, .06f, .1f, .97f), legendGlow(t), 12 * u);
  text(x + w * 0.5f, y + 14 * u, "Hall of Fame", 30 * u, rgba(1, .85f, .5f), 1);
  char b[128];
  snprintf(b, sizeof b, "Fame to spend: %d      Lifetime fame: %d", (int)g.sv.fameBank, (int)g.sv.totalFame);
  text(x + w * 0.5f, y + 52 * u, b, 17 * u, rgba(1, .95f, .75f), 1);
  // tabs: shop / reforge / feats
  {
    static const char* TN[3] = {"Shop", "Reforge", "Feats"};
    for (int k = 0; k < 3; k++) {
      float bx = x + w - 20 * u - (3 - k) * 94 * u;
      if (button(in, bx, y + 12 * u, 88 * u, 32 * u, TN[k], true, g.shopTab == k ? rgba(1, .85f, .4f) : rgba(.45f, .4f, .55f))) g.shopTab = k;
    }
  }
  if (g.shopTab == 1) {
    // ---- reforge: pick an item, optionally lock one bonus, reroll the rest ----
    float lx = x + 24 * u, top = y + 100 * u, ss = 60 * u, gp = 8 * u;
    text(lx, top - 22 * u, "Choose an item", 16 * u, rgba(.8f, .75f, 1));
    text(lx, top, "Equipped", 13 * u, rgba(.6f, .6f, .68f));
    for (int k = 0; k < 4 + INV_N; k++) {
      bool eq = k < 4; int i = eq ? k : k - 4;
      float sx = lx + (i % 4) * (ss + gp), sy = eq ? top + 18 * u : top + 18 * u + ss + 34 * u + (i / 4) * (ss + gp);
      if (k == 4) text(lx, sy - 20 * u, "Inventory", 13 * u, rgba(.6f, .6f, .68f));
      Item& it = *forgeItem(k);
      bool sel = g.forgeSel == k;
      SlotHit hh = slot(in, sx, sy, ss, it, "Click: select for reforging", sel ? rgba(1, .85f, .4f) : rgba(.3f, .3f, .38f));
      if (sel) panel(sx - 3 * u, sy - 3 * u, ss + 6 * u, ss + 6 * u, rgba(0, 0, 0, 0), rgba(1, .85f, .4f), 8 * u);
      if (hh.click && it.kind) { if (g.forgeSel != k) g.forgeLock = -1; g.forgeSel = k; }
    }
    float rx = lx + 4 * (ss + gp) + 30 * u, rw = x + w - 24 * u - rx;
    panel(rx, top - 6 * u, rw, h - (top - y) - 50 * u, rgba(.1f, .09f, .14f), g.forgeFlash > 0 ? rgba(1, .7f, .3f) : rgba(.3f, .28f, .4f), 8 * u);
    Item* it = forgeItem(g.forgeSel);
    if (!it || !it->kind) { g.forgeSel = -1; it = nullptr; }
    if (!it) {
      text(rx + rw * 0.5f, top + 60 * u, "Select a weapon, ability, armor or ring.", 16 * u, rgba(.7f, .7f, .78f), 1);
      text(rx + rw * 0.5f, top + 90 * u, "Reforging rerolls its bonus stats (the ones its rarity", 13 * u, rgba(.6f, .6f, .68f), 1);
      text(rx + rw * 0.5f, top + 110 * u, "gives it). Lock one bonus to keep it, at double cost.", 13 * u, rgba(.6f, .6f, .68f), 1);
    } else {
      Col rc = it->uniq ? legendGlow(t) : RCOL[it->rar % NRAR];
      if (g.forgeFlash > 0) softS(rx + 50 * u, top + 44 * u, 70 * u, rgba(1, .7f, .3f, g.forgeFlash));
      drawItemIcon(*it, rx + 50 * u, top + 44 * u, 64 * u);
      itemName(*it, b, sizeof b);
      text(rx + 100 * u, top + 16 * u, b, 20 * u, rc);
      snprintf(b, sizeof b, "%s  -  Tier %d", RAR_N[it->rar % NRAR], it->tier);
      text(rx + 100 * u, top + 44 * u, b, 14 * u, rgba(.75f, .75f, .8f));
      int na = it->kind <= K_RING ? affixCount(*it) : 0;
      if (!na) {
        text(rx + 20 * u, top + 110 * u, it->kind <= K_RING ? "This item has no bonus stats to reroll." : "Only gear has bonus stats.", 15 * u, rgba(1, .6f, .5f));
        text(rx + 20 * u, top + 134 * u, "Uncommon gives 1 bonus, Rare 2, Epic 3, Legendary 2.", 13 * u, rgba(.6f, .6f, .68f));
      } else {
        text(rx + 20 * u, top + 92 * u, "Bonus stats  (click one to lock it)", 14 * u, rgba(.8f, .75f, 1));
        if (g.forgeLock >= na) g.forgeLock = -1;
        for (int a = 0; a < na; a++) {
          float ay = top + 116 * u + a * 40 * u, aw = rw - 40 * u;
          bool lk = g.forgeLock == a, hot = inRect(in.mouse, rx + 20 * u, ay, aw, 34 * u);
          panel(rx + 20 * u, ay, aw, 34 * u, lk ? rgba(.25f, .2f, .08f) : hot ? rgba(.16f, .15f, .22f) : rgba(.12f, .11f, .17f), lk ? rgba(1, .8f, .3f) : rgba(.3f, .28f, .4f), 6 * u);
          int st = it->aff[a] - 1, v = it->val[a] * (st <= S_MP ? 5 : 1);
          snprintf(b, sizeof b, "%+d %s", v, st >= 0 && st < NSTAT ? STATLONG[st] : "?");
          text(rx + 34 * u, ay + 7 * u, b, 17 * u, st >= 0 && st < NSTAT ? mixc(STATCOL[st], rgba(1, 1, 1), 0.5f) : rgba(1, 1, 1));
          text(rx + 20 * u + aw - 14 * u, ay + 9 * u, lk ? "LOCKED" : "click to lock", 13 * u, lk ? rgba(1, .8f, .3f) : rgba(.5f, .5f, .58f), 2);
          if (hot && in.lClick) g.forgeLock = lk ? -1 : a;
        }
        int maxv = 1 + (1 + it->tier / 2) + (it->rar >= R_EPIC ? 1 : 0);
        snprintf(b, sizeof b, "Each reroll: a random stat, +1 to +%d (x5 for HP/MP). No duplicates.", maxv);
        text(rx + 20 * u, top + 124 * u + na * 40 * u, b, 12 * u, rgba(.6f, .6f, .68f));
        int c = reforgeCost(*it, g.forgeLock >= 0);
        snprintf(b, sizeof b, "Reroll%s  -  %d fame", g.forgeLock >= 0 ? " (1 locked)" : "", c);
        bool can = g.sv.fameBank >= c;
        if (button(in, rx + 20 * u, top + 150 * u + na * 40 * u, rw - 40 * u, 46 * u, b, true, can ? rgba(1, .75f, .3f) : rgba(.45f, .4f, .4f))) reforge();
      }
    }
    return;
  }
  if (g.shopTab == 2) {
    float cw = (w - 60 * u) * 0.5f, rh = 30 * u, top = y + 108 * u;
    int hd = 0; for (int k = 0; k < NHFEAT; k++) if (g.sv.heroFeat & (1u << k)) hd++;
    snprintf(b, sizeof b, "This hero  (%d / %d)%s", hd, NHFEAT, g.me.hardcore ? "  - double in hardcore" : "");
    text(x + 20 * u, top - 26 * u, b, 16 * u, rgba(.8f, .75f, 1));
    for (int k = 0; k < NHFEAT; k++) {
      bool got = g.sv.heroFeat & (1u << k);
      float ry = top + k * std::min((rh - 6 * u) * 0.92f, (h - 132 * u) / NHFEAT);
      float fx = x + 20 * u;
      rectF(fx, ry + 4 * u, 12 * u, 12 * u, got ? rgba(1, .8f, .3f) : rgba(.25f, .25f, .32f));
      snprintf(b, sizeof b, "%s - %s", HFEAT[k].name, HFEAT[k].desc);
      text(fx + 20 * u, ry + 1 * u, b, 13 * u, got ? rgba(1, .9f, .6f) : rgba(.7f, .7f, .76f));
      snprintf(b, sizeof b, "+%d", HFEAT[k].fame);
      text(fx + cw, ry + 1 * u, b, 13 * u, got ? rgba(.6f, .55f, .4f) : rgba(1, .8f, .35f), 2);
    }
    float rx = x + 40 * u + cw;
    int ad = 0; for (int k = 0; k < NAFEAT; k++) if (g.sv.accFeat & (1u << k)) ad++;
    snprintf(b, sizeof b, "All heroes  (%d / %d)", ad, NAFEAT);
    text(rx, top - 26 * u, b, 16 * u, rgba(.8f, .75f, 1));
    for (int k = 0; k < NAFEAT; k++) {
      bool got = g.sv.accFeat & (1u << k);
      float ry = top + k * 46 * u;
      rectF(rx, ry + 5 * u, 14 * u, 14 * u, got ? rgba(1, .8f, .3f) : rgba(.25f, .25f, .32f));
      text(rx + 22 * u, ry, AFEAT[k].name, 16 * u, got ? rgba(1, .9f, .6f) : rgba(1, 1, 1));
      text(rx + 22 * u, ry + 20 * u, AFEAT[k].desc, 12 * u, rgba(.65f, .65f, .72f));
      snprintf(b, sizeof b, "+%d", AFEAT[k].fame);
      text(rx + cw, ry + 2 * u, b, 15 * u, got ? rgba(.6f, .55f, .4f) : rgba(1, .8f, .35f), 2);
    }
    snprintf(b, sizeof b, "Lifetime kills: %u", g.sv.lifeKills);
    text(rx, top + NAFEAT * 46 * u + 10 * u, b, 14 * u, rgba(.7f, .7f, .78f));
    return;
  }
  float cw = (w - 60 * u) * 0.5f, rh = 52 * u, top = y + 108 * u;
  // left: permanent blessings for every hero
  float lx = x + 20 * u;
  text(lx, top - 26 * u, "Blessings  (permanent, all heroes)", 16 * u, rgba(.8f, .75f, 1));
  for (int k = 0; k < NPERK; k++) {
    float ry = top + k * rh;
    int lv = g.sv.perk[k]; bool maxed = lv >= PERKS[k].maxLv;
    panel(lx, ry, cw, rh - 6 * u, rgba(.12f, .11f, .17f), rgba(.3f, .28f, .4f), 6 * u);
    text(lx + 10 * u, ry + 5 * u, PERKS[k].name, 16 * u, rgba(1, 1, 1));
    text(lx + 10 * u, ry + 25 * u, PERKS[k].desc, 12 * u, rgba(.65f, .65f, .72f));
    for (int p = 0; p < PERKS[k].maxLv; p++)
      rectF(lx + 150 * u + p * 13 * u, ry + 9 * u, 9 * u, 9 * u, p < lv ? rgba(1, .8f, .3f) : rgba(.3f, .3f, .38f));
    float bw = 88 * u, bx = lx + cw - bw - 8 * u;
    if (maxed) text(bx + bw * 0.5f, ry + 14 * u, "MAX", 16 * u, rgba(1, .8f, .3f), 1);
    else {
      int c = perkCost(k, lv);
      snprintf(b, sizeof b, "%d", c);
      bool can = g.sv.fameBank >= c;
      if (button(in, bx, ry + 5 * u, bw, rh - 16 * u, b, true, can ? rgba(1, .75f, .3f) : rgba(.45f, .4f, .4f))) buyPerk(k);
    }
  }
  // right: things to buy for this hero
  float rx = x + 40 * u + cw;
  text(rx, top - 26 * u, "Offerings  (for this hero)", 16 * u, rgba(.8f, .75f, 1));
  for (int k = 0; k < NSHOP; k++) {
    float ry = top + k * rh;
    panel(rx, ry, cw, rh - 6 * u, rgba(.12f, .11f, .17f), k == SH_RELIC ? withA(legendGlow(t), .8f) : rgba(.3f, .28f, .4f), 6 * u);
    Item icon = {};
    switch (k) {
      case SH_HPPOT: icon = makeStarter(K_HPPOT, 0); break;
      case SH_MPPOT: icon = makeStarter(K_MPPOT, 0); break;
      case SH_STATPOT: icon = makeStatPot((int)(t * 1.5f) % NSTAT); break;
      case SH_EGG: icon.kind = K_EGG; icon.sub = (uint8_t)((int)(t * 1.2f) % NPET); break;
      default: icon.kind = K_WEAPON; icon.sub = (uint8_t)g.me.cls; icon.tier = (uint8_t)std::min(11, 2 + g.me.level / 3); icon.rar = k == SH_RELIC ? R_EPIC : R_RARE; break;
    }
    drawItemIcon(icon, rx + 24 * u, ry + (rh - 6 * u) * 0.5f, 30 * u);
    text(rx + 48 * u, ry + 5 * u, SHOP[k].name, 16 * u, k == SH_RELIC ? legendGlow(t) : rgba(1, 1, 1));
    text(rx + 48 * u, ry + 25 * u, SHOP[k].desc, 12 * u, rgba(.65f, .65f, .72f));
    float bw = 88 * u, bx = rx + cw - bw - 8 * u;
    snprintf(b, sizeof b, "%d", SHOP[k].cost);
    bool can = g.sv.fameBank >= SHOP[k].cost;
    if (button(in, bx, ry + 5 * u, bw, rh - 16 * u, b, true, can ? rgba(1, .75f, .3f) : rgba(.45f, .4f, .4f))) buyShop(k);
  }
  text(x + w * 0.5f, y + h - 30 * u, "Earn fame by killing bosses (double in hardcore), by XP past level 20, and when a hardcore hero dies.", 13 * u, rgba(.6f, .6f, .68f), 1);
}

// ---------------- HUD + side panel ----------------
static void drawHud(const Input& in) {
  VL = &VO;
  float u = US(), t = (float)g.time;
  Map* m = mapOf(g.zone);
  g_tipItem = nullptr;
  // low health: the screen edges pulse red
  if (g.me.alive && g.state == ST_PLAY) {
    float hf = g.me.hp / std::max(1.0f, maxHp());
    if (hf < 0.3f) {
      float a = (0.3f - hf) / 0.3f * (0.35f + 0.2f * sinf(t * 7)), e = 90 * u;
      Col r = rgba(.8f, .05f, .05f, a), z = rgba(.8f, .05f, .05f, 0);
      gradQ(0, 0, VIEWW, e, r, r, z, z); gradQ(0, g_H - e, VIEWW, e, z, z, r, r);
      gradQ(0, 0, e, g_H, r, z, z, r); gradQ(VIEWW - e, 0, e, g_H, z, r, r, z);
    }
  }
  // off-screen pointers: the quest boss, open portals, your grave
  auto edgeArrow = [&](V2 wp, Col col, const char* label) {
    V2 sp = w2s(wp);
    float mg = 40 * u;
    if (!(sp.x < mg || sp.y < mg || sp.x > VIEWW - mg || sp.y > g_H - mg)) return;
    V2 c = v2(VIEWW * 0.5f, g_H * 0.5f), d = norm(sp - c);
    float k = std::min((VIEWW * 0.5f - mg) / std::max(0.001f, fabsf(d.x)), (g_H * 0.5f - mg) / std::max(0.001f, fabsf(d.y)));
    V2 p = c + d * k, n = v2(-d.y, d.x);
    tri(p.x + d.x * 16 * u, p.y + d.y * 16 * u, p.x + n.x * 10 * u, p.y + n.y * 10 * u, p.x - n.x * 10 * u, p.y - n.y * 10 * u, col);
    char b[80]; snprintf(b, sizeof b, "%s  %dm", label, (int)len(wp - g.pos));
    textS(p.x - d.x * 30 * u, p.y - d.y * 30 * u - 8 * u, b, 15 * u, col, 1);
  };
  if (g.questOn && m) edgeArrow(g.questP, rgba(1, .7f, .2f, .9f), ED[g.questType % NED].name);
  if (m) {
    for (auto& p : g.portals) if (p.zone == g.zone && len2(p.p - g.pos) < 60 * 60) {
      char b[48]; snprintf(b, sizeof b, "%s %ds", DUNGEON_NAME[p.dtype % NDUNGEON], (int)p.life);
      edgeArrow(p.p, withA(portalCol(p), 0.9f), p.kind == 1 ? "Exit" : b);
    }
    if (g.zone == 1 && g.sv.hasGrave) edgeArrow(v2(g.sv.gx, g.sv.gy), rgba(.75f, .75f, .85f, .85f), "Your grave");
    if (g.zone == 1 && g.revType >= 0) edgeArrow(g.revP, rgba(.8f, .5f, 1, .95f), REV_NAME[g.revType % NREV]);
  }
  // realm event tracker (top right of the view)
  if (g.revType >= 0) {
    int ty = g.revType % NREV;
    float pw2 = 330 * u, ph2 = 76 * u, px2 = VIEWW - pw2 - 14 * u, py2 = 14 * u;
    panel(px2, py2, pw2, ph2, rgba(.08f, .05f, .12f, .88f), rgba(.7f, .4f, 1, .8f + .2f * sinf(t * 4)), 8 * u);
    char b[96];
    int sec = (int)std::max(0.0f, g.revT);
    snprintf(b, sizeof b, "REALM EVENT: %s", REV_NAME[ty]);
    text(px2 + 12 * u, py2 + 6 * u, b, 16 * u, rgba(.9f, .7f, 1));
    snprintf(b, sizeof b, "%d:%02d", sec / 60, sec % 60);
    text(px2 + pw2 - 12 * u, py2 + 6 * u, b, 16 * u, sec < 20 ? rgba(1, .5f, .4f) : rgba(1, 1, 1), 2);
    if (g.revNeed > 1) snprintf(b, sizeof b, "%s  (%d left)", REV_GOAL[ty], g.revLeft);
    else snprintf(b, sizeof b, "%s", REV_GOAL[ty]);
    text(px2 + 12 * u, py2 + 30 * u, b, 13 * u, rgba(.85f, .85f, .9f));
    int o = snprintf(b, sizeof b, "Keep seals:");
    for (int k = 0; k < NREV; k++) o += snprintf(b + o, sizeof b - o, " %s %d/%d", REV_SHORT[k], std::min<int>(g.revDone[k], KEEP_NEED), KEEP_NEED);
    text(px2 + 12 * u, py2 + 52 * u, b, 11.5f * u, rgba(.7f, .6f, .8f));
  }
  // boss bar
  {
    const Enemy* boss = nullptr; float bd = 18 * 18;
    for (auto& e : g.en) if (e.zone == g.zone && ED[e.type].boss && len2(e.p - g.pos) < bd) { bd = len2(e.p - g.pos); boss = &e; }
    if (boss) {
      float w = std::min(VIEWW * 0.6f, 620 * u), x = (VIEWW - w) * 0.5f, y = 18 * u;
      textS(VIEWW * 0.5f, y, ED[boss->type].name, 22 * u, rgba(1, .85f, .5f), 1);
      panel(x, y + 30 * u, w, 14 * u, rgba(0, 0, 0, .7f), rgba(.6f, .4f, .2f), 5 * u);
      panel(x, y + 30 * u, std::max(10 * u, w * clampf(boss->hp / boss->maxhp, 0, 1)), 14 * u, rgba(.85f, .2f, .15f), rgba(0, 0, 0, 0), 5 * u);
      for (int k = 0; k < 2; k++) rectF(x + w * BOSS_PHASE_AT[k] - 1.5f * u, y + 28 * u, 3 * u, 18 * u, rgba(1, .9f, .7f, .9f));
      float bf = boss->hp / std::max(1.0f, boss->maxhp);
      const char* phn = boss->roarT > 0 ? "SHIELDED" : bf < BOSS_PHASE_AT[1] ? "FRENZY" : bf < BOSS_PHASE_AT[0] ? "ENRAGED" : nullptr;
      if (phn) textS(x + w, y + 50 * u, phn, 14 * u, boss->roarT > 0 ? rgba(1, .9f, .5f) : rgba(1, .45f, .25f), 2);
    }
  }
  // prompts
  if (m && g.me.alive && g.deadT <= 0) {
    const char* pr = nullptr; char b[96];
    for (auto& p : g.portals) if (p.zone == g.zone && len2(p.p - g.pos) < 1.6f * 1.6f) {
      snprintf(b, sizeof b, "[G] Enter %s", p.kind == 1 ? "the Realm" : DUNGEON_NAME[p.dtype % NDUNGEON]); pr = b;
    }
    if (m->kind == Z_HAVEN) for (auto& p : m->props) if (len2(p.p - g.pos) < 2.2f * 2.2f) {
      if (p.kind == PR_GATE) pr = "[G] Enter the Realm";
      if (p.kind == PR_VAULT && !g.vaultOpen) pr = "[G] Open vault";
      if (p.kind == PR_STATUE && !g.shopOpen) { snprintf(b, sizeof b, "[G] Spend fame (%d)", (int)g.sv.fameBank); pr = b; }
      if (p.kind == PR_BOOK && !g.bookOpen) pr = "[G] Read the Compendium";
      if (p.kind == PR_POTVAULT && !g.potOpen) pr = "[G] Open potion vault";
      if (p.kind == PR_BOARD && !g.boardOpen) pr = "[G] Read the bounty board";
    }
    if (pr) {
      float w = textW(pr, 20 * u) + 30 * u;
      panel(VIEWW * 0.5f - w * 0.5f, g_H * 0.68f, w, 34 * u, rgba(0, 0, 0, .6f), rgba(.6f, .5f, 1, .6f), 8 * u);
      text(VIEWW * 0.5f, g_H * 0.68f + 6 * u, pr, 20 * u, rgba(1, 1, 1), 1);
    }
  }
  if (g.zoneTitleT > 0) {
    float a = clampf(g.zoneTitleT, 0, 1) * clampf((4 - g.zoneTitleT) * 3, 0, 1);
    textS(VIEWW * 0.5f, g_H * 0.2f, g.zoneTitle, 44 * u, rgba(1, .95f, .85f, a), 1);
    textS(VIEWW * 0.5f, g_H * 0.2f + 54 * u, g.zoneSub, 18 * u, rgba(.85f, .85f, .9f, a), 1);
  }
  if (g.announceT > 0) {
    float a = clampf(g.announceT, 0, 1);
    float w = textW(g.announce, 20 * u) + 40 * u;
    panel(VIEWW * 0.5f - w * 0.5f, g_H * 0.12f - 6 * u + 60 * u, w, 36 * u, rgba(.05f, .04f, .08f, .75f * a), rgba(1, .7f, .3f, .7f * a), 8 * u);
    text(VIEWW * 0.5f, g_H * 0.12f + 60 * u, g.announce, 20 * u, rgba(1, .85f, .5f, a), 1);
  }
  // legendary drop: flash, banner, the item's name
  if (g.legendT > 0) {
    float age = 5 - g.legendT, a = clampf(g.legendT, 0, 1);
    if (age < 0.4f) rectF(0, 0, VIEWW, g_H, rgba(1, .85f, .4f, (0.4f - age) * 0.9f));
    float pop = age < 0.25f ? 0.6f + age * 1.6f : 1.0f;
    Col gc = legendGlow(t);
    float y = g_H * 0.3f;
    softS(VIEWW * 0.5f, y + 40 * u, 380 * u, withA(gc, 0.25f * a));
    for (int k = 0; k < 10; k++) {
      float ang = t * 0.6f + k * PI / 5;
      capS(VIEWW * 0.5f, y + 40 * u, VIEWW * 0.5f + cosf(ang) * 330 * u, y + 40 * u + sinf(ang) * 140 * u, 6 * u, withA(gc, 0.12f * a), 0, true);
    }
    text(VIEWW * 0.5f + 4 * u, y + 4 * u, "LEGENDARY!", 70 * u * pop, rgba(0, 0, 0, .6f * a), 1, 0, 0.1f);
    text(VIEWW * 0.5f, y, "LEGENDARY!", 70 * u * pop, withA(gc, a), 1, 0.4f, 0.08f);
    textS(VIEWW * 0.5f, y + 84 * u, g.legendName, 30 * u, rgba(1, .95f, .8f, a), 1);
  }
  // feat unlocked: a gold plaque sliding down from the top
  if (g.featT > 0) {
    float age = 4.5f - g.featT, a = clampf(g.featT, 0, 1), drop = std::min(1.0f, age * 5);
    char b[128]; snprintf(b, sizeof b, "%s: %s   +%d fame", g.featKind, g.featName, g.featFame);
    float w = std::max(textW(b, 22 * u), textW(g.featDesc, 15 * u)) + 50 * u, h = 64 * u;
    float x = VIEWW * 0.5f - w * 0.5f, y = -h + drop * (h + 70 * u);
    softS(VIEWW * 0.5f, y + h * 0.5f, w * 0.6f, rgba(1, .75f, .3f, .25f * a));
    panel(x, y, w, h, rgba(.1f, .07f, .03f, .92f * a), withA(legendGlow(t), a), 10 * u);
    text(VIEWW * 0.5f, y + 9 * u, b, 22 * u, rgba(1, .87f, .45f, a), 1);
    text(VIEWW * 0.5f, y + 38 * u, g.featDesc, 15 * u, rgba(.9f, .85f, .75f, a), 1);
  }
  if (g.netMsgT > 0) textS(16 * u, g_H - 34 * u, g.netMsg, 16 * u, rgba(.7f, 1, .8f, clampf(g.netMsgT, 0, 1)));
  float ty0 = 14 * u;
  if (g.net == NET_HOST) {
    int n = 0; for (int i = 1; i < MAXP; i++) if (g.rp[i].on) n++;
    char b[96]; snprintf(b, sizeof b, "HOSTING  %d friend%s connected", n, n == 1 ? "" : "s");
    textS(16 * u, ty0, b, 15 * u, rgba(.6f, 1, .7f, .8f)); ty0 += 22 * u;
  } else if (g.net == NET_CLIENT) { textS(16 * u, ty0, g.connected ? "ONLINE" : "Connecting...", 15 * u, rgba(.6f, .8f, 1, .8f)); ty0 += 22 * u; }
  if (g.autofire) { textS(16 * u, ty0, "AUTOFIRE  [I]", 15 * u, rgba(1, .85f, .4f, .75f + .25f * sinf(t * 4))); ty0 += 24 * u; }
  // bounty tracker
  for (int k = 0; k < 3; k++) {
    const Bounty& B = g.sv.bounty[k];
    if (!B.need) continue;
    char bt[128], line[160]; bountyText(B, bt, sizeof bt);
    if (B.done) snprintf(line, sizeof line, "[done] %s - claim at the board", bt);
    else snprintf(line, sizeof line, "%s  %d/%d", bt, B.have, B.need);
    textS(16 * u, ty0, line, 13 * u, B.done ? rgba(1, .82f, .35f, .95f) : rgba(.9f, .85f, .75f, .7f));
    ty0 += 18 * u;
  }
  if (g.deadT > 0) {
    textS(VIEWW * 0.5f, g_H * 0.4f, "You were slain", 48 * u, rgba(1, .4f, .35f, clampf(g.deadT, 0, 1)), 1);
    drawRecap(VIEWW * 0.5f, g_H * 0.4f + 64 * u, clampf(g.deadT, 0, 1));
  }
  if (g.net == NET_CLIENT && !g.connected) {
    char b[96]; snprintf(b, sizeof b, "Connecting to %s ...", g.joinIp);
    textS(VIEWW * 0.5f, g_H * 0.45f, b, 26 * u, rgba(1, 1, 1), 1);
  }
  if (g.showMap) drawFullMap();

  // ---- side panel ----
  float PW = panelW(), x0 = VIEWW, pad = 12 * u;
  rectF(x0, 0, PW, g_H, rgba(.08f, .08f, .11f));
  rectF(x0, 0, 2 * u, g_H, rgba(.25f, .22f, .35f));
  float x = x0 + pad, w = PW - pad * 2, y = pad;
  drawMinimap(x, y, w, w * 0.72f);
  y += w * 0.72f + 10 * u;
  const ClassDef& cd = CLASSES[g.me.cls];
  char b[128];
  snprintf(b, sizeof b, "%s", g.me.name);
  text(x, y, b, 20 * u, rgba(1, 1, 1));
  snprintf(b, sizeof b, "Lv %d %s%s", g.me.level, cd.name, g.me.hardcore ? "  HC" : "");
  text(x + w, y + 3 * u, b, 16 * u, g.me.hardcore ? rgba(1, .5f, .4f) : rgba(.75f, .75f, .8f), 2);
  y += 28 * u;
  if (g.me.level < MAXLV) { snprintf(b, sizeof b, "XP %d / %d", g.me.xp, xpNeed(g.me.level)); bar(x, y, w, 16 * u, g.me.xp / (float)xpNeed(g.me.level), rgba(.3f, .7f, .3f), b); }
  else { snprintf(b, sizeof b, "Fame %d", (int)g.me.fame); bar(x, y, w, 16 * u, 1, rgba(.75f, .5f, .15f), b); }
  y += 20 * u;
  snprintf(b, sizeof b, "%d / %d", (int)ceilf(g.me.hp), (int)maxHp()); bar(x, y, w, 20 * u, g.me.hp / maxHp(), rgba(.8f, .2f, .22f), b); y += 24 * u;
  snprintf(b, sizeof b, "%d / %d", (int)g.me.mp, (int)maxMp()); bar(x, y, w, 20 * u, g.me.mp / std::max(1.0f, maxMp()), rgba(.2f, .4f, .9f), b); y += 28 * u;
  // stats
  for (int s2 = S_ATT; s2 < NSTAT; s2++) {
    int col = (s2 - S_ATT) % 2, row = (s2 - S_ATT) / 2;
    float sx = x + col * w * 0.5f, sy = y + row * 22 * u;
    int bonus = g.st[s2] - g.me.base[s2];
    bool maxed = g.me.base[s2] >= cd.cap[s2];
    text(sx, sy, STATN[s2], 16 * u, rgba(.65f, .65f, .7f));
    snprintf(b, sizeof b, "%d", g.st[s2]);
    text(sx + 46 * u, sy, b, 16 * u, maxed ? rgba(1, .8f, .3f) : rgba(1, 1, 1));
    if (bonus) { snprintf(b, sizeof b, "(%+d)", bonus); text(sx + 84 * u, sy, b, 14 * u, bonus > 0 ? rgba(.5f, 1, .55f) : rgba(1, .5f, .4f)); }
  }
  y += 3 * 22 * u + 8 * u;
  float gap = 6 * u, sz = (w - gap * 3) / 4;
  bool shift = in.shift;
  // equipment
  for (int k = 0; k < 4; k++) {
    SlotHit h = slot(in, x + k * (sz + gap), y, sz, g.me.eq[k], "Click: unequip", rgba(.45f, .4f, .2f));
    if (h.click) unequip(k);
  }
  y += sz + gap;
  // inventory
  for (int k = 0; k < INV_N; k++) {
    float sx = x + (k % 4) * (sz + gap), sy = y + (k / 4) * (sz + gap);
    const char* hint = g.vaultOpen ? "Click: store in vault   Right-click: drop" : g.me.pet.has ? "Click: use   Right-click: drop   Shift+click: feed pet" : "Click: use/equip   Right-click: drop";
    SlotHit h = slot(in, sx, sy, sz, g.me.inv[k], hint);
    char nb[4]; snprintf(nb, sizeof nb, "%d", k + 1);
    text(sx + 4 * u, sy + 2 * u, nb, 11 * u, rgba(.5f, .5f, .55f));
    if (h.click) { if (shift && g.me.pet.has) feedPet(k); else useInv(k); }
    if (h.rclick) dropInv(k);
  }
  y += 2 * (sz + gap);
  // potions + pet
  {
    float pw = sz * 0.9f;
    Item hp = makeStarter(K_HPPOT, 0), mp = makeStarter(K_MPPOT, 0);
    panel(x, y, pw * 1.6f, pw * 0.7f, rgba(.13f, .13f, .18f), rgba(.4f, .2f, .2f), 6 * u);
    drawItemIcon(hp, x + pw * 0.35f, y + pw * 0.35f, pw * 0.55f);
    snprintf(b, sizeof b, "%d  [F]", g.me.hpPots); text(x + pw * 0.7f, y + pw * 0.35f - 9 * u, b, 16 * u, rgba(1, .7f, .7f));
    if (inRect(in.mouse, x, y, pw * 1.6f, pw * 0.7f) && in.lClick) drinkHp();
    float x2 = x + pw * 1.6f + gap;
    panel(x2, y, pw * 1.6f, pw * 0.7f, rgba(.13f, .13f, .18f), rgba(.2f, .25f, .45f), 6 * u);
    drawItemIcon(mp, x2 + pw * 0.35f, y + pw * 0.35f, pw * 0.55f);
    snprintf(b, sizeof b, "%d  [V]", g.me.mpPots); text(x2 + pw * 0.7f, y + pw * 0.35f - 9 * u, b, 16 * u, rgba(.7f, .8f, 1));
    if (inRect(in.mouse, x2, y, pw * 1.6f, pw * 0.7f) && in.lClick) drinkMp();
    float x3 = x2 + pw * 1.6f + gap, w3 = x + w - x3;
    panel(x3, y, w3, pw * 0.7f, rgba(.13f, .13f, .18f), g.me.pet.has ? withA(RCOL[g.me.pet.rar], 0.7f) : rgba(.3f, .3f, .38f), 6 * u);
    if (g.me.pet.has) {
      Pet& p = g.me.pet;
      drawPet(v2(x3 + 16 * u, y + pw * 0.42f), p.species, 40 * u, t);
      snprintf(b, sizeof b, "%s Lv%d", PET_N[p.species], p.level);
      text(x3 + 32 * u, y + 4 * u, b, 13 * u, PET_COL[p.species]);
      float f = p.level >= PET_MAXLV[p.rar] ? 1 : p.xp / petXpNeed(p.level);
      rectF(x3 + 32 * u, y + pw * 0.7f - 12 * u, w3 - 40 * u, 5 * u, rgba(0, 0, 0, .6f));
      rectF(x3 + 32 * u, y + pw * 0.7f - 12 * u, (w3 - 40 * u) * f, 5 * u, PET_COL[p.species]);
      // pet skill [C]: a key badge that fills back up as the cooldown runs out
      int rk = petSkillRank();
      float bs = 20 * u, bx = x3 + w3 - bs - 4 * u, by = y + 3 * u;
      float cdf = rk ? clampf(g.petSkT / petSkillCD(), 0, 1) : 1;
      panel(bx, by, bs, bs, rk && cdf <= 0 ? withA(PET_COL[p.species], 0.35f) : rgba(.08f, .08f, .1f), rk ? PET_COL[p.species] : rgba(.35f, .35f, .4f), 4 * u);
      if (rk && cdf > 0) rectF(bx, by, bs, bs * cdf, rgba(0, 0, 0, .55f));
      text(bx + bs * 0.5f, by + 2 * u, "C", 14 * u, rk ? (cdf <= 0 ? rgba(1, 1, 1) : rgba(.6f, .6f, .65f)) : rgba(.4f, .4f, .45f), 1);
      if (inRect(in.mouse, x3, y, w3, pw * 0.7f)) {
        if (in.lClick) usePetSkill();
        char l1[64], l2[96];
        if (rk) snprintf(l1, sizeof l1, "[C] %s  (rank %d, %ds)", PET_SKILL_N[p.species], rk, (int)(petSkillCD() + 0.5f));
        else snprintf(l1, sizeof l1, "[C] %s  (unlocks at pet level 10)", PET_SKILL_N[p.species]);
        snprintf(l2, sizeof l2, "%s Stronger at pet level 30 and 60.", PET_SKILL_D[p.species]);
        float tw = std::max(textW(l1, 15 * u), textW(l2, 13 * u)) + 20 * u;
        float tx = std::min(in.mouse.x, g_W - tw - 4 * u) , ty = y - 58 * u;
        tx = std::max(4 * u, tx - tw);
        panel(tx, ty, tw, 50 * u, rgba(.07f, .07f, .1f, .96f), PET_COL[p.species], 6 * u);
        text(tx + 10 * u, ty + 6 * u, l1, 15 * u, PET_COL[p.species]);
        text(tx + 10 * u, ty + 28 * u, l2, 13 * u, rgba(.85f, .85f, .9f));
      }
    } else text(x3 + w3 * 0.5f, y + pw * 0.35f - 8 * u, "no pet", 13 * u, rgba(.5f, .5f, .55f), 1);
  }
  y += sz * 0.9f * 0.7f + 12 * u;
  // loot bag under you
  Bag* bag = bagUnderMe();
  if (bag) {
    text(x, y, bag->grave ? "Your grave" : "Loot", 16 * u, rgba(1, .9f, .6f));
    if (button(in, x + w - 120 * u, y - 4 * u, 120 * u, 24 * u, "Take all [X]")) takeAllFromBag(bag);
    y += 26 * u;
    for (int k = 0; k < 8; k++) {
      float sx = x + (k % 4) * (sz + gap), sy = y + (k / 4) * (sz + gap);
      SlotHit h = slot(in, sx, sy, sz, bag->it[k], "Click: take", rgba(.4f, .35f, .2f));
      if (h.click) { pickFromBag(bag, k); break; }
    }
  } else {
    float ty = std::max(y, g_H - 142 * u);
    float ty2 = std::max(y, g_H - 164 * u);
    ty = ty2;
    const char* help[] = {"WASD move   Mouse aim   LMB shoot", "Q / E rotate view   Z reset", "I autofire   Space ability", "F / V potions   G interact", "X take all loot   R Haven", "C pet skill   M map   Esc menu"};
    for (int k = 0; k < 6; k++) text(x, ty + k * 22 * u, help[k], 14 * u, rgba(.5f, .5f, .58f));
  }
  // vault window
  if (g.vaultOpen) {
    float vs = 58 * u, vg = 6 * u, cols = 6, rows = VAULT_N / 6;
    float vw = cols * vs + (cols - 1) * vg + 40 * u, vh = rows * vs + (rows - 1) * vg + 90 * u;
    float vx = (VIEWW - vw) * 0.5f, vy = (g_H - vh) * 0.5f;
    panel(vx, vy, vw, vh, rgba(.07f, .07f, .1f, .96f), rgba(.95f, .75f, .3f), 10 * u);
    text(vx + vw * 0.5f, vy + 14 * u, "Vault", 26 * u, rgba(1, .85f, .5f), 1);
    if (button(in, vx + 20 * u, vy + 12 * u, 90 * u, 30 * u, "Sort")) sortVault();
    if (button(in, vx + vw - 150 * u, vy + 12 * u, 130 * u, 30 * u, "Deposit all")) depositAll();
    text(vx + vw * 0.5f, vy + vh - 32 * u, "Click items to move them between vault and inventory. Vault items survive death.", 13 * u, rgba(.65f, .65f, .7f), 1);
    for (int k = 0; k < VAULT_N; k++) {
      float sx = vx + 20 * u + (k % 6) * (vs + vg), sy = vy + 52 * u + (k / 6) * (vs + vg);
      SlotHit h = slot(in, sx, sy, vs, g.sv.vault[k], "Click: take", rgba(.4f, .35f, .2f));
      if (h.click) takeVault(k);
    }
  }
  if (g.shopOpen) drawShop(in);
  if (g.bookOpen) drawBook(in);
  if (g.potOpen) drawPotVault(in);
  if (g.boardOpen) drawBoard(in);
  if (g_tipItem && g_tipItem->kind) drawTooltip(*g_tipItem, g_tipX, g_tipY, g_tipHint);
}

// ---------------- cursor ----------------
static void drawCursor(V2 m) {
  VL = &VO;
  float u = US();
  if (g.state == ST_PLAY && m.x < viewW() && !g.paused && !g.vaultOpen && !g.shopOpen && !g.bookOpen && !g.potOpen && !g.boardOpen) {
    // pixel crosshair
    float p = 2.5f * u;
    Col k = rgba(0, 0, 0, .6f), w = g.autofire ? rgba(1, .85f, .4f) : rgba(1, 1, 1);
    for (int i = 0; i < 4; i++) {
      float dx = (i == 0 ? 1.f : i == 1 ? -1.f : 0.f), dy = (i == 2 ? 1.f : i == 3 ? -1.f : 0.f);
      rectF(m.x + dx * p * 2.5f - p * 0.75f - 1, m.y + dy * p * 2.5f - p * 0.75f - 1, p * 1.5f + 2, p * 1.5f + 2, k);
      rectF(m.x + dx * p * 2.5f - p * 0.75f, m.y + dy * p * 2.5f - p * 0.75f, p * 1.5f, p * 1.5f, w);
    }
    rectF(m.x - p * 0.5f, m.y - p * 0.5f, p, p, w);
  } else {
    tri(m.x, m.y, m.x + 14 * u, m.y + 10 * u, m.x + 5 * u, m.y + 16 * u, rgba(0, 0, 0, .6f));
    tri(m.x, m.y, m.x + 12 * u, m.y + 9 * u, m.x + 4 * u, m.y + 13 * u, rgba(1, 1, 1));
  }
}
