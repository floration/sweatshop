// ui.h - 2D drawing: goochie's fonts baked into the exe (Bigdex for HUD and menus, Bakso Sapi for the comms),
// Determination and a 5x7 font as fallbacks, rectangles, rings and lines,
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

static const u8 FONT_TTF[] = {   // Determination: only a fallback now
#include "font_determination.inc"
};
static const u8 FONT_BIGDEX[] = {   // goochie's pick for the HUD and menus
#include "font_bigdex.inc"
};
static const u8 FONT_BAKSO[] = {   // goochie's pick for what the squad says over the radio
#include "font_bakso.inc"
};
static const u8 FONT_PEARSODA[] = {   // goochie's pick for the UI now (replaces Bigdex), drawn at its pixel size
#include "font_pearsoda.inc"
};
struct PixFont { bool ok; int h, base, top, cap, lh; int adv[95]; u64 rows[95][64]; };   // glyphs up to 64x64, so capitals can be up to ~40 px
static PixFont g_pf, g_pfNpc, g_pfEd;   // g_pf: Bigdex (HUD, menus), g_pfNpc: Bakso Sapi (comms text), g_pfEd: Bakso Sapi small (the level editor's dense panels)
// rasterise a baked TTF/OTF with GDI into 1-bit glyph rows, at the pixel size whose capitals are at least capPx tall
static bool loadFontBytes(PixFont& out, const u8* d, size_t N, int capPx, const char* label, bool exactPx = false) {   // exactPx: capPx is the font's pixel size itself (pixel fonts)
    out.ok = false; if (N < 12) return false;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
    if (!face[0]) return false; DWORD nf = 0; if (!AddFontMemResourceEx((void*)d, (DWORD)N, 0, &nf)) return false;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 128; bi.bmiHeader.biHeight = -128; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); return false; }
    HGDIOBJ ob = SelectObject(dc, bm); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    bool same = false; int top = 99, bot = 0, px = capPx;
    for (; px <= 60; px++) {
        HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) break;
        HGDIOBJ of_ = SelectObject(dc, f);
        wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); same = !_wcsicmp(got, face);
        out.h = tmin((int)tm.tmHeight, 64); top = 99; bot = 0;
        for (int c = 0; c < 95; c++) { memset(bits, 0, 128 * 128 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 2, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); out.adv[c] = tmin((int)sz.cx, 63);
            const u32* px_ = (const u32*)bits; int lead = 0;
            for (int x = 0; x < 2; x++) for (int y = 0; y < 64; y++) if (px_[y * 128 + x] & 0xffffff) lead = 2;   // a glyph that hangs left of its origin (italics)
            for (int y = 0; y < 64; y++) { u64 m = 0; for (int x = 0; x < 64; x++) if (px_[y * 128 + x + 2 - lead] & 0xffffff) m |= 1ull << x; out.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } }
            int right = 0; for (int y = 0; y < 64; y++) for (int x = 63; x >= 0; x--) if (out.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; } if (right) out.adv[c] = tmin(tmax(out.adv[c], right + 1), 64); }   // wide or slanted glyphs never run into the next one
        SelectObject(dc, of_); DeleteObject(f);
        if (!same || exactPx || bot - top + 1 >= capPx) break;
    }
    SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
    out.base = bot + 1; out.top = top; out.cap = bot - top + 1; out.lh = (int)(out.cap * 1.5f + 1.5f); out.ok = same && top < bot;
    LOG("font %s: %s (px %d, h %d, cap %d, adv H %d)", label, out.ok ? "ok" : "failed", px, out.h, out.cap, out.adv['H' - 32]);
    { char miss[96]; int nm = 0; for (int c = 1; c < 95; c++) { bool any = false; for (int y = 0; y < 64; y++) if (out.rows[c][y]) any = true; if (!any) miss[nm++] = (char)(c + 32); } miss[nm] = 0; if (nm) LOG("font %s: no glyph for %s", label, miss); }
    return out.ok;
}
// the HUD/menu font is Bigdex, the comms font Bakso Sapi; Determination steps in if either fails to load
// cap: the HUD font's capital height in pixels (11 by default; the debug menu changes it). The comms font is 9/11 of it.
// goochie: the UI font is Pear Soda now, at `cap` as its pixel size (16 by default); Bigdex only if it's missing
// goochie (later): back to Bigdex ("the font from before") at 32 px on the 720p UI canvas. Pear Soda only if Bigdex won't load
static void loadFonts(int cap = 11) {
    if (sizeof FONT_BIGDEX < 16 && loadFontBytes(g_pf, FONT_PEARSODA, sizeof FONT_PEARSODA, cap, "pearsoda", true)) {
        static PixFont d; if (loadFontBytes(d, FONT_TTF, sizeof FONT_TTF, g_pf.cap, "determination (fill-in)")) for (int c = 1; c < 95; c++) {
            bool any = false; for (int y = 0; y < 64; y++) if (g_pf.rows[c][y]) any = true; if (any || c == 0) continue;
            int sh = g_pf.base - d.base; for (int y = 0; y < 64; y++) { int sy = y - sh; g_pf.rows[c][y] = sy >= 0 && sy < 64 ? d.rows[c][sy] : 0; } g_pf.adv[c] = d.adv[c]; }
        if (!loadFontBytes(g_pfNpc, FONT_BAKSO, sizeof FONT_BAKSO, tmax(6, g_pf.cap * 9 / 10), "bakso")) g_pfNpc = g_pf;
        return;
    }
    if (!loadFontBytes(g_pf, FONT_BIGDEX, sizeof FONT_BIGDEX, cap, "bigdex")) loadFontBytes(g_pf, FONT_TTF, sizeof FONT_TTF, tmax(6, cap * 9 / 11), "determination");
    else {   // Bigdex has no / < > [ ] \ ^ ` { | }: borrow those from Determination at the same cap height, sat on the same baseline
        static PixFont d; if (loadFontBytes(d, FONT_TTF, sizeof FONT_TTF, g_pf.cap, "determination (fill-in)")) for (int c = 1; c < 95; c++) {
            bool any = false; for (int y = 0; y < 64; y++) if (g_pf.rows[c][y]) any = true; if (any) continue;
            int sh = g_pf.base - d.base; for (int y = 0; y < 64; y++) { int sy = y - sh; g_pf.rows[c][y] = sy >= 0 && sy < 64 ? d.rows[c][sy] : 0; } g_pf.adv[c] = d.adv[c]; } }
    if (!loadFontBytes(g_pfNpc, FONT_BAKSO, sizeof FONT_BAKSO, tmax(6, (cap * 9 + 5) / 11), "bakso")) g_pfNpc = g_pf;
    if (!g_pfEd.ok && !loadFontBytes(g_pfEd, FONT_BAKSO, sizeof FONT_BAKSO, 13, "bakso (editor)")) g_pfEd = g_pfNpc;
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static const Col WHITE = { 1, 1, 1, 1 }, SAND = { 1.0f, .88f, .62f, 1 }, CORAL = { 1.0f, .42f, .30f, 1 }, AQUA = { .40f, .95f, 1.0f, 1 }, PINK = { 1.0f, .40f, .80f, 1 }, GOLD = { 1.0f, .82f, .25f, 1 },
                 ORANGE = { 1.0f, .55f, .15f, 1 };   // goochie: text that was yellow is orange now; GOLD stays only for treasure and the gold medal

struct Ui {
    std::vector<UiV>* v; int W, H; const PixFont* pf = &g_pf;   // the font text() draws with
    float boil = 0; int boilFrame = 0;   // line boil on text(): how far letters hop (px, 0 = off), and which redraw we're on
    int shadowOv = -1;   // >= 0: the drop shadow's depth in px instead of shadowPx() (the editor's small text)
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; e.x = x3; e.y = y3; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return; float nx = -dy / l * w * .5f, ny = dx / l * w * .5f; quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c); }
    void ring(float cx, float cy, float r, float w, Col c, int n = 24, float a0 = 0, float a1 = 2 * PI) {
        for (int i = 0; i < n; i++) { float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n; float c0 = cosf(t0), s0 = sinf(t0), c1 = cosf(t1), s1 = sinf(t1);
            quad(cx + c0 * (r - w), cy + s0 * (r - w), cx + c0 * r, cy + s0 * r, cx + c1 * r, cy + s1 * r, cx + c1 * (r - w), cy + s1 * (r - w), c); } }
    // goochie: every panel box the same way: a dark fill with a solid yellow drop shadow down-right, the same depth everywhere
    static float boxShadowPx() { return floorf(g_pf.cap * .12f + 1); }
    void shadowBox(float x, float y, float w, float h, Col bg, float a = 1) {
        const float sd = boxShadowPx(); const Col Y = { 1, .86f, .22f, .9f * a };
        rect(x + w, y + sd, sd, h, Y); rect(x + sd, y + h, w - sd, sd, Y);
        rect(x, y, w, h, bg);
    }
    // goochie: the scoreboard's 90s zigzag border, right on a box's edge, teeth poking outward, slowly crawling round.
    // s: its scale (tooth size), clk: a clock to crawl by
    void zigzag(float x, float y, float bw, float bh, float s, float clk, Col zc) {
        // goochie: finer pixels again and less uniform: one loop of hand-drawn teeth, each its own width and height, that boils (its
        // points are nudged 8 times a second, the line's weight with them) while it crawls. Everything snaps to p-sized blocks
        const float p = tmax(1.0f, floorf(s * .75f)), zA = 4.4f * s, zP = 8 * s, th = floorf(3.5f * s) + 1, per = 2 * (bw + bh), crawl = floorf(clk * 10 / p) * p; const u32 fr = (u32)(int)floorf(clk * 8);
        auto rnd = [](u32 a, u32 b) { u32 h = a * 0x9e3779b1u ^ b * 0x85ebca6bu; h ^= h >> 15; h *= 0xc2b2ae35u; h ^= h >> 13; h *= 0x27d4eb2du; h ^= h >> 16; return (h & 0xffff) / 65535.0f; };
        const int n = 2 * tmax(2, (int)(per / (2 * zP) + .5f)); std::vector<float> at(n + 1), ht(n + 1); float sum = 0;
        for (int i = 0; i < n; i++) { at[i] = sum; sum += .62f + .85f * rnd(i, 1); }
        for (int i = 0; i < n; i++) { at[i] = at[i] * per / sum + (i ? (rnd(i, fr + 100) - .5f) * zP * .22f : 0); ht[i] = (i & 1 ? .72f + .62f * rnd(i, 2) : .24f * rnd(i, 3)) * zA + (rnd(i, fr + 5000) - .5f) * zA * .30f; }
        at[n] = per; ht[n] = ht[0];
        float u0 = fmodf(crawl, per); int k = 0;   // where the walk round the box is on the loop of teeth
        while (k < n - 1 && at[k + 1] <= u0) k++;
        auto side = [&](float len, int which) {
            for (float d = 0; d < len; d += p) {
                float w = tmin(p, len - d), u = u0 + d; while (u >= per) u -= per;
                if (u < at[k]) k = 0; while (k < n - 1 && at[k + 1] <= u) k++;
                float f = (u - at[k]) / tmax(.01f, at[k + 1] - at[k]), o = ht[k] + (ht[k + 1] - ht[k]) * f, t = th + (rnd((u32)k, fr + 9000) - .5f) * 1.2f * s;
                o *= clampf(tmin(d, len - d) / (zP * .6f), 0, 1); o = floorf(o / p + .5f) * p; t = tmax(p, floorf(t / p + .5f) * p);   // flat into the corners, so the sides always meet
                if (which == 0) rect(x + d, y - o, w, t, zc); else if (which == 1) rect(x + bw - t + o, y + d, t, w, zc);
                else if (which == 2) rect(x + bw - d - w, y + bh - t + o, w, t, zc); else rect(x - o, y + bh - d - w, t, w, zc); }
            u0 += len; while (u0 >= per) u0 -= per; };
        side(bw, 0); side(bh, 1); side(bw, 2); side(bh, 3);
    }
    static int width(const char* s, int k = 1, const PixFont* f = &g_pf) { if (f->ok) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += f->adv[ch]; } return w * k; } return (int)strlen(s) * 6 * k - k; }
    // the drop shadow's depth in UI pixels: thick enough to read on the 720p layer (goochie), about a tenth of the capitals
    static int shadowPx() { return tmax(1, (int)(g_pf.cap / 10.0f + .5f)); }
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x); y = floorf(y); const PixFont& F_ = *pf;
        if (F_.ok) {
            // the shadow is the glyphs stepped down-right one pixel at a time, a solid block of shade under the text
            int sd = shadow ? (shadowOv >= 0 ? shadowOv : shadowPx()) * k : 0;
            // line boil (goochie, on the spoken text): like hand-drawn animation redrawn every few frames, each letter hops by
            // up to boil px and bands of its rows slip sideways, re-rolled boilFrame times. The shadow boils with its letter
            auto hsh = [](u32 a) { a ^= a >> 16; a *= 0x7feb352du; a ^= a >> 15; a *= 0x846ca68bu; a ^= a >> 16; return a; };
            const u32 seed = hsh((u32)(int)x * 7919u ^ (u32)(int)y * 104729u ^ (u32)boilFrame * 2654435761u);
            for (int step = sd; step >= 0; step--) { bool top = step == 0; Col cc = top ? c : C(0, 0, 0, c.a * (step == sd ? .8f : .45f)); float ox = x + step, oy = y - F_.top * k + step;   // y is the top of the capitals
                int ci = 0;
                for (const char* p = s; *p; p++, ci++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue;
                    float gx = 0, gy = 0; int band = tmax(2, F_.h / 5); if (boil > 0) { u32 h = hsh(seed + (u32)ci * 0x9e3779b9u); gx = (float)((int)(h % 3) - 1) * boil; gy = (float)((int)(h / 3 % 3) - 1) * boil; }
                    for (int r = 0; r < F_.h; r++) { u64 m = F_.rows[ch][r]; if (!m) continue;
                        float rx = 0; if (boil > 0) { u32 h = hsh(seed + (u32)ci * 131u + (u32)(r / band) * 977u); rx = (h % 3 == 0) ? (float)((int)(h / 4 % 2) * 2 - 1) * boil : 0.0f; }
                        for (int i = 0; i < 64 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 64 && (m >> e & 1)) e++; rect(ox + gx + rx + i * k, oy + gy + r * k, (float)(e - i) * k, (float)k, cc); i = e; } }
                    ox += F_.adv[ch] * k; } }
            return;
        }
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * .8f); float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            for (const char* p = s; *p; p++, ox += 6 * k) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int i = 0; i < 5; i++) { int b = FONT[ch][i]; for (int j = 0; j < 8;) { if (!(b >> j & 1)) { j++; continue; } int e = j; while (e < 8 && (b >> e & 1)) e++; rect(ox + i * k, oy + j * k, (float)k, (float)(e - j) * k, cc); j = e; } } } }
    }
    static std::vector<std::string> wrap(const char* s, int w, const PixFont* f = &g_pf) {   // greedy word wrap to w pixels
        std::vector<std::string> out; std::string line, word; const char* p = s;
        while (true) { char ch = *p; if (ch == ' ' || ch == 0) { if (!word.empty()) { std::string t = line.empty() ? word : line + " " + word; if (width(t.c_str(), 1, f) > w && !line.empty()) { out.push_back(line); line = word; } else line = t; word.clear(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) out.push_back(line); return out;
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k, pf) / 2 : align == 2 ? width(b, k, pf) : 0), y, b, c, k); }
};
