// Pixel font: the TTF in assets/ is embedded as resource 1 (RCDATA, see src/zeggle.rc). At startup GDI loads it
// from memory, we find the size it was drawn for (where it renders pixel-perfect), and rasterize ASCII into 1-bit
// glyphs. text() in draw.h then draws those glyphs as whole-pixel quads. Falls back to the built-in 3x5 font.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <vector>

struct PixFont {
  bool ok = false;
  int cellH = 0, capTop = 0, capH = 7;
  int adv[128] = {};
  int w[128] = {};
  std::vector<uint8_t> bits[128];  // w x cellH, 1 = ink
};
static PixFont g_font;

// family name (nameID 1) from the TTF 'name' table
static bool ttfFamily(const uint8_t* d, size_t n, wchar_t* out, int cap) {
  auto u16 = [&](size_t o) -> uint32_t { return o + 2 <= n ? (uint32_t)(d[o] << 8 | d[o + 1]) : 0; };
  auto u32 = [&](size_t o) -> uint32_t { return o + 4 <= n ? (u16(o) << 16 | u16(o + 2)) : 0; };
  if (n < 12) return false;
  uint32_t nt = u16(4);
  for (uint32_t i = 0; i < nt; i++) {
    size_t r = 12 + 16 * (size_t)i;
    if (r + 16 > n) return false;
    if (memcmp(d + r, "name", 4) != 0) continue;
    size_t off = u32(r + 8);
    uint32_t count = u16(off + 2);
    size_t strs = off + u16(off + 4);
    bool got = false;
    for (uint32_t j = 0; j < count; j++) {
      size_t q = off + 6 + 12 * (size_t)j;
      uint32_t plat = u16(q), nameId = u16(q + 6), len = u16(q + 8), so = u16(q + 10);
      if (nameId != 1 || strs + so + len > n) continue;
      const uint8_t* s = d + strs + so;
      int k = 0;
      if (plat == 3 || plat == 0) {
        for (uint32_t b = 0; b + 1 < len && k < cap - 1; b += 2) out[k++] = (wchar_t)(s[b] << 8 | s[b + 1]);
        out[k] = 0;
        return k > 0;
      }
      if (plat == 1 && !got) {
        for (uint32_t b = 0; b < len && k < cap - 1; b++) out[k++] = (wchar_t)s[b];
        out[k] = 0;
        got = k > 0;
      }
    }
    return got;
  }
  return false;
}

static const int FR_W = 160, FR_H = 160;
struct FontRaster {
  HDC dc = 0; HBITMAP bmp = 0; uint32_t* px = nullptr;
  bool init() {
    dc = CreateCompatibleDC(0);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = FR_W; bi.bmiHeader.biHeight = -FR_H;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&px, 0, 0);
    if (!bmp || !px) return false;
    SelectObject(dc, bmp);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    return true;
  }
  void done() { if (bmp) DeleteObject(bmp); if (dc) DeleteDC(dc); }
  HFONT make(const wchar_t* face, int px) {
    return CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS,
                       NONANTIALIASED_QUALITY, DEFAULT_PITCH, face);
  }
  void draw(wchar_t ch) {
    memset(px, 0, FR_W * FR_H * 4);
    GdiFlush();
    TextOutW(dc, 4, 4, &ch, 1);
    GdiFlush();
  }
  bool ink(int x, int y) const { return (px[y * FR_W + x] & 0xFF) > 127; }
  bool bbox(int& x0, int& y0, int& x1, int& y1) const {
    x0 = FR_W; y0 = FR_H; x1 = -1; y1 = -1;
    for (int y = 0; y < FR_H; y++)
      for (int x = 0; x < FR_W; x++)
        if (ink(x, y)) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    return x1 >= 0;
  }
};

// does the font at size n, drawn 3x bigger, come out as exactly the size-n glyphs scaled up? then n is its pixel grid
static bool fontNativeAt(FontRaster& fr, const wchar_t* face, int n) {
  HFONT a = fr.make(face, n), b = fr.make(face, n * 3);
  const wchar_t* probe = L"AHMW8#gS";
  bool ok = a && b;
  for (const wchar_t* p = probe; ok && *p; p++) {
    std::vector<uint8_t> small;
    int ax0, ay0, ax1, ay1, bx0, by0, bx1, by1;
    SelectObject(fr.dc, a); fr.draw(*p);
    if (!fr.bbox(ax0, ay0, ax1, ay1)) continue;
    int aw = ax1 - ax0 + 1, ah = ay1 - ay0 + 1;
    small.resize(aw * ah);
    for (int y = 0; y < ah; y++) for (int x = 0; x < aw; x++) small[y * aw + x] = fr.ink(ax0 + x, ay0 + y);
    SelectObject(fr.dc, b); fr.draw(*p);
    if (!fr.bbox(bx0, by0, bx1, by1)) { ok = false; break; }
    if (bx1 - bx0 + 1 != aw * 3 || by1 - by0 + 1 != ah * 3) { ok = false; break; }
    for (int y = 0; ok && y < ah * 3; y++)
      for (int x = 0; x < aw * 3; x++)
        if (fr.ink(bx0 + x, by0 + y) != (small[(y / 3) * aw + x / 3] != 0)) { ok = false; break; }
  }
  SelectObject(fr.dc, GetStockObject(SYSTEM_FONT));
  if (a) DeleteObject(a);
  if (b) DeleteObject(b);
  return ok;
}

static void fontInit() {
  HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(1), MAKEINTRESOURCEW(10) /*RT_RCDATA*/);
  if (!r) return;
  HGLOBAL h = LoadResource(0, r);
  const uint8_t* data = h ? (const uint8_t*)LockResource(h) : nullptr;
  DWORD size = SizeofResource(0, r);
  if (!data || !size) return;
  wchar_t face[64];
  if (!ttfFamily(data, size, face, 64)) return;
  DWORD count = 0;
  if (!AddFontMemResourceEx((void*)data, size, 0, &count)) return;

  FontRaster fr;
  if (!fr.init()) { fr.done(); return; }
  int N = 0;
  for (int n = 5; n <= 24 && !N; n++) if (fontNativeAt(fr, face, n)) N = n;
  if (!N) N = 8;

  HFONT f = fr.make(face, N);
  SelectObject(fr.dc, f);
  TEXTMETRICW tm;
  GetTextMetricsW(fr.dc, &tm);
  PixFont& F = g_font;
  F.cellH = tm.tmHeight;
  if (F.cellH <= 0 || F.cellH > FR_H - 8) { SelectObject(fr.dc, GetStockObject(SYSTEM_FONT)); DeleteObject(f); fr.done(); return; }
  for (int c = 32; c < 127; c++) {
    wchar_t ch = (wchar_t)c;
    SIZE sz = {};
    GetTextExtentPoint32W(fr.dc, &ch, 1, &sz);
    F.adv[c] = sz.cx;
    fr.draw(ch);
    int x0, y0, x1, y1;
    int wdt = sz.cx;
    if (fr.bbox(x0, y0, x1, y1) && x1 - 4 + 1 > wdt) wdt = x1 - 4 + 1;  // allow overhang
    if (wdt > FR_W - 8) wdt = FR_W - 8;
    F.w[c] = wdt;
    F.bits[c].assign(wdt * F.cellH, 0);
    for (int y = 0; y < F.cellH; y++)
      for (int x = 0; x < wdt; x++) F.bits[c][y * wdt + x] = fr.ink(4 + x, 4 + y);
  }
  // cap line from 'H' so text(y) puts the top of capitals at y, like the old font
  int top = -1, bot = -1;
  for (int y = 0; y < F.cellH; y++)
    for (int x = 0; x < F.w['H']; x++)
      if (F.bits['H'][y * F.w['H'] + x]) { if (top < 0) top = y; bot = y; }
  if (top >= 0) { F.capTop = top; F.capH = bot - top + 1; }
  F.ok = F.adv['A'] > 0 && top >= 0;
  SelectObject(fr.dc, GetStockObject(SYSTEM_FONT));
  DeleteObject(f);
  fr.done();
}

// old callers pass a scale tuned for a 5px-tall font: small sizes use the font at 1x, big ones scale to match height
static inline int fontScale(float sc) {
  if (sc <= 2.01f) return 1;
  int s = (int)floorf(sc * 5.0f / g_font.capH + 0.5f);
  return s < 1 ? 1 : s;
}
