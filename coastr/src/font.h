// Text: GDI rasterises printable ASCII once at startup (bold Bahnschrift, else Segoe UI) into 1-bit glyphs, which are
// stored as horizontal pixel runs and drawn as little quads in the UI pass (MSAA keeps the edges clean).
#pragma once
#include "mesh.h"

static const int FPX = 40, FCW = 48, FCH = 56;
struct Run { uint8_t y, x0, x1; };
static std::vector<Run> g_glyph[128];
static float g_adv[128];

static void fontInit() {
  HDC dc = CreateCompatibleDC(0);
  BITMAPINFO bmi = {};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bmi.bmiHeader.biWidth = FCW; bmi.bmiHeader.biHeight = -FCH;
  bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32; bmi.bmiHeader.biCompression = BI_RGB;
  void* bits = 0;
  HBITMAP bm = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, 0, 0);
  if (!bm || !bits) { DeleteDC(dc); return; }
  HGDIOBJ oldBm = SelectObject(dc, bm);
  HFONT fnt = CreateFontA(-FPX, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                          NONANTIALIASED_QUALITY, DEFAULT_PITCH, "Bahnschrift");
  HGDIOBJ oldF = SelectObject(dc, fnt);
  char face[64] = {};
  GetTextFaceA(dc, 64, face);
  if (lstrcmpiA(face, "Bahnschrift") != 0) {
    SelectObject(dc, oldF); DeleteObject(fnt);
    fnt = CreateFontA(-FPX, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                      NONANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
    SelectObject(dc, fnt);
  }
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, RGB(255, 255, 255));
  SetTextAlign(dc, TA_TOP | TA_LEFT);
  for (int c = 32; c < 127; c++) {
    memset(bits, 0, FCW * FCH * 4);
    char s[2] = {(char)c, 0};
    TextOutA(dc, 2, 2, s, 1);
    GdiFlush();
    SIZE sz; GetTextExtentPoint32A(dc, s, 1, &sz);
    g_adv[c] = (float)sz.cx;
    const uint32_t* px = (const uint32_t*)bits;
    for (int y = 0; y < FCH; y++) {
      int x = 0;
      while (x < FCW) {
        while (x < FCW && ((px[y * FCW + x] >> 8) & 255) < 128) x++;
        if (x >= FCW) break;
        int x0 = x;
        while (x < FCW && ((px[y * FCW + x] >> 8) & 255) >= 128) x++;
        g_glyph[c].push_back({(uint8_t)y, (uint8_t)x0, (uint8_t)x});
      }
    }
  }
  SelectObject(dc, oldF); DeleteObject(fnt);
  SelectObject(dc, oldBm); DeleteObject(bm); DeleteDC(dc);
}

// size = cap-ish height in pixels
static float textW(const char* s, float size) {
  float k = size / FPX, w = 0;
  for (; *s; s++) { int c = (unsigned char)*s; if (c >= 32 && c < 127) w += g_adv[c] * k; }
  return w;
}
static void text(Mesh& o, float x, float y, float size, const char* s, uint32_t col, int align = 0) {
  float k = size / FPX;
  if (align == 1) x -= textW(s, size) * 0.5f;
  if (align == 2) x -= textW(s, size);
  for (; *s; s++) {
    int c = (unsigned char)*s;
    if (c < 32 || c >= 127) continue;
    for (const Run& r : g_glyph[c]) rect2(o, x + (r.x0 - 2) * k, y + (r.y - 2) * k, (r.x1 - r.x0) * k, k, col);
    x += g_adv[c] * k;
  }
}
// text with a soft dark drop shadow
static void textS(Mesh& o, float x, float y, float size, const char* s, uint32_t col, int align = 0, float a = 1) {
  float off = size * 0.06f + 1;
  text(o, x + off, y + off, size, s, pm(v3(0, 0, 0), 0.55f * a), align);
  text(o, x, y, size, s, col, align);
}
