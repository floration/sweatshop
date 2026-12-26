// ui.h - 2D drawing: a 5x7 bitmap font and rectangles, straight onto the low-resolution picture.
#pragma once
#include "render.h"
#include <string>

static const u8 FONT[95][5] = {
{0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x56,0x20,0x50},{0,0x08,0x07,0x03,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},{8,8,0x3E,8,8},{0,0x80,0x70,0x30,0},{8,8,8,8,8},{0,0,0x60,0x60,0},{0x20,0x10,8,4,2},
{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,9,7},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},{0,0,0x14,0,0},{0,0x40,0x34,0,0},{0,8,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x59,9,6},
{0x3E,0x41,0x5D,0x59,0x4E},{0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x41,0x51,0x73},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x1C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{3,1,0x7F,1,3},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x59,0x49,0x4D,0x43},{0,0x7F,0x41,0x41,0x41},{2,4,8,0x10,0x20},{0,0x41,0x41,0x41,0x7F},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},
{0,3,7,8,0},{0x20,0x54,0x54,0x78,0x40},{0x7F,0x28,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x28},{0x38,0x44,0x44,0x28,0x7F},{0x38,0x54,0x54,0x54,0x18},{0,8,0x7E,9,2},{0x18,0xA4,0xA4,0x9C,0x78},{0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},{0x20,0x40,0x40,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},{0x7C,4,0x78,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
{0xFC,0x18,0x24,0x24,0x18},{0x18,0x24,0x24,0x18,0xFC},{0x7C,8,4,4,8},{0x48,0x54,0x54,0x54,0x24},{4,4,0x3F,0x44,0x24},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x4C,0x90,0x90,0x90,0x7C},{0x44,0x64,0x54,0x4C,0x44},{0,8,0x36,0x41,0},{0,0,0x77,0,0},{0,0x41,0x36,8,0},{2,1,2,4,2} };

// The HUD font: an LCD face in two weights, TTFs baked into the exe (build.bat turns fonts\lcd_normal.ttf and lcd_bold.ttf
// into font_lcd_*.inc). Windows' own GDI rasterises each size once, unsmoothed, into per-glyph bit rows;
// text is drawn as runs of rectangles like the old 5x7 font (the fallback).
static const u8 FONT_LCD_N[] = {
#include "font_lcd_normal.inc"
};
static const u8 FONT_LCD_B[] = {
#include "font_lcd_bold.inc"
};
struct PixFont { bool ok, tried; int h, base; int adv[95]; u64 rows[95][64]; int size; u64 cell[64]; /* every segment a cell has, for the unlit ones */ std::vector<float> glow[95]; int gx[95], gy[95]; };   // glow: the glyph blurred, sampled on a coarse grid (gx by gy nodes), made the first time it's drawn
static float glowStep(const PixFont& f) { return tmax(2.0f, f.size * .25f); }   // glyph pixels between the grid's nodes
static int glowPad(const PixFont& f) { return (int)ceilf(f.size * .80f / glowStep(f)); }   // nodes outside the glyph's box on every side
static void makeGlow(PixFont& f, int ch) {   // a soft light round the lit segments: a tight halo and a wide faint one. It adds up from glyph to glyph like real light, so words glow as one
    const float st = glowStep(f); const int pad = glowPad(f); int nx = (int)ceilf(f.adv[ch] / st) + 1 + pad * 2, ny = (int)ceilf(f.h / st) + 1 + pad * 2; f.gx[ch] = nx; f.gy[ch] = ny; f.glow[ch].assign(nx * ny, 0);
    const float s1 = f.size * .15f, s2 = f.size * .32f, a1 = 1 / (2 * s1 * s1), a2 = 1 / (2 * s2 * s2), n1 = a1 / 3.14159f * .5f, n2 = a2 / 3.14159f * .5f;
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { float x = (i - pad) * st, y = (j - pad) * st, s = 0; for (int r = 0; r < f.h; r++) { u64 m = f.rows[ch][r]; for (int b = 0; b < 64 && m >> b; b++) if (m >> b & 1) { float dx = b + .5f - x, dy = r + .5f - y, d = dx * dx + dy * dy; s += n1 * expf(-d * a1) + n2 * expf(-d * a2); } }
        if (i == 0 || j == 0 || i == nx - 1 || j == ny - 1) s = 0; /* dies out exactly at the edge */ f.glow[ch][j * nx + i] = s; }
}
static PixFont g_pf;                    // the normal face at the reference size (10 px): layouts measure with it
static PixFont* g_fonts[2][65];         // [bold][px in real window pixels], rasterised the first time a size is asked for
static wchar_t g_face[2][64]; static int g_weight[2] = { FW_NORMAL, FW_BOLD }; static int g_uiK = 1;
static int g_uiScale = 1;               // real window pixels per HUD unit: the HUD is laid out on the small picture's grid but drawn at full resolution
static void loadPixFontInto(PixFont& g_pf, int bold, int px);
// Register both TTFs with GDI (private to this process) and read each one's family name and weight from its own tables
static void loadPixFont(int px) {
    for (int b = 0; b < 2; b++) {
        const u8* d = b ? FONT_LCD_B : FONT_LCD_N; size_t N = b ? sizeof FONT_LCD_B : sizeof FONT_LCD_N; if (N < 12) continue;
        auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
        wchar_t* face = g_face[b]; face[0] = 0; u32 nt = be16(4);
        for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N) continue; size_t t = be32(r + 8);
            if (!memcmp(d + r, "OS/2", 4)) { u32 w = be16(t + 4); if (w >= 100 && w <= 900) g_weight[b] = (int)w; }
            if (memcmp(d + r, "name", 4)) continue; u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
            for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
                if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
                else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
        DWORD nf = 0; if (face[0] && !AddFontMemResourceEx((void*)d, (DWORD)N, 0, &nf)) face[0] = 0;
    }
    loadPixFontInto(g_pf, 0, px);
}
static const PixFont& pixFont(int bold, int px) { px = px < 4 ? 4 : px > 64 ? 64 : px; PixFont*& f = g_fonts[bold][px]; if (!f) { f = new PixFont(); loadPixFontInto(*f, bold, px); } if (!f->ok) return bold ? pixFont(0, px) : g_pf; return *f; }
static void loadPixFontInto(PixFont& g_pf, int bold, int px) {
    g_pf.ok = false; g_pf.tried = true; g_pf.size = px; const wchar_t* face = g_face[bold]; if (!face[0]) return;
    HFONT f = CreateFontW(-px, 0, 0, 0, g_weight[bold], 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) return;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 128; bi.bmiHeader.biHeight = -128; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); bool same = !_wcsicmp(got, face);
    g_pf.h = tmin((int)tm.tmHeight, 64); int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 128 * 128 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 64);
        const u32* px_ = (const u32*)bits; for (int y = 0; y < 64; y++) { u64 m = 0; for (int x = 0; x < 64; x++) if (px_[y * 128 + x] & 0xffffff) m |= 1ull << x; g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } } }
    g_pf.base = bot + 1;
    if (top < bot) {   // the face has no hyphen (and a few others), and Windows draws a box for those: the hyphen becomes a middle segment, the rest come from the old 5x7 font
        wchar_t all[96] = { 0 }; WORD gi[96] = { 0 }; for (int c = 0; c < 95; c++) all[c] = (wchar_t)(c + 32); char miss[96]; int nm = 0; int cap = bot - top + 1, th = tmax(1, (int)(px * .085f + .5f)); if (GetGlyphIndicesW(dc, all, 95, gi, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR)
            for (int c = 1; c < 95; c++) if (gi[c] == 0xffff || gi[c] == 0) { miss[nm++] = (char)(c + 32); u64* q = g_pf.rows[c]; memset(q, 0, sizeof g_pf.rows[c]); g_pf.adv[c] = tmin(g_pf.adv['H' - 32], 60);
                if (c == '-' - 32) { int w = g_pf.adv[c], a = w / 5, b = w - w / 5, y = (top + bot + 1 - th) / 2; for (int t = 0; t < th; t++) for (int x = a; x < b; x++) q[y + t] |= 1ull << x; }
                else for (int y = top; y <= bot; y++) for (int x = 0, gw = tmax(5, g_pf.adv[c] - 1); x < gw; x++) if (FONT[c][x * 5 / gw] >> ((y - top) * 7 / cap) & 1) q[y] |= 1ull << x; }
        miss[nm] = 0; if (nm) LOG("hud font: made up %s", miss); }
    {   // the unlit cell: the seven segments of the face's own 8, and in its two windows a post and four diagonals, leaning like the rest, with a gap round each piece. Tiny sizes only have room for the 8
        const u64* e = g_pf.rows['8' - 32]; memcpy(g_pf.cell, e, sizeof g_pf.cell); auto hole = [&](int y, int& a, int& b) { a = b = -1; if (y < 0 || y > 63 || !e[y]) return false; int l = 0, r = 63; while (!(e[y] >> l & 1)) l++; while (!(e[y] >> r & 1)) r--; int i = l; while (i <= r && (e[y] >> i & 1)) i++; int j = r; while (j >= l && (e[y] >> j & 1)) j--; if (j - i < px / 5) return false; a = i; b = j + 1; return true; };
        float th = tmax(1.0f, px * (bold ? .095f : .065f)), gap = tmax(1.0f, px * .035f); int a, b; if (px >= 18) for (int y = 0; y < 64;) { if (!hole(y, a, b)) { y++; continue; } int y1 = y; while (hole(y1, a, b)) y1++;   // y..y1: one window
            int a0, b0, a1, b1; hole(y, a0, b0); hole(y1 - 1, a1, b1); bool upper = y < (top + bot) / 2; float hh = (float)(y1 - y), wd = tmin((float)(b0 - a0), (float)(b1 - a1));
            if (hh > 4) for (int r = y; r < y1; r++) { float v = (r - y + .5f) / hh, lx = lerpf((float)a0, (float)a1, v), mid = lx + wd * .5f, q = upper ? v : 1 - v, reach = wd * .5f - th * .5f - gap, sl = reach / hh, dw = th * .5f * sqrtf(1 + sl * sl); if ((r - y) < gap || (y1 - 1 - r) < gap) continue;
                for (int x = a0 < a1 ? a0 : a1; x < b0 + 2 && x < 64; x++) { float d = x + .5f - mid, ad = fabsf(d), dg = wd * .5f - gap - dw - q * (reach - gap - dw); bool in = x >= lx + gap && x < lx + wd - gap; if (in && (ad <= th * .5f || (fabsf(ad - dg) <= dw && ad > th * .5f + gap))) g_pf.cell[r] |= 1ull << x; } }
            y = y1; } }
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    g_pf.ok = same && top < bot; LOG("hud font: %ls (%s) at %d px, %s (height %d, cap %d)", face, bold ? "bold" : "normal", px, g_pf.ok ? "loaded" : "NOT loaded", g_pf.h, bot - top + 1);
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static const Col BONE = { .80f, .79f, .73f, 1 }, ASH = { .52f, .52f, .49f, 1 }, LAMP = { .92f, .20f, .13f, 1 }, AMBER = { .95f, .62f, .22f, 1 };

// Text size k_ is 10 HUD units per step. It's rasterised at that size in real window pixels (so it's sharp at any
// window size), halved and drawn doubled past 60 px. u is one glyph pixel in HUD units. Headings (twice the base scale or more) are bold.
static inline const PixFont& fontFor(int k_, float& u) { int px = 10 * (k_ < 1 ? 1 : k_) * g_uiScale, m = 1; while (px > 60) { px /= 2; m *= 2; } u = (float)m / g_uiScale; return pixFont(k_ >= 2 * g_uiK ? 1 : 0, px); }
struct AmberTube { bool& f; bool was; AmberTube(bool& f_) : f(f_), was(f_) { f = true; } ~AmberTube() { f = was; } };   // turns a Ui amber for one scope
// Amber phosphor: any colour becomes its brightness on an amber monochrome tube, the brightest parts running toward a hot pale yellow
static inline Col amberOf(Col c) { float l = clampf(c.r * .3f + c.g * .59f + c.b * .11f, 0, 1.4f), hot = clampf((l - .8f) * 2.5f, 0, 1); return C(tmin(1.0f, l * 1.18f), tmin(1.0f, l * .70f + hot * .25f), tmin(1.0f, l * .16f + hot * .35f), c.a); }
// What a rectangle is made of travels in its alpha (ui.frag)
enum { MAT_GLASS = 1, MAT_PLASTIC, MAT_SEGMENT };
static inline Col matOf(Col c, int m) { c.a = m * 2 + clampf(c.a, .004f, 1); return c; }
// Text isn't drawn when it's asked for: it's collected, and at the end of the frame flush() gives it displays to sit in, with
// lines that are close together sharing one. Order: g_under (full-screen dims), the displays, everything else, the text
struct TextQ { float x, y; int k; Col c; bool lcd, bare; std::string s; };
struct Box { float x, y, w, h, a; };
static std::vector<TextQ> g_texts; static std::vector<Box> g_mounts, g_screens; static std::vector<UiV> g_under;
struct Ui {
    std::vector<UiV>* v; int W, H; bool amber = false; bool lcd = true; bool bare = false;   // lcd: text drawn as glowing amber LCD (off: text keeps the colour it's given). bare: floating in the world, so no display behind it   // amber: everything drawn goes through the amber tube
    void text(float x, float y, const char* s, Col c, int k_ = 1) { if (*s) { TextQ q = { floorf(x), floorf(y), k_, c, lcd, bare, s }; g_texts.push_back(q); } }
    static void mount(float x, float y, float w, float h, float a = 1) { Box b = { x, y, w, h, a }; g_mounts.push_back(b); }   // something that isn't text but belongs in the display next to it (rounds, bars)
    static float edge() { return tmax(3.0f, floorf(g_uiK * g_uiScale * 1.34f)) / g_uiScale; }   // how wide a frame is: a thin bezel, whole real pixels (4 at 1080p)
    void slope(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); }
    void quadA(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c, float a0, float a1, float a2, float a3) {   // four corners in order, an alpha each
        UiV A = { x0, y0, c.r, c.g, c.b, a0 }, B = { x1, y1, c.r, c.g, c.b, a1 }, D = { x2, y2, c.r, c.g, c.b, a2 }, E = { x3, y3, c.r, c.g, c.b, a3 }; v->push_back(A); v->push_back(B); v->push_back(D); v->push_back(A); v->push_back(D); v->push_back(E); }
    // One segment that isn't part of a letter (a round, a piece of a bar): it leans like the font, shows when it's off, and glows amber when it's on
    void seg(float x, float y, float w, float h, bool on, Col c = BONE) {
        bool was = amber; amber = false; const float L = h * .09f, k = (float)g_uiK; float lb = .40f + .46f * clampf(c.r * .3f + c.g * .59f + c.b * .11f, 0, 1); Col core = amberOf(C(lb, lb, lb, 1));   // a solid block looks brighter than a thin stroke, so it's lit less than the text
        slope(x + L, y, x + w + L, y, x + w - L, y + h, x - L, y + h, matOf(on ? core : C(.215f, .185f, .160f, 1), MAT_SEGMENT));
        if (on) { const float s = 3 * k, m = -.13f * tmin(1.0f, c.a); Col g = C(core.r, core.g * .78f, core.b * .45f); float X[4] = { x - s, x, x + w, x + w + s }, Y[4] = { y - s, y, y + h, y + h + s }, S[4] = { L, L, -L, -L };
            for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) { if (i == 1 && j == 1) continue; auto a = [&](int p, int q) { return p > 0 && p < 3 && q > 0 && q < 3 ? m : 0.0f; }; quadA(X[i] + S[j], Y[j], X[i + 1] + S[j], Y[j], X[i + 1] + S[j + 1], Y[j + 1], X[i] + S[j + 1], Y[j + 1], g, a(i, j), a(i + 1, j), a(i + 1, j + 1), a(i, j + 1)); } }
        amber = was; }
    void bar(float x, float y, float w, float h, int n, float frac, Col c = BONE) { float p = w / n, gap = (float)g_uiK; int lit = (int)ceilf(clampf(frac, 0, 1) * n - .001f); for (int i = 0; i < n; i++) seg(x + i * p, y, p - gap, h, i < lit, c); }   // a gauge made of n segments
    void display(float x, float y, float w, float h, float a) {   // a panel meter: smoked glass at x y w h, set back in a black plastic frame that goes round the outside
        bool was = amber; amber = false; const float k = (float)g_uiK, E = edge(), r = 1.0f / g_uiScale, f = floorf(E * g_uiScale * .5f) * r, x1 = x + w, y1 = y + h; float X0 = x - E, Y0 = y - E, X1 = x1 + E, Y1 = y1 + E; auto pl = [&](float g) { return matOf(C(g, g * .98f, g * .96f, a), MAT_PLASTIC); };
        rect(X0 + f, Y0 + f, X1 - X0, Y1 - Y0, C(0, 0, 0, .38f * a));   // its shadow
        rect(X0, Y0, X1 - X0, f, pl(.115f)); rect(X0, Y1 - f, X1 - X0, f, pl(.085f)); rect(X0, Y0 + f, f, Y1 - Y0 - 2 * f, pl(.10f)); rect(X1 - f, Y0 + f, f, Y1 - Y0 - 2 * f, pl(.09f));   // the flat face
        rect(X0, Y0, X1 - X0, r, pl(.30f)); rect(X0, Y0 + r, r, Y1 - Y0 - r, pl(.20f)); rect(X0 + r, Y1 - r, X1 - X0 - r, r, pl(.02f)); rect(X1 - r, Y0 + r, r, Y1 - Y0 - 2 * r, pl(.03f));   // the light on its outer edges
        X0 += f; Y0 += f; X1 -= f; Y1 -= f;   // the slopes down to the glass, mitred: light from above falls on the bottom one
        slope(X0, Y0, X1, Y0, x1, y, x, y, pl(.030f)); slope(X0, Y0, x, y, x, y1, X0, Y1, pl(.055f)); slope(X1, Y0, X1, Y1, x1, y1, x1, y, pl(.095f)); slope(X0, Y1, x, y1, x1, y1, X1, Y1, pl(.200f));
        const int N = 6; for (int i = 0; i < N; i++) { float g0 = floorf(h * i / N * g_uiScale) / g_uiScale, g1 = i == N - 1 ? h : floorf(h * (i + 1) / N * g_uiScale) / g_uiScale, q = 1 - i / (N - 1.0f); rect(x, y + g0, w, g1 - g0, matOf(C(.050f + .022f * q, .040f + .019f * q, .033f + .017f * q, a * .94f), MAT_GLASS)); }   // a touch lighter toward the top, where the room is in it
        rect(x, y, w, k, C(0, 0, 0, .45f * a)); rect(x, y + k, k, h - k, C(0, 0, 0, .25f * a));   // the frame's shadow on the glass
        amber = was;
    }
    void screen(float x, float y, float w, float h) {
        const float E = 5.0f * g_uiK; for (size_t i = 0; i < g_texts.size();) { const TextQ& t = g_texts[i]; if (t.x < x + w + E && t.x + width(t.s.c_str(), t.k) > x - E && t.y < y + h + E && t.y + 7 * t.k > y - E) g_texts.erase(g_texts.begin() + i); else i++; }   // whatever it covers doesn't show through
        display(x, y, w, h, 1); Box b = { x, y, w, h, 1 }; g_screens.push_back(b); }   // one display for a whole panel: the text inside doesn't get its own
    static void drop() { g_texts.clear(); g_mounts.clear(); g_screens.clear(); g_under.clear(); }
    static void flush(std::vector<UiV>& ui, int W, int H) {
        static std::vector<Box> b; b.clear(); const float k = (float)g_uiK, E = 6 * k;   // E: how near two displays get before they become one
        auto add = [&](float x, float y, float w, float h, float a) { for (size_t i = 0; i < g_screens.size(); i++) { const Box& s = g_screens[i]; float mx = x + w / 2, my = y + h / 2; if (mx >= s.x && mx <= s.x + s.w && my >= s.y && my <= s.y + s.h) return; } Box q = { x - 3 * k, y - 2 * k, w + 6 * k, h + 4 * k, clampf(a * 3, 0, 1) }; b.push_back(q); };
        for (size_t i = 0; i < g_texts.size(); i++) { const TextQ& t = g_texts[i]; if (t.lcd && !t.bare) add(t.x, t.y - t.k, (float)width(t.s.c_str(), t.k), 8.0f * t.k, t.c.a); }
        for (size_t i = 0; i < g_mounts.size(); i++) add(g_mounts[i].x, g_mounts[i].y, g_mounts[i].w, g_mounts[i].h, g_mounts[i].a);
        for (bool again = true; again;) { again = false; for (size_t i = 0; i < b.size() && !again; i++) for (size_t j = i + 1; j < b.size(); j++) { Box& p = b[i]; const Box q = b[j]; if (p.x - E >= q.x + q.w + E || q.x - E >= p.x + p.w + E || p.y - E >= q.y + q.h + E || q.y - E >= p.y + p.h + E) continue;   // close neighbours become one display
            float x1 = tmax(p.x + p.w, q.x + q.w), y1 = tmax(p.y + p.h, q.y + q.h); p.x = tmin(p.x, q.x); p.y = tmin(p.y, q.y); p.w = x1 - p.x; p.h = y1 - p.y; p.a = tmax(p.a, q.a); b.erase(b.begin() + j); again = true; break; } }
        static std::vector<UiV> out; out.clear(); out.swap(g_under); Ui u = { &out, W, H }; for (size_t i = 0; i < b.size(); i++) u.display(b[i].x, b[i].y, b[i].w, b[i].h, b[i].a);
        out.insert(out.end(), ui.begin(), ui.end()); for (size_t i = 0; i < g_texts.size(); i++) { const TextQ& t = g_texts[i]; u.lcd = t.lcd; u.bare = t.bare; u.draw(t.x, t.y, t.s.c_str(), t.c, t.k); } ui.swap(out); drop();
    }
    void rect(float x, float y, float w, float h, Col c) { if (amber) c = amberOf(c); UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { if (amber) c = amberOf(c); UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    static int width(const char* s, int k_ = 1) { float k; const PixFont& g_pf = fontFor(k_, k); if (g_pf.ok) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.adv[ch]; } return (int)ceilf(w * k); } return (int)strlen(s) * 6 * k_ - k_; }
    void draw(float x, float y, const char* s, Col c, int k_) {
        float k; const PixFont& g_pf = fontFor(k_, k); const bool shadow = bare || !lcd || !g_pf.ok;
        if (g_pf.ok) {   // baseline where the old font's was (7 rows down per step), so the layout stays put
            // all text is an amber LCD: the colour asked for only sets how bright it glows. Passes: every segment of every cell,
            // unlit (or a dark drop shadow, if it's bare), the soft glow (light, added), then the lit segments
            float sh = tmax(1.0f, floorf(g_uiScale * .5f + .5f)) / g_uiScale;
            float lum = clampf(c.r * .3f + c.g * .59f + c.b * .11f, 0, 1), lb = .42f + .7f * lum; Col core = lcd ? amberOf(C(lb, lb, lb, c.a)) : c; bool wasAmber = amber; amber = false; if (!shadow) sh = 0;
            for (int pass = 0; pass < 3; pass++) {
                const bool unlit = pass == 0 && !shadow; Col cc = unlit ? matOf(C(.215f, .185f, .160f, clampf(c.a * 3, 0, 1)), MAT_SEGMENT) : pass == 0 ? C(0, 0, 0, c.a * .6f) : lcd ? matOf(core, MAT_SEGMENT) : core;
                float ox = x + (pass == 0 ? sh : 0), oy = y + 7 * k_ - floorf(g_pf.base * k * g_uiScale) / g_uiScale + (pass == 0 ? sh : 0);
                if (pass == 1) {   // the glow: each glyph's blurred copy as a grid of shaded squares. A negative alpha means added light (ui.frag)
                    if (!lcd || v->size() > (size_t)(Renderer::DYN_BYTES / sizeof(UiV)) / 2) continue; PixFont& pf = const_cast<PixFont&>(g_pf); const float st = glowStep(pf) * k, off = glowPad(pf) * st, GLOW = .85f;
                    for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; if (pf.glow[ch].empty()) makeGlow(pf, ch); const int nx = pf.gx[ch], ny = pf.gy[ch]; const float* g = pf.glow[ch].data();
                        for (int j = 0; j + 1 < ny; j++) for (int i = 0; i + 1 < nx; i++) { const float* q = g + j * nx + i; float a = q[0], b = q[1], d = q[nx + 1], e = q[nx]; if (tmax(tmax(a, b), tmax(d, e)) < .008f) continue;
                            float x0 = ox - off + i * st, y0 = oy - off + j * st, m = -c.a * GLOW; UiV A = { x0, y0, core.r, core.g * .78f, core.b * .45f, a * m }, B = A, D = A, E = A; B.x += st; B.a = b * m; D.x += st; D.y += st; D.a = d * m; E.y += st; E.a = e * m; v->push_back(A); v->push_back(B); v->push_back(D); v->push_back(A); v->push_back(D); v->push_back(E); }
                        ox += pf.adv[ch] * k; }
                    continue; }
                for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; const u64* R_ = unlit ? g_pf.cell : g_pf.rows[ch]; for (int r = 0, n; r < g_pf.h; r += n) { u64 m = R_[r]; n = 1; while (r + n < g_pf.h && R_[r + n] == m) n++;   /* identical rows become one tall run */
                    for (int i = 0; i < 64 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 64 && (m >> e & 1)) e++; rect(ox + i * k, oy + r * k, (float)(e - i) * k, k * n, cc); i = e; } } ox += g_pf.adv[ch] * k; } }
            amber = wasAmber; return;
        }
        int ki = k_;
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * .75f); float ox = x + (pass ? 0 : ki), oy = y + (pass ? 0 : ki);
            for (const char* p = s; *p; p++, ox += 6 * ki) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int i = 0; i < 5; i++) { int b = FONT[ch][i]; for (int j = 0; j < 8;) { if (!(b >> j & 1)) { j++; continue; } int e = j; while (e < 8 && (b >> e & 1)) e++; rect(ox + i * ki, oy + j * ki, (float)ki, (float)(e - j) * ki, cc); j = e; } } } }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[200]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
};
