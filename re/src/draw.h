// draw.h - a plain RGBA canvas (editor UI, debug text) and the Determination font, baked into the exe and rasterised once by GDI at 12px.
#pragma once
#include "present.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
static const u8 FONT_GAME_TTF[] = {
#include "font_atwriter.inc"
};
struct PixFont { bool ok = false; int h = 0, top = 0, lh = 13; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf, g_gf;          // the editor's Determination, the game's typewriter (atwriter)
static PixFont* g_font = &g_pf;     // what Canvas::text draws with right now
#define TXT_LH (g_font->lh)
// switches text to the in-game font for a scope (play mode drawing)
struct GameFontScope { PixFont* prev; GameFontScope() : prev(g_font) { if (g_gf.ok) g_font = &g_gf; } ~GameFontScope() { g_font = prev; } };
static void loadFontInto(PixFont& g_pf, const u8* FONT_TTF, size_t N, int px, int lh, const char* label);
static void loadPixFont(int px) { loadFontInto(g_pf, FONT_TTF, sizeof FONT_TTF, px, 13, "Determination"); loadFontInto(g_gf, FONT_GAME_TTF, sizeof FONT_GAME_TTF, 13, 13, "atwriter (in game)");
    // characters the typewriter face doesn't have (it renders them blank) are borrowed from Determination
    if (g_gf.ok && g_pf.ok) { int n = 0; for (int c = 1; c < 95; c++) { bool any = false; for (int y = 0; y < 32; y++) any |= g_gf.rows[c][y] != 0; if (any) continue;
        int dy = g_gf.top - g_pf.top; for (int y = 0; y < 32; y++) { int sy = y - dy; g_gf.rows[c][y] = sy >= 0 && sy < 32 ? g_pf.rows[c][sy] : 0; } g_gf.adv[c] = g_pf.adv[c]; n++; }
      if (n) LOG("font atwriter: %d missing characters borrowed from Determination", n); } }
static void loadFontInto(PixFont& g_pf, const u8* FONT_TTF, size_t N, int px, int lh, const char* label) {
    g_pf.ok = false; g_pf.lh = lh; const u8* d = FONT_TTF; if (N < 12) return;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
    if (!face[0]) { LOG("font %s: no name table", label); return; } DWORD nf = 0; if (!AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return;
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) return;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); bool same = !_wcsicmp(got, face);
    g_pf.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 32);
        const u32* px_ = (const u32*)bits; for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (px_[y * 64 + x] & 0xffffff) m |= 1u << x; g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } }
        int right = 0; for (int y = 0; y < 32; y++) for (int x = 31; x >= 0; x--) if (g_pf.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; } if (right) g_pf.adv[c] = tmin(tmax(g_pf.adv[c], right + 1), 32); }
    g_pf.top = top; SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    g_pf.ok = same && top < bot; LOG("font %s: %s (h %d, cap %d-%d)", label, g_pf.ok ? "ok" : "missing", g_pf.h, top, bot);
}

struct Canvas {
    int w = 0, h = 0; std::vector<u32> px;
    int cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0;   // clip
    void resize(int W, int H) { w = W; h = H; px.assign((size_t)W * H, 0xff000000u); noclip(); }
    void noclip() { cx0 = 0; cy0 = 0; cx1 = w; cy1 = h; }
    void clip(int x, int y, int ww, int hh) { cx0 = tmax(0, x); cy0 = tmax(0, y); cx1 = tmin(w, x + ww); cy1 = tmin(h, y + hh); }
    void clear(u32 c) { std::fill(px.begin(), px.end(), c); }
    inline void pset(int x, int y, u32 c) { if (x >= cx0 && y >= cy0 && x < cx1 && y < cy1) px[(size_t)y * w + x] = c; }
    inline void pblend(int x, int y, u32 c, int a) {
        if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return; u32& d = px[(size_t)y * w + x];
        int r = ((d & 255) * (255 - a) + (c & 255) * a) / 255, g = ((d >> 8 & 255) * (255 - a) + (c >> 8 & 255) * a) / 255, b = ((d >> 16 & 255) * (255 - a) + (c >> 16 & 255) * a) / 255; d = RGBc(r, g, b);
    }
    void fill(int x, int y, int ww, int hh, u32 c) { int x0 = tmax(x, cx0), y0 = tmax(y, cy0), x1 = tmin(x + ww, cx1), y1 = tmin(y + hh, cy1); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) px[(size_t)j * w + i] = c; }
    void blend(int x, int y, int ww, int hh, u32 c, int a) { for (int j = y; j < y + hh; j++) for (int i = x; i < x + ww; i++) pblend(i, j, c, a); }
    void frame(int x, int y, int ww, int hh, u32 c) { fill(x, y, ww, 1, c); fill(x, y + hh - 1, ww, 1, c); fill(x, y, 1, hh, c); fill(x + ww - 1, y, 1, hh, c); }
    void line(int x0, int y0, int x1, int y1, u32 c, int a = 255) {
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
        for (int n = 0; n < 4096; n++) { if (a >= 255) pset(x0, y0, c); else pblend(x0, y0, c, a); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
    }
    void circle(int cx, int cy, int r, u32 c, bool filled = false) {
        for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { int d = x * x + y * y; if (filled ? d <= r * r + r : (d <= r * r + r && d >= (r - 1) * (r - 1) + (r - 1))) pset(cx + x, cy + y, c); }
    }
    // filled polygon, alpha blended (scanline, even-odd)
    void poly(const std::vector<P2>& p, u32 c, int a) {
        if (p.size() < 3) return; float y0 = 1e9f, y1 = -1e9f; for (auto& q : p) { y0 = tmin(y0, q.z); y1 = tmax(y1, q.z); }
        std::vector<float> xs; for (int y = tmax(cy0, (int)floorf(y0)); y <= tmin(cy1 - 1, (int)ceilf(y1)); y++) { float sy = y + .5f; xs.clear();
            for (size_t i = 0; i < p.size(); i++) { P2 a_ = p[i], b = p[(i + 1) % p.size()]; if ((a_.z <= sy) != (b.z <= sy)) xs.push_back(a_.x + (sy - a_.z) / (b.z - a_.z) * (b.x - a_.x)); }
            std::sort(xs.begin(), xs.end()); for (size_t k = 0; k + 1 < xs.size(); k += 2) for (int x = (int)ceilf(xs[k] - .5f); x < (int)ceilf(xs[k + 1] - .5f); x++) pblend(x, y, c, a); }
    }
    void blit(const u32* src, int sw, int sh, int dx, int dy) { for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) pset(dx + x, dy + y, src[(size_t)y * sw + x]); }
    static int textW(const char* s) { const PixFont& g_pf = *g_font; int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.ok ? g_pf.adv[ch] : 6; } return w; }
    // y is the top of the capitals
    void text(int x, int y, const char* s, u32 c, bool shadow = true) {
        const PixFont& g_pf = *g_font;
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { u32 cc = pass ? c : 0xff000000u; int ox = x + (pass ? 0 : 1), oy = y + (pass ? 0 : 1);
            if (!g_pf.ok) { for (const char* p = s; *p; p++, ox += 6) { if (*p == ' ') continue; fill(ox, oy, 5, 9, cc); } continue; }
            oy -= g_pf.top;
            for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[ch][r]; for (int i = 0; m >> i && i < 32; i++) if (m >> i & 1) pset(ox + i, oy + r, cc); } ox += g_pf.adv[ch]; } }
    }
    void textf(int x, int y, u32 c, const char* f, ...) { char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x, y, b, c); }
};
