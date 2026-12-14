// Immediate-mode 2D drawing in screen pixels. Two vertex lists: VB (metaball splats, drawn into the field targets)
// and VO (everything drawn over the composited dish: HUD, panel, effects, text).
#pragma once
#include "base.h"
#include "font.h"

struct Col { float r, g, b, a; };
static inline Col rgba(float r, float g, float b, float a = 1) { return {r, g, b, a}; }
static inline Col withA(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t}; }
static inline Col hsv(float h, float s, float v, float a = 1) {
  h = h - floorf(h);
  float r = fabsf(h * 6 - 3) - 1, g = 2 - fabsf(h * 6 - 2), b = 2 - fabsf(h * 6 - 4);
  r = sat(r); g = sat(g); b = sat(b);
  return {v * (1 - s + s * r), v * (1 - s + s * g), v * (1 - s + s * b), a};
}

struct Vtx { float x, y, u, v; Col c; float p[4]; };
static std::vector<Vtx> VB, VO;

enum { M_FILL = 0, M_CAP = 1, M_RING = 2, M_TEXT = 3, M_SOFT = 4, M_BOX = 5, M_ADD = 8 };

static inline void pushV(std::vector<Vtx>& L, float x, float y, float u, float v, Col c, float m, float a, float b, float d) {
  L.push_back({x, y, u, v, c, {m, a, b, d}});
}
static inline void quadP(std::vector<Vtx>& L, const float* xy, const float* uv, Col c, float m, float a, float b, float d) {
  static const int idx[6] = {0, 1, 2, 0, 2, 3};
  for (int k : idx) pushV(L, xy[k * 2], xy[k * 2 + 1], uv[k * 2], uv[k * 2 + 1], c, m, a, b, d);
}
static inline void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) {
  pushV(VO, x0, y0, 0, 0, c, 0, 0, 0, 0); pushV(VO, x1, y1, 0, 0, c, 0, 0, 0, 0); pushV(VO, x2, y2, 0, 0, c, 0, 0, 0, 0);
}
static inline void rectF(float x, float y, float w, float h, Col c) { tri(x, y, x + w, y, x + w, y + h, c); tri(x, y, x + w, y + h, x, y + h, c); }
// rounded box, x/y top-left
static void boxS(float x, float y, float w, float h, float r, Col c) {
  float hw = w * 0.5f, hh = h * 0.5f, cx = x + hw, cy = y + hh, e = 1.5f;
  r = std::min(r, std::min(hw, hh));
  float xy[8] = {x - e, y - e, x + w + e, y - e, x + w + e, y + h + e, x - e, y + h + e};
  float uv[8] = {-hw - e, -hh - e, hw + e, -hh - e, hw + e, hh + e, -hw - e, hh + e};
  (void)cx; (void)cy;
  quadP(VO, xy, uv, c, (float)M_BOX, hw, hh, r);
}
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
  quadP(VO, xy, uv, c, (float)(M_CAP + (add ? M_ADD : 0)), hl, r, glow);
}
static inline void discS(float x, float y, float r, Col c, float glow = 0, bool add = false) { capS(x, y, x, y, r, c, glow, add); }
static void ringS(float x, float y, float R, float th, Col c, float glow = 0, bool add = false) {
  float e = R + th + glow * 2.6f + 1.5f;
  float xy[8] = {x - e, y - e, x + e, y - e, x + e, y + e, x - e, y + e};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(VO, xy, uv, c, (float)(M_RING + (add ? M_ADD : 0)), R, th * 0.5f, glow);
}
static void softS(float x, float y, float r, Col c) {
  float xy[8] = {x - r, y - r, x + r, y - r, x + r, y + r, x - r, y + r};
  float uv[8] = {-1, -1, 1, -1, 1, 1, -1, 1};
  quadP(VO, xy, uv, c, (float)(M_SOFT + M_ADD), 0, 0, 0);
}
static void arcS(float x, float y, float R, float a0, float a1, float th, Col c, float glow = 0, bool add = false) {
  int n = (int)(fabsf(a1 - a0) * R / 7.0f) + 2;
  if (n > 200) n = 200;
  for (int i = 0; i < n; i++) {
    float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    capS(x + cosf(b0) * R, y + sinf(b0) * R, x + cosf(b1) * R, y + sinf(b1) * R, th * 0.5f, c, glow, add);
  }
}
// metaball splat: x,y centre px, r = drop radius px; the splat reaches 1.6 r so the surface sits at r
static const float BLOB_K = 1.6f;
static void blobS(float x, float y, float r, Col tc, float weight, float metal, float glow, float sparkle) {
  float e = r * BLOB_K;
  float xy[8] = {x - e, y - e, x + e, y - e, x + e, y + e, x - e, y + e};
  float uv[8] = {-1, -1, 1, -1, 1, 1, -1, 1};
  tc.a = weight;
  quadP(VB, xy, uv, tc, metal, glow, sparkle, r);
}

// ---- text ----
static float textW(const char* s, float size) {
  float k = size / FPX, w = 0;
  for (; *s; s++) { unsigned char ch = (unsigned char)*s; if (ch >= 32 && ch < 127) w += g_fontAdv[ch] * k; }
  return w;
}
// y is the top of the text line; align: 0 left, 1 centre, 2 right
static void text(float x, float y, const char* s, float size, Col c, int align = 0, float bold = 0, float glow = 0) {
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
      quadP(VO, xy, uv, c, (float)M_TEXT, bold, 0, glow);
    }
    x += g_fontAdv[ch] * k;
  }
}
// text that shrinks to fit a width
static void textFit(float x, float y, const char* s, float size, float maxW, Col c, int align = 0, float bold = 0) {
  float w = textW(s, size);
  if (w > maxW && w > 0) size *= maxW / w;
  text(x, y, s, size, c, align, bold);
}
// word-wrapped text; returns the height used
static float textWrap(float x, float y, const char* s, float size, float maxW, Col c, float lineH = 1.3f) {
  char line[256]; int ln = 0;
  float yy = y;
  const char* p = s;
  while (*p) {
    const char* wEnd = p;
    while (*wEnd && *wEnd != ' ' && *wEnd != '\n') wEnd++;
    char trial[256];
    int tl = ln;
    memcpy(trial, line, ln);
    if (tl) trial[tl++] = ' ';
    int wl = (int)(wEnd - p);
    if (tl + wl > 250) wl = 250 - tl;
    if (wl < 0) wl = 0;
    memcpy(trial + tl, p, wl); tl += wl; trial[tl] = 0;
    if (ln && textW(trial, size) > maxW) {
      line[ln] = 0; text(x, yy, line, size, c); yy += size * lineH;
      ln = 0;
      memcpy(line, p, wl); ln = wl;
    } else { memcpy(line, trial, tl); ln = tl; }
    p = wEnd;
    if (*p == '\n') { line[ln] = 0; text(x, yy, line, size, c); yy += size * lineH; ln = 0; p++; }
    else if (*p == ' ') p++;
  }
  if (ln) { line[ln] = 0; text(x, yy, line, size, c); yy += size * lineH; }
  return yy - y;
}
