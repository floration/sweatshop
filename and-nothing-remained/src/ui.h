// ui.h - 2D drawing (from murk): the Determination TTF baked into the exe, a 5x7 fallback font, and rectangles, straight onto the low-res picture.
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
static const int GLYPHS = 224;   // Windows-1252 from the space on: umlauts and accents are in the font too, and people write descriptions with them
struct PixFont { bool ok; int h, base, top; float s; /* how big one of its pixels is, in units */ int adv[GLYPHS]; u32 rows[GLYPHS][32]; };
static const int TXT_LH = 13;   // line height for Determination at its 12px base size (9px caps, descenders to 12)
static PixFont g_det, g_dig, *g_font = &g_det;   // Determination: the editor, and whatever there is to read about an item. Digital Numbers (assets\digital.ttf): what's on the picture while you play, the menu and titles
#define g_pf (*g_font)
struct UseFont { PixFont* was; explicit UseFont(PixFont& f) : was(g_font) { g_font = f.ok ? &f : &g_det; } ~UseFont() { g_font = was; } UseFont(const UseFont&) = delete; UseFont& operator=(const UseFont&) = delete; };   // while there is one, text is written in that
static void loadPixFont(PixFont& F_, const u8* d, size_t N, int px, const char* what, const PixFont* spare = 0, int fine = 1) {   // spare: where the characters come from that it doesn't have. fine: that many of its pixels in a unit
    F_.ok = false; F_.s = 1.0f / fine; px *= fine; if (!d || N < 12) return;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
    if (!face[0]) return; DWORD nf = 0; if (!AddFontMemResourceEx((void*)d, (DWORD)N, 0, &nf)) return;
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) return;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); bool same = !_wcsicmp(got, face);
    F_.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0, lent = 0; static bool has[GLYPHS];
    for (int c = 0; c < GLYPHS; c++) { memset(bits, 0, 64 * 64 * 4); char b8 = (char)(c + 32); wchar_t wc = L' '; MultiByteToWideChar(1252, 0, &b8, 1, &wc, 1); if (c == 95) wc = L' '; WORD gi = 0; GetGlyphIndicesW(dc, &wc, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS); has[c] = gi != 0xffff; TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); F_.adv[c] = tmin((int)sz.cx, 32);
        const u32* px_ = (const u32*)bits; bool any = false; for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (px_[y * 64 + x] & 0xffffff) m |= 1u << x; F_.rows[c][y] = m; any |= m != 0; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } } if (!any && c && c != 95) has[c] = false;
        int right = 0; for (int y = 0; y < 32; y++) for (int x = 31; x >= 0; x--) if (F_.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; } if (right) F_.adv[c] = tmin(tmax(F_.adv[c], right + 1), 32); }   // wide glyphs (M, W) never run into the next one
    F_.base = bot + 1; F_.top = top; if (spare && spare->ok) for (int c = 1; c < GLYPHS; c++) if (!has[c] && c != 95) { lent++; F_.adv[c] = spare->adv[c] * fine; for (int y = 0; y < 32; y++) { const int s = y - F_.base + spare->base * fine; u32 m = 0; if (s >= 0 && s / fine < 32) for (int i = 0; i < 32; i++) m |= (spare->rows[c][s / fine] >> (i / fine) & 1) << i; F_.rows[c][y] = m; } F_.h = tmin(32, tmax(F_.h, F_.base + (spare->h - spare->base) * fine)); }
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    F_.ok = same && top < bot; LOG("font: %s (h %d, cap %d-%d, adv H %d, %d characters lent)", F_.ok ? what : "built-in fallback", F_.h, top, bot, F_.adv['H' - 32], lent);
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static const Col BONE = { .80f, .79f, .73f, 1 }, ASH = { .52f, .52f, .49f, 1 }, LAMP = { .92f, .20f, .13f, 1 }, AMBER = { .95f, .62f, .22f, 1 }, PHOS = { .45f, .95f, .55f, 1 };

struct Ui {
    std::vector<UiV>* v; int W, H;
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col a, Col b, Col c, Col d) { UiV q[4] = { { x0, y0, a.r, a.g, a.b, a.a }, { x1, y1, b.r, b.g, b.b, b.a }, { x2, y2, c.r, c.g, c.b, c.a }, { x3, y3, d.r, d.g, d.b, d.a } }; for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(q[i]); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < .01f) return; float nx = -dy / l * w * .5f, ny = dx / l * w * .5f; quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c, c, c, c); }
    void frame(float x, float y, float w, float h, Col c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c); }
    static int width(const char* s, int k = 1) { if (g_pf.ok) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0) w += g_pf.adv[ch]; } return (int)ceilf(w * g_pf.s * k); } return (int)strlen(s) * 6 * k - k; }
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x); y = floorf(y);
        if (g_pf.ok) {
            const float q = g_pf.s * k; for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * .75f); float ox = x + (pass ? 0 : k), oy = y - g_pf.top * q + (pass ? 0 : k);  // y is the top of the capitals
                for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0) continue; for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[ch][r]; for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(ox + i * q, oy + r * q, (e - i) * q, q, cc); i = e; } } ox += g_pf.adv[ch] * q; } }
            return;
        }
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * .75f); float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            for (const char* p = s; *p; p++, ox += 6 * k) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int i = 0; i < 5; i++) { int b = FONT[ch][i]; for (int j = 0; j < 8;) { if (!(b >> j & 1)) { j++; continue; } int e = j; while (e < 8 && (b >> e & 1)) e++; rect(ox + i * k, oy + j * k, (float)k, (float)(e - j) * k, cc); j = e; } } } }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
    // word-wrapped paragraph; returns the y below it
    float para(float x, float y, float w, const char* s, Col c, int k, float lh) {
        std::string line, word; const char* p = s;
        auto flush = [&]() { if (line.empty()) { y += floorf(lh * .5f); return; } text(x, y, line.c_str(), c, k); y += lh; line.clear(); };   // a blank line between paragraphs is half a line
        while (true) { char ch = *p; if (ch == ' ' || ch == '\n' || ch == 0) { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { flush(); line = word; } else if (!word.empty()) line = t; word.clear(); if (ch == '\n') { flush(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) flush(); return y;
    }
};
