// Immediate-mode 2D drawing. Games draw on a fixed 960x720 canvas (LW x LH) that is rasterised at half size into a
// 480x360 pixel picture (SW x SH) with hard edges, then blown up to the window with nearest filtering and snapped to
// a 32-colour palette (see shaders/blit.frag). Shapes are quads carrying SDF parameters (see shaders/shape.frag).
#pragma once
#include <vector>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "font.h"

static const float LW = 960, LH = 720;
static const int SW = 480, SH = 360;
static float g_S = 0.5f, g_ox = 0, g_oy = 0;  // canvas -> picture pixels
static inline float TX(float x) { return x * g_S + g_ox; }
static inline float TY(float y) { return y * g_S + g_oy; }

struct Col { float r, g, b, a; };
static inline Col rgba(float r, float g, float b, float a = 1) { return {r, g, b, a}; }
static inline Col hexc(unsigned h, float a = 1) { return {((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f, a}; }
static inline Col withA(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t}; }
static inline Col shade(Col c, float k) { return k < 0 ? mixc(c, rgba(0, 0, 0, c.a), -k) : mixc(c, rgba(1, 1, 1, c.a), k); }
static const Col WHITE = {1, 1, 1, 1}, BLACK = {0, 0, 0, 1}, INK = {0.094f, 0.078f, 0.145f, 1};
// ENDESGA 32, the palette the picture is snapped to; UI colours are picked straight from it
enum : unsigned {
  E_DARK = 0x181425, E_NAVY = 0x262B44, E_SLATE = 0x3A4466, E_GREY = 0x5A6988, E_LGREY = 0x8B9BB4, E_PALE = 0xC0CBDC,
  E_RED = 0xE43B44, E_CRIMSON = 0xA22633, E_ORANGE = 0xF77622, E_GOLD = 0xFEAE34, E_YELLOW = 0xFEE761, E_GREEN = 0x63C74D,
  E_DGREEN = 0x3E8948, E_FOREST = 0x265C42, E_TEAL = 0x193C3E, E_BLUE = 0x0099DB, E_DBLUE = 0x124E89, E_CYAN = 0x2CE8F5,
  E_PINK = 0xF6757A, E_MAGENTA = 0xB55088, E_PLUM = 0x68386C, E_SKIN = 0xE8B796, E_TAN = 0xE4A672, E_BROWN = 0xB86F50,
  E_DBROWN = 0x733E39, E_ROSE = 0xFF0044, E_SAND = 0xEAD4AA, E_RUST = 0xBE4A2F, E_CLAY = 0xD77643, E_MAROON = 0x3E2731
};

struct Vtx { float x, y, u, v; Col c; float p[4]; };
static std::vector<Vtx> VB;
struct Clip { uint32_t at; bool on; float x0, y0, x1, y1; };
static std::vector<Clip> g_clips;
static inline uint32_t tmin_u(uint32_t a, uint32_t b) { return a < b ? a : b; }
// clip everything drawn after this to a canvas rectangle (until clipOff)
static void clipOn(float x, float y, float w, float h) { g_clips.push_back({(uint32_t)VB.size(), true, TX(x), TY(y), TX(x + w), TY(y + h)}); }
static void clipOff() { g_clips.push_back({(uint32_t)VB.size(), false, 0, 0, 0, 0}); }

static const float PI = 3.14159265f;
enum { M_FILL = 0, M_CAP = 1, M_RING = 2, M_TEXT = 3, M_SOFT = 4, M_BOX = 5, M_BOXO = 6, M_ADD = 8 };

static inline void pushV(float x, float y, float u, float v, Col c, float m, float a, float b, float d) {
  VB.push_back({x, y, u, v, c, {m, a, b, d}});
}
// raw pixel-space quad
static inline void quadP(const float* xy, const float* uv, Col c, float m, float a, float b, float d) {
  int idx[6] = {0, 1, 2, 0, 2, 3};
  for (int k : idx) pushV(xy[k * 2], xy[k * 2 + 1], uv[k * 2], uv[k * 2 + 1], c, m, a, b, d);
}

// ---- canvas-space primitives ----
static inline void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) {
  pushV(TX(x0), TY(y0), 0, 0, c, 0, 0, 0, 0); pushV(TX(x1), TY(y1), 0, 0, c, 0, 0, 0, 0); pushV(TX(x2), TY(y2), 0, 0, c, 0, 0, 0, 0);
}
static inline void rectF(float x, float y, float w, float h, Col c) {
  tri(x, y, x + w, y, x + w, y + h, c); tri(x, y, x + w, y + h, x, y + h, c);
}
static void gradRect(float x, float y, float w, float h, Col top, Col bot) {
  float X0 = TX(x), Y0 = TY(y), X1 = TX(x + w), Y1 = TY(y + h);
  pushV(X0, Y0, 0, 0, top, 0, 0, 0, 0); pushV(X1, Y0, 0, 0, top, 0, 0, 0, 0); pushV(X1, Y1, 0, 0, bot, 0, 0, 0, 0);
  pushV(X0, Y0, 0, 0, top, 0, 0, 0, 0); pushV(X1, Y1, 0, 0, bot, 0, 0, 0, 0); pushV(X0, Y1, 0, 0, bot, 0, 0, 0, 0);
}
// capsule from a to b, radius r, glow (0 = none)
static void cap(float ax, float ay, float bx, float by, float r, Col c, float glow = 0, bool add = false) {
  ax = TX(ax); ay = TY(ay); bx = TX(bx); by = TY(by); r *= g_S; glow *= g_S;
  if (r < 0.6f) r = 0.6f;  // thin lines stay at least one pixel wide instead of breaking up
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
static inline void disc(float x, float y, float r, Col c, float glow = 0) { cap(x, y, x, y, r, c, glow); }
// ellipse: a stretched disc (edge softness differs slightly along the stretched axis, invisible at these sizes)
static void ellipse(float x, float y, float rx, float ry, Col c) {
  float X = TX(x), Y = TY(y), r = rx * g_S, e = r + 1.5f, k = ry / rx;
  float xy[8] = {X - e, Y - e * k, X + e, Y - e * k, X + e, Y + e * k, X - e, Y + e * k};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(xy, uv, c, (float)M_CAP, 0, r, 0);
}
static void ring(float x, float y, float Rr, float th, Col c, float glow = 0) {
  x = TX(x); y = TY(y); Rr *= g_S; th *= g_S; glow *= g_S;
  if (th < 1.2f) th = 1.2f;
  float e = Rr + th + glow * 2.6f + 1.5f;
  float xy[8] = {x - e, y - e, x + e, y - e, x + e, y + e, x - e, y + e};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(xy, uv, c, (float)M_RING, Rr, th * 0.5f, glow);
}
static void soft(float x, float y, float r, Col c) {
  x = TX(x); y = TY(y); r *= g_S;
  float xy[8] = {x - r, y - r, x + r, y - r, x + r, y + r, x - r, y + r};
  float uv[8] = {-1, -1, 1, -1, 1, 1, -1, 1};
  quadP(xy, uv, c, (float)(M_SOFT + M_ADD), 0, 0, 0);
}
// rounded box, top-left x,y
static void rbox(float x, float y, float w, float h, float r, Col c, bool outline = false) {
  float X = TX(x), Y = TY(y), W = w * g_S, H = h * g_S, Rr = r * g_S, e = 1.5f;
  float cx = X + W * 0.5f, cy = Y + H * 0.5f, hx = W * 0.5f, hy = H * 0.5f;
  if (Rr > hx) Rr = hx; if (Rr > hy) Rr = hy;
  float xy[8] = {cx - hx - e, cy - hy - e, cx + hx + e, cy - hy - e, cx + hx + e, cy + hy + e, cx - hx - e, cy + hy + e};
  float uv[8] = {-hx - e, -hy - e, hx + e, -hy - e, hx + e, hy + e, -hx - e, hy + e};
  quadP(xy, uv, c, (float)(outline ? M_BOXO : M_BOX), hx, hy, Rr);
}
// box with a darker drop edge underneath: the chunky handheld-menu look
// outlined, with a darker lip underneath and a light line along the top edge
static void panel(float x, float y, float w, float h, float r, Col c, float lip = 6) {
  rbox(x - 4, y - 4, w + 8, h + lip + 8, r + 4, hexc(0x181425));
  rbox(x, y + lip, w, h, r, shade(c, -0.4f));
  rbox(x, y, w, h, r, c);
  rbox(x + r * 0.6f + 4, y + 4, w - r * 1.2f - 8, 4, 2, withA(WHITE, 0.4f));
}
static void line(float ax, float ay, float bx, float by, float th, Col c) { cap(ax, ay, bx, by, th * 0.5f, c); }
static void arc(float x, float y, float Rr, float a0, float a1, float th, Col c) {
  int n = (int)(fabsf(a1 - a0) * Rr / 8.0f) + 2;
  for (int i = 0; i < n; i++) {
    float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    cap(x + cosf(b0) * Rr, y + sinf(b0) * Rr, x + cosf(b1) * Rr, y + sinf(b1) * Rr, th * 0.5f, c);
  }
}
static void star(float x, float y, float r, Col c, float rot = 0) {
  float ri = r * 0.45f;
  for (int i = 0; i < 5; i++) {
    float a0 = rot - PI / 2 + i * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5;
    float ox = x + cosf(a0) * r, oy = y + sinf(a0) * r;
    tri(x, y, ox, oy, x + cosf(a1) * ri, y + sinf(a1) * ri, c);
    tri(x, y, ox, oy, x + cosf(a2) * ri, y + sinf(a2) * ri, c);
  }
}
static void heart(float x, float y, float r, Col c) {
  disc(x - r * 0.5f, y - r * 0.2f, r * 0.55f, c);
  disc(x + r * 0.5f, y - r * 0.2f, r * 0.55f, c);
  tri(x - r * 1.03f, y - r * 0.02f, x + r * 1.03f, y - r * 0.02f, x, y + r, c);
}
static void diamond(float x, float y, float rx, float ry, Col c) {
  tri(x, y - ry, x + rx, y, x, y + ry, c); tri(x, y - ry, x, y + ry, x - rx, y, c);
}

// ---- text (y = top of the line box of height `size`; align 0 left, 1 centre, 2 right) ----
// The pixel font only comes in whole multiples of its 8px size; `size` (canvas units) picks the nearest one.
static inline int fontK(float size) { int k = (int)floorf(size * g_S / 8.0f + 0.5f); return k < 1 ? 1 : k; }
static float textW(const char* s, float size) {
  int k = fontK(size); float w = 0;
  for (; *s; s++) { unsigned char ch = (unsigned char)*s; if (ch >= 32 && ch < 127) w += g_fontAdv[ch] * k; }
  return w / g_S;
}
static void text(float x, float y, const char* s, float size, Col c, int align = 0, float bold = 0) {
  (void)bold;
  float w = textW(s, size);
  if (align == 1) x -= w * 0.5f; else if (align == 2) x -= w;
  int k = fontK(size);
  float capH = (float)(g_fontCapBot - g_fontCapTop + 1) * k;
  float px = floorf(TX(x) + 0.5f), py = floorf(TY(y) + (size * g_S - capH) * 0.5f - g_fontCapTop * k + 0.5f);
  for (; *s; s++) {
    unsigned char ch = (unsigned char)*s;
    if (ch < 32 || ch >= 127) continue;
    if (ch != ' ') {
      int i = ch - 32;
      float u0 = (float)((i % 16) * FCELL) / FONT_W, v0 = (float)((i / 16) * FCELL) / FONT_H;
      float u1 = u0 + (float)FCELL / FONT_W, v1 = v0 + (float)FCELL / FONT_H;
      float qw = (float)FCELL * k;
      float xy[8] = {px, py, px + qw, py, px + qw, py + qw, px, py + qw};
      float uv[8] = {u0, v0, u1, v0, u1, v1, u0, v1};
      quadP(xy, uv, c, (float)M_TEXT, 0, 0, 0);
    }
    px += g_fontAdv[ch] * k;
  }
}
// biggest size (in whole font steps) at or below `size` that fits in maxW
static float fitSize(const char* s, float size, float maxW) { while (size > 16 && textW(s, size) > maxW) size -= 16; return size; }
// text with a hard one-pixel drop shadow (scaled with the font), the default for HUD labels
static void textS(float x, float y, const char* s, float size, Col c, int align = 0) {
  float o = fontK(size) / g_S;
  text(x + o, y + o, s, size, rgba(0.09f, 0.07f, 0.14f, 0.9f * c.a), align);
  text(x, y, s, size, c, align);
}
static const char* fmt(const char* f, ...) {
  static char buf[8][256]; static int k = 0;
  k = (k + 1) & 7;
  va_list ap; va_start(ap, f); vsnprintf(buf[k], 256, f, ap); va_end(ap);
  return buf[k];
}
