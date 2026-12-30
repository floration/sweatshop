// ui.h - 2D drawing: the Determination TTF baked into the exe, always scaled by a whole number, and boards of painted wood.
#pragma once
#include "render.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
struct PixFont { bool ok; int h, base, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void loadPixFont(int px) {
    g_pf.ok = false; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF; auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); }; wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0; for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue; if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; } else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
    DWORD nf = 0; if (!face[0] || !AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return; HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) return;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_pf.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 32); const u32* p = (const u32*)bits; int right = 0; for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (p[y * 64 + x] & 0xffffff) { m |= 1u << x; right = tmax(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } } if (right) g_pf.adv[c] = tmin(tmax(g_pf.adv[c], right + 1), 32); }
    g_pf.base = bot + 1; g_pf.top = top; SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); g_pf.ok = top < bot; LOG("font: %s, capitals %d-%d", g_pf.ok ? "Determination" : "missing", top, bot);
}
static const u32 CREAM = HEX(0xfdeefa), INK = HEX(0x2f2299), REDC = HEX(0x0a4bff), DIM = HEX(0x6061ef), GOLDC = HEX(0xeeffa3);
struct Ui {
    std::vector<UiV>* v = 0; float W = 1280, H = 720; int k = 2; float mx = 0, my = 0; bool click = false, down = false; int hot = -1;
    void quad(float x, float y, float w, float h, u32 c, int t, float rad, float soft) { float g = t ? soft + 1 : 0; const float X[4] = { x - g, x + w + g, x + w + g, x - g }, Y[4] = { y - g, y - g, y + h + g, y + h + g }; static const int I[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : I) { UiV a = { X[i], Y[i], X[i] - (x + w / 2), Y[i] - (y + h / 2), c, { w / 2, h / 2, rad, soft }, (u32)t }; v->push_back(a); } }
    void rect(float x, float y, float w, float h, u32 c) { quad(x, y, w, h, c, 0, 0, 0); }
    void board(float x, float y, float w, float h, u32 c, float rad = 5) { quad(x, y + 3 * k, w, h, HEX(0x1a1266, .35f), 1, rad * k, 6.0f * k); quad(x, y, w, h, c, 2, rad * k, 1); }
    void round(float x, float y, float w, float h, u32 c, float rad = 4) { quad(x, y, w, h, c, 1, rad * k, 1); }
    int width(const char* s, int m) const { int w = 0; for (const char* p = s; *p; p++) { int c = (u8)*p - 32; if (c >= 0 && c < 95) w += g_pf.adv[c]; } return w * m; }
    // y is the top of the capitals
    void text(float x, float y, const char* s, u32 col, int m = 0, int align = 0) { if (!m) m = k; x = floorf(x - (align == 1 ? width(s, m) / 2 : align == 2 ? width(s, m) : 0)); y = floorf(y) - g_pf.top * m; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int r = 0; r < g_pf.h; r++) { u32 b = g_pf.rows[ch][r]; for (int i = 0; i < 32 && b >> i;) { if (!(b >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (b >> e & 1)) e++; rect(x + i * m, y + r * m, (float)(e - i) * m, (float)m, col); i = e; } } x += g_pf.adv[ch] * m; } }
    bool over(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
};
