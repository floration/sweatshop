// Drawing: tiles, decorations, characters, monsters, bullets, and all of the UI (side panel, tooltips, menus).
// UI is immediate mode: the functions that draw a button or slot also report clicks on it.
#pragma once
#include "game.h"

static float TS = 60;           // tile size in px this frame
static V2 CAM = {0, 0};         // world point at the centre of the view
static float VIEWW = 1200;      // width of the world view (the side panel covers the rest)
static inline V2 w2s(V2 p) { return v2(VIEWW * 0.5f + (p.x - CAM.x) * TS, g_H * 0.5f + (p.y - CAM.y) * TS); }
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

// ---------------- tiles ----------------
static Col biomeLeaf(const Map& m, int x, int y) {
  int b = m.biome(x, y);
  float v = hashf(x, y, 31) * 0.08f;
  if (b == B_FOREST) return rgba(.12f + v, .32f + v, .14f);
  if (b == B_MARSH) return rgba(.25f + v, .33f + v, .18f);
  return rgba(.2f + v, .5f + v, .2f);
}
static void drawFlatDeco(const Map& m, int x, int y, int dc, float cx, float cy, float s) {
  uint32_t h = hash3(x, y, 77);
  float ox = ((h & 255) / 255.0f - 0.5f) * 0.4f * s, oy = (((h >> 8) & 255) / 255.0f - 0.5f) * 0.4f * s;
  cx += ox; cy += oy;
  switch (dc) {
    case D_FLOWER: {
      static const Col FC[5] = {rgba(1, .9f, .3f), rgba(1, .5f, .6f), rgba(.7f, .6f, 1), rgba(1, 1, 1), rgba(1, .55f, .25f)};
      Col c = FC[(h >> 16) % 5];
      for (int k = 0; k < 3; k++) { float a = k * 2.1f + (h & 7); discS(cx + cosf(a) * s * 0.12f, cy + sinf(a) * s * 0.1f, s * 0.045f, c); }
      break;
    }
    case D_TUFT: {
      Col c = mulc(tileColor(m, m.tile(x, y), x, y), 0.78f);
      for (int k = -1; k <= 1; k++) capS(cx + k * s * 0.07f, cy, cx + k * s * 0.11f, cy - s * 0.13f, s * 0.02f, c);
      break;
    }
    case D_REED:
      for (int k = -1; k <= 1; k++) {
        capS(cx + k * s * 0.08f, cy + s * 0.1f, cx + k * s * 0.1f, cy - s * 0.25f, s * 0.022f, rgba(.42f, .5f, .25f));
        capS(cx + k * s * 0.1f, cy - s * 0.22f, cx + k * s * 0.1f, cy - s * 0.32f, s * 0.035f, rgba(.45f, .3f, .18f));
      }
      break;
    case D_PEBBLE: discS(cx, cy, s * 0.06f, mulc(tileColor(m, m.tile(x, y), x, y), 0.7f)); break;
    case D_BONES:
      capS(cx - s * 0.15f, cy - s * 0.05f, cx + s * 0.15f, cy + s * 0.05f, s * 0.025f, rgba(.9f, .88f, .8f));
      capS(cx - s * 0.1f, cy + s * 0.1f, cx + s * 0.12f, cy - s * 0.08f, s * 0.025f, rgba(.85f, .83f, .75f));
      discS(cx + s * 0.18f, cy - s * 0.1f, s * 0.06f, rgba(.9f, .88f, .8f));
      break;
    case D_BUSH: {
      Col c = biomeLeaf(m, x, y);
      discS(cx, cy, s * 0.22f, mulc(c, 0.8f)); discS(cx - s * 0.06f, cy - s * 0.05f, s * 0.14f, mixc(c, rgba(.6f, .9f, .4f), 0.25f));
      break;
    }
  }
}
static void drawTallDeco(const Map& m, int x, int y, int dc, float cx, float cy, float s) {
  uint32_t h = hash3(x, y, 91);
  float j = ((h & 255) / 255.0f - 0.5f) * 0.16f * s;
  cx += j;
  float sc = 0.9f + ((h >> 8) & 255) / 255.0f * 0.25f;
  switch (dc) {
    case D_TREE: {
      Col c = biomeLeaf(m, x, y);
      softS(cx, cy + s * 0.28f, s * 0.5f * sc, rgba(0, 0, 0, .35f), false, 0.45f);
      capS(cx, cy + s * 0.25f, cx, cy - s * 0.05f, s * 0.08f, rgba(.4f, .28f, .18f));
      discS(cx, cy - s * 0.3f * sc, s * 0.42f * sc, mulc(c, 0.85f));
      discS(cx - s * 0.1f, cy - s * 0.4f * sc, s * 0.28f * sc, c);
      discS(cx - s * 0.16f, cy - s * 0.48f * sc, s * 0.12f * sc, mixc(c, rgba(.8f, 1, .6f), 0.3f));
      break;
    }
    case D_PINE: {
      softS(cx, cy + s * 0.28f, s * 0.45f, rgba(0, 0, 0, .35f), false, 0.45f);
      capS(cx, cy + s * 0.25f, cx, cy, s * 0.07f, rgba(.35f, .25f, .18f));
      Col c = rgba(.13f, .32f, .26f), sn = rgba(.92f, .95f, 1);
      for (int k = 0; k < 3; k++) {
        float yb = cy + s * (0.1f - k * 0.27f) * sc, w = s * (0.42f - k * 0.1f) * sc, ht = s * 0.45f * sc;
        tri(cx - w, yb, cx + w, yb, cx, yb - ht, mulc(c, 1 + k * 0.12f));
        tri(cx - w * 0.35f, yb - ht * 0.65f, cx + w * 0.35f, yb - ht * 0.65f, cx, yb - ht, sn);
      }
      break;
    }
    case D_PALM: {
      softS(cx, cy + s * 0.28f, s * 0.4f, rgba(0, 0, 0, .3f), false, 0.45f);
      float tx = cx + s * 0.15f, ty = cy - s * 0.55f;
      capS(cx, cy + s * 0.25f, cx + s * 0.08f, cy - s * 0.2f, s * 0.07f, rgba(.55f, .4f, .25f));
      capS(cx + s * 0.08f, cy - s * 0.2f, tx, ty, s * 0.06f, rgba(.6f, .45f, .28f));
      for (int k = 0; k < 6; k++) { float a = k * PI / 3 + 0.3f; capS(tx, ty, tx + cosf(a) * s * 0.4f, ty + sinf(a) * s * 0.22f + s * 0.05f, s * 0.05f, rgba(.25f, .6f, .25f)); }
      break;
    }
    case D_ROCK: {
      Col c = m.biome(x, y) == B_BAD ? rgba(.55f, .33f, .25f) : m.biome(x, y) == B_ASH ? rgba(.22f, .2f, .22f) : rgba(.5f, .5f, .52f);
      softS(cx, cy + s * 0.2f, s * 0.45f, rgba(0, 0, 0, .3f), false, 0.45f);
      discS(cx, cy, s * 0.36f * sc, mulc(c, 0.8f)); discS(cx - s * 0.06f, cy - s * 0.08f, s * 0.26f * sc, c);
      discS(cx - s * 0.12f, cy - s * 0.15f, s * 0.08f, mixc(c, rgba(1, 1, 1), 0.3f));
      break;
    }
    case D_CACTUS: {
      Col c = rgba(.3f, .6f, .3f);
      softS(cx, cy + s * 0.25f, s * 0.35f, rgba(0, 0, 0, .3f), false, 0.45f);
      capS(cx, cy + s * 0.2f, cx, cy - s * 0.45f, s * 0.11f, c);
      capS(cx - s * 0.22f, cy - s * 0.1f, cx - s * 0.22f, cy - s * 0.3f, s * 0.06f, c); capS(cx - s * 0.22f, cy - s * 0.1f, cx, cy - s * 0.1f, s * 0.06f, c);
      capS(cx + s * 0.2f, cy - s * 0.2f, cx + s * 0.2f, cy - s * 0.38f, s * 0.06f, c); capS(cx + s * 0.2f, cy - s * 0.2f, cx, cy - s * 0.2f, s * 0.06f, c);
      capS(cx - s * 0.03f, cy - s * 0.4f, cx - s * 0.03f, cy, s * 0.03f, mixc(c, rgba(1, 1, 1), 0.25f));
      break;
    }
    case D_DEAD: {
      Col c = rgba(.32f, .25f, .2f);
      softS(cx, cy + s * 0.25f, s * 0.35f, rgba(0, 0, 0, .3f), false, 0.45f);
      capS(cx, cy + s * 0.25f, cx, cy - s * 0.4f, s * 0.07f, c);
      capS(cx, cy - s * 0.1f, cx - s * 0.3f, cy - s * 0.4f, s * 0.04f, c); capS(cx, cy - s * 0.25f, cx + s * 0.28f, cy - s * 0.55f, s * 0.04f, c);
      capS(cx - s * 0.2f, cy - s * 0.3f, cx - s * 0.32f, cy - s * 0.3f, s * 0.03f, c);
      break;
    }
    case D_ICE: {
      softS(cx, cy + s * 0.2f, s * 0.4f, rgba(.2f, .4f, .6f, .3f), false, 0.45f);
      Col c = rgba(.6f, .85f, 1, .9f);
      tri(cx - s * 0.2f, cy + s * 0.2f, cx + s * 0.05f, cy + s * 0.2f, cx - s * 0.1f, cy - s * 0.55f, c);
      tri(cx, cy + s * 0.2f, cx + s * 0.25f, cy + s * 0.2f, cx + s * 0.15f, cy - s * 0.35f, mulc(c, 0.85f));
      softS(cx - s * 0.05f, cy - s * 0.15f, s * 0.4f, rgba(.4f, .7f, 1, .25f));
      break;
    }
    case D_SPIRE: {
      Col c = m.biome(x, y) == B_ASH ? rgba(.16f, .12f, .18f) : rgba(.55f, .32f, .24f);
      softS(cx, cy + s * 0.22f, s * 0.4f, rgba(0, 0, 0, .35f), false, 0.45f);
      tri(cx - s * 0.3f, cy + s * 0.25f, cx + s * 0.3f, cy + s * 0.25f, cx + s * 0.03f, cy - s * 0.85f * sc, c);
      tri(cx - s * 0.05f, cy + s * 0.25f, cx + s * 0.3f, cy + s * 0.25f, cx + s * 0.03f, cy - s * 0.85f * sc, mulc(c, 1.4f));
      if (m.biome(x, y) == B_ASH) softS(cx, cy, s * 0.5f, rgba(.8f, .3f, .9f, .12f));
      break;
    }
    case D_PILLAR: {
      Col c = m.kind == Z_HAVEN ? rgba(.82f, .78f, .7f) : mulc(tileColor(m, T_FLOOR, x, y), 1.5f);
      softS(cx, cy + s * 0.3f, s * 0.5f, rgba(0, 0, 0, .4f), false, 0.45f);
      rectF(cx - s * 0.3f, cy - s * 0.7f, s * 0.6f, s * 0.95f, mulc(c, 0.8f));
      rectF(cx - s * 0.3f, cy - s * 0.7f, s * 0.15f, s * 0.95f, c);
      rectF(cx - s * 0.36f, cy - s * 0.8f, s * 0.72f, s * 0.14f, mixc(c, rgba(1, 1, 1), 0.2f));
      rectF(cx - s * 0.36f, cy + s * 0.18f, s * 0.72f, s * 0.1f, mulc(c, 0.7f));
      break;
    }
  }
}

static void drawGround(const Map& m, float vx0, float vw, bool title = false) {
  float s = TS;
  int x0 = (int)floorf(CAM.x - (vw * 0.5f) / s) - 1, x1 = (int)floorf(CAM.x + (vw * 0.5f) / s) + 1;
  int y0 = (int)floorf(CAM.y - (g_H * 0.5f) / s) - 1, y1 = (int)floorf(CAM.y + (g_H * 0.5f) / s) + 2;
  float t = (float)g.time;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      int tt = m.tile(x, y);
      if (tt == T_VOID) continue;
      V2 sp = w2s(v2((float)x, (float)y));
      if (tt == T_WALL) { rectF(sp.x, sp.y, s + 1, s + 1, mulc(tileColor(m, tt, x, y), 0.7f)); continue; }
      Col c = tileColor(m, tt, x, y);
      if (tt == T_LAVA) c = mixc(c, rgba(1, .8f, .3f), 0.25f + 0.25f * sinf(t * 2 + x * 0.7f + y * 0.5f));
      rectF(sp.x, sp.y, s + 1, s + 1, c);
      if (tt == T_WATER || tt == T_DEEP) {
        if (hashf(x, y, 7) < 0.35f) {
          float ph = t * 1.3f + hashf(x, y, 8) * 6.28f;
          float wy = sp.y + s * (0.3f + 0.4f * hashf(x, y, 9)), wx = sp.x + s * (0.2f + 0.3f * hashf(x, y, 10)) + sinf(ph) * s * 0.1f;
          capS(wx, wy, wx + s * 0.3f, wy, s * 0.025f, rgba(1, 1, 1, 0.12f + 0.08f * sinf(ph)));
        }
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (auto& d : D4) {
          int nt = m.tile(x + d[0], y + d[1]);
          if (nt == T_WATER || nt == T_DEEP || nt == T_VOID) continue;
          float fa = 0.35f + 0.15f * sinf(t * 2 + x + y);
          float ax = sp.x + (d[0] > 0 ? s : 0), ay = sp.y + (d[1] > 0 ? s : 0);
          float bx = ax + (d[1] != 0 ? s : 0), by = ay + (d[0] != 0 ? s : 0);
          float ix = -d[0] * s * 0.08f, iy = -d[1] * s * 0.08f;
          capS(ax + ix, ay + iy, bx + ix, by + iy, s * 0.06f, rgba(.9f, .97f, 1, fa));
        }
        if (tt == T_WATER && m.tile(x, y) == T_WATER) {}
      }
      if (tt == T_LAVA && ((x + y) & 1)) softS(sp.x + s * 0.5f, sp.y + s * 0.5f, s * 1.1f, rgba(1, .4f, .1f, 0.18f));
      if (tt == T_DEEP) rectF(sp.x, sp.y, s + 1, s + 1, rgba(0, 0, .05f, 0.25f));
      int dc = m.deco(x, y);
      if (dc && !decoBlocks(dc)) drawFlatDeco(m, x, y, dc, sp.x + s * 0.5f, sp.y + s * 0.5f, s);
    }
  // walls: raised blocks with a front face
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      if (m.tile(x, y) != T_WALL) continue;
      bool nearFloor = false;
      for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int nt = m.tile(x + dx, y + dy); if (nt != T_WALL && nt != T_VOID) nearFloor = true; }
      V2 sp = w2s(v2((float)x, (float)y));
      Col c = tileColor(m, T_WALL, x, y);
      if (!nearFloor) { rectF(sp.x, sp.y - s * 0.35f, s + 1, s + 1, mulc(c, 0.55f)); continue; }
      int below = m.tile(x, y + 1);
      if (below != T_WALL && below != T_VOID) rectF(sp.x, sp.y + s * 0.65f, s + 1, s * 0.35f + 1, mulc(c, 0.55f));
      rectF(sp.x, sp.y - s * 0.35f, s + 1, s + 1, c);
      rectF(sp.x, sp.y - s * 0.35f, s + 1, s * 0.08f, mixc(c, rgba(1, 1, 1), 0.15f));
    }
  (void)vx0; (void)title;
}

// ---------------- characters ----------------
static void drawWeapon(int sub, V2 hand, float aim, float s, Col wc, float al) {
  V2 d = angv(aim), n = v2(-d.y, d.x);
  Col wood = withA(rgba(.45f, .32f, .2f), al), metal = withA(wc, al);
  switch (sub) {
    case WT_SWORD:
      capS(hand.x, hand.y, hand.x + d.x * s * 0.5f, hand.y + d.y * s * 0.5f, s * 0.04f, metal);
      capS(hand.x + n.x * s * 0.1f + d.x * s * 0.08f, hand.y + n.y * s * 0.1f + d.y * s * 0.08f, hand.x - n.x * s * 0.1f + d.x * s * 0.08f, hand.y - n.y * s * 0.1f + d.y * s * 0.08f, s * 0.025f, withA(rgba(.7f, .55f, .25f), al));
      break;
    case WT_BOW: {
      float a = aim;
      arcS(hand.x - d.x * s * 0.05f, hand.y - d.y * s * 0.05f, s * 0.28f, a - 1.1f, a + 1.1f, s * 0.05f, wood);
      V2 e1 = hand + angv(a - 1.1f) * (s * 0.28f) - d * (s * 0.05f), e2 = hand + angv(a + 1.1f) * (s * 0.28f) - d * (s * 0.05f);
      capS(e1.x, e1.y, e2.x, e2.y, s * 0.008f, withA(rgba(1, 1, 1, .7f), al));
      capS(hand.x, hand.y, hand.x + d.x * s * 0.3f, hand.y + d.y * s * 0.3f, s * 0.015f, metal);
      break;
    }
    case WT_STAFF:
      capS(hand.x - d.x * s * 0.25f, hand.y - d.y * s * 0.25f, hand.x + d.x * s * 0.5f, hand.y + d.y * s * 0.5f, s * 0.035f, wood);
      discS(hand.x + d.x * s * 0.55f, hand.y + d.y * s * 0.55f, s * 0.08f, metal, s * 0.08f);
      break;
    case WT_DAGGER:
      capS(hand.x, hand.y, hand.x + d.x * s * 0.3f, hand.y + d.y * s * 0.3f, s * 0.035f, metal);
      break;
    case WT_WAND:
      capS(hand.x, hand.y, hand.x + d.x * s * 0.35f, hand.y + d.y * s * 0.35f, s * 0.025f, wood);
      discS(hand.x + d.x * s * 0.38f, hand.y + d.y * s * 0.38f, s * 0.05f, metal, s * 0.1f);
      break;
    default: {
      capS(hand.x - d.x * s * 0.1f, hand.y - d.y * s * 0.1f, hand.x + d.x * s * 0.45f, hand.y + d.y * s * 0.45f, s * 0.035f, wood);
      V2 hc = hand + d * (s * 0.38f) + n * (s * 0.08f);
      discS(hc.x, hc.y, s * 0.13f, metal);
      discS(hc.x - n.x * s * 0.06f, hc.y - n.y * s * 0.06f, s * 0.1f, withA(rgba(0, 0, 0, .25f), al));
      break;
    }
  }
}
static void drawCharacter(V2 sp, int cls, float aim, float s, float al, Col wc, int wsub, float walk, bool hurt) {
  const ClassDef& c = CLASSES[cls];
  float bob = sinf(walk * 12) * s * 0.03f;
  V2 d = angv(aim);
  softS(sp.x, sp.y + s * 0.3f, s * 0.36f, rgba(0, 0, 0, .35f * al), false, 0.45f);
  Col body = withA(hurt ? mixc(c.body, rgba(1, .3f, .3f), 0.6f) : c.body, al), trim = withA(c.trim, al);
  Col skin = withA(rgba(.96f, .8f, .65f), al);
  float y = sp.y + bob;
  bool behind = d.y < -0.3f;
  V2 hand = v2(sp.x + d.x * s * 0.22f, y + s * 0.05f + d.y * s * 0.18f);
  if (behind) drawWeapon(wsub, hand, aim, s, wc, al);
  discS(sp.x - s * 0.1f, y + s * 0.26f, s * 0.07f, withA(rgba(.2f, .16f, .14f), al));
  discS(sp.x + s * 0.1f, y + s * 0.26f, s * 0.07f, withA(rgba(.2f, .16f, .14f), al));
  discS(sp.x, y + s * 0.06f, s * 0.24f, withA(mulc(c.body, 0.7f), al));
  discS(sp.x, y + s * 0.05f, s * 0.21f, body);
  capS(sp.x - s * 0.17f, y + s * 0.04f, sp.x + s * 0.17f, y + s * 0.04f, s * 0.04f, trim);
  discS(sp.x, y - s * 0.2f, s * 0.15f, skin);
  // faces look toward the aim
  if (!behind) {
    float ex = d.x * s * 0.05f;
    discS(sp.x - s * 0.055f + ex, y - s * 0.2f, s * 0.022f, withA(rgba(.15f, .1f, .1f), al));
    discS(sp.x + s * 0.055f + ex, y - s * 0.2f, s * 0.022f, withA(rgba(.15f, .1f, .1f), al));
  }
  switch (cls) {
    case 0:  // knight helm
      arcS(sp.x, y - s * 0.2f, s * 0.15f, PI * 1.05f, PI * 1.95f, s * 0.09f, withA(rgba(.75f, .78f, .85f), al));
      capS(sp.x, y - s * 0.38f, sp.x, y - s * 0.46f, s * 0.03f, trim);
      break;
    case 1: arcS(sp.x, y - s * 0.2f, s * 0.16f, PI * 0.95f, PI * 2.05f, s * 0.1f, body); break;  // hood
    case 2:  // pointed hat
      tri(sp.x - s * 0.22f, y - s * 0.27f, sp.x + s * 0.22f, y - s * 0.27f, sp.x + s * 0.05f, y - s * 0.68f, body);
      capS(sp.x - s * 0.22f, y - s * 0.27f, sp.x + s * 0.22f, y - s * 0.27f, s * 0.03f, trim);
      break;
    case 3: arcS(sp.x, y - s * 0.2f, s * 0.16f, PI * 0.9f, PI * 2.1f, s * 0.1f, withA(rgba(.18f, .18f, .22f), al)); break;
    case 4: ringS(sp.x, y - s * 0.42f, s * 0.12f, s * 0.025f, withA(rgba(1, .85f, .3f), al), s * 0.05f); break;
    case 5:
      capS(sp.x - s * 0.12f, y - s * 0.3f, sp.x - s * 0.24f, y - s * 0.45f, s * 0.035f, withA(rgba(.95f, .92f, .85f), al));
      capS(sp.x + s * 0.12f, y - s * 0.3f, sp.x + s * 0.24f, y - s * 0.45f, s * 0.035f, withA(rgba(.95f, .92f, .85f), al));
      arcS(sp.x, y - s * 0.2f, s * 0.15f, PI * 1.05f, PI * 1.95f, s * 0.07f, withA(rgba(.5f, .45f, .4f), al));
      break;
  }
  if (!behind) drawWeapon(wsub, hand, aim, s, wc, al);
}
static void drawPet(V2 sp, int species, float s, float t) {
  float bob = sinf(t * 5) * s * 0.05f;
  Col c = PET_COL[species % NPET];
  softS(sp.x, sp.y + s * 0.15f, s * 0.2f, rgba(0, 0, 0, .3f), false, 0.45f);
  float y = sp.y - s * 0.1f + bob;
  switch (species) {
    case 0:  // sprite: tiny winged ball
      capS(sp.x - s * 0.15f, y - s * 0.05f + sinf(t * 20) * s * 0.03f, sp.x - s * 0.05f, y, s * 0.05f, withA(rgba(1, 1, 1), 0.6f));
      capS(sp.x + s * 0.15f, y - s * 0.05f + sinf(t * 20) * s * 0.03f, sp.x + s * 0.05f, y, s * 0.05f, withA(rgba(1, 1, 1), 0.6f));
      discS(sp.x, y, s * 0.1f, c, s * 0.1f);
      break;
    case 1: discS(sp.x, y, s * 0.09f, c, s * 0.15f); softS(sp.x, y, s * 0.4f, withA(c, 0.3f)); break;
    case 2:
      discS(sp.x, y + s * 0.03f, s * 0.12f, c);
      discS(sp.x + s * 0.08f, y - s * 0.06f, s * 0.08f, c);
      tri(sp.x + s * 0.02f, y - s * 0.1f, sp.x + s * 0.08f, y - s * 0.12f, sp.x + s * 0.03f, y - s * 0.2f, mulc(c, 0.8f));
      discS(sp.x + s * 0.1f, y - s * 0.07f, s * 0.015f, rgba(0, 0, 0));
      break;
    default:
      discS(sp.x, y, s * 0.11f, c, s * 0.08f);
      tri(sp.x - s * 0.08f, y - s * 0.05f, sp.x + s * 0.08f, y - s * 0.05f, sp.x, y - s * 0.25f - sinf(t * 15) * s * 0.03f, rgba(1, .85f, .3f));
      break;
  }
}

static void drawEnemy(const Enemy& e, float s, float t) {
  const EnemyDef& d = ED[e.type];
  V2 sp = w2s(e.p);
  float R = d.size * s * 0.5f;
  Col c = d.col;
  if (e.flash > 0) c = mixc(c, rgba(1, 1, 1), 0.7f);
  if (e.stun > 0) c = mixc(c, rgba(.5f, .6f, 1), 0.4f);
  Col dk = mulc(c, 0.65f), lt = mixc(c, rgba(1, 1, 1), 0.3f);
  V2 f = angv(e.face);
  float ph = t * 6 + e.id;
  softS(sp.x, sp.y + R * 0.8f, R * 1.3f, rgba(0, 0, 0, .35f), false, 0.4f);
  if (d.boss) softS(sp.x, sp.y, R * 3, withA(d.col, 0.18f + 0.06f * sinf(t * 3)));
  auto eyes = [&](float ex, float ey, float r, float sep) {
    V2 o = f * (r * 0.4f);
    discS(ex - sep, ey, r, rgba(1, 1, 1)); discS(ex + sep, ey, r, rgba(1, 1, 1));
    discS(ex - sep + o.x, ey + o.y, r * 0.5f, rgba(.05f, .05f, .08f)); discS(ex + sep + o.x, ey + o.y, r * 0.5f, rgba(.05f, .05f, .08f));
  };
  switch (d.shape) {
    case SH_BLOB: {
      float sq = 1 + 0.08f * sinf(ph);
      discS(sp.x, sp.y + R * 0.1f, R * sq, dk);
      discS(sp.x, sp.y, R * 0.9f * sq, c);
      discS(sp.x - R * 0.3f, sp.y - R * 0.35f, R * 0.25f, withA(rgba(1, 1, 1), 0.4f));
      eyes(sp.x, sp.y - R * 0.1f, R * 0.2f, R * 0.3f);
      break;
    }
    case SH_CRAB:
      for (int k = -1; k <= 1; k += 2) for (int l = 0; l < 3; l++) capS(sp.x + k * R * 0.5f, sp.y + R * (0.1f + l * 0.2f), sp.x + k * R * 1.1f, sp.y + R * (0.3f + l * 0.25f) + sinf(ph + l) * R * 0.1f, R * 0.07f, dk);
      discS(sp.x, sp.y, R * 0.75f, c);
      discS(sp.x - R * 0.8f, sp.y - R * 0.55f, R * 0.32f, c); discS(sp.x + R * 0.8f, sp.y - R * 0.55f, R * 0.32f, c);
      eyes(sp.x, sp.y - R * 0.35f, R * 0.16f, R * 0.25f);
      break;
    case SH_BIRD: {
      float w = sinf(ph * 2) * R * 0.5f;
      capS(sp.x, sp.y, sp.x - R * 1.4f, sp.y - w, R * 0.22f, lt); capS(sp.x, sp.y, sp.x + R * 1.4f, sp.y - w, R * 0.22f, lt);
      discS(sp.x, sp.y, R * 0.55f, c);
      tri(sp.x + f.x * R * 0.5f - f.y * R * 0.15f, sp.y + f.y * R * 0.5f + f.x * R * 0.15f, sp.x + f.x * R * 0.5f + f.y * R * 0.15f,
          sp.y + f.y * R * 0.5f - f.x * R * 0.15f, sp.x + f.x * R * 0.95f, sp.y + f.y * R * 0.95f, rgba(1, .75f, .2f));
      eyes(sp.x + f.x * R * 0.2f, sp.y + f.y * R * 0.2f - R * 0.1f, R * 0.13f, R * 0.2f);
      break;
    }
    case SH_BEAST: {
      V2 b = sp - f * (R * 0.4f), h = sp + f * (R * 0.55f);
      for (int k = 0; k < 4; k++) { float lx = (k < 2 ? -0.3f : 0.3f) * R, ly = R * 0.5f; discS(sp.x + lx + sinf(ph + k * 1.6f) * R * 0.08f, sp.y + ly, R * 0.15f, dk); }
      capS(b.x, b.y, sp.x + f.x * R * 0.1f, sp.y + f.y * R * 0.1f, R * 0.55f, c);
      discS(h.x, h.y - R * 0.15f, R * 0.4f, lt);
      tri(h.x - R * 0.3f, h.y - R * 0.35f, h.x - R * 0.1f, h.y - R * 0.4f, h.x - R * 0.25f, h.y - R * 0.75f, dk);
      tri(h.x + R * 0.3f, h.y - R * 0.35f, h.x + R * 0.1f, h.y - R * 0.4f, h.x + R * 0.25f, h.y - R * 0.75f, dk);
      eyes(h.x + f.x * R * 0.1f, h.y - R * 0.2f, R * 0.11f, R * 0.15f);
      break;
    }
    case SH_HUMAN: {
      discS(sp.x, sp.y + R * 0.15f, R * 0.62f, dk); discS(sp.x, sp.y + R * 0.1f, R * 0.55f, c);
      discS(sp.x, sp.y - R * 0.5f, R * 0.38f, lt);
      eyes(sp.x + f.x * R * 0.1f, sp.y - R * 0.5f, R * 0.09f, R * 0.14f);
      V2 hnd = sp + f * (R * 0.5f);
      capS(hnd.x, hnd.y, hnd.x + f.x * R * 0.9f, hnd.y + f.y * R * 0.9f, R * 0.08f, rgba(.8f, .8f, .85f));
      break;
    }
    case SH_GOLEM:
      discS(sp.x - R * 0.75f, sp.y + R * 0.1f + sinf(ph) * R * 0.08f, R * 0.32f, dk);
      discS(sp.x + R * 0.75f, sp.y + R * 0.1f - sinf(ph) * R * 0.08f, R * 0.32f, dk);
      discS(sp.x, sp.y + R * 0.15f, R * 0.75f, dk);
      discS(sp.x, sp.y, R * 0.68f, c);
      discS(sp.x, sp.y - R * 0.55f, R * 0.38f, lt);
      discS(sp.x - R * 0.13f + f.x * R * 0.06f, sp.y - R * 0.58f, R * 0.07f, rgba(1, .9f, .4f), R * 0.15f);
      discS(sp.x + R * 0.13f + f.x * R * 0.06f, sp.y - R * 0.58f, R * 0.07f, rgba(1, .9f, .4f), R * 0.15f);
      break;
    case SH_WISP: {
      for (int k = 1; k <= 4; k++) { V2 q = sp - f * (R * 0.35f * k) + v2(sinf(ph + k) * R * 0.2f, 0); discS(q.x, q.y, R * (0.5f - k * 0.09f), withA(c, 0.5f - k * 0.1f), 0, true); }
      softS(sp.x, sp.y, R * 2.2f, withA(c, 0.35f));
      discS(sp.x, sp.y, R * 0.55f, c, R * 0.6f);
      discS(sp.x, sp.y, R * 0.3f, rgba(1, 1, 1, 0.9f));
      break;
    }
    case SH_EYE: {
      for (int k = 0; k < 6; k++) { float a = k * PI / 3 + t * 0.5f; capS(sp.x, sp.y, sp.x + cosf(a) * R * 1.2f, sp.y + sinf(a) * R * 1.2f, R * 0.08f, dk); }
      discS(sp.x, sp.y, R * 0.95f, dk); discS(sp.x, sp.y, R * 0.85f, rgba(.95f, .93f, .9f));
      V2 ir = sp + f * (R * 0.35f);
      discS(ir.x, ir.y, R * 0.42f, c, R * 0.2f); discS(ir.x + f.x * R * 0.05f, ir.y + f.y * R * 0.05f, R * 0.18f, rgba(0, 0, 0));
      discS(ir.x - R * 0.12f, ir.y - R * 0.12f, R * 0.08f, rgba(1, 1, 1, .8f));
      break;
    }
    case SH_SPIKE:
      for (int k = 0; k < 8; k++) { float a = k * PI / 4 + t * 1.2f; tri(sp.x + cosf(a + 0.3f) * R * 0.6f, sp.y + sinf(a + 0.3f) * R * 0.6f, sp.x + cosf(a - 0.3f) * R * 0.6f, sp.y + sinf(a - 0.3f) * R * 0.6f, sp.x + cosf(a) * R * 1.25f, sp.y + sinf(a) * R * 1.25f, dk); }
      discS(sp.x, sp.y, R * 0.7f, c, R * 0.2f);
      discS(sp.x - R * 0.2f, sp.y - R * 0.25f, R * 0.2f, withA(rgba(1, 1, 1), 0.5f));
      eyes(sp.x, sp.y, R * 0.17f, R * 0.24f);
      break;
    case SH_SERPENT: {
      V2 prev = sp;
      for (int k = 5; k >= 1; k--) {
        V2 q = sp - f * (R * 0.55f * k) + v2(-f.y, f.x) * (sinf(ph - k * 0.9f) * R * 0.3f);
        discS(q.x, q.y, R * (0.62f - k * 0.07f), (k & 1) ? c : dk);
        prev = q;
      }
      (void)prev;
      discS(sp.x, sp.y, R * 0.62f, c);
      eyes(sp.x + f.x * R * 0.25f, sp.y + f.y * R * 0.25f - R * 0.1f, R * 0.15f, R * 0.22f);
      break;
    }
    case SH_TREE:
      capS(sp.x, sp.y + R * 0.6f, sp.x, sp.y, R * 0.22f, rgba(.4f, .28f, .18f));
      discS(sp.x, sp.y - R * 0.4f, R * 0.85f, dk); discS(sp.x - R * 0.2f, sp.y - R * 0.55f, R * 0.55f, c);
      eyes(sp.x, sp.y - R * 0.3f, R * 0.14f, R * 0.25f);
      break;
  }
  if (d.boss) {
    float cy = sp.y - R * 1.15f;
    for (int k = -1; k <= 1; k++) tri(sp.x + k * R * 0.3f - R * 0.12f, cy, sp.x + k * R * 0.3f + R * 0.12f, cy, sp.x + k * R * 0.3f, cy - R * 0.35f, rgba(1, .82f, .25f));
    capS(sp.x - R * 0.42f, cy, sp.x + R * 0.42f, cy, R * 0.06f, rgba(1, .82f, .25f));
  }
  if (e.stun > 0) for (int k = 0; k < 3; k++) { float a = t * 4 + k * 2.1f; discS(sp.x + cosf(a) * R * 0.7f, sp.y - R * 1.1f + sinf(a) * R * 0.2f, s * 0.03f, rgba(.7f, .8f, 1), s * 0.04f); }
  if (e.hp < e.maxhp && !d.boss) {
    float w = std::max(R * 2, s * 0.6f), hy = sp.y + R + s * 0.12f;
    rectF(sp.x - w * 0.5f, hy, w, s * 0.07f, rgba(0, 0, 0, .6f));
    rectF(sp.x - w * 0.5f, hy, w * clampf(e.hp / e.maxhp, 0, 1), s * 0.07f, rgba(.9f, .25f, .25f));
  }
}

static Col bagCol(const Bag& b) {
  int best = 0;
  for (int k = 0; k < 8; k++) if (b.it[k].kind) best = std::max(best, (int)b.it[k].rar);
  static const Col BC[NRAR] = {rgba(.55f, .4f, .25f), rgba(.3f, .7f, .35f), rgba(.3f, .5f, .95f), rgba(.65f, .35f, .9f), rgba(1, .6f, .15f)};
  return BC[best];
}
static void drawBag(const Bag& b, float s, float t) {
  V2 sp = w2s(b.p);
  if (b.grave) {
    softS(sp.x, sp.y + s * 0.25f, s * 0.35f, rgba(0, 0, 0, .35f), false, 0.45f);
    discS(sp.x, sp.y - s * 0.15f, s * 0.2f, rgba(.6f, .6f, .65f));
    rectF(sp.x - s * 0.2f, sp.y - s * 0.15f, s * 0.4f, s * 0.4f, rgba(.6f, .6f, .65f));
    capS(sp.x, sp.y - s * 0.25f, sp.x, sp.y + s * 0.05f, s * 0.025f, rgba(.35f, .35f, .4f));
    capS(sp.x - s * 0.08f, sp.y - s * 0.15f, sp.x + s * 0.08f, sp.y - s * 0.15f, s * 0.025f, rgba(.35f, .35f, .4f));
    textS(sp.x, sp.y - s * 0.75f, "Your grave", s * 0.22f, rgba(.8f, .8f, .9f), 1);
    return;
  }
  Col c = bagCol(b);
  float bob = sinf(t * 3 + b.p.x) * s * 0.03f;
  int best = 0; for (int k = 0; k < 8; k++) if (b.it[k].kind) best = std::max(best, (int)b.it[k].rar);
  if (best >= R_RARE) softS(sp.x, sp.y, s * (0.6f + best * 0.15f), withA(RCOL[best], 0.35f + 0.1f * sinf(t * 4)));
  if (best >= R_LEGEND) { for (int k = 0; k < 4; k++) { float a = t * 2 + k * PI / 2; capS(sp.x, sp.y, sp.x + cosf(a) * s * 0.7f, sp.y + sinf(a) * s * 0.7f, s * 0.02f, withA(RCOL[best], 0.4f), s * 0.05f, true); } }
  softS(sp.x, sp.y + s * 0.2f, s * 0.3f, rgba(0, 0, 0, .35f), false, 0.45f);
  discS(sp.x, sp.y + bob, s * 0.2f, mulc(c, 0.75f));
  discS(sp.x, sp.y - s * 0.02f + bob, s * 0.17f, c);
  capS(sp.x - s * 0.08f, sp.y - s * 0.17f + bob, sp.x + s * 0.08f, sp.y - s * 0.17f + bob, s * 0.04f, mulc(c, 0.6f));
}
static Col portalCol(const Portal& p) {
  static const Col PC[NDUNGEON] = {rgba(.3f, .8f, .9f), rgba(.7f, .6f, .4f), rgba(.6f, .85f, 1), rgba(1, .45f, .15f)};
  return p.kind == 1 ? rgba(.6f, .5f, 1) : PC[p.dtype % NDUNGEON];
}
static void drawPortal(const Portal& p, float s, float t) {
  V2 sp = w2s(p.p);
  Col c = portalCol(p);
  softS(sp.x, sp.y, s * 1.4f, withA(c, 0.35f));
  ringS(sp.x, sp.y, s * 0.42f, s * 0.08f, c, s * 0.15f);
  discS(sp.x, sp.y, s * 0.36f, mulc(c, 0.3f));
  for (int k = 0; k < 8; k++) {
    float a = t * 2.5f + k * PI / 4, r = s * (0.1f + 0.25f * fmodf(t * 0.7f + k * 0.13f, 1.0f));
    discS(sp.x + cosf(a) * r, sp.y + sinf(a) * r, s * 0.03f, withA(c, 0.9f), s * 0.04f, true);
  }
  char b[64];
  if (p.kind == 1) snprintf(b, sizeof b, "Exit to the Realm");
  else snprintf(b, sizeof b, "%s  %ds", DUNGEON_NAME[p.dtype % NDUNGEON], (int)p.life);
  textS(sp.x, sp.y - s * 0.95f, b, s * 0.24f, rgba(1, 1, 1, .9f), 1);
}
static void drawProp(const Map& m, const Prop& pr, float s, float t) {
  V2 sp = w2s(pr.p);
  switch (pr.kind) {
    case PR_FOUNTAIN:
      softS(sp.x, sp.y, s * 2.2f, rgba(.3f, .6f, 1, .2f));
      discS(sp.x, sp.y, s * 1.3f, rgba(.6f, .58f, .55f)); discS(sp.x, sp.y, s * 1.1f, rgba(.25f, .5f, .8f));
      for (int k = 0; k < 3; k++) { float r = s * fmodf(t * 0.4f + k * 0.33f, 1.0f) * 1.05f; ringS(sp.x, sp.y, r, s * 0.03f, rgba(.8f, .95f, 1, 0.5f * (1 - r / (s * 1.05f)))); }
      discS(sp.x, sp.y, s * 0.25f, rgba(.7f, .68f, .62f));
      discS(sp.x, sp.y - s * 0.2f, s * 0.12f, rgba(.8f, .95f, 1), s * 0.2f);
      textS(sp.x, sp.y - s * 1.8f, "Fountain - restores you", s * 0.24f, rgba(.8f, .9f, 1, .8f), 1);
      break;
    case PR_VAULT:
      softS(sp.x, sp.y + s * 0.35f, s * 0.7f, rgba(0, 0, 0, .4f), false, 0.45f);
      rectF(sp.x - s * 0.55f, sp.y - s * 0.3f, s * 1.1f, s * 0.65f, rgba(.45f, .28f, .15f));
      rectF(sp.x - s * 0.55f, sp.y - s * 0.45f, s * 1.1f, s * 0.22f, rgba(.55f, .35f, .2f));
      rectF(sp.x - s * 0.55f, sp.y - s * 0.12f, s * 1.1f, s * 0.08f, rgba(.95f, .75f, .3f));
      rectF(sp.x - s * 0.08f, sp.y - s * 0.2f, s * 0.16f, s * 0.2f, rgba(.95f, .75f, .3f));
      textS(sp.x, sp.y - s * 1.0f, "Vault  [E]", s * 0.26f, rgba(1, .9f, .6f), 1);
      break;
    case PR_GATE: {
      Col c = rgba(.55f, .4f, 1);
      softS(sp.x, sp.y, s * 2.4f, withA(c, 0.3f + 0.1f * sinf(t * 2)));
      rectF(sp.x - s * 1.3f, sp.y - s * 1.2f, s * 0.35f, s * 1.6f, rgba(.7f, .66f, .6f));
      rectF(sp.x + s * 0.95f, sp.y - s * 1.2f, s * 0.35f, s * 1.6f, rgba(.7f, .66f, .6f));
      arcS(sp.x, sp.y - s * 1.2f, s * 1.12f, PI, 2 * PI, s * 0.3f, rgba(.75f, .7f, .64f));
      discS(sp.x, sp.y - s * 0.2f, s * 0.85f, withA(c, 0.6f), s * 0.3f);
      for (int k = 0; k < 10; k++) { float a = t * 1.5f + k * 0.63f, r = s * 0.6f * fmodf(t * 0.5f + k * 0.1f, 1.0f); discS(sp.x + cosf(a) * r, sp.y - s * 0.2f + sinf(a) * r, s * 0.04f, rgba(.9f, .85f, 1), s * 0.05f, true); }
      textS(sp.x, sp.y - s * 2.6f, "THE REALM  [E]", s * 0.32f, rgba(.9f, .85f, 1), 1);
      break;
    }
    case PR_STATUE: {
      softS(sp.x, sp.y + s * 0.35f, s * 0.7f, rgba(0, 0, 0, .4f), false, 0.45f);
      rectF(sp.x - s * 0.5f, sp.y - s * 0.1f, s * 1.0f, s * 0.45f, rgba(.6f, .58f, .55f));
      drawCharacter(v2(sp.x, sp.y - s * 0.5f), (int)(t * 0.2f) % NCLASS, -PI / 2 + 0.6f, s * 1.3f, 1, rgba(1, .85f, .4f), (int)(t * 0.2f) % NCLASS, 0, false);
      char b[64]; snprintf(b, sizeof b, "Hall of Fame: %d fame", (int)g.sv.totalFame);
      textS(sp.x, sp.y - s * 1.6f, b, s * 0.24f, rgba(1, .85f, .4f), 1);
      break;
    }
  }
  (void)m;
}

// ---------------- world ----------------
struct DrawItem { float y; int kind, a, b; };
static void drawWorld() {
  Map* m = mapOf(g.zone);
  if (!m) return;
  VL = &VW;
  TS = tileSize(); CAM = g.cam; VIEWW = viewW();
  float s = TS, t = (float)g.time;
  drawGround(*m, 0, VIEWW);
  std::vector<DrawItem> di;
  int x0 = (int)floorf(CAM.x - VIEWW * 0.5f / s) - 1, x1 = (int)floorf(CAM.x + VIEWW * 0.5f / s) + 1;
  int y0 = (int)floorf(CAM.y - g_H * 0.5f / s) - 1, y1 = (int)floorf(CAM.y + g_H * 0.5f / s) + 2;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { int dc = m->deco(x, y); if (dc && decoBlocks(dc) && m->tile(x, y) != T_WALL) di.push_back({y + 0.5f, 0, x, y}); }
  for (int i = 0; i < (int)g.en.size(); i++) if (g.en[i].zone == g.zone && !g.en[i].dead) di.push_back({g.en[i].p.y, 1, i, 0});
  if (g.me.alive && g.deadT <= 0) di.push_back({g.pos.y, 2, 0, 0});
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone && !(g.rp[i].flags & 4)) di.push_back({g.rp[i].p.y, 3, i, 0});
  for (int i = 0; i < (int)g.bags.size(); i++) if (g.bags[i].zone == g.zone) di.push_back({g.bags[i].p.y - 0.2f, 4, i, 0});
  for (int i = 0; i < (int)g.portals.size(); i++) if (g.portals[i].zone == g.zone) di.push_back({g.portals[i].p.y - 0.3f, 5, i, 0});
  for (int i = 0; i < (int)m->props.size(); i++) di.push_back({m->props[i].p.y, 6, i, 0});
  if (g.me.pet.has && g.me.alive && g.deadT <= 0) di.push_back({g.petP.y, 7, 0, 0});
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone && g.rp[i].pet < NPET) di.push_back({g.rp[i].petP.y, 8, i, 0});
  std::sort(di.begin(), di.end(), [](const DrawItem& a, const DrawItem& b) { return a.y < b.y; });
  for (auto& d : di) {
    switch (d.kind) {
      case 0: { V2 sp = w2s(v2((float)d.a, (float)d.b)); drawTallDeco(*m, d.a, d.b, m->deco(d.a, d.b), sp.x + s * 0.5f, sp.y + s * 0.5f, s); break; }
      case 1: drawEnemy(g.en[d.a], s, t); break;
      case 2: {
        V2 sp = w2s(g.pos);
        float al = g.cloakT > 0 ? 0.35f : 1;
        if (g.berserkT > 0) softS(sp.x, sp.y, s * 0.9f, rgba(1, .3f, .2f, .35f));
        Item w = g.me.eq[0];
        drawCharacter(sp, g.me.cls, g.aim, s, al, w.kind ? weaponCol(w.sub, w.rar) : rgba(.8f, .8f, .8f), w.kind ? w.sub : g.me.cls, g.walkT, g.hurtT > 0);
        break;
      }
      case 3: {
        RPlayer& p = g.rp[d.a];
        V2 sp = w2s(p.p);
        drawCharacter(sp, p.cls, p.aim, s, (p.flags & 2) ? 0.35f : 1, weaponCol(p.wsub, p.wrar), p.wsub, (float)g.time * (len2(p.b - p.a) > 1e-5f ? 1 : 0), false);
        char b[40]; snprintf(b, sizeof b, "%s  Lv%d", p.name, p.level);
        textS(sp.x, sp.y - s * 0.9f, b, s * 0.22f, rgba(1, .95f, .6f), 1);
        rectF(sp.x - s * 0.3f, sp.y + s * 0.42f, s * 0.6f, s * 0.06f, rgba(0, 0, 0, .6f));
        rectF(sp.x - s * 0.3f, sp.y + s * 0.42f, s * 0.6f * p.hpf, s * 0.06f, rgba(.3f, .9f, .4f));
        break;
      }
      case 4: drawBag(g.bags[d.a], s, t); break;
      case 5: drawPortal(g.portals[d.a], s, t); break;
      case 6: drawProp(*m, m->props[d.a], s, t); break;
      case 7: drawPet(w2s(g.petP), g.me.pet.species, s, t); break;
      case 8: drawPet(w2s(g.rp[d.a].petP), g.rp[d.a].pet, s, t + d.a); break;
    }
  }
  // bullets
  for (auto& b : g.pb) {
    V2 sp = w2s(b.p);
    V2 dir = norm(b.v);
    float L = s * 0.18f, al = b.kind == 2 ? 0.45f : 1;
    capS(sp.x - dir.x * L, sp.y - dir.y * L, sp.x + dir.x * L * 0.5f, sp.y + dir.y * L * 0.5f, b.r * s * 0.6f, withA(b.col, al), s * 0.06f);
    discS(sp.x, sp.y, b.r * s * 0.3f, rgba(1, 1, 1, al * 0.9f));
  }
  for (auto& b : g.eb) {
    V2 sp = w2s(b.p);
    discS(sp.x, sp.y, b.r * s, b.col, s * 0.08f);
    discS(sp.x, sp.y, b.r * s * 0.55f, rgba(1, 1, 1, 0.95f));
    if (b.slow) ringS(sp.x, sp.y, b.r * s * 1.2f, s * 0.02f, rgba(.4f, .6f, 1));
  }
  for (auto& p : g.parts) {
    if (p.zone != g.zone) continue;
    V2 sp = w2s(p.p);
    float k = p.life / p.max;
    discS(sp.x, sp.y, p.r * s * k, withA(p.c, k), p.add ? s * 0.05f : 0, p.add);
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
  Col rc = RCOL[it.rar % NRAR];
  float r = s * 0.5f;
  if (it.rar >= R_RARE && it.kind <= K_RING) softS(cx, cy, r * 1.3f, withA(rc, 0.25f + 0.1f * it.rar));
  switch (it.kind) {
    case K_WEAPON: drawWeapon(it.sub, v2(cx - r * 0.45f, cy + r * 0.45f), -PI / 4, s * 1.25f, weaponCol(it.sub, it.rar), 1); break;
    case K_ABILITY: {
      Col c = mixc(weaponCol(it.sub, it.rar), rgba(1, 1, 1), 0.1f);
      switch (it.sub) {
        case 0: discS(cx, cy, r * 0.6f, rgba(.6f, .62f, .7f)); discS(cx, cy, r * 0.45f, c); ringS(cx, cy, r * 0.25f, r * 0.08f, rgba(.95f, .8f, .3f)); break;
        case 1: rectF(cx - r * 0.25f, cy - r * 0.4f, r * 0.5f, r * 0.85f, rgba(.5f, .33f, .2f));
          for (int k = -1; k <= 1; k++) capS(cx + k * r * 0.15f, cy - r * 0.4f, cx + k * r * 0.15f, cy - r * 0.75f, r * 0.05f, c); break;
        case 2: rectF(cx - r * 0.45f, cy - r * 0.55f, r * 0.9f, r * 1.1f, rgba(.35f, .2f, .5f)); discS(cx, cy, r * 0.25f, c, r * 0.3f); break;
        case 3: tri(cx - r * 0.55f, cy + r * 0.55f, cx + r * 0.55f, cy + r * 0.55f, cx, cy - r * 0.6f, rgba(.25f, .25f, .3f)); discS(cx, cy - r * 0.25f, r * 0.12f, c); break;
        case 4: rectF(cx - r * 0.45f, cy - r * 0.55f, r * 0.9f, r * 1.1f, rgba(.85f, .8f, .65f)); capS(cx, cy - r * 0.3f, cx, cy + r * 0.3f, r * 0.07f, rgba(.95f, .75f, .25f));
          capS(cx - r * 0.2f, cy - r * 0.1f, cx + r * 0.2f, cy - r * 0.1f, r * 0.07f, rgba(.95f, .75f, .25f)); break;
        default: arcS(cx, cy + r * 0.2f, r * 0.5f, PI, 2 * PI, r * 0.45f, rgba(.55f, .5f, .45f));
          capS(cx - r * 0.35f, cy - r * 0.2f, cx - r * 0.6f, cy - r * 0.6f, r * 0.08f, rgba(.95f, .9f, .8f)); capS(cx + r * 0.35f, cy - r * 0.2f, cx + r * 0.6f, cy - r * 0.6f, r * 0.08f, rgba(.95f, .9f, .8f)); break;
      }
      break;
    }
    case K_ARMOR: {
      Col c = it.sub == AR_HEAVY ? rgba(.7f, .72f, .78f) : it.sub == AR_LEATHER ? rgba(.55f, .38f, .22f) : rgba(.45f, .3f, .7f);
      c = mixc(c, rc, 0.25f);
      rectF(cx - r * 0.4f, cy - r * 0.4f, r * 0.8f, r * 0.9f, c);
      discS(cx - r * 0.45f, cy - r * 0.35f, r * 0.22f, mulc(c, 0.85f)); discS(cx + r * 0.45f, cy - r * 0.35f, r * 0.22f, mulc(c, 0.85f));
      discS(cx, cy - r * 0.45f, r * 0.17f, rgba(.08f, .08f, .1f));
      break;
    }
    case K_RING: ringS(cx, cy + r * 0.1f, r * 0.4f, r * 0.14f, rgba(.95f, .8f, .35f)); discS(cx, cy - r * 0.32f, r * 0.17f, mixc(STATCOL[it.sub % NSTAT], rgba(1, 1, 1), 0.2f), r * 0.2f); break;
    case K_STATPOT: case K_HPPOT: case K_MPPOT: {
      Col c = it.kind == K_HPPOT ? rgba(.95f, .25f, .25f) : it.kind == K_MPPOT ? rgba(.3f, .5f, 1) : STATCOL[it.sub % NSTAT];
      if (it.kind == K_STATPOT && it.sub == S_DEF) c = rgba(.25f, .25f, .3f);
      discS(cx, cy + r * 0.15f, r * 0.42f, c); discS(cx - r * 0.12f, cy, r * 0.12f, rgba(1, 1, 1, .5f));
      rectF(cx - r * 0.12f, cy - r * 0.55f, r * 0.24f, r * 0.35f, rgba(.8f, .85f, .9f, .8f));
      rectF(cx - r * 0.15f, cy - r * 0.62f, r * 0.3f, r * 0.1f, rgba(.6f, .45f, .3f));
      if (it.kind == K_STATPOT) softS(cx, cy, r, withA(c, 0.3f));
      break;
    }
    case K_EGG: {
      Col c = PET_COL[it.sub % NPET];
      discS(cx, cy + r * 0.1f, r * 0.45f, rgba(.95f, .92f, .85f)); discS(cx, cy - r * 0.15f, r * 0.36f, rgba(.95f, .92f, .85f));
      for (int k = 0; k < 4; k++) discS(cx + cosf(k * 1.7f) * r * 0.25f, cy + sinf(k * 2.3f) * r * 0.25f, r * 0.08f, c);
      ringS(cx, cy, r * 0.62f, r * 0.04f, rc);
      break;
    }
  }
  if (it.kind <= K_RING && !it.uniq) {
    char b[8]; snprintf(b, sizeof b, "T%d", it.tier);
    text(cx + r * 0.95f, cy + r * 0.45f, b, r * 0.42f, rgba(1, 1, 1, .85f), 2);
  } else if (it.uniq) text(cx + r * 0.95f, cy + r * 0.45f, "UT", r * 0.42f, rc, 2);
}

static void itemLines(const Item& it, std::vector<std::pair<std::string, Col>>& L) {
  char b[128]; Col gr = rgba(.8f, .8f, .82f), gn = rgba(.5f, 1, .55f), rd = rgba(1, .45f, .4f), gold = rgba(1, .75f, .3f);
  itemName(it, b, sizeof b); L.push_back({b, RCOL[it.rar % NRAR]});
  if (it.kind <= K_RING) {
    const char* kn = it.kind == K_WEAPON ? WEAPON_N[it.sub] : it.kind == K_ABILITY ? ABIL_N[it.sub] : it.kind == K_ARMOR ? ARMOR_N[it.sub] : "Ring";
    if (it.uniq) snprintf(b, sizeof b, "%s %s  (unique)", RAR_N[it.rar], kn);
    else snprintf(b, sizeof b, "%s %s  -  Tier %d", RAR_N[it.rar], kn, it.tier);
    L.push_back({b, gr});
  }
  switch (it.kind) {
    case K_WEAPON: {
      WeaponStats w = weaponStats(it);
      snprintf(b, sizeof b, "Damage: %d - %d%s", (int)w.dmin, (int)w.dmax, w.shots > 1 ? "" : ""); L.push_back({b, rgba(1, 1, 1)});
      if (w.shots > 1) { snprintf(b, sizeof b, "Shots: %d", w.shots); L.push_back({b, gr}); }
      snprintf(b, sizeof b, "Range: %.1f   Rate: %d%%", w.range, (int)(w.rate * 100)); L.push_back({b, gr});
      std::string fx;
      if (w.fx & FX_PIERCE) fx += "Piercing  "; if (w.fx & FX_WAVE) fx += "Waving  "; if (w.fx & FX_HOMING) fx += "Homing  ";
      if (w.fx & FX_BOOMER) fx += "Returns  "; if (w.fx & FX_LIFESTEAL) fx += "Lifesteal  ";
      if (!fx.empty()) L.push_back({fx, rgba(.6f, .85f, 1)});
      if (g.me.eq[0].kind && it.sub == g.me.cls) {
        WeaponStats e = weaponStats(g.me.eq[0]);
        float a = (w.dmin + w.dmax) * 0.5f * w.shots / std::max(0.01f, (1 / w.rate)), bq = (e.dmin + e.dmax) * 0.5f * e.shots / std::max(0.01f, (1 / e.rate));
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
  }
  if (it.uniq) L.push_back({UNIQ[it.uniq - 1].desc, gold});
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
  for (size_t i = 0; i < L.size(); i++) w = std::max(w, textW(L[i].first.c_str(), i == 0 ? fs * 1.25f : fs));
  w += 24 * u;
  float h = L.size() * lh + 18 * u + 6 * u;
  float x = mx - w - 16 * u, y = my + 10 * u;
  if (x < 4) x = mx + 20 * u;
  if (y + h > g_H - 4) y = g_H - 4 - h;
  panel(x, y, w, h, rgba(.07f, .07f, .1f, .96f), RCOL[it.rar % NRAR], 6 * u);
  float ty = y + 10 * u;
  for (size_t i = 0; i < L.size(); i++) {
    text(x + 12 * u, ty, L[i].first.c_str(), i == 0 ? fs * 1.25f : fs, L[i].second);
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
  panel(x, y, sz, sz, bg, it.kind ? mixc(edge, RCOL[it.rar % NRAR], it.rar >= R_UNCOMMON ? 0.8f : 0.2f) : edge, 6 * u);
  drawItemIcon(it, x + sz * 0.5f, y + sz * 0.5f, sz * 0.72f);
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
  int span = m->kind == Z_HAVEN ? 40 : 64;
  float px = w / span;
  int cx = (int)g.pos.x - span / 2, cy = (int)g.pos.y - (int)(span * h / w) / 2;
  int rows = (int)(h / px);
  for (int j = 0; j < rows; j++)
    for (int i = 0; i < span; i++) {
      int tx = cx + i, ty = cy + j;
      if (!m->in(tx, ty) || m->tile(tx, ty) == T_VOID) continue;
      if (m->kind != Z_HAVEN && !m->seen[ty * m->w + tx]) continue;
      rectF(x + i * px, y + j * px, px + 0.5f, px + 0.5f, miniCol(*m, tx, ty));
    }
  auto mp = [&](V2 p) { return v2(x + (p.x - cx) * px, y + (p.y - cy) * px); };
  auto inside = [&](V2 s) { return s.x > x && s.y > y && s.x < x + w && s.y < y + h; };
  for (auto& e : g.en) if (e.zone == g.zone) { V2 s = mp(e.p); if (inside(s)) discS(s.x, s.y, ED[e.type].boss ? 3.5f : 1.8f, ED[e.type].boss ? rgba(1, .6f, .1f) : rgba(1, .25f, .2f)); }
  for (auto& b : g.bags) if (b.zone == g.zone) { V2 s = mp(b.p); if (inside(s)) discS(s.x, s.y, 2.2f, bagCol(b)); }
  for (auto& p : g.portals) if (p.zone == g.zone) { V2 s = mp(p.p); if (inside(s)) ringS(s.x, s.y, 3, 1.5f, portalCol(p)); }
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone) { V2 s = mp(g.rp[i].p); if (inside(s)) discS(s.x, s.y, 2.5f, rgba(1, .9f, .3f)); }
  V2 me = mp(g.pos);
  discS(me.x, me.y, 3, rgba(1, 1, 1), 2);
  if (g.questOn) {
    V2 q = mp(g.questP);
    if (inside(q)) ringS(q.x, q.y, 5, 1.5f, rgba(1, .7f, .2f));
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
  for (auto& p : g.portals) if (p.zone == g.zone) { V2 s = mp(p.p); ringS(s.x, s.y, 5 * u, 2 * u, portalCol(p)); }
  if (g.questOn) { V2 q = mp(g.questP); ringS(q.x, q.y, 7 * u, 2 * u, rgba(1, .7f, .2f)); text(q.x, q.y - 22 * u, ED[g.questType % NED].name, 14 * u, rgba(1, .75f, .3f), 1); }
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == g.zone) { V2 s = mp(g.rp[i].p); discS(s.x, s.y, 4 * u, rgba(1, .9f, .3f)); }
  V2 me = mp(g.pos);
  discS(me.x, me.y, 5 * u, rgba(1, 1, 1), 4 * u);
  if (m->kind == Z_REALM) {
    V2 c = mp(m->center);
    ringS(c.x, c.y, 6 * u, 1.5f * u, rgba(1, .4f, .2f, .6f));
  }
  text(x + sz * 0.5f, y + sz + 14 * u, "M to close", 16 * u, rgba(.7f, .7f, .75f), 1);
}

// ---------------- HUD + side panel ----------------
static void drawHud(const Input& in) {
  VL = &VO;
  float u = US(), t = (float)g.time;
  Map* m = mapOf(g.zone);
  g_tipItem = nullptr;
  // in-world overlays
  if (g.questOn && m) {
    V2 sp = w2s(g.questP);
    float mg = 40 * u;
    if (sp.x < mg || sp.y < mg || sp.x > VIEWW - mg || sp.y > g_H - mg) {
      V2 c = v2(VIEWW * 0.5f, g_H * 0.5f), d = norm(sp - c);
      float k = std::min((VIEWW * 0.5f - mg) / std::max(0.001f, fabsf(d.x)), (g_H * 0.5f - mg) / std::max(0.001f, fabsf(d.y)));
      V2 p = c + d * k, n = v2(-d.y, d.x);
      tri(p.x + d.x * 16 * u, p.y + d.y * 16 * u, p.x + n.x * 10 * u, p.y + n.y * 10 * u, p.x - n.x * 10 * u, p.y - n.y * 10 * u, rgba(1, .7f, .2f, .9f));
      char b[64]; snprintf(b, sizeof b, "%s  %dm", ED[g.questType % NED].name, (int)len(g.questP - g.pos));
      textS(p.x - d.x * 30 * u, p.y - d.y * 30 * u - 8 * u, b, 15 * u, rgba(1, .8f, .4f), 1);
    }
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
    }
  }
  // prompts
  if (m && g.me.alive && g.deadT <= 0) {
    const char* pr = nullptr; char b[96];
    for (auto& p : g.portals) if (p.zone == g.zone && len2(p.p - g.pos) < 1.6f * 1.6f) {
      snprintf(b, sizeof b, "[E] Enter %s", p.kind == 1 ? "the Realm" : DUNGEON_NAME[p.dtype % NDUNGEON]); pr = b;
    }
    if (m->kind == Z_HAVEN) for (auto& p : m->props) if (len2(p.p - g.pos) < 2.2f * 2.2f) {
      if (p.kind == PR_GATE) pr = "[E] Enter the Realm";
      if (p.kind == PR_VAULT && !g.vaultOpen) pr = "[E] Open vault";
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
  if (g.netMsgT > 0) textS(16 * u, g_H - 34 * u, g.netMsg, 16 * u, rgba(.7f, 1, .8f, clampf(g.netMsgT, 0, 1)));
  if (g.net == NET_HOST) {
    int n = 0; for (int i = 1; i < MAXP; i++) if (g.rp[i].on) n++;
    char b[96]; snprintf(b, sizeof b, "HOSTING  %d friend%s connected", n, n == 1 ? "" : "s");
    textS(16 * u, 14 * u, b, 15 * u, rgba(.6f, 1, .7f, .8f));
  } else if (g.net == NET_CLIENT) textS(16 * u, 14 * u, g.connected ? "ONLINE" : "Connecting...", 15 * u, rgba(.6f, .8f, 1, .8f));
  if (g.deadT > 0) {
    textS(VIEWW * 0.5f, g_H * 0.4f, "You were slain", 48 * u, rgba(1, .4f, .35f, clampf(g.deadT, 0, 1)), 1);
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
    } else text(x3 + w3 * 0.5f, y + pw * 0.35f - 8 * u, "no pet", 13 * u, rgba(.5f, .5f, .55f), 1);
  }
  y += sz * 0.9f * 0.7f + 12 * u;
  // loot bag under you
  Bag* bag = bagUnderMe();
  if (bag) {
    text(x, y, bag->grave ? "Your grave" : "Loot", 16 * u, rgba(1, .9f, .6f));
    y += 22 * u;
    for (int k = 0; k < 8; k++) {
      float sx = x + (k % 4) * (sz + gap), sy = y + (k / 4) * (sz + gap);
      SlotHit h = slot(in, sx, sy, sz, bag->it[k], "Click: take", rgba(.4f, .35f, .2f));
      if (h.click) { pickFromBag(bag, k); break; }
    }
  } else {
    float ty = std::max(y, g_H - 120 * u);
    const char* help[] = {"WASD move   Mouse aim   LMB shoot", "Space ability   F / V potions", "E interact   R return to Haven", "M map   Esc menu   Wheel zoom"};
    for (int k = 0; k < 4; k++) text(x, ty + k * 22 * u, help[k], 14 * u, rgba(.5f, .5f, .58f));
  }
  // vault window
  if (g.vaultOpen) {
    float vs = 58 * u, vg = 6 * u, cols = 6, rows = VAULT_N / 6;
    float vw = cols * vs + (cols - 1) * vg + 40 * u, vh = rows * vs + (rows - 1) * vg + 90 * u;
    float vx = (VIEWW - vw) * 0.5f, vy = (g_H - vh) * 0.5f;
    panel(vx, vy, vw, vh, rgba(.07f, .07f, .1f, .96f), rgba(.95f, .75f, .3f), 10 * u);
    text(vx + vw * 0.5f, vy + 14 * u, "Vault", 26 * u, rgba(1, .85f, .5f), 1);
    text(vx + vw * 0.5f, vy + vh - 32 * u, "Click items to move them between vault and inventory. Vault items survive death.", 13 * u, rgba(.65f, .65f, .7f), 1);
    for (int k = 0; k < VAULT_N; k++) {
      float sx = vx + 20 * u + (k % 6) * (vs + vg), sy = vy + 52 * u + (k / 6) * (vs + vg);
      SlotHit h = slot(in, sx, sy, vs, g.sv.vault[k], "Click: take", rgba(.4f, .35f, .2f));
      if (h.click) takeVault(k);
    }
  }
  if (g_tipItem && g_tipItem->kind) drawTooltip(*g_tipItem, g_tipX, g_tipY, g_tipHint);
}

// ---------------- cursor ----------------
static void drawCursor(V2 m) {
  VL = &VO;
  float u = US();
  if (g.state == ST_PLAY && m.x < viewW() && !g.paused && !g.vaultOpen) {
    ringS(m.x, m.y, 9 * u, 2 * u, rgba(0, 0, 0, .5f));
    ringS(m.x, m.y, 9 * u, 1.2f * u, rgba(1, 1, 1, .9f));
    discS(m.x, m.y, 1.5f * u, rgba(1, 1, 1));
  } else {
    tri(m.x, m.y, m.x + 14 * u, m.y + 10 * u, m.x + 5 * u, m.y + 16 * u, rgba(0, 0, 0, .6f));
    tri(m.x, m.y, m.x + 12 * u, m.y + 9 * u, m.x + 4 * u, m.y + 13 * u, rgba(1, 1, 1));
  }
}
