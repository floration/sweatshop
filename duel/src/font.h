// Text font: goochie's GLAMOROUS.otf (src/font_glamorous.inc, from assets/glamorous.otf) baked into the exe.
// Every text size is rasterised by GDI at its real pixel size (no scaling): the first time a size is asked for, its
// glyphs are drawn into a free strip of the atlas texture (gFontDirty makes the renderer re-upload it), and text is
// drawn 1:1 on whole pixels. A size is named by its capital-letter height in pixels, round(6 * sc), so layouts
// written in "units" (sc pixels per unit, capitals 6 units tall) keep working. text() gives every string a hard
// black shadow down and to the right (no glow). Characters the font lacks (and everything, if the TTF can't be loaded) come
// from a built-in 5x7 font at a whole-number scale.
#pragma once

// the glyph atlas: big enough that every text size a 4K screen uses fits at once (at 1024 rows a high-res UI
// filled it, and the reset-every-frame that followed garbled text and dropped the game to 10 fps)
static const uint32_t FONT_W = 4096, FONT_H = 4096;
static std::vector<uint8_t> g_fontPix;
static bool gFontDirty = false;

static const uint8_t FONT_TTF[] = {
#include "font_glamorous.inc"
};
// an optional second (hollow) cut layered over the first; none with the current font
static const uint8_t FONT_TTF2[] = {0};
static const uint8_t FONT57[95][5] = {
{0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x56,0x20,0x50},{0,0x08,0x07,0x03,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},{8,8,0x3E,8,8},{0,0x80,0x70,0x30,0},{8,8,8,8,8},{0,0,0x60,0x60,0},{0x20,0x10,8,4,2},
{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,9,7},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},{0,0,0x14,0,0},{0,0x40,0x34,0,0},{0,8,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x59,9,6},
{0x3E,0x41,0x5D,0x59,0x4E},{0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x41,0x51,0x73},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x1C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{3,1,0x7F,1,3},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x59,0x49,0x4D,0x43},{0,0x7F,0x41,0x41,0x41},{2,4,8,0x10,0x20},{0,0x41,0x41,0x41,0x7F},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},
{0,3,7,8,0},{0x20,0x54,0x54,0x78,0x40},{0x7F,0x28,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x28},{0x38,0x44,0x44,0x28,0x7F},{0x38,0x54,0x54,0x54,0x18},{0,8,0x7E,9,2},{0x18,0xA4,0xA4,0x9C,0x78},{0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},{0x20,0x40,0x40,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},{0x7C,4,0x78,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
{0xFC,0x18,0x24,0x24,0x18},{0x18,0x24,0x24,0x18,0xFC},{0x7C,8,4,4,8},{0x48,0x54,0x54,0x54,0x24},{4,4,0x3F,0x44,0x24},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x4C,0x90,0x90,0x90,0x7C},{0x44,0x64,0x54,0x4C,0x44},{0,8,0x36,0x41,0},{0,0,0x77,0,0},{0,0x41,0x36,8,0},{2,1,2,4,2} };

// one glyph of one size: its atlas rectangle, where that rectangle sits relative to the pen (x) and the top of the
// capitals (y), and how far the pen moves on
struct Glyph { int ax, ay, w, h, ox, oy, adv; };
// g: the font; h: the hollow cut when there is one, otherwise each glyph's baked drop shadow (w = 0 where missing)
struct FontSize { int cap; int shL = 0; Glyph g[95]; Glyph h[95]; };
static int gTextShadow = 1;  // F1 debug TEXT SHADOW: shadow length down-right, in pixels x the UI scale
// the shadow length in pixels for text of capital height cap (TEXT SHADOW x the UI scale for that size)
static int shadowLen(int cap) { return gTextShadow * std::max(1, (int)lroundf(cap / 6.0f)); }
static std::vector<FontSize*> g_sizes;

// GDI state, kept for rasterising new sizes
static wchar_t g_face[64] = {0}, g_face2[64] = {0};
static bool g_ttfOK = false, g_ttf2OK = false;
static float g_capRatio = 0.7f;  // capital height / em height, measured once
static HDC g_fdc = 0;
static HBITMAP g_fbm = 0;
static void* g_fbits = 0;
static const int FDIB = 256;
// atlas shelf packing
static int g_shX = 1, g_shY = 1, g_shH = 0;

static bool g_atlasFull = false;  // a glyph didn't fit (fontSize then starts the atlas over)
static bool atlasAlloc(int w, int h, int& x, int& y) {
  if (g_shX + w + 1 > (int)FONT_W) { g_shX = 1; g_shY += g_shH + 1; g_shH = 0; }
  if (g_shY + h + 1 > (int)FONT_H) { g_atlasFull = true; return false; }
  x = g_shX; y = g_shY;
  g_shX += w + 1;
  if (h > g_shH) g_shH = h;
  return true;
}
static int g_atlasResets = 0;
// weapon icons baked into the atlas (icons.h), one entry per icon and size
struct IconCache { int icon, box; Glyph g; };
static std::vector<IconCache> gIconCache;
static void atlasReset() {
  g_atlasResets++;
  gIconCache.clear();
  for (auto* s : g_sizes) delete s;
  g_sizes.clear();
  std::fill(g_fontPix.begin(), g_fontPix.end(), (uint8_t)0);
  g_shX = 1; g_shY = 1; g_shH = 0;
}

static uint8_t dibAt(int x, int y) {
  uint32_t v = ((const uint32_t*)g_fbits)[y * FDIB + x];
  int a = (int)(v & 0xff);
  if ((int)(v >> 8 & 0xff) > a) a = v >> 8 & 0xff;
  if ((int)(v >> 16 & 0xff) > a) a = v >> 16 & 0xff;
  return (uint8_t)a;
}

// Pixel fonts (blocky TTFs drawn on a pixel grid) only look right at their native size and whole multiples of it,
// without antialiasing. fontDetectPixelGrid tries em sizes 5..40 and looks for one where antialiased rendering
// leaves (almost) no partly-covered pixels: that is the native size. g_pixEm > 0 then makes every text size render
// at the nearest whole multiple of it, unantialiased.
static int g_pixEm = 0, g_pixCap = 0;
static void fontDetectPixelGrid() {
  const wchar_t* probe = L"HOWMAEX8ae";
  int bestEm = 0, bestCap = 0; float bestGrey = 1;
  for (int em = 5; em <= 40; em++) {
    HFONT f = CreateFontW(-em, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                          DEFAULT_PITCH | FF_DONTCARE, g_face);
    if (!f) continue;
    HGDIOBJ of = SelectObject(g_fdc, f);
    memset(g_fbits, 0, FDIB * FDIB * 4);
    TextOutW(g_fdc, 4, 4, probe, (int)wcslen(probe)); GdiFlush();
    int lit = 0, grey = 0, top = -1, bot = -1;
    for (int y = 0; y < FDIB; y++)
      for (int x = 0; x < FDIB; x++) {
        uint8_t a = dibAt(x, y);
        if (!a) continue;
        lit++;
        if (a < 230) grey++;
      }
    // capital height at this size, from 'H' alone
    memset(g_fbits, 0, FDIB * FDIB * 4);
    wchar_t wc = L'H';
    TextOutW(g_fdc, 4, 4, &wc, 1); GdiFlush();
    for (int y = 0; y < FDIB; y++)
      for (int x = 0; x < FDIB; x++) if (dibAt(x, y) > 128) { if (top < 0) top = y; bot = y; break; }
    SelectObject(g_fdc, of);
    DeleteObject(f);
    if (lit < 20 || top < 0) continue;
    float g = (float)grey / lit;
    if (g < bestGrey - 0.005f) { bestGrey = g; bestEm = em; bestCap = bot - top + 1; }
  }
  if (bestEm && bestGrey < 0.04f) { g_pixEm = bestEm; g_pixCap = bestCap; }
}

static void buildSize(FontSize& fs);
static std::vector<Vtx> gUiShadow, gUiFace;  // queued text (see textFlush)
static FontSize& fontSize(int cap) {
  if (cap < 4) cap = 4;
  if (cap > 120) cap = 120;
  for (auto* s : g_sizes) if (s->cap == cap) return *s;
  FontSize* s = new FontSize();
  s->cap = cap;
  g_atlasFull = false;
  buildSize(*s);
  if (g_atlasFull) {
    // no room left: start the atlas over with just this size (the others rebuild as they're used). Text already
    // queued this frame points into the wiped atlas, so that queue is dropped (one frame without it) rather than
    // drawn as garbage. With the 4096x4096 atlas this should never come up in play.
    atlasReset();
    gUiShadow.clear(); gUiFace.clear();
    g_atlasFull = false;
    buildSize(*s);
  }
  g_sizes.push_back(s);
  gFontDirty = true;
  return *s;
}

// a 5x7 stand-in glyph at a whole-number scale, capitals as tall as the real font's
static void fallbackGlyph(FontSize& fs, int c) {
  int k = std::max(1, (int)lroundf(fs.cap / 7.0f));
  Glyph& g = fs.g[c];
  g.w = 5 * k; g.h = 8 * k; g.ox = 0; g.oy = fs.cap - 7 * k; g.adv = 6 * k;
  if (!atlasAlloc(g.w, g.h, g.ax, g.ay)) { g.w = g.h = 0; return; }
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 8; j++)
      if (FONT57[c][i] >> j & 1)
        for (int y = 0; y < k; y++)
          for (int x = 0; x < k; x++) g_fontPix[(size_t)(g.ay + j * k + y) * FONT_W + g.ax + i * k + x] = 255;
}

static void buildSize(FontSize& fs) {
  memset(fs.g, 0, sizeof fs.g);
  memset(fs.h, 0, sizeof fs.h);
  int tracking = std::max(1, (int)lroundf(fs.cap * 0.1f));
  HFONT f = 0, f2 = 0;
  if (g_ttfOK) {
    int em = std::max(4, (int)lroundf(fs.cap / g_capRatio));
    DWORD quality = ANTIALIASED_QUALITY;
    if (g_pixEm) {
      // pixel font: the nearest whole multiple of its native size, hard-edged
      int k = std::max(1, (int)lroundf((float)fs.cap / g_pixCap));
      em = g_pixEm * k;
      quality = NONANTIALIASED_QUALITY;
    }
    f = CreateFontW(-em, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, quality,
                    DEFAULT_PITCH | FF_DONTCARE, g_face);
    if (g_ttf2OK)
      f2 = CreateFontW(-em, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, quality,
                       DEFAULT_PITCH | FF_DONTCARE, g_face2);
  }
  if (!f) {
    for (int c = 0; c < 95; c++) { if (c) fallbackGlyph(fs, c); else fs.g[0].adv = 6 * std::max(1, (int)lroundf(fs.cap / 7.0f)); }
    return;
  }
  HGDIOBJ of = SelectObject(g_fdc, f);
  const int pad = 4;
  fs.shL = g_ttf2OK ? 0 : shadowLen(fs.cap);
  // Smooth edges: unless it's a pixel font (or the hollow-cut path), each glyph is drawn SS times bigger and
  // averaged down SSxSS -> 1, so the antialiasing doesn't depend on GDI (many fonts tell GDI not to smooth at
  // small sizes). SS shrinks for big text so the big glyph still fits the scratch bitmap.
  int ss = 1;
  HFONT fh = 0;
  int emNow = std::max(4, (int)lroundf(fs.cap / g_capRatio));
  if (!g_pixEm && !g_ttf2OK) {
    ss = std::min(4, (FDIB - 8 * 4) / std::max(1, emNow * 3 / 2));
    if (ss >= 2) {
      fh = CreateFontW(-emNow * ss, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_face);
      if (!fh) ss = 1;
    } else ss = 1;
  }
  // characters the font hasn't got (Dalmation lacks brackets, the colon and more) come from Windows' Impact,
  // slanted to sit with the italic letters, through the same smoothing; the 5x7 bitmap font only if that fails too
  HFONT fsys = CreateFontW(-emNow * ss, 0, 0, 0, FW_NORMAL, TRUE, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                           ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Impact");
  HFONT fsys1 = CreateFontW(-emNow, 0, 0, 0, FW_NORMAL, TRUE, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Impact");
  bool useSys = false;
  static uint8_t lo[FDIB * FDIB];
  const int LW = FDIB / ss;
  // draw one character at the pen (pad, pad) and leave its 1x coverage in lo
  auto drawChar = [&](wchar_t wc) {
    memset(g_fbits, 0, FDIB * FDIB * 4);
    HFONT use = useSys ? fsys : fh;
    if (use) SelectObject(g_fdc, use);
    TextOutW(g_fdc, pad * ss, pad * ss, &wc, 1); GdiFlush();
    if (use) SelectObject(g_fdc, f);
    for (int y = 0; y < LW; y++)
      for (int x = 0; x < LW; x++) {
        int s = 0;
        for (int j = 0; j < ss; j++) for (int i = 0; i < ss; i++) s += dibAt(x * ss + i, y * ss + j);
        lo[y * LW + x] = (uint8_t)(s / (ss * ss));
      }
  };
  auto cov = [&](int x, int y) -> uint8_t { return x < LW && y < LW ? lo[y * LW + x] : 0; };
  // where the capitals start, from 'H'
  int capTop = -1;
  {
    drawChar(L'H');
    for (int y = 0; y < LW && capTop < 0; y++)
      for (int x = 0; x < LW; x++) if (cov(x, y) > 96) { capTop = y; break; }
    if (capTop < 0) capTop = pad;
  }
  for (int c = 0; c < 95; c++) {
    wchar_t wc = (wchar_t)(c + 32);
    Glyph& g = fs.g[c];
    SIZE sz = {}; GetTextExtentPoint32W(g_fdc, &wc, 1, &sz);
    if (c == 0) { g.adv = sz.cx + tracking; continue; }
    int x0, y0, x1, y1, lit;
    int need = std::max(2, fs.cap * fs.cap / 40);
    bool got = false;
    for (int pass = 0; pass < 2 && !got; pass++) {
      useSys = pass == 1;
      if (useSys) {
        if (!fsys || !fsys1 || g_ttf2OK) break;
        HGDIOBJ o1 = SelectObject(g_fdc, fsys1);
        GetTextExtentPoint32W(g_fdc, &wc, 1, &sz);
        SelectObject(g_fdc, o1);
      } else {
        WORD gi = 0;
        if (GetGlyphIndicesW(g_fdc, &wc, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR && gi == 0xFFFF) continue;
      }
      drawChar(wc);
      x0 = FDIB; y0 = FDIB; x1 = -1; y1 = -1; lit = 0;
      for (int y = 0; y < LW; y++)
        for (int x = 0; x < LW; x++) {
          uint8_t a = cov(x, y);
          if (!a) continue;
          if (a > 96) lit++;
          if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
        }
      // a (nearly) blank glyph isn't really there
      got = !(x1 < 0 || lit < need / 4 || (wc == L':' && lit < need / 2));
    }
    useSys = false;
    if (!got) { fallbackGlyph(fs, c); continue; }
    g.w = x1 - x0 + 1; g.h = y1 - y0 + 1;
    g.ox = x0 - pad; g.oy = y0 - capTop;
    g.adv = std::max((int)sz.cx, x1 - pad + 1) + tracking;
    if (!atlasAlloc(g.w, g.h, g.ax, g.ay)) { g.w = g.h = 0; continue; }
    if (f2) {
      // under a hollow cut this layer is the white fill, so fill it solid: every pixel the outside can't reach
      // (flood from the box edge through uncovered pixels) becomes fully covered
      std::vector<uint8_t> out((size_t)g.w * g.h, 0);
      std::vector<int> st;
      auto seed = [&](int x, int y) {
        size_t i = (size_t)y * g.w + x;
        if (!out[i] && dibAt(x0 + x, y0 + y) < 128) { out[i] = 1; st.push_back((int)i); }
      };
      for (int x = 0; x < g.w; x++) { seed(x, 0); seed(x, g.h - 1); }
      for (int y = 0; y < g.h; y++) { seed(0, y); seed(g.w - 1, y); }
      while (!st.empty()) {
        int i = st.back(); st.pop_back();
        int x = i % g.w, y = i / g.w;
        if (x > 0) seed(x - 1, y); if (x + 1 < g.w) seed(x + 1, y);
        if (y > 0) seed(x, y - 1); if (y + 1 < g.h) seed(x, y + 1);
      }
      for (int y = 0; y < g.h; y++)
        for (int x = 0; x < g.w; x++)
          g_fontPix[(size_t)(g.ay + y) * FONT_W + g.ax + x] = out[(size_t)y * g.w + x] ? dibAt(x0 + x, y0 + y) : 255;
      continue;
    }
    for (int y = 0; y < g.h; y++)
      for (int x = 0; x < g.w; x++) g_fontPix[(size_t)(g.ay + y) * FONT_W + g.ax + x] = cov(x0 + x, y0 + y);
    // its drop shadow, baked as one smooth shape: the big (SS x) glyph still in the scratch bitmap is extruded
    // down-right (each pixel = the most covered pixel up-left of it along the diagonal, out to the shadow length),
    // then averaged down like the glyph. Stamping the glyph at every whole-pixel step instead gave the slanted
    // sides hard stair steps.
    int L = fs.shL;
    if (L > 0) {
      int Lh = L * ss, hx0 = x0 * ss, hy0 = y0 * ss, hw = g.w * ss, hh = g.h * ss;
      int SW = hw + Lh, SH = hh + Lh;
      static std::vector<uint8_t> sh;
      sh.assign((size_t)SW * SH, 0);
      for (int y = 0; y < SH; y++)
        for (int x = 0; x < SW; x++) {
          uint8_t mx = 0;
          for (int k = 0; k <= Lh; k++) {
            int sx = x - k, sy = y - k;
            if (sx < 0 || sy < 0) break;
            if (sx >= hw || sy >= hh) continue;
            int X = hx0 + sx, Y = hy0 + sy;
            if (X >= FDIB || Y >= FDIB) continue;
            uint8_t v = dibAt(X, Y);
            if (v > mx) { mx = v; if (mx == 255) break; }
          }
          sh[(size_t)y * SW + x] = mx;
        }
      Glyph& sg = fs.h[c];
      sg.w = g.w + L; sg.h = g.h + L; sg.ox = g.ox; sg.oy = g.oy; sg.adv = g.adv;
      if (!atlasAlloc(sg.w, sg.h, sg.ax, sg.ay)) { sg.w = sg.h = 0; continue; }
      for (int y = 0; y < sg.h; y++)
        for (int x = 0; x < sg.w; x++) {
          int s = 0;
          for (int j = 0; j < ss; j++)
            for (int i = 0; i < ss; i++) {
              int X = x * ss + i, Y = y * ss + j;
              if (X < SW && Y < SH) s += sh[(size_t)Y * SW + X];
            }
          g_fontPix[(size_t)(sg.ay + y) * FONT_W + sg.ax + x] = (uint8_t)(s / (ss * ss));
        }
    }
  }
  if (fh) DeleteObject(fh);
  if (fsys) DeleteObject(fsys);
  if (fsys1) DeleteObject(fsys1);
  // the hollow cut: same em, same pen positions, placed against the solid font's capital line so the layers line up
  if (f2) {
    SelectObject(g_fdc, f2);
    for (int c = 1; c < 95; c++) {
      wchar_t wc = (wchar_t)(c + 32);
      Glyph& g = fs.h[c];
      if (fs.g[c].w <= 0) continue;
      WORD gi = 0;
      if (GetGlyphIndicesW(g_fdc, &wc, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR && gi == 0xFFFF) continue;
      memset(g_fbits, 0, FDIB * FDIB * 4);
      TextOutW(g_fdc, pad, pad, &wc, 1); GdiFlush();
      int x0 = FDIB, y0 = FDIB, x1 = -1, y1 = -1;
      for (int y = 0; y < FDIB; y++)
        for (int x = 0; x < FDIB; x++)
          if (dibAt(x, y)) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
      if (x1 < 0) continue;
      g.w = x1 - x0 + 1; g.h = y1 - y0 + 1;
      g.ox = x0 - pad; g.oy = y0 - capTop; g.adv = fs.g[c].adv;
      if (!atlasAlloc(g.w, g.h, g.ax, g.ay)) { g.w = g.h = 0; continue; }
      for (int y = 0; y < g.h; y++)
        for (int x = 0; x < g.w; x++) g_fontPix[(size_t)(g.ay + y) * FONT_W + g.ax + x] = dibAt(x0 + x, y0 + y);
    }
    DeleteObject(SelectObject(g_fdc, f));
  }
  SelectObject(g_fdc, of);
  DeleteObject(f);
}

// the family name (name id 1) from a TTF's name table
static void ttfFamily(const uint8_t* d, size_t N, wchar_t* face) {
  face[0] = 0;
  if (N < 12) return;
  auto be16 = [&](size_t o) { return o + 2 <= N ? (uint32_t)(d[o] << 8 | d[o + 1]) : 0u; };
  auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
  uint32_t nt = be16(4);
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
}

// -shot mode: both cuts as GDI draws them (solid on top, hollow below, white on black), saved as <shot>_font.png
static std::vector<uint8_t> gFontPreview;
static void fontPreview() {
  if (!strstr(GetCommandLineA(), "-shot")) return;
  memset(g_fbits, 0, FDIB * FDIB * 4);
  const wchar_t* s = L"E";
  for (int k = 0; k < 2; k++) {
    if (k && !g_ttf2OK) break;
    HFONT f = CreateFontW(-150, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                          DEFAULT_PITCH | FF_DONTCARE, k ? g_face2 : g_face);
    if (!f) continue;
    HGDIOBJ of = SelectObject(g_fdc, f);
    SetBkMode(g_fdc, TRANSPARENT);
    TextOutW(g_fdc, 4 + k * 128, 4, s, 1);
    SetBkMode(g_fdc, OPAQUE);
    SelectObject(g_fdc, of);
    DeleteObject(f);
  }
  GdiFlush();
  gFontPreview.resize(FDIB * FDIB * 4);
  for (int i = 0; i < FDIB * FDIB; i++) {
    uint8_t v = dibAt(i % FDIB, i / FDIB);
    gFontPreview[i * 4] = gFontPreview[i * 4 + 1] = gFontPreview[i * 4 + 2] = v; gFontPreview[i * 4 + 3] = 255;
  }
  // bottom half: the in-game layering from the atlas (hollow white, then solid black) on grey, at cap 60 and 24
  for (int i = 128 * FDIB; i < FDIB * FDIB; i++) gFontPreview[i * 4] = gFontPreview[i * 4 + 1] = gFontPreview[i * 4 + 2] = 110;
  // three "E"s at cap 50: hollow layer alone (white), solid layer alone (black), both
  for (int ci = 0; ci < 3; ci++) {
    FontSize& fs = fontSize(50);
    int pen = 4 + ci * 84, top = 150;
    {
      int c = 'E' - 32;
      for (int layer = 0; layer < 2; layer++) {
        if ((ci == 0 && layer == 1) || (ci == 1 && layer == 0)) continue;
        const Glyph& gl = layer ? fs.h[c] : fs.g[c];
        uint8_t col = layer ? 0 : 255;
        for (int y = 0; y < gl.h; y++)
          for (int x = 0; x < gl.w; x++) {
            int X = pen + gl.ox + x, Y = top + gl.oy + y;
            if (X < 0 || Y < 128 || X >= FDIB || Y >= FDIB) continue;
            float al = g_fontPix[(size_t)(gl.ay + y) * FONT_W + gl.ax + x] / 255.0f;
            uint8_t* d = &gFontPreview[(Y * FDIB + X) * 4];
            for (int k = 0; k < 3; k++) d[k] = (uint8_t)(d[k] * (1 - al) + col * al);
          }
      }
      pen += fs.g[c].adv;
    }
  }
}

static void fontInit() {
  g_fontPix.assign((size_t)FONT_W * FONT_H, 0);
  const uint8_t* d = FONT_TTF; size_t N = sizeof FONT_TTF;
  if (N < 12) return;
  ttfFamily(d, N, g_face);
  ttfFamily(FONT_TTF2, sizeof FONT_TTF2, g_face2);
  g_fdc = CreateCompatibleDC(0);
  BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = FDIB; bi.bmiHeader.biHeight = -FDIB;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
  g_fbm = CreateDIBSection(g_fdc, &bi, DIB_RGB_COLORS, &g_fbits, 0, 0);
  if (!g_fbm || !g_fbits) return;
  SelectObject(g_fdc, g_fbm);
  SetTextColor(g_fdc, RGB(255, 255, 255)); SetBkColor(g_fdc, RGB(0, 0, 0)); SetBkMode(g_fdc, OPAQUE);
  DWORD nf = 0;
  if (!g_face[0] || !AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return;
  // measure the capital height at a 100px em, and make sure GDI really gave us this face
  HFONT f = CreateFontW(-100, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                        DEFAULT_PITCH | FF_DONTCARE, g_face);
  if (!f) return;
  HGDIOBJ of = SelectObject(g_fdc, f);
  wchar_t got[64] = {0}; GetTextFaceW(g_fdc, 64, got);
  if (_wcsicmp(got, g_face) == 0) {
    memset(g_fbits, 0, FDIB * FDIB * 4);
    wchar_t wc = L'H';
    TextOutW(g_fdc, 4, 4, &wc, 1); GdiFlush();
    int top = -1, bot = -1;
    for (int y = 0; y < FDIB; y++)
      for (int x = 0; x < FDIB; x++) if (dibAt(x, y) > 128) { if (top < 0) top = y; bot = y; break; }
    if (top >= 0 && bot > top) { g_capRatio = (bot - top + 1) / 100.0f; g_ttfOK = true; }
  }
  SelectObject(g_fdc, of);
  DeleteObject(f);
  if (!g_ttfOK) return;
  // (no pixel-font detection: Dalmation tells GDI not to smooth small sizes, which made the test take it for a
  // pixel font and render every size hard-edged; text is always supersampled now)
  (void)&fontDetectPixelGrid;
  // the hollow cut, if it's there and GDI really hands back that face
  DWORD nf2 = 0;
  if (g_face2[0] && _wcsicmp(g_face2, g_face) != 0 && AddFontMemResourceEx((void*)FONT_TTF2, (DWORD)sizeof FONT_TTF2, 0, &nf2)) {
    HFONT f2 = CreateFontW(-100, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, g_face2);
    if (f2) {
      HGDIOBJ o2 = SelectObject(g_fdc, f2);
      wchar_t got2[64] = {0}; GetTextFaceW(g_fdc, 64, got2);
      g_ttf2OK = _wcsicmp(got2, g_face2) == 0;
      SelectObject(g_fdc, o2);
      DeleteObject(f2);
    }
  }
  fontPreview();
}

// ---- 2D drawing (pixels, y down) ----------------------------------------------------------------------------------
static float gScrW = 1280, gScrH = 720;
// set while drawing greyed-out HUD items: they come out as a 1x1 checkerboard dither (ui.frag)
static bool gUiDither = false;
static void uiRect(float x, float y, float w, float h, float r, float g, float b, float a) {
  float c[4] = {r, g, b, a}; V3 n = {gUiDither ? 1.0f : 0.0f, 0, 1};
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1);
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1); pv(gUi, {x, y + h, 0}, n, c, -1, -1);
}
// a rectangle of TV static (ui.frag): a random grey per 2x2 pixel block times r g b; seed picks the pattern (>= 1)
static void uiStatic(float x, float y, float w, float h, float r, float g, float b, int seed) {
  float c[4] = {r, g, b, 1}; V3 n = {0, (float)std::max(1, seed), 1};
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1);
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1); pv(gUi, {x, y + h, 0}, n, c, -1, -1);
}
// a rectangle of soft film grain (ui.frag, vNoise < 0): blurred monochrome noise at alpha a
static void uiGrain(float x, float y, float w, float h, float a, int seed) {
  float c[4] = {1, 1, 1, a}; V3 n = {0, -(float)std::max(1, seed), 1};
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1);
  pv(gUi, {x, y, 0}, n, c, -1, -1); pv(gUi, {x + w, y + h, 0}, n, c, -1, -1); pv(gUi, {x, y + h, 0}, n, c, -1, -1);
}
// the pixel size (capital height) that a layout scale sc asks for
static int fontCap(float sc) { return std::max(4, (int)lroundf(6 * sc)); }
static float textW(const char* s, float sc) {
  FontSize& fs = fontSize(fontCap(sc));
  int w = 0;
  for (; *s; s++) { unsigned ch = (unsigned char)*s; if (ch >= 32 && ch < 127) w += fs.g[ch - 32].adv; }
  return (float)w;
}
// one glyph's inked columns relative to its pen position (its bitmap's left and right edges) and its advance
static void glyphInk(char c, float sc, float* l, float* r, float* adv) {
  FontSize& fs = fontSize(fontCap(sc));
  unsigned ch = (unsigned char)c;
  if (ch < 32 || ch >= 127) { *l = *r = *adv = 0; return; }
  const Glyph& g = fs.g[ch - 32];
  *l = (float)g.ox; *r = (float)(g.ox + g.w); *adv = (float)g.adv;
}
// text is queued here and moved into gUi by textFlush(), all shadows before all letters, so no line's shadow
// lands on another line's letters
static void textFlush() {
  gUi.insert(gUi.end(), gUiShadow.begin(), gUiShadow.end());
  gUi.insert(gUi.end(), gUiFace.begin(), gUiFace.end());
  gUiShadow.clear(); gUiFace.clear();
}
// y is the top of the capital letters; glyphs land on whole pixels, one texel per pixel
static void text1(float x, float y, float sc, const char* s, float r, float g, float b, float a, bool hollow = false) {
  std::vector<Vtx>& gUi = gUiFace;  // queued (see textFlush)
  float c[4] = {r, g, b, a}; V3 n = {gUiDither ? 1.0f : 0.0f, 0, 1};
  FontSize& fs = fontSize(fontCap(sc));
  int px = (int)floorf(x + 0.5f), py = (int)floorf(y + 0.5f);
  for (; *s; s++) {
    unsigned ch = (unsigned char)*s;
    if (ch < 32 || ch >= 127) continue;
    const Glyph& gl = (hollow ? fs.h : fs.g)[ch - 32];
    if (gl.w > 0) {
      float x0 = (float)(px + gl.ox), y0 = (float)(py + gl.oy), x1 = x0 + gl.w, y1 = y0 + gl.h;
      float u0 = (float)gl.ax / FONT_W, v0 = (float)gl.ay / FONT_H;
      float u1 = (float)(gl.ax + gl.w) / FONT_W, v1 = (float)(gl.ay + gl.h) / FONT_H;
      pv(gUi, {x0, y0, 0}, n, c, u0, v0); pv(gUi, {x1, y0, 0}, n, c, u1, v0); pv(gUi, {x1, y1, 0}, n, c, u1, v1);
      pv(gUi, {x0, y0, 0}, n, c, u0, v0); pv(gUi, {x1, y1, 0}, n, c, u1, v1); pv(gUi, {x0, y1, 0}, n, c, u0, v1);
    }
    px += fs.g[ch - 32].adv;
  }
}
static float gTextGlow = 0.0f;  // glow strength (0 = none; goochie had it removed)
// text, back to front: a soft glow, a hard shadow down and to the right, then the text itself.
// align 0 left, 1 centre, 2 right
static const float* gTextTint = nullptr;  // set: the fill colour for text() calls instead of white
static const float HOVER_CRIMSON[3] = {0.863f, 0.078f, 0.235f};  // #DC143C, hovered menu items
static void text(float x, float y, float sc, const char* s, float r, float g, float b, float a = 1, int align = 0) {
  if (align) x -= textW(s, sc) * (align == 1 ? 0.5f : 1.0f);
  x = floorf(x); y = floorf(y);
  float o = maxf(1, floorf(sc + 0.5f));  // whole-pixel offsets keep every copy sharp
  if (gTextGlow > 0) {
    // rings of faint copies in a brightened text colour, centred on text + shadow: a soft halo behind both
    float gr = minf(1, r * 0.6f + 0.4f), gg = minf(1, g * 0.6f + 0.4f), gb = minf(1, b * 0.6f + 0.4f);
    float cx = x + floorf(o * 0.5f), cy = y + floorf(o * 0.5f);
    static const float RING[3][2] = {{1.5f, 0.10f}, {2.5f, 0.06f}, {3.5f, 0.03f}};
    for (auto& ring : RING)
      for (int k = 0; k < 8; k++) {
        float ang = k * 0.7853982f + ring[0] * 0.4f;
        float dx = floorf(cosf(ang) * ring[0] * o + 0.5f), dy = floorf(sinf(ang) * ring[0] * o + 0.5f);
        text1(cx + dx, cy + dy, sc, s, gr, gg, gb, a * ring[1] * gTextGlow);
      }
  }
  // text is never coloured (goochie): the solid cut's filled silhouette in white, the hollow cut in black on top.
  // The one exception is gTextTint (menu hover: maroon), which replaces the white while it's set.
  (void)r; (void)g; (void)b; (void)o;
  const float fr = gTextTint ? gTextTint[0] : 1, fg = gTextTint ? gTextTint[1] : 1, fb = gTextTint ? gTextTint[2] : 1;
  if (g_ttf2OK) {
    text1(x, y, sc, s, fr, fg, fb, a);
    text1(x, y, sc, s, UI_INK, UI_INK, UI_INK, a, true);
    return;
  }
  // a solid black shadow behind every letter, straight down and to the right everywhere: the glyph stamped at
  // every whole-pixel diagonal step out to TEXT SHADOW x the UI scale (o), so the stamps join into one shape
  {
    float c4[4] = {UI_INK, UI_INK, UI_INK, a}; V3 n = {gUiDither ? 1.0f : 0.0f, 0, 1};
    FontSize& fs = fontSize(fontCap(sc));
    int steps = std::min(120, shadowLen(fs.cap));
    std::vector<Vtx>& gUi = gUiShadow;
    int px = (int)floorf(x + 0.5f), py = (int)floorf(y + 0.5f);
    for (const char* q = s; *q; q++) {
      unsigned ch = (unsigned char)*q;
      if (ch < 32 || ch >= 127) continue;
      const Glyph& gl = fs.g[ch - 32];
      const Glyph& sg = fs.h[ch - 32];
      if (steps > 0 && fs.shL == steps && sg.w > 0) {
        // the baked smooth shadow: one quad
        float x0 = (float)(px + sg.ox), y0 = (float)(py + sg.oy), x1 = x0 + sg.w, y1 = y0 + sg.h;
        float u0 = (float)sg.ax / FONT_W, v0 = (float)sg.ay / FONT_H;
        float u1 = (float)(sg.ax + sg.w) / FONT_W, v1 = (float)(sg.ay + sg.h) / FONT_H;
        pv(gUi, {x0, y0, 0}, n, c4, u0, v0); pv(gUi, {x1, y0, 0}, n, c4, u1, v0); pv(gUi, {x1, y1, 0}, n, c4, u1, v1);
        pv(gUi, {x0, y0, 0}, n, c4, u0, v0); pv(gUi, {x1, y1, 0}, n, c4, u1, v1); pv(gUi, {x0, y1, 0}, n, c4, u0, v1);
      } else if (gl.w > 0) {
        float gx = (float)(px + gl.ox), gy = (float)(py + gl.oy);
        float u0 = (float)gl.ax / FONT_W, v0 = (float)gl.ay / FONT_H;
        float u1 = (float)(gl.ax + gl.w) / FONT_W, v1 = (float)(gl.ay + gl.h) / FONT_H;
        for (int k = steps; k >= 1; k--) {
          float x0 = gx + k, y0 = gy + k, x1 = x0 + gl.w, y1 = y0 + gl.h;
          pv(gUi, {x0, y0, 0}, n, c4, u0, v0); pv(gUi, {x1, y0, 0}, n, c4, u1, v0); pv(gUi, {x1, y1, 0}, n, c4, u1, v1);
          pv(gUi, {x0, y0, 0}, n, c4, u0, v0); pv(gUi, {x1, y1, 0}, n, c4, u1, v1); pv(gUi, {x0, y1, 0}, n, c4, u0, v1);
        }
      }
      px += gl.adv;
    }
  }
  text1(x, y, sc, s, fr, fg, fb, a);
}
static float capH(float sc) { return (float)fontCap(sc); }

// ---- the console's monospace font: Windows' Consolas (Courier New if it's missing) drawn by GDI into the same
// atlas, one cache per pixel size (em height). Every glyph advances the same width (gMono.adv).
struct MonoSize { int px = 0, adv = 0, lineH = 0; Glyph g[95]; };
static std::vector<MonoSize*> g_mono;
static int g_monoResets = -1;
static MonoSize& monoSize(int px) {
  if (g_monoResets != g_atlasResets) { for (auto* m : g_mono) delete m; g_mono.clear(); g_monoResets = g_atlasResets; }
  for (auto* m : g_mono) if (m->px == px) return *m;
  MonoSize* m = new MonoSize();
  m->px = px;
  memset(m->g, 0, sizeof m->g);
  g_mono.push_back(m);
  if (!g_fdc || !g_fbits) { m->adv = px / 2; m->lineH = px; return *m; }
  HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                        ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
  if (!f) f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Courier New");
  HGDIOBJ of = SelectObject(g_fdc, f);
  TEXTMETRICW tm = {}; GetTextMetricsW(g_fdc, &tm);
  SIZE sz = {}; wchar_t M = L'M'; GetTextExtentPoint32W(g_fdc, &M, 1, &sz);
  m->adv = std::max(1, (int)sz.cx); m->lineH = std::max(1, (int)tm.tmHeight);
  const int pad = 4;
  for (int c = 1; c < 95; c++) {
    wchar_t wc = (wchar_t)(c + 32);
    memset(g_fbits, 0, FDIB * FDIB * 4);
    TextOutW(g_fdc, pad, pad, &wc, 1); GdiFlush();
    int x0 = FDIB, y0 = FDIB, x1 = -1, y1 = -1;
    int lim = std::min(FDIB, pad + px * 2);
    for (int y = 0; y < lim; y++)
      for (int x = 0; x < lim; x++)
        if (dibAt(x, y)) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    if (x1 < 0) continue;
    Glyph& g = m->g[c];
    g.w = x1 - x0 + 1; g.h = y1 - y0 + 1; g.ox = x0 - pad; g.oy = y0 - pad; g.adv = m->adv;
    g_atlasFull = false;
    if (!atlasAlloc(g.w, g.h, g.ax, g.ay)) { g.w = g.h = 0; continue; }
    for (int y = 0; y < g.h; y++)
      for (int x = 0; x < g.w; x++) g_fontPix[(size_t)(g.ay + y) * FONT_W + g.ax + x] = dibAt(x0 + x, y0 + y);
  }
  SelectObject(g_fdc, of);
  DeleteObject(f);
  gFontDirty = true;
  return *m;
}
// monospace text, no shadow, straight into the UI layer; y is the top of the line (the font's cell)
static void monoText(float x, float y, int px, const char* s, const float* col) {
  MonoSize& m = monoSize(px);
  float c[4] = {col[0], col[1], col[2], 1}; V3 n = {0, 0, 1};
  int pxx = (int)floorf(x + 0.5f), py = (int)floorf(y + 0.5f);
  for (; *s; s++) {
    unsigned ch = (unsigned char)*s;
    if (ch < 32 || ch >= 127) continue;
    const Glyph& gl = m.g[ch - 32];
    if (gl.w > 0) {
      float x0 = (float)(pxx + gl.ox), y0 = (float)(py + gl.oy), x1 = x0 + gl.w, y1 = y0 + gl.h;
      float u0 = (float)gl.ax / FONT_W, v0 = (float)gl.ay / FONT_H;
      float u1 = (float)(gl.ax + gl.w) / FONT_W, v1 = (float)(gl.ay + gl.h) / FONT_H;
      pv(gUi, {x0, y0, 0}, n, c, u0, v0); pv(gUi, {x1, y0, 0}, n, c, u1, v0); pv(gUi, {x1, y1, 0}, n, c, u1, v1);
      pv(gUi, {x0, y0, 0}, n, c, u0, v0); pv(gUi, {x1, y1, 0}, n, c, u1, v1); pv(gUi, {x0, y1, 0}, n, c, u0, v1);
    }
    pxx += m.adv;
  }
}
