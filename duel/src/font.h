// Text font: Aerobus Dotty (src/font_aerobus.inc, from assets/aerobusdotty.ttf) baked into the exe, rasterised by GDI
// with antialiasing at 24px into an atlas texture (linear sampling). Layout works in "units": capitals are 6 units
// tall, so g_fontK atlas pixels make one unit. text() puts a soft glow in the text's colour behind every string.
// A 5x7 built-in font stands in if the TTF can't be loaded.
#pragma once

static const uint32_t FONT_W = 512, FONT_H = 192;  // 16 x 6 cells of 32x32
static const int FCELL = 32;
static std::vector<uint8_t> g_fontPix;
static float g_fontAdv[128];  // in units
static float g_fontCapTop = 1, g_fontCapBot = 7;  // in units
static float g_fontK = 1;     // atlas pixels per unit

static const uint8_t FONT_TTF[] = {
#include "font_aerobus.inc"
};
static const uint8_t FONT57[95][5] = {
{0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x56,0x20,0x50},{0,0x08,0x07,0x03,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},{8,8,0x3E,8,8},{0,0x80,0x70,0x30,0},{8,8,8,8,8},{0,0,0x60,0x60,0},{0x20,0x10,8,4,2},
{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,9,7},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},{0,0,0x14,0,0},{0,0x40,0x34,0,0},{0,8,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x59,9,6},
{0x3E,0x41,0x5D,0x59,0x4E},{0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x41,0x51,0x73},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x1C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{3,1,0x7F,1,3},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x59,0x49,0x4D,0x43},{0,0x7F,0x41,0x41,0x41},{2,4,8,0x10,0x20},{0,0x41,0x41,0x41,0x7F},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},
{0,3,7,8,0},{0x20,0x54,0x54,0x78,0x40},{0x7F,0x28,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x28},{0x38,0x44,0x44,0x28,0x7F},{0x38,0x54,0x54,0x54,0x18},{0,8,0x7E,9,2},{0x18,0xA4,0xA4,0x9C,0x78},{0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},{0x20,0x40,0x40,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},{0x7C,4,0x78,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
{0xFC,0x18,0x24,0x24,0x18},{0x18,0x24,0x24,0x18,0xFC},{0x7C,8,4,4,8},{0x48,0x54,0x54,0x54,0x24},{4,4,0x3F,0x44,0x24},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x4C,0x90,0x90,0x90,0x7C},{0x44,0x64,0x54,0x4C,0x44},{0,8,0x36,0x41,0},{0,0,0x77,0,0},{0,0x41,0x36,8,0},{2,1,2,4,2} };

static void fontFallback() {
  for (int c = 0; c < 95; c++) {
    int cx = (c % 16) * FCELL, cy = (c / 16) * FCELL;
    for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) if (FONT57[c][i] >> j & 1) g_fontPix[(cy + j) * FONT_W + cx + i] = 255;
    g_fontAdv[c + 32] = 6;
  }
  g_fontCapTop = 0; g_fontCapBot = 6; g_fontK = 1;
}

static void fontInit() {
  g_fontPix.assign(FONT_W * FONT_H, 0);
  for (auto& a : g_fontAdv) a = 6;
  const uint8_t* d = FONT_TTF; size_t N = sizeof FONT_TTF;
  if (N < 12) { fontFallback(); return; }
  auto be16 = [&](size_t o) { return o + 2 <= N ? (uint32_t)(d[o] << 8 | d[o + 1]) : 0u; };
  auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
  wchar_t face[64] = {0}; uint32_t nt = be16(4);
  for (uint32_t i = 0; i < nt; i++) {
    size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue;
    size_t t = be32(r + 8); uint32_t cnt = be16(t + 2), so = be16(t + 4); int best = 0;
    for (uint32_t k = 0; k < cnt; k++) {
      size_t e = t + 6 + 12 * k; uint32_t plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10);
      if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
      if (plat == 3 || plat == 0) { int m = 0; for (uint32_t q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
      else if (plat == 1 && best < 1) { int m = 0; for (uint32_t q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; }
    }
  }
  DWORD nf = 0;
  if (!face[0] || !AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) { fontFallback(); return; }
  HFONT f = CreateFontW(-24, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
  if (!f) { fontFallback(); return; }
  HDC dc = CreateCompatibleDC(0);
  BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
  HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
  if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); fontFallback(); return; }
  HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f);
  SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
  wchar_t got[64] = {0}; GetTextFaceW(dc, 64, got);
  if (_wcsicmp(got, face) != 0) { SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); fontFallback(); return; }
  int top = 99, bot = 0;
  float advPx[128] = {};
  bool missing[95] = {};
  for (int c = 0; c < 95; c++) {
    memset(bits, 0, 64 * 64 * 4);
    wchar_t wc = (wchar_t)(c + 32);
    WORD gi = 0;
    if (c && GetGlyphIndicesW(dc, &wc, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR && gi == 0xFFFF) { missing[c] = true; continue; }
    TextOutW(dc, 1, 1, &wc, 1); GdiFlush();  // 1px margin so linear sampling doesn't bleed between cells
    SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz);
    int adv = sz.cx, right = 0;
    const uint32_t* px = (const uint32_t*)bits;
    int cx = (c % 16) * FCELL, cy = (c / 16) * FCELL;
    int lit = 0;
    for (int y = 0; y < FCELL - 1; y++)
      for (int x = 0; x < FCELL - 1; x++) {
        uint32_t v = px[y * 64 + x];
        int a = (int)(v & 0xff); if ((int)(v >> 8 & 0xff) > a) a = v >> 8 & 0xff; if ((int)(v >> 16 & 0xff) > a) a = v >> 16 & 0xff;
        if (a > 96) lit++;
      }
    // a glyph that's (nearly) blank isn't really there: Vasca's ':' is one of those
    if (c && (lit < 6 || (wc == L':' && lit < 24))) { missing[c] = true; continue; }
    for (int y = 0; y < FCELL - 1; y++)
      for (int x = 0; x < FCELL - 1; x++) {
        uint32_t v = px[y * 64 + x];
        int a = (int)(v & 0xff); if ((int)(v >> 8 & 0xff) > a) a = v >> 8 & 0xff; if ((int)(v >> 16 & 0xff) > a) a = v >> 16 & 0xff;
        if (!a) continue;
        g_fontPix[(cy + y) * FONT_W + cx + x] = (uint8_t)a;
        if (x > right) right = x;
        if (c == 'H' - 32 && a > 96) { if (y < top) top = y; if (y > bot) bot = y; }
      }
    if (right && adv < right) adv = right;
    if (adv > FCELL - 1) adv = FCELL - 1;
    advPx[c + 32] = (float)adv;
  }
  if (top >= bot) { top = 4; bot = 20; }
  g_fontK = (bot - top + 1) / 6.0f;  // capitals come out 6 units tall (Vasca runs wide; the old font was 7)
  g_fontCapTop = top / g_fontK; g_fontCapBot = g_fontCapTop + 5;
  for (int c = 32; c < 127; c++) g_fontAdv[c] = advPx[c] / g_fontK + 0.5f;  // a little extra tracking
  // characters Vasca doesn't have (':' among them) come from the built-in 5x7 font, scaled up to match
  for (int c = 1; c < 95; c++) {
    if (!missing[c]) continue;
    int cx = (c % 16) * FCELL, cy = (c / 16) * FCELL;
    float k = g_fontK * 6.0f / 7.0f;
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 8; j++)
        if (FONT57[c][i] >> j & 1)
          for (int y = (int)(top + j * k); y < (int)(top + (j + 1) * k) && y < FCELL - 1; y++)
            for (int x = (int)(1 + i * k); x < (int)(1 + (i + 1) * k) && x < FCELL - 1; x++) g_fontPix[(cy + y) * FONT_W + cx + x] = 255;
    g_fontAdv[c + 32] = 6 * 6.0f / 7.0f + 0.5f;
  }
  SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}

// ---- 2D drawing (pixels, y down) ----------------------------------------------------------------------------------
static float gScrW = 1280, gScrH = 720;
static void uiRect(float x, float y, float w, float h, float r, float g, float b, float a) {
  float c[4] = {r, g, b, a}; V3 n = {0, 0, 1};
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1);
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1); pv(gUi, {x, y + h, 0}, n, c, -1, -1);
}
static float textW(const char* s, float sc) {
  float w = 0;
  for (; *s; s++) { unsigned ch = (unsigned char)*s; if (ch >= 32 && ch < 127) w += g_fontAdv[ch] * sc; }
  return w;
}
// y is the top of the capital letters
static void text1(float x, float y, float sc, const char* s, float r, float g, float b, float a) {
  float c[4] = {r, g, b, a}; V3 n = {0, 0, 1};
  y -= g_fontCapTop * sc;
  const float G = (float)FCELL;
  for (; *s; s++) {
    unsigned ch = (unsigned char)*s;
    if (ch < 32 || ch >= 127) continue;
    int i = ch - 32;
    if (ch != ' ') {
      float u0 = (float)((i % 16) * FCELL) / FONT_W, v0 = (float)((i / 16) * FCELL) / FONT_H;
      float u1 = u0 + G / FONT_W, v1 = v0 + G / FONT_H;
      float w = G / g_fontK * sc;
      pv(gUi, {x, y, 0}, n, c, u0, v0); pv(gUi, {x + w, y, 0}, n, c, u1, v0); pv(gUi, {x + w, y + w, 0}, n, c, u1, v1);
      pv(gUi, {x, y, 0}, n, c, u0, v0); pv(gUi, {x + w, y + w, 0}, n, c, u1, v1); pv(gUi, {x, y + w, 0}, n, c, u0, v1);
    }
    x += g_fontAdv[ch] * sc;
  }
}
static float gTextGlow = 1.0f;  // glow strength (0 = none)
// text with a drop shadow and a glow; align 0 left, 1 centre, 2 right
static void text(float x, float y, float sc, const char* s, float r, float g, float b, float a = 1, int align = 0) {
  if (align) x -= textW(s, sc) * (align == 1 ? 0.5f : 1.0f);
  x = floorf(x); y = floorf(y);
  text1(x + sc, y + sc, sc, s, 0, 0, 0, a * 0.7f);
  if (gTextGlow > 0) {
    // two rings of faint copies in a brightened text colour: a soft halo that fades out about 3 units from the glyphs
    float gr = minf(1, r * 0.6f + 0.4f), gg = minf(1, g * 0.6f + 0.4f), gb = minf(1, b * 0.6f + 0.4f);
    static const float RING[3][2] = {{1.0f, 0.10f}, {2.0f, 0.06f}, {3.2f, 0.03f}};
    for (auto& ring : RING)
      for (int k = 0; k < 8; k++) {
        float ang = k * 0.7853982f + ring[0] * 0.4f;
        text1(x + cosf(ang) * ring[0] * sc, y + sinf(ang) * ring[0] * sc, sc, s, gr, gg, gb, a * ring[1] * gTextGlow);
      }
  }
  text1(x, y, sc, s, r, g, b, a);
}
static float capH(float sc) { return (g_fontCapBot - g_fontCapTop + 1) * sc; }
