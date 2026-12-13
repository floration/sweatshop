// Immediate-mode 2D drawing into one triangle list, in 640x360 virtual pixels (y down).
#pragma once
#include <vector>
#include <math.h>
#include <string.h>
#include "font.h"

struct Col { float r, g, b, a; };
static const Col WHITE  = {1.0f, 1.0f, 1.0f, 1.0f};
static const Col YELLOW = {1.0f, 0.86f, 0.12f, 1.0f};
static const Col RED    = {0.95f, 0.12f, 0.16f, 1.0f};  // everything that can kill you
static const Col BLACK  = {0.0f, 0.0f, 0.0f, 1.0f};
static inline Col withA(Col c, float a) { c.a *= a; return c; }

struct Vtx { float x, y; Col c; };
static std::vector<Vtx> V;

static const float PI = 3.14159265f;
static const float VW_PIX = 640, VH_PIX = 360;

static inline void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) {
  V.push_back({x0, y0, c}); V.push_back({x1, y1, c}); V.push_back({x2, y2, c});
}
static inline void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) {
  tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c);
}
static inline void rect(float x, float y, float w, float h, Col c) { quad(x, y, x + w, y, x + w, y + h, x, y + h, c); }
static inline void line(float x0, float y0, float x1, float y1, float t, Col c) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
  if (l < 1e-4f) return;
  float nx = -dy / l * t * 0.5f, ny = dx / l * t * 0.5f;
  quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}
static inline int segsFor(float r) { int n = (int)(r * 1.5f + 10); return n < 10 ? 10 : (n > 72 ? 72 : n); }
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
static inline void capsule(float x0, float y0, float x1, float y1, float r, Col c) {
  line(x0, y0, x1, y1, r * 2, c); disc(x0, y0, r, c); disc(x1, y1, r, c);
}

// 3x5 pixel font.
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
    case ',': return "000000000010100";
  }
  return nullptr;
}
static inline float textW(const char* s, float sc) {
  if (g_font.ok) {
    int fs = fontScale(sc), w = 0;
    for (; *s; s++) { unsigned char ch = (unsigned char)*s; if (ch < 128) w += g_font.adv[ch]; }
    return (float)(w * fs);
  }
  int n = (int)strlen(s); return n ? n * 4 * sc - sc : 0;
}
static void text(float x, float y, const char* s, float sc, Col c) {
  if (g_font.ok) {  // the TTF pixel font, one quad per horizontal run of ink
    int fs = fontScale(sc);
    x = floorf(x); y = floorf(y);
    for (; *s; s++) {
      unsigned char ch = (unsigned char)*s;
      if (ch >= 128) continue;
      const PixFont& F = g_font;
      int w = F.w[ch];
      for (int r = 0; r < F.cellH; r++) {
        const uint8_t* row = F.bits[ch].data() + r * w;
        for (int i = 0; i < w;) {
          if (!row[i]) { i++; continue; }
          int j = i; while (j < w && row[j]) j++;
          rect(x + i * fs, y + (r - F.capTop) * fs, (float)((j - i) * fs), (float)fs, c);
          i = j;
        }
      }
      x += F.adv[ch] * fs;
    }
    return;
  }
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
