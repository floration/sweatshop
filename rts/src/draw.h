// 2D drawing into the vertex list: sprites, solid rects, lines, iso rings and Determination text.
#pragma once

static inline void pushV(float x, float y, float u, float v, u32 c, float m) { V.push_back({x, y, u, v, c, m}); }
static void quadUV(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, u32 c, float mode) {
  pushV(x0, y0, u0, v0, c, mode); pushV(x1, y0, u1, v0, c, mode); pushV(x1, y1, u1, v1, c, mode);
  pushV(x0, y0, u0, v0, c, mode); pushV(x1, y1, u1, v1, c, mode); pushV(x0, y1, u0, v1, c, mode);
}
static void sprite(const Spr& s, float x, float y, float scale, u32 c = 0xffffffffu, float mode = 0) {
  quadUV(x, y, x + s.w * scale, y + s.h * scale, s.u0, s.v0, s.u1, s.v1, c, mode);
}
static void spriteWH(const Spr& s, float x, float y, float w, float h, u32 c = 0xffffffffu, float mode = 0) {
  quadUV(x, y, x + w, y + h, s.u0, s.v0, s.u1, s.v1, c, mode);
}
static void whiteUV(float& u, float& v) { u = (g_white.ax + 4) / (float)ATLAS; v = (g_white.ay + 4) / (float)ATLAS; }
static void rect(float x, float y, float w, float h, u32 c) {
  float u, v; whiteUV(u, v);
  quadUV(x, y, x + w, y + h, u, v, u, v, c, 1);
}
static void outlineRect(float x, float y, float w, float h, u32 c) {
  rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c);
}
static void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) {
  float u, v; whiteUV(u, v);
  pushV(x0, y0, u, v, c, 1); pushV(x1, y1, u, v, c, 1); pushV(x2, y2, u, v, c, 1);
}
static void line(float x0, float y0, float x1, float y1, float t, u32 c) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
  if (l < 1e-4f) { rect(x0 - t * 0.5f, y0 - t * 0.5f, t, t, c); return; }
  float nx = -dy / l * t * 0.5f, ny = dx / l * t * 0.5f;
  float u, v; whiteUV(u, v);
  pushV(x0 + nx, y0 + ny, u, v, c, 1); pushV(x1 + nx, y1 + ny, u, v, c, 1); pushV(x1 - nx, y1 - ny, u, v, c, 1);
  pushV(x0 + nx, y0 + ny, u, v, c, 1); pushV(x1 - nx, y1 - ny, u, v, c, 1); pushV(x0 - nx, y0 - ny, u, v, c, 1);
}
static inline u32 withAlpha(u32 c, float a) { int A = (int)(fminf(1, fmaxf(0, a)) * 255); return (c & 0xffffff) | (u32)A << 24; }

static int textWidth(const char* s) {
  int w = 0;
  for (; *s; s++) { unsigned ch = (unsigned char)*s; if (ch < 128) w += g_glyph[ch].adv; }
  return w;
}
// y is the top of the capitals.
static int text(float x, float y, const char* s, u32 c, bool shadow = true) {
  float x0 = x;
  x = floorf(x); y = floorf(y);
  for (; *s; s++) {
    unsigned ch = (unsigned char)*s;
    if (ch >= 128) continue;
    const Glyph& g = g_glyph[ch];
    if (ch != ' ') {
      if (shadow) sprite(g.s, x + 1, y - g_fontCapTop + 1, 1, rgba(8, 8, 12, (c >> 24) & 255), 1);
      sprite(g.s, x, y - g_fontCapTop, 1, c, 1);
    }
    x += g.adv;
  }
  return (int)(x - x0);
}
static void textC(float cx, float y, const char* s, u32 c) { text(cx - textWidth(s) * 0.5f, y, s, c); }
