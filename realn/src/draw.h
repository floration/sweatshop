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
static void ringS(float x, float y, float R, float th, Col c, float glow = 0, bool add = false) {
  float e = R + th + glow * 2.6f + 1.5f;
  float xy[8] = {x - e, y - e, x + e, y - e, x + e, y + e, x - e, y + e};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(xy, uv, c, (float)(M_RING + (add ? M_ADD : 0)), R, th * 0.5f, glow);
}
// soft radial blob; add = light, otherwise a soft shadow. sy squashes it vertically.
static void softS(float x, float y, float r, Col c, bool add = true, float sy = 1) {
  float ry = r * sy;
  float xy[8] = {x - r, y - ry, x + r, y - ry, x + r, y + ry, x - r, y + ry};
  float uv[8] = {-1, -1, 1, -1, 1, 1, -1, 1};
  quadP(xy, uv, c, (float)(M_SOFT + (add ? M_ADD : 0)), 0, 0, 0);
}
static void arcS(float x, float y, float R, float a0, float a1, float th, Col c, float glow = 0) {
  int n = (int)(fabsf(a1 - a0) * R / 6.0f) + 2;
  for (int i = 0; i < n; i++) {
    float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    capS(x + cosf(b0) * R, y + sinf(b0) * R, x + cosf(b1) * R, y + sinf(b1) * R, th * 0.5f, c, glow);
  }
}
// rounded panel (stadium corners approximated by discs)
static void panel(float x, float y, float w, float h, Col fill, Col edge, float r = 6) {
  rectF(x + r, y, w - 2 * r, h, fill);
  rectF(x, y + r, r, h - 2 * r, fill); rectF(x + w - r, y + r, r, h - 2 * r, fill);
  discS(x + r, y + r, r, fill); discS(x + w - r, y + r, r, fill); discS(x + r, y + h - r, r, fill); discS(x + w - r, y + h - r, r, fill);
  if (edge.a > 0) {
    capS(x + r, y, x + w - r, y, 0.75f, edge); capS(x + r, y + h, x + w - r, y + h, 0.75f, edge);
    capS(x, y + r, x, y + h - r, 0.75f, edge); capS(x + w, y + r, x + w, y + h - r, 0.75f, edge);
    arcS(x + r, y + r, r, PI, PI * 1.5f, 1.5f, edge); arcS(x + w - r, y + r, r, PI * 1.5f, PI * 2, 1.5f, edge);
    arcS(x + r, y + h - r, r, PI * 0.5f, PI, 1.5f, edge); arcS(x + w - r, y + h - r, r, 0, PI * 0.5f, 1.5f, edge);
  }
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
  text(x + size * 0.06f, y + size * 0.08f, s, size, rgba(0, 0, 0, c.a * 0.7f), align, 0, 0.05f);
  text(x, y, s, size, c, align);
}
