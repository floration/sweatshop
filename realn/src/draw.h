// Immediate-mode 2D drawing in screen pixels. Two layers: VW (world) and VO (overlay / UI), drawn in that order.
// Shapes are quads carrying SDF parameters, so every edge is anti-aliased and discs/lines/rings can glow.
#pragma once
#include "base.h"
#include "font.h"

struct Col { float r, g, b, a; };
static inline Col rgba(float r, float g, float b, float a = 1) { return {r, g, b, a}; }
static inline Col withA(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t}; }
static inline Col mulc(Col a, float k) { return {a.r * k, a.g * k, a.b * k, a.a}; }

// The look is 640x360 in a native window: one "low-res pixel" is g_lp window pixels (set every frame).
static float g_lp = 2.5f;
// the paper-cutout shadow colour (palette #2f2556), drawn one low-res pixel down-right of things
static const Col SHADOW_COL = {0x2f / 255.0f, 0x25 / 255.0f, 0x56 / 255.0f, 1};
struct Vtx { float x, y, u, v; Col c; float p[4]; };
static std::vector<Vtx> VW, VO;
static std::vector<Vtx>* VL = &VW;  // current layer

enum { M_FILL = 0, M_CAP = 1, M_RING = 2, M_TEXT = 3, M_SOFT = 4, M_ADD = 8 };

static inline void pushV(float x, float y, float u, float v, Col c, float m, float a, float b, float d) {
  VL->push_back({x, y, u, v, c, {m, a, b, d}});
}
static inline void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c, bool add = false) {
  float m = add ? (float)M_ADD : 0;
  pushV(x0, y0, 0, 0, c, m, 0, 0, 0); pushV(x1, y1, 0, 0, c, m, 0, 0, 0); pushV(x2, y2, 0, 0, c, m, 0, 0, 0);
}
static inline void rectF(float x, float y, float w, float h, Col c) {
  tri(x, y, x + w, y, x + w, y + h, c); tri(x, y, x + w, y + h, x, y + h, c);
}
static inline void rectO(float x, float y, float w, float h, float t, Col c) {
  rectF(x, y, w, t, c); rectF(x, y + h - t, w, t, c); rectF(x, y + t, t, h - 2 * t, c); rectF(x + w - t, y + t, t, h - 2 * t, c);
}
static inline void quadP(const float* xy, const float* uv, Col c, float m, float a, float b, float d) {
  static const int idx[6] = {0, 1, 2, 0, 2, 3};
  for (int k : idx) pushV(xy[k * 2], xy[k * 2 + 1], uv[k * 2], uv[k * 2 + 1], c, m, a, b, d);
}
// capsule from a to b, radius r px, glow px (0 = none)
static void capS(float ax, float ay, float bx, float by, float r, Col c, float glow = 0, bool add = false) {
  float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy);
  float ux, uy;
  if (l < 1e-4f) { ux = 1; uy = 0; } else { ux = dx / l; uy = dy / l; }
  float vx = -uy, vy = ux;
  float hl = l * 0.5f, ext = r + glow * 2.6f + 1.5f;
  float cx = (ax + bx) * 0.5f, cy = (ay + by) * 0.5f;
  float A = hl + ext, B = ext;
  float xy[8] = {cx - ux * A - vx * B, cy - uy * A - vy * B, cx + ux * A - vx * B, cy + uy * A - vy * B,
                 cx + ux * A + vx * B, cy + uy * A + vy * B, cx - ux * A + vx * B, cy - uy * A + vy * B};
  float uv[8] = {-A, -B, A, -B, A, B, -A, B};
  quadP(xy, uv, c, (float)(M_CAP + (add ? M_ADD : 0)), hl, r, glow);
}
static inline void discS(float x, float y, float r, Col c, float glow = 0, bool add = false) { capS(x, y, x, y, r, c, glow, add); }
// disc squashed vertically by sy (a circle lying on the tilted ground)
static void discE(float x, float y, float r, float sy, Col c, float glow = 0, bool add = false) {
  float e = r + glow * 2.6f + 1.5f;
  float xy[8] = {x - e, y - e * sy, x + e, y - e * sy, x + e, y + e * sy, x - e, y + e * sy};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(xy, uv, c, (float)(M_CAP + (add ? M_ADD : 0)), 0, r, glow);
}
static void ringS(float x, float y, float R, float th, Col c, float glow = 0, bool add = false, float sy = 1) {
  float e = R + th + glow * 2.6f + 1.5f;
  float xy[8] = {x - e, y - e * sy, x + e, y - e * sy, x + e, y + e * sy, x - e, y + e * sy};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(xy, uv, c, (float)(M_RING + (add ? M_ADD : 0)), R, th * 0.5f, glow);
}
// soft radial blob; add = light, otherwise a soft shadow. sy squashes it vertically.
static void softS(float x, float y, float r, Col c, bool add = true, float sy = 1) {
  if (!add) return;   // no blurry blob shadows: things cast a crisp offset silhouette instead (sprOut)
  float ry = r * sy;
  float xy[8] = {x - r, y - ry, x + r, y - ry, x + r, y + ry, x - r, y + ry};
  float uv[8] = {-1, -1, 1, -1, 1, 1, -1, 1};
  quadP(xy, uv, c, (float)(M_SOFT + (add ? M_ADD : 0)), 0, 0, 0);
}
static void arcS(float x, float y, float R, float a0, float a1, float th, Col c, float glow = 0, float sy = 1) {
  int n = (int)(fabsf(a1 - a0) * R / 6.0f) + 2;
  for (int i = 0; i < n; i++) {
    float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    capS(x + cosf(b0) * R, y + sinf(b0) * R * sy, x + cosf(b1) * R, y + sinf(b1) * R * sy, th * 0.5f, c, glow);
  }
}
// panel: square corners, a one low-res-pixel border (the r argument is ignored: nothing is rounded)
static void panel(float x, float y, float w, float h, Col fill, Col edge, float r = 6) {
  (void)r;
  if (fill.a > 0) rectF(x, y, w, h, fill);
  if (edge.a > 0) rectO(x, y, w, h, g_lp, edge);
}

// ---- text ----
static float textW(const char* s, float size) {
  float k = size / FPX, w = 0;
  for (; *s; s++) { unsigned char ch = (unsigned char)*s; if (ch >= 32 && ch < 127) w += g_fontAdv[ch] * k; }
  return w;
}
// y is the top of the text line; align: 0 left, 1 centre, 2 right
static void text(float x, float y, const char* s, float size, Col c, int align = 0, float glow = 0, float bold = 0) {
  float k = size / FPX;
  float w = textW(s, size);
  if (align == 1) x -= w * 0.5f; else if (align == 2) x -= w;
  for (; *s; s++) {
    unsigned char ch = (unsigned char)*s;
    if (ch < 32 || ch >= 127) continue;
    if (ch != ' ') {
      int i = ch - 32;
      float u0 = (float)((i % 16) * FCELL_W) / FONT_W, v0 = (float)((i / 16) * FCELL_H) / FONT_H;
      float u1 = u0 + (float)FCELL_W / FONT_W, v1 = v0 + (float)FCELL_H / FONT_H;
      float qx = x - FPAD_X * k, qy = y - FPAD_Y * k, qw = FCELL_W * k, qh = FCELL_H * k;
      float xy[8] = {qx, qy, qx + qw, qy, qx + qw, qy + qh, qx, qy + qh};
      float uv[8] = {u0, v0, u1, v0, u1, v1, u0, v1};
      quadP(xy, uv, c, (float)M_TEXT, bold, 0, glow);
    }
    x += g_fontAdv[ch] * k;
  }
}
// text with a dark drop shadow for readability over the world
static void textS(float x, float y, const char* s, float size, Col c, int align = 0) {
  text(x + g_lp, y + g_lp, s, size, withA(SHADOW_COL, c.a), align);
  text(x, y, s, size, c, align);
}
// square particle / pixel (optionally additive)
static inline void sqS(float cx, float cy, float h, Col c, bool add = false) {
  tri(cx - h, cy - h, cx + h, cy - h, cx + h, cy + h, c, add); tri(cx - h, cy - h, cx + h, cy + h, cx - h, cy + h, c, add);
}

// ---- pixel sprites: everything in the world is an 8x8 (bosses 16x16) sprite in one RGBA atlas, sampled nearest ----
enum { M_SPR = 5, M_TINT = 6, M_SIL = 7 };
static const int ATLAS = 512;
static std::vector<uint8_t> g_sprPix;
struct SprInfo { int x, y, w, h; float u0, v0, u1, v1; };
static std::vector<SprInfo> g_spr;
static int s_ax = 1, s_ay = 1, s_rowH = 0;
static int sprNew(int w, int h) {
  if (g_sprPix.empty()) g_sprPix.assign(ATLAS * ATLAS * 4, 0);
  if (s_ax + w + 1 > ATLAS) { s_ax = 1; s_ay += s_rowH + 2; s_rowH = 0; }
  if (s_ay + h + 1 > ATLAS) s_ay = 1;  // out of room: overwrite (never happens with the current art)
  SprInfo s = {s_ax, s_ay, w, h, (float)s_ax / ATLAS, (float)s_ay / ATLAS, (float)(s_ax + w) / ATLAS, (float)(s_ay + h) / ATLAS};
  s_ax += w + 2; if (h > s_rowH) s_rowH = h;
  g_spr.push_back(s);
  return (int)g_spr.size() - 1;
}
static inline void sprPut(int id, int x, int y, Col c) {
  const SprInfo& s = g_spr[id];
  if (x < 0 || y < 0 || x >= s.w || y >= s.h) return;
  uint8_t* p = &g_sprPix[((size_t)(s.y + y) * ATLAS + s.x + x) * 4];
  p[0] = (uint8_t)(clampf(c.r, 0, 1) * 255 + 0.5f); p[1] = (uint8_t)(clampf(c.g, 0, 1) * 255 + 0.5f);
  p[2] = (uint8_t)(clampf(c.b, 0, 1) * 255 + 0.5f); p[3] = (uint8_t)(clampf(c.a, 0, 1) * 255 + 0.5f);
}
// centred sprite; px = screen pixels per sprite pixel
static void sprDraw(int id, float cx, float cy, float px, Col tint = rgba(1, 1, 1), float ang = 0, bool flip = false, int mode = M_SPR, bool add = false) {
  if (id < 0 || id >= (int)g_spr.size()) return;
  const SprInfo& s = g_spr[id];
  float hw = s.w * px * 0.5f, hh = s.h * px * 0.5f;
  float u0 = flip ? s.u1 : s.u0, u1 = flip ? s.u0 : s.u1;
  float xy[8];
  if (ang == 0) {
    float xs[8] = {cx - hw, cy - hh, cx + hw, cy - hh, cx + hw, cy + hh, cx - hw, cy + hh};
    memcpy(xy, xs, sizeof xy);
  } else {
    float c = cosf(ang), sn = sinf(ang);
    float lx[4] = {-hw, hw, hw, -hw}, ly[4] = {-hh, -hh, hh, hh};
    for (int k = 0; k < 4; k++) { xy[k * 2] = cx + lx[k] * c - ly[k] * sn; xy[k * 2 + 1] = cy + lx[k] * sn + ly[k] * c; }
  }
  float uv[8] = {u0, s.v0, u1, s.v0, u1, s.v1, u0, s.v1};
  quadP(xy, uv, tint, (float)(mode + (add ? M_ADD : 0)), 0, 0, 0);
}
// axis-aligned sprite stretched over a rectangle (ground tiles)
static void sprRect(int id, float x, float y, float w, float h, Col tint = rgba(1, 1, 1)) {
  if (id < 0 || id >= (int)g_spr.size()) return;
  const SprInfo& s = g_spr[id];
  float xy[8] = {x, y, x + w, y, x + w, y + h, x, y + h};
  float uv[8] = {s.u0, s.v0, s.u1, s.v0, s.u1, s.v1, s.u0, s.v1};
  quadP(xy, uv, tint, (float)M_SPR, 0, 0, 0);
}
// sprite mapped onto any 4 screen points (tl, tr, br, bl of the sprite): terrain tiles and wall faces
static void sprQuad(int id, const float* xy, Col tint = rgba(1, 1, 1)) {
  if (id < 0 || id >= (int)g_spr.size()) return;
  const SprInfo& s = g_spr[id];
  float uv[8] = {s.u0, s.v0, s.u1, s.v0, s.u1, s.v1, s.u0, s.v1};
  quadP(xy, uv, tint, (float)M_SPR, 0, 0, 0);
}
// paper-cutout sprite: a #2f2556 silhouette one low-res pixel down-right of it (like a text shadow).
// A coloured outline (oc not black: elites, legendary chests...) is still drawn around it as a highlight.
static void sprOut(int id, float cx, float cy, float px, Col tint = rgba(1, 1, 1), float ang = 0, bool flip = false,
                   Col oc = rgba(0, 0, 0, 1), float ow = -1) {
  sprDraw(id, cx + g_lp, cy + g_lp, px, withA(SHADOW_COL, tint.a), ang, flip, M_SIL);
  if (oc.r + oc.g + oc.b > 0.15f) {
    if (ow < 0) ow = g_lp;
    Col o = withA(oc, tint.a);
    sprDraw(id, cx - ow, cy, px, o, ang, flip, M_SIL); sprDraw(id, cx + ow, cy, px, o, ang, flip, M_SIL);
    sprDraw(id, cx, cy - ow, px, o, ang, flip, M_SIL); sprDraw(id, cx, cy + ow, px, o, ang, flip, M_SIL);
  }
  sprDraw(id, cx, cy, px, tint, ang, flip);
}
