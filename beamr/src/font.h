// Font atlas made at startup: GDI rasterises printable ASCII in a clean sans (Bahnschrift, falling back to Segoe UI)
// at 56px, then each pixel becomes a signed distance so text stays crisp and smooth at any size.
#pragma once
#include <vector>
#include <stdint.h>

static const uint32_t FONT_W = 1024, FONT_H = 512;
static const int FCELL_W = 64, FCELL_H = 80, FPAD_X = 8, FPAD_Y = 8, FPX = 56, FSPREAD = 8;
static std::vector<uint8_t> g_fontPix;
static float g_fontAdv[128];

static void fontInit() {
  g_fontPix.assign(FONT_W * FONT_H, 0);
  HDC dc = CreateCompatibleDC(0);
  BITMAPINFO bmi = {};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bmi.bmiHeader.biWidth = FONT_W; bmi.bmiHeader.biHeight = -(int)FONT_H;
  bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32; bmi.bmiHeader.biCompression = BI_RGB;
  void* bits = 0;
  HBITMAP bm = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, 0, 0);
  if (!bm || !bits) { DeleteDC(dc); return; }
  HGDIOBJ oldBm = SelectObject(dc, bm);
  HFONT fnt = CreateFontA(-FPX, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, DEFAULT_PITCH, "Bahnschrift");
  HGDIOBJ oldF = SelectObject(dc, fnt);
  char face[64] = {};
  GetTextFaceA(dc, 64, face);
  if (lstrcmpiA(face, "Bahnschrift") != 0) {
    SelectObject(dc, oldF); DeleteObject(fnt);
    fnt = CreateFontA(-FPX, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                      ANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
    SelectObject(dc, fnt);
  }
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, RGB(255, 255, 255));
  SetTextAlign(dc, TA_TOP | TA_LEFT);
  memset(bits, 0, FONT_W * FONT_H * 4);
  for (int c = 32; c < 127; c++) {
    int i = c - 32, cx = (i % 16) * FCELL_W, cy = (i / 16) * FCELL_H;
    char s[2] = {(char)c, 0};
    TextOutA(dc, cx + FPAD_X, cy + FPAD_Y, s, 1);
    SIZE sz; GetTextExtentPoint32A(dc, s, 1, &sz);
    g_fontAdv[c] = (float)sz.cx;
  }
  GdiFlush();
  // binary mask then brute-force signed distance within FSPREAD pixels
  std::vector<uint8_t> in(FONT_W * FONT_H);
  const uint32_t* px = (const uint32_t*)bits;
  for (uint32_t i = 0; i < FONT_W * FONT_H; i++) in[i] = ((px[i] >> 8) & 255) > 110;
  const int S = FSPREAD;
  for (int y = 0; y < (int)FONT_H; y++)
    for (int x = 0; x < (int)FONT_W; x++) {
      uint8_t me = in[y * FONT_W + x];
      int best = S * S + 1;
      int x0 = x - S < 0 ? 0 : x - S, x1 = x + S >= (int)FONT_W ? FONT_W - 1 : x + S;
      int y0 = y - S < 0 ? 0 : y - S, y1 = y + S >= (int)FONT_H ? FONT_H - 1 : y + S;
      for (int yy = y0; yy <= y1; yy++) {
        int dy = (yy - y) * (yy - y);
        if (dy >= best) continue;
        const uint8_t* row = &in[yy * FONT_W];
        for (int xx = x0; xx <= x1; xx++)
          if (row[xx] != me) { int d = dy + (xx - x) * (xx - x); if (d < best) best = d; }
      }
      float d = sqrtf((float)best) - 0.5f;
      if (d > S) d = (float)S;
      float sd = me ? d : -d;
      float v = 0.5f + sd / (2.0f * S);
      g_fontPix[y * FONT_W + x] = (uint8_t)(v < 0 ? 0 : v > 1 ? 255 : v * 255.0f + 0.5f);
    }
  SelectObject(dc, oldF); DeleteObject(fnt);
  SelectObject(dc, oldBm); DeleteObject(bm); DeleteDC(dc);
}
