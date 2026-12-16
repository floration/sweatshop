// ui.h - 2D drawing straight onto the picture: text in Park Lane (an art deco TTF baked into the exe, rasterised
// through GDI with anti-aliasing for each text size the HUD asks for; the hand-drawn "Redline" pixel font in
// font_redline.h stands in if it can't be loaded), rectangles, slanted panels, lines and discs.
#pragma once
#include "render.h"
#include "font_redline.h"

struct PixFont { int adv[95]; u32 rows[95][REDLINE_ROWS]; };
static PixFont g_pf;
static const u8 PARKLANE_TTF[] = {
#include "font_parklane.inc"
};
// one text size of the TTF: glyph coverage (0-4) cropped to its ink, placed against the cap line
struct TRect { short x, y, w, h; u8 l; };
struct TGlyph { bool done; int w, h, x0, y0, adv; std::vector<u8> cov; std::vector<TRect> rects; };
struct TSize { HFONT f; int capTop, capH, px; bool lowerOk; TGlyph g[95]; };
static std::map<int, TSize*> g_tsz; static wchar_t g_tface[64]; static bool g_ttf; static HDC g_tdc; static HBITMAP g_tbm; static u32* g_tbits; static const int TBM = 1024;
static void ttfGlyphRender(TSize& S, int c) {
    TGlyph& G = S.g[c]; G.done = true; G.w = G.h = 0; G.adv = 0; wchar_t wc = (wchar_t)(c + 32);
    if (!S.lowerOk && wc >= 'a' && wc <= 'z') wc = (wchar_t)(wc - 'a' + 'A');
    HGDIOBJ of = SelectObject(g_tdc, S.f); SIZE sz = {}; GetTextExtentPoint32W(g_tdc, &wc, 1, &sz); G.adv = sz.cx;
    int pad = S.px / 2; int box = tmin(TBM, S.px * 3);
    memset(g_tbits, 0, (size_t)TBM * TBM * 4); TextOutW(g_tdc, pad, pad, &wc, 1); GdiFlush();
    int x0 = box, y0 = box, x1 = -1, y1 = -1;
    for (int y = 0; y < box; y++) for (int x = 0; x < box; x++) if ((g_tbits[y * TBM + x] >> 8 & 255) > 20) { x0 = tmin(x0, x); y0 = tmin(y0, y); x1 = tmax(x1, x); y1 = tmax(y1, y); }
    SelectObject(g_tdc, of);
    if (x1 < 0) return;
    G.w = x1 - x0 + 1; G.h = y1 - y0 + 1; G.x0 = x0 - pad; G.y0 = y0 - pad; G.cov.resize((size_t)G.w * G.h);
    for (int y = 0; y < G.h; y++) for (int x = 0; x < G.w; x++) { int v = g_tbits[(y + y0) * TBM + x + x0] >> 8 & 255; G.cov[y * G.w + x] = (u8)((v * 4 + 128) / 256); }
    G.adv = tmax(G.adv, G.x0 + G.w);
    // as few rectangles as possible: each run of equal coverage grows down while the rows below repeat it exactly
    std::vector<u8> used(G.cov.size(), 0);
    for (int y = 0; y < G.h; y++) for (int x = 0; x < G.w;) { int i = y * G.w + x, l = G.cov[i]; if (!l || used[i]) { x++; continue; }
        int e = x; while (e < G.w && G.cov[y * G.w + e] == l && !used[y * G.w + e]) e++;
        int b = y + 1; for (; b < G.h; b++) { bool same = true; for (int q = x; q < e && same; q++) if (G.cov[b * G.w + q] != l || used[b * G.w + q]) same = false;
            if (!same) break; }
        for (int r = y; r < b; r++) for (int q = x; q < e; q++) used[r * G.w + q] = 1;
        TRect R = { (short)x, (short)y, (short)(e - x), (short)(b - y), (u8)l }; G.rects.push_back(R); x = e; }
    G.cov.clear(); G.cov.shrink_to_fit();
}
static HFONT ttfMake(int px) { return CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_tface); }
// the size whose capitals stand 8*k pixels tall, the same as the pixel font's
static TSize* ttfSize(int k) {
    auto it = g_tsz.find(k); if (it != g_tsz.end()) return it->second;
    TSize* S = new TSize(); S->px = (int)clampf((float)(k * 11), 6, TBM / 3); S->f = ttfMake(S->px);
    for (int pass = 0; pass < 2; pass++) { S->g['H' - 32].done = false; ttfGlyphRender(*S, 'H' - 32); const TGlyph& H = S->g['H' - 32];
        S->capTop = H.y0; S->capH = tmax(1, H.h); if (pass || H.h <= 0) break;
        int want = (int)(S->px * tmax(8.0f * k, 10.0f) / H.h + 0.5f);   /* the fine deco strokes need at least 10 px of capital to read */ if (abs(want - S->px) <= 1) break; DeleteObject(S->f); S->px = tmin(want, TBM / 3); S->f = ttfMake(S->px); }
    for (int c = 0; c < 95; c++) S->g[c].done = false;
    HGDIOBJ of = SelectObject(g_tdc, S->f); WORD gi[2] = { 0, 0 }; wchar_t t[2] = { L'a', L'e' }; GetGlyphIndicesW(g_tdc, t, 2, gi, GGI_MARK_NONEXISTING_GLYPHS); S->lowerOk = gi[0] != 0xffff && gi[1] != 0xffff; SelectObject(g_tdc, of);
    g_tsz[k] = S; return S;
}
static const TGlyph& ttfGlyph(TSize* S, int c) { if (!S->g[c].done) ttfGlyphRender(*S, c); return S->g[c]; }
static void loadPixFont() {
    memset(&g_pf, 0, sizeof g_pf); g_pf.adv[0] = REDLINE_SPACE;
    for (const RedlineGlyph& G : REDLINE) { int c = (u8)G.c - 32; if (c < 0 || c > 94) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '/' || !*p) { r++; x = 0; if (!*p) break; continue; } if (*p == '#' && r < REDLINE_ROWS) g_pf.rows[c][r] |= 1u << x; x++; w = tmax(w, x); }
        g_pf.adv[c] = w + 2; }
    for (int c = 'a'; c <= 'z'; c++) { int s = c - 32, d = c - 'a' + 'A' - 32; g_pf.adv[s] = g_pf.adv[d]; memcpy(g_pf.rows[s], g_pf.rows[d], sizeof g_pf.rows[d]); }   // lower case is drawn with the capitals
    // Park Lane: find its family name in the TTF's name table, hand the bytes to GDI, and check GDI really picked it
    g_ttf = false; const u8* d = PARKLANE_TTF; size_t N = sizeof PARKLANE_TTF;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    memset(g_tface, 0, sizeof g_tface); u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) g_tface[m++] = (wchar_t)be16(s + q); g_tface[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) g_tface[m++] = d[s + q]; g_tface[m] = 0; best = 1; } } }
    DWORD nf = 0;
    if (g_tface[0] && AddFontMemResourceEx((void*)PARKLANE_TTF, (DWORD)N, 0, &nf)) {
        g_tdc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = TBM; bi.bmiHeader.biHeight = -TBM; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        void* bits = 0; g_tbm = CreateDIBSection(g_tdc, &bi, DIB_RGB_COLORS, &bits, 0, 0); g_tbits = (u32*)bits;
        if (g_tbm && g_tbits) { SelectObject(g_tdc, g_tbm); SetTextColor(g_tdc, RGB(255, 255, 255)); SetBkColor(g_tdc, RGB(0, 0, 0)); SetBkMode(g_tdc, OPAQUE);
            HFONT f = ttfMake(20); HGDIOBJ of = SelectObject(g_tdc, f); wchar_t got[64] = { 0 }; GetTextFaceW(g_tdc, 64, got); SelectObject(g_tdc, of); DeleteObject(f);
            g_ttf = !_wcsicmp(got, g_tface); }
    }
    char fn[64] = { 0 }; for (int i = 0; i < 63 && g_tface[i]; i++) fn[i] = (char)g_tface[i];
    LOG("hud font: %s", g_ttf ? fn : "Redline (built in; the TTF did not load)");
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
// goochie's base palette: every UI ink is one of these 39
static const unsigned PALETTE[39] = { 0xa6884a, 0x906c30, 0x825337, 0x83473d, 0x66352e, 0x562923, 0x612638, 0x46332c, 0x323230, 0x3e4055,
    0x382d35, 0x323b42, 0x1f2d36, 0x141f25, 0x0b1016, 0x245273, 0x4e7499, 0x5e7e8b, 0x798a92, 0x879ea3, 0xe3ddd1, 0xbdbbae, 0xaf9e94, 0x907c75,
    0xa29f7e, 0x969372, 0x78735d, 0x696353, 0x4f493b, 0x212528, 0x595c55, 0x4b4e4f, 0x57562a, 0x675f30, 0x727234, 0x73804b, 0x5f7b53, 0x3b6d62, 0x32534a };
static constexpr Col HX(unsigned h) { return Col{ ((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f, 1 }; }
static Col nearestPal(Col c) { float bd = 1e9f; Col best = c; for (unsigned h : PALETTE) { Col q = HX(h); float dr = c.r - q.r, dg = c.g - q.g, db = c.b - q.b, d = dr * dr * 0.3f + dg * dg * 0.59f + db * db * 0.11f; if (d < bd) { bd = d; best = q; } } best.a = c.a; return best; }
static const Col WHITE = HX(0xe3ddd1), BLACK = HX(0x0b1016), INK = HX(0x141f25), RED = HX(0x83473d), ORANGE = HX(0x825337), GOLD = HX(0xa6884a),
                 CYAN = HX(0x879ea3), LIME = HX(0x73804b), GREY = HX(0xbdbbae), DIM = HX(0x798a92), PINK = HX(0x612638),
                 PANEL = HX(0xe3ddd1), PAPER2 = HX(0xbdbbae), INKP = HX(0x0b1016);
// paper print: the panels are opaque cream card. Any colour printed onto it becomes ink: whites and greys turn to
// black and brown-grey ink, colours to the darker palette ink nearest them (gold to mustard, brick to oxblood).
static Col inkOf(Col c) {
    float mx = tmax(c.r, tmax(c.g, c.b)), mn = tmin(c.r, tmin(c.g, c.b)), l = 0.3f * c.r + 0.55f * c.g + 0.15f * c.b;
    if (mx - mn < 0.12f) { if (l < 0.25f) return C(INKP.r, INKP.g, INKP.b, c.a); Col k = l > 0.8f ? INKP : l > 0.6f ? HX(0x46332c) : HX(0x696353); k.a = c.a; return k; }
    return nearestPal(C(c.r * 0.86f, c.g * 0.86f, c.b * 0.86f, c.a));
}

struct Ui {
    std::vector<UiV>* v; float W, H; float s = 1;
    // where paper (p) or solid ink cards lie this frame; text over the last one it starts in takes that card's inks
    struct Reg { float x, y, w, h; bool p; }; std::vector<Reg> regs;
    int region(float x, float y) const { for (size_t i = regs.size(); i-- > 0;) { const Reg& r = regs[i]; if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return r.p ? 1 : 2; } return 0; }
    void mark(float x, float y, float w, float h, bool p = true) { Reg r = { x, y, w, h, p }; regs.push_back(r); }
    // an opaque card of printed paper: a hard ink shadow, a few specks, a heavy ink rule with a fine one inside it
    // and little square corner stops, and a coloured band down the left edge
    void paper(float x, float y, float w, float h, Col accent, float a = 1) {
        float o = tmax(2.0f, 3 * s); rect(x + o, y + o, w, h, fade(INKP, 0.92f * a)); rect(x, y, w, h, fade(PANEL, a));
        u32 q = (u32)(int)(x * 7.0f) * 73856093u ^ (u32)(int)(y * 3.0f) * 19349663u ^ (u32)(int)w * 83492791u; int n = (int)tmin(70.0f, w * h / (650.0f * s * s));
        for (int i = 0; i < n; i++) { q = q * 1664525u + 1013904223u; float fx = (q >> 8 & 0xffff) / 65535.0f; q = q * 1664525u + 1013904223u; float fy = (q >> 8 & 0xffff) / 65535.0f;
            rect(floorf(x + 6 * s + fx * (w - 12 * s)), floorf(y + 6 * s + fy * (h - 12 * s)), s, s, C(0.3f, 0.24f, 0.16f, 0.25f * a)); }
        frame(x, y, w, h, fade(INKP, a), tmax(1.0f, 2 * s)); float in = 4 * s;
        if (w > 3 * in && h > 3 * in) { frame(x + in, y + in, w - 2 * in, h - 2 * in, fade(INKP, 0.85f * a), tmax(1.0f, s * 0.75f));
            float c = 3 * s; rect(x + in - s, y + in - s, c, c, fade(INKP, a)); rect(x + w - in - 2 * s, y + in - s, c, c, fade(INKP, a)); rect(x + in - s, y + h - in - 2 * s, c, c, fade(INKP, a)); rect(x + w - in - 2 * s, y + h - in - 2 * s, c, c, fade(INKP, a)); }
        // the accent ink is a fine printed rule just inside the bottom of the inner frame, between the corner stops
        if (accent.a > 0 && w > 3 * in && h > 3 * in) rect(x + in + 4 * s, y + h - in - 3.5f * s, w - 2 * in - 8 * s, tmax(1.0f, 1.25f * s), fade(inkOf(accent), a));
        mark(x, y, w, h, true);
    }
    // an opaque card printed solid in one ink (a highlighted row, a key cap)
    void solid(float x, float y, float w, float h, Col body, Col accent) {
        float o = tmax(2.0f, 3 * s); rect(x + o, y + o, w, h, fade(INKP, 0.92f * body.a)); rect(x, y, w, h, body);
        frame(x, y, w, h, fade(INKP, body.a), tmax(1.0f, 2 * s));
        if (accent.a > 0 && w > 16 * s && h > 12 * s) rect(x + 5 * s, y + h - 4.5f * s, w - 10 * s, tmax(1.0f, 1.25f * s), fade(inkOf(accent), body.a));
        mark(x, y, w, h, false);
    }
    // words printed on their own slip of paper, centred on cx
    void label(float cx, float y, const char* t, Col c, int k, Col accent = C(0, 0, 0, 0), float a = 1) {
        float w = (float)width(t, k) + 28 * s, h = 10.0f * k + 12 * s; paper(floorf(cx - w / 2), y - 6 * s, w, h, accent, a); text(floorf(cx - width(t, k) / 2.0f), y, t, fade(c, a), k); }
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void grad(float x, float y, float w, float h, Col top, Col bot) { UiV a = { x, y, top.r, top.g, top.b, top.a }, b = a, d = { x + w, y + h, bot.r, bot.g, bot.b, bot.a }, e = d; b.x += w; e.x = x; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a panel: paper when it's PANEL coloured, otherwise a solid ink card (the lean is from the old slanted look)
    void slant(float x, float y, float w, float h, Col body, Col edge, float lean = -1) {
        (void)lean; bool isPaper = fabsf(body.r - PANEL.r) < 0.01f && fabsf(body.g - PANEL.g) < 0.01f && fabsf(body.b - PANEL.b) < 0.01f;
        if (isPaper) paper(x, y, w, h, edge, body.a); else solid(x, y, w, h, body, edge);
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f; quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c); }
    void disc(float cx, float cy, float r, Col c, int n = 20) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void ring(float cx, float cy, float r0, float r1, float a0, float a1, Col c, int n = 32) { for (int i = 0; i < n; i++) { float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n; quad(cx + cosf(t0) * r0, cy + sinf(t0) * r0, cx + cosf(t0) * r1, cy + sinf(t0) * r1, cx + cosf(t1) * r1, cy + sinf(t1) * r1, cx + cosf(t1) * r0, cy + sinf(t1) * r0, c); } }
    static int width(const char* s, int k = 1) {
        if (g_ttf) { TSize* S = ttfSize(k); int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += ttfGlyph(S, ch).adv + tmax(1, k / 2); } return w; }
        int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.adv[ch]; } return w * k; }
    // one glyph of the TTF: each row's runs of equal coverage become rectangles
    void glyphRuns(const TGlyph& G, float x, float y, Col c) { for (const TRect& R : G.rects) rect(x + R.x, y + R.y, (float)R.w, (float)R.h, fade(c, R.l / 4.0f)); }
    void runs(u32 m, float x, float y, int k, float h, Col c) { for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y, (float)(e - i) * k, h, c); i = e; } }
    // text: k is the pixel size. A drop shadow, and from size 3 up a hot top edge on every stroke.
    void text(float x, float y, const char* s, Col c, int k = 2, bool shadow = true) {
        x = floorf(x); y = floorf(y);
        if (region(x + 2, y + 2) == 1) { c = inkOf(c); shadow = false; }
        if (g_ttf) { TSize* S = ttfSize(k); float sh = (float)tmax(1, (k * 2) / 3);
            for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * 0.7f); float ox = x + (pass ? 0 : sh), oy = y + (pass ? 0 : sh) - S->capTop;
                for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; const TGlyph& G = ttfGlyph(S, ch);
                    if (G.w) glyphRuns(G, ox + G.x0, oy + G.y0, cc); ox += G.adv + tmax(1, k / 2); } }
            return; }
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * 0.75f); float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            Col hot = lerpc(c, C(1, 1, 1, c.a), 0.6f); bool gloss = pass && k >= 3;
            for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue;
                for (int r = 0; r < REDLINE_ROWS; r++) { u32 m = g_pf.rows[ch][r]; if (!m) continue; float sx = ox + (float)(REDLINE_SLANT[r] * k);
                    runs(m, sx, oy + r * k, k, (float)k, cc);
                    if (gloss) runs(m & ~(r ? g_pf.rows[ch][r - 1] : 0u), sx, oy + r * k, k, (float)(k / 3 + 1), hot); }
                ox += g_pf.adv[ch] * k; } }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
    float para(float x, float y, float w, const char* s, Col c, int k, float lh, int align = 0) {
        std::string line, word; const char* p = s;
        auto flush = [&]() { float xx = align == 1 ? x + (w - width(line.c_str(), k)) / 2 : x; text(xx, y, line.c_str(), c, k); y += lh; line.clear(); };
        while (true) { char ch = *p; if (ch == ' ' || ch == '\n' || ch == 0) { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { flush(); line = word; } else if (!word.empty()) line = t; word.clear(); if (ch == '\n') { flush(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) flush(); return y;
    }
};
static std::string money(long long v) { char b[32]; bool neg = v < 0; if (neg) v = -v; std::string s = std::to_string(v); std::string o; int n = (int)s.size(); for (int i = 0; i < n; i++) { o += s[i]; if ((n - i - 1) % 3 == 0 && i < n - 1) o += ','; } snprintf(b, sizeof b, "%s$%s", neg ? "-" : "", o.c_str()); return b; }
