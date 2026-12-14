// ui.h - 2D drawing: the Determination TTF baked into the exe (5x7 fallback font if GDI can't load it), and rectangles,
// straight onto the low-res picture.
#pragma once
#include "render.h"

static const u8 FONT[95][5] = {
{0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x56,0x20,0x50},{0,0x08,0x07,0x03,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},{8,8,0x3E,8,8},{0,0x80,0x70,0x30,0},{8,8,8,8,8},{0,0,0x60,0x60,0},{0x20,0x10,8,4,2},
{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,9,7},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},{0,0,0x14,0,0},{0,0x40,0x34,0,0},{0,8,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x59,9,6},
{0x3E,0x41,0x5D,0x59,0x4E},{0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x41,0x51,0x73},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x1C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{3,1,0x7F,1,3},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x59,0x49,0x4D,0x43},{0,0x7F,0x41,0x41,0x41},{2,4,8,0x10,0x20},{0,0x41,0x41,0x41,0x7F},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},
{0,3,7,8,0},{0x20,0x54,0x54,0x78,0x40},{0x7F,0x28,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x28},{0x38,0x44,0x44,0x28,0x7F},{0x38,0x54,0x54,0x54,0x18},{0,8,0x7E,9,2},{0x18,0xA4,0xA4,0x9C,0x78},{0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},{0x20,0x40,0x40,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},{0x7C,4,0x78,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
{0xFC,0x18,0x24,0x24,0x18},{0x18,0x24,0x24,0x18,0xFC},{0x7C,8,4,4,8},{0x48,0x54,0x54,0x54,0x24},{4,4,0x3F,0x44,0x24},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x4C,0x90,0x90,0x90,0x7C},{0x44,0x64,0x54,0x4C,0x44},{0,8,0x36,0x41,0},{0,0,0x77,0,0},{0,0x41,0x36,8,0},{2,1,2,4,2} };

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
struct PixFont { bool ok; int h, base, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void loadPixFont(int px) {
    g_pf.ok = false; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF; if (N < 12) return;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
    if (!face[0]) return; DWORD nf = 0; if (!AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return;
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) return;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); bool same = !_wcsicmp(got, face);
    g_pf.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 32);
        const u32* px_ = (const u32*)bits; for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (px_[y * 64 + x] & 0xffffff) m |= 1u << x; g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } }
        int right = 0; for (int y = 0; y < 32; y++) for (int x = 31; x >= 0; x--) if (g_pf.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; } if (right) g_pf.adv[c] = tmin(tmax(g_pf.adv[c], right + 1), 32); }   // wide glyphs (M, W) never run into the next one
    g_pf.base = bot + 1; g_pf.top = top < 99 ? top : 0; SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    g_pf.ok = same && top < bot; LOG("hud font: %s (h %d, cap %d-%d, adv H %d)", g_pf.ok ? "Determination" : "built-in fallback", g_pf.h, top, bot, g_pf.adv['H' - 32]);
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static const Col WHITE = { 1, 1, 1, 1 }, CREAM = { 1.0f, .96f, .86f, 1 }, INK = { .10f, .07f, .14f, 1 }, PINK = { 1.0f, .45f, .66f, 1 }, GOLD = { 1.0f, .82f, .25f, 1 },
                 MINT = { .45f, .95f, .7f, 1 }, SKY = { .45f, .78f, 1.0f, 1 }, GREY = { .62f, .6f, .66f, 1 }, RED = { 1.0f, .36f, .3f, 1 };

struct Ui {
    std::vector<UiV>* v; int W, H;
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a chunky panel: dark body, coloured rim, cut corners
    void panel(float x, float y, float w, float h, Col body, Col rim) {
        x = floorf(x); y = floorf(y); w = floorf(w); h = floorf(h);
        rect(x + 2, y, w - 4, h, rim); rect(x, y + 2, w, h - 4, rim); rect(x + 1, y + 1, w - 2, h - 2, rim);
        rect(x + 3, y + 2, w - 6, h - 4, body); rect(x + 2, y + 3, w - 4, h - 6, body);
    }
    void disc(float cx, float cy, float r, Col c) { int n = 18; for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    static int width(const char* s, int k = 1) { if (g_pf.ok) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.adv[ch]; } return w * k; } return (int)strlen(s) * 6 * k - k; }
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x); y = floorf(y);
        if (g_pf.ok) {
            for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0.06f, 0.03f, 0.1f, c.a * .85f); float ox = x + (pass ? 0 : k), oy = y - g_pf.top * k + (pass ? 0 : k);   /* capitals start exactly at y */
                for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[ch][r]; for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(ox + i * k, oy + r * k, (float)(e - i) * k, (float)k, cc); i = e; } } ox += g_pf.adv[ch] * k; } }
            return;
        }
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0.06f, 0.03f, 0.1f, c.a * .85f); float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            for (const char* p = s; *p; p++, ox += 6 * k) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int i = 0; i < 5; i++) { int b = FONT[ch][i]; for (int j = 0; j < 8;) { if (!(b >> j & 1)) { j++; continue; } int e = j; while (e < 8 && (b >> e & 1)) e++; rect(ox + i * k, oy + j * k, (float)k, (float)(e - j) * k, cc); j = e; } } } }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
    float para(float x, float y, float w, const char* s, Col c, int k, float lh, int align = 0) {
        std::string line, word; const char* p = s;
        auto flush = [&]() { float xx = align == 1 ? x + (w - width(line.c_str(), k)) / 2 : x; text(xx, y, line.c_str(), c, k); y += lh; line.clear(); };
        while (true) { char ch = *p; if (ch == ' ' || ch == '\n' || ch == 0) { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { flush(); line = word; } else if (!word.empty()) line = t; word.clear(); if (ch == '\n') { flush(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) flush(); return y;
    }
};
