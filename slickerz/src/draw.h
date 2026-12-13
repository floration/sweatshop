// Immediate-mode drawing into one triangle list, in 320x180 virtual pixels (y down). Colours come from a fixed
// 32-entry palette (the fragment shader snaps everything to it). A simple perspective camera hangs over the screen
// centre so things with height (buildings, choppers, particles) lean away from the middle of the screen.
#pragma once
#include <vector>
#include <math.h>
#include <string.h>
#include <stdint.h>

struct Col { float r, g, b, a; };
struct Vtx { float x, y; Col c; };
static std::vector<Vtx> V;

static const float PI = 3.14159265f;
// The render target is half the window size (every pixel shows as 2x2 on screen), g_rw x g_rh. The HUD is laid out
// in an SW x SH space (about 320x180, wider on wide screens) scaled up by the whole number g_hs. The world uses the
// same space centred on (SW/2, SH/2) but scaled by the zoom. Every vertex is mapped through g_tz.
static float SW = 320, SH = 180;
static float g_rw = 640, g_rh = 360, g_hs = 2;
static float g_tz = 2;
static void setLayout(float rw, float rh) {
  g_rw = rw; g_rh = rh;
  g_hs = floorf(fminf(rw / 320.0f, rh / 180.0f));
  if (g_hs < 1) g_hs = 1;
  SW = rw / g_hs; SH = rh / g_hs;
}

static const uint32_t PALHEX[32] = {
  0x0b0a12, 0x1a1a2e, 0x2b2d42, 0x3d405b, 0x575a7a, 0x8d8fa8, 0xc9cbd9, 0xf4f4f0,
  0x1d2b53, 0x2958b8, 0x4a8cff, 0x8fd3ff, 0x3a1a2e, 0x7e2553, 0xc3264b, 0xff5468,
  0x5a2a12, 0xab5236, 0xff8a3d, 0xffcf4a, 0xfff3a8, 0x10331f, 0x1f6b3a, 0x4fb84a,
  0xa6e36b, 0xe8b796, 0x9a6a4f, 0x6b3fa0, 0xb37ae6, 0x134a4a, 0x2aa198, 0xff77a8};
enum {
  C_BLACK, C_NAVY, C_SLATE, C_SLATE2, C_GRAY, C_LGRAY, C_PALE, C_WHITE,
  C_DBLUE, C_BLUE, C_BBLUE, C_CYAN, C_DPLUM, C_PLUM, C_RED, C_LRED,
  C_BROWN, C_RUST, C_ORANGE, C_YELLOW, C_PYELLOW, C_DGREEN, C_GREEN, C_LGREEN,
  C_LIME, C_SKIN, C_DSKIN, C_PURPLE, C_LAV, C_DTEAL, C_TEAL, C_PINK};
static inline Col P(int i, float a = 1) {
  uint32_t h = PALHEX[i & 31];
  return {((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f, a};
}
static inline Col shade(Col c, float k) { return {c.r * k, c.g * k, c.b * k, c.a}; }
static inline Col withA(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t}; }

static inline void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) {
  float z = g_tz, hx = SW * 0.5f, hy = SH * 0.5f, ox = g_rw * 0.5f, oy = g_rh * 0.5f;
  V.push_back({(x0 - hx) * z + ox, (y0 - hy) * z + oy, c});
  V.push_back({(x1 - hx) * z + ox, (y1 - hy) * z + oy, c});
  V.push_back({(x2 - hx) * z + ox, (y2 - hy) * z + oy, c});
}
static inline void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) {
  tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c);
}
static inline void rect(float x, float y, float w, float h, Col c) { quad(x, y, x + w, y, x + w, y + h, x, y + h, c); }
static inline void frame(float x, float y, float w, float h, Col c) {
  rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c);
}
static inline void line(float x0, float y0, float x1, float y1, float t, Col c) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
  if (l < 1e-4f) return;
  float nx = -dy / l * t * 0.5f, ny = dx / l * t * 0.5f;
  quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}
static inline int segsFor(float r) { int n = (int)(r * 1.2f + 8); return n < 8 ? 8 : (n > 64 ? 64 : n); }
static inline void disc(float x, float y, float r, Col c) {
  int n = segsFor(r);
  float px = x + r, py = y;
  for (int i = 1; i <= n; i++) {
    float a = i * 2 * PI / n, qx = x + cosf(a) * r, qy = y + sinf(a) * r;
    tri(x, y, px, py, qx, qy, c); px = qx; py = qy;
  }
}
static inline void arc(float x, float y, float r, float t, float a0, float a1, Col c) {
  int n = (int)(segsFor(r) * fabsf(a1 - a0) / (2 * PI)) + 2;
  float ri = r - t * 0.5f, ro = r + t * 0.5f;
  if (ri < 0) ri = 0;
  for (int i = 0; i < n; i++) {
    float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    float c0 = cosf(b0), s0 = sinf(b0), c1 = cosf(b1), s1 = sinf(b1);
    quad(x + c0 * ri, y + s0 * ri, x + c0 * ro, y + s0 * ro, x + c1 * ro, y + s1 * ro, x + c1 * ri, y + s1 * ri, c);
  }
}
static inline void ring(float x, float y, float r, float t, Col c) { arc(x, y, r, t, 0, 2 * PI, c); }

// ---- 3D-ish camera: world (x, y) on the ground, z up. Camera hovers CAMZ above the screen centre.
// The camera height grows when zoomed out, so buildings lean by about the same amount on screen at any zoom.
static float g_camz = 230;
static bool g_noWin = false;      // skip window detail (zoomed far out)
static float g_cx = 0, g_cy = 0;  // camera centre in world pixels (rounded each frame)
struct P2 { float x, y; };
// Fixed 3/4 oblique view: height goes up the screen with a slight lean to the right, the same everywhere, so
// buildings never splay out at the screen edges. You see the roof, the south wall and the west wall.
static const float LEAN_X = 0.3f, LEAN_Y = 0.8f;
static inline P2 proj(float x, float y, float z) {
  return {x - g_cx + SW * 0.5f + z * LEAN_X, y - g_cy + SH * 0.5f - z * LEAN_Y};
}
// draw-order key for the painter's sort: further south and further west is nearer the viewer
static inline float depthKey(float ySouth, float xWest) { return ySouth - xWest * (LEAN_X / LEAN_Y); }
static inline void pquad(P2 a, P2 b, P2 c, P2 d, Col col) { quad(a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y, col); }
static inline P2 bil(P2 a0, P2 a1, P2 b0, P2 b1, float u, float v) {
  P2 p = {a0.x + (a1.x - a0.x) * u, a0.y + (a1.y - a0.y) * u};
  P2 q = {b0.x + (b1.x - b0.x) * u, b0.y + (b1.y - b0.y) * u};
  return {p.x + (q.x - p.x) * v, p.y + (q.y - p.y) * v};
}
static inline uint32_t hash32(uint32_t h) { h ^= h >> 16; h *= 0x7feb352d; h ^= h >> 15; h *= 0x846ca68b; h ^= h >> 16; return h; }

// Lit / dark window grid on one wall face (a0-a1 bottom edge, b0-b1 top edge).
static void windows(P2 a0, P2 a1, P2 b0, P2 b1, float len, float h, uint32_t seed, float night) {
  int floors = (int)(h / 6), cols = (int)(len / 5);
  if (floors < 1 || cols < 1) return;
  if (floors > 10) floors = 10;
  for (int f = 0; f < floors; f++)
    for (int c = 0; c < cols; c++) {
      uint32_t r = hash32(seed + f * 131 + c * 7);
      bool lit = (r & 255) < (uint32_t)(70 + night * 60);
      float u0 = (c + 0.25f) / cols, u1 = (c + 0.75f) / cols, v0 = (f + 0.3f) / floors, v1 = (f + 0.75f) / floors;
      Col col = lit ? P(((r >> 8) & 3) == 0 ? C_PYELLOW : C_YELLOW) : P(C_BLACK, 0.7f);
      pquad(bil(a0, a1, b0, b1, u0, v0), bil(a0, a1, b0, b1, u1, v0), bil(a0, a1, b0, b1, u1, v1), bil(a0, a1, b0, b1, u0, v1), col);
    }
}

// Axis-aligned box from (x0,y0,z0) to (x1,y1,z1). Only the faces turned toward the camera are drawn, then the top.
static void prism(float x0, float y0, float x1, float y1, float z0, float z1, Col side, Col top, uint32_t win = 0, float night = 0) {
  P2 b00 = proj(x0, y0, z0), b10 = proj(x1, y0, z0), b11 = proj(x1, y1, z0), b01 = proj(x0, y1, z0);
  P2 t00 = proj(x0, y0, z1), t10 = proj(x1, y0, z1), t11 = proj(x1, y1, z1), t01 = proj(x0, y1, z1);
  Col sx = shade(side, 0.78f), sy = shade(side, 0.6f);
  float h = z1 - z0;
  if (g_noWin) win = 0;
  // west wall then south wall (the only two that face the viewer), then the roof
  pquad(b00, b01, t01, t00, sx); if (win) windows(b00, b01, t00, t01, y1 - y0, h, win * 3 + 1, night);
  pquad(b01, b11, t11, t01, sy); if (win) windows(b01, b11, t01, t11, x1 - x0, h, win * 3 + 4, night);
  pquad(t00, t10, t11, t01, top);
}
static inline void cube(float x, float y, float r, float z0, float z1, Col side, Col top) { prism(x - r, y - r, x + r, y + r, z0, z1, side, top); }

// ---- 3x5 pixel font.
static const char* glyph(char ch) {
  switch (ch) {
    case '0': return "111101101101111"; case '1': return "010110010010111"; case '2': return "111001111100111";
    case '3': return "111001111001111"; case '4': return "101101111001001"; case '5': return "111100111001111";
    case '6': return "111100111101111"; case '7': return "111001001010010"; case '8': return "111101111101111";
    case '9': return "111101111001111"; case 'A': return "010101111101101"; case 'B': return "110101110101110";
    case 'C': return "011100100100011"; case 'D': return "110101101101110"; case 'E': return "111100110100111";
    case 'F': return "111100110100100"; case 'G': return "011100101101011"; case 'H': return "101101111101101";
    case 'I': return "111010010010111"; case 'J': return "001001001101010"; case 'K': return "101101110101101";
    case 'L': return "100100100100111"; case 'M': return "101111111101101"; case 'N': return "110101101101101";
    case 'O': return "010101101101010"; case 'P': return "110101110100100"; case 'Q': return "010101101110011";
    case 'R': return "110101110101101"; case 'S': return "011100010001110"; case 'T': return "111010010010010";
    case 'U': return "101101101101111"; case 'V': return "101101101101010"; case 'W': return "101101111111101";
    case 'X': return "101101010101101"; case 'Y': return "101101010010010"; case 'Z': return "111001010100111";
    case ':': return "000010000010000"; case '.': return "000000000000010"; case '-': return "000000111000000";
    case '/': return "001001010100100"; case '!': return "010010010000010"; case '+': return "000010111010000";
    case '%': return "101001010100101"; case '>': return "100010001010100"; case '<': return "001010100010001";
    case '(': return "010100100100010"; case ')': return "010001001001010"; case '^': return "010101000000000";
    case ',': return "000000000010100"; case '$': return "011110010011110"; case '?': return "111001010000010";
    case '=': return "000111000111000"; case '*': return "101010101000000"; case '\'': return "010010000000000";
    case '#': return "101111101111101"; case '[': return "110100100100110"; case ']': return "011001001001011";
  }
  return nullptr;
}
static inline float textW(const char* s, float sc) { int n = (int)strlen(s); return n ? n * 4 * sc - sc : 0; }
static void text(float x, float y, const char* s, float sc, Col c) {
  x = floorf(x); y = floorf(y);
  for (; *s; s++, x += 4 * sc) {
    char ch = *s;
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    const char* g = glyph(ch);
    if (!g) continue;
    for (int i = 0; i < 15; i++)
      if (g[i] == '1') rect(x + (i % 3) * sc, y + (i / 3) * sc, sc, sc, c);
  }
}
static inline void textC(float cx, float y, const char* s, float sc, Col c) { text(floorf(cx - textW(s, sc) * 0.5f), y, s, sc, c); }
static inline void textS(float x, float y, const char* s, float sc, Col c) { text(x + sc, y + sc, s, sc, P(C_BLACK)); text(x, y, s, sc, c); }
static inline void textCS(float cx, float y, const char* s, float sc, Col c) { textS(floorf(cx - textW(s, sc) * 0.5f), y, s, sc, c); }
