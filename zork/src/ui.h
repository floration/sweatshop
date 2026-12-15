// ui.h - immediate-mode drawing: rectangles, gradients, discs, the Cinder font, buttons, tooltips.
#pragma once
#include "base.h"
#include "render.h"
#include "game.h"
#include "font_cinder.h"

// the palette: night, soot and firelight
static const u32 COL_BG = HEX(0x07060b), COL_NIGHT = HEX(0x07060b), COL_PANEL = HEX(0x15100f), COL_PANEL2 = HEX(0x1d1614), COL_EDGE = HEX(0x3c2a22), COL_EDGE_HI = HEX(0x6a4630);
static const u32 COL_TEXT = HEX(0xf0e2cc), COL_DIM = HEX(0x8f7a68), COL_GOLD = HEX(0xffc458), COL_FIRE = HEX(0xff8a3a), COL_GOOD = HEX(0x9ce07a), COL_BAD = HEX(0xff6a50), COL_BLUE = HEX(0x9cd8ff), COL_INK = HEX(0x050406);

struct Glyph { int w, rows; u16 bits[10]; };

struct UI {
    std::vector<UiV> v; int W, H;
    float mx, my; bool down, pressed, rpressed, released; int wheel; bool shift, ctrl;
    bool consumed; int cx0, cy0, cx1, cy1; std::string tip; float time;
    Glyph glyph[128];

    void initFont() {
        memset(glyph, 0, sizeof glyph);
        for (size_t i = 0; i < sizeof CINDER / sizeof CINDER[0]; i++) {
            Glyph& g = glyph[(u8)CINDER[i].c]; const char* s = CINDER[i].g; int row = 0, col = 0; g.w = 0;
            for (; *s; s++) { if (*s == '/') { row++; col = 0; continue; } if (*s == '#') g.bits[row] |= (u16)(1 << col); col++; g.w = tmax(g.w, col); }
            g.rows = row + 1;
        }
        glyph[' '].w = CINDER_SPACE - 1;
    }
    void begin(int w, int h) { v.clear(); W = w; H = h; consumed = false; noClip(); tip.clear(); }
    void clip(int x0, int y0, int x1, int y1) { cx0 = tmax(0, x0); cy0 = tmax(0, y0); cx1 = tmin(W, x1); cy1 = tmin(H, y1); }
    void noClip() { cx0 = 0; cy0 = 0; cx1 = W; cy1 = H; }

    void quad(float x0, float y0, float x1, float y1, u32 c00, u32 c10, u32 c11, u32 c01) { UiV a = { x0, y0, c00 }, b = { x1, y0, c10 }, cc = { x1, y1, c11 }, d = { x0, y1, c01 }; v.push_back(a); v.push_back(b); v.push_back(cc); v.push_back(a); v.push_back(cc); v.push_back(d); }
    void rect(float x, float y, float w, float h, u32 c) {
        float x0 = tmax(x, (float)cx0), y0 = tmax(y, (float)cy0), x1 = tmin(x + w, (float)cx1), y1 = tmin(y + h, (float)cy1); if (x1 <= x0 || y1 <= y0 || CA(c) == 0) return;
        quad(x0, y0, x1, y1, c, c, c, c);
    }
    void px(float x, float y, u32 c) { rect(floorf(x), floorf(y), 1, 1, c); }
    void vgrad(float x, float y, float w, float h, u32 top, u32 bot) {
        float x0 = tmax(x, (float)cx0), y0 = tmax(y, (float)cy0), x1 = tmin(x + w, (float)cx1), y1 = tmin(y + h, (float)cy1); if (x1 <= x0 || y1 <= y0) return;
        u32 t = cmix(top, bot, (y0 - y) / h), b2 = cmix(top, bot, (y1 - y) / h); quad(x0, y0, x1, y1, t, t, b2, b2);
    }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, u32 c) { UiV a = { ax, ay, c }, b = { bx, by, c }, d = { cx, cy, c }; v.push_back(a); v.push_back(b); v.push_back(d); }
    void tri3(float ax, float ay, u32 ca, float bx, float by, u32 cb, float cx, float cy, u32 cc) { UiV a = { ax, ay, ca }, b = { bx, by, cb }, d = { cx, cy, cc }; v.push_back(a); v.push_back(b); v.push_back(d); }
    // an ellipse ring band from radius r0 to r1 (squashed vertically by sy), colour c0 on the inside fading to c1 outside
    void ring(float cx, float cy, float r0, float r1, float sy, u32 c0, u32 c1, int seg = 64) {
        for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; float c0x = cosf(a0), s0 = sinf(a0), c1x = cosf(a1), s1 = sinf(a1);
            if (r0 <= 0) { tri3(cx, cy, c0, cx + c0x * r1, cy + s0 * r1 * sy, c1, cx + c1x * r1, cy + s1 * r1 * sy, c1); continue; }
            quadP(cx + c0x * r0, cy + s0 * r0 * sy, cx + c1x * r0, cy + s1 * r0 * sy, cx + c1x * r1, cy + s1 * r1 * sy, cx + c0x * r1, cy + s0 * r1 * sy, c0, c0, c1, c1); }
    }
    void quadP(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, u32 ca, u32 cb, u32 cc, u32 cd) { tri3(ax, ay, ca, bx, by, cb, cx, cy, cc); tri3(ax, ay, ca, cx, cy, cc, dx, dy, cd); }
    void disc(float cx, float cy, float r, float sy, u32 c, int seg = 20) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r * sy, cx + cosf(a1) * r, cy + sinf(a1) * r * sy, c); } }
    // pixel-snapped filled ellipse built from rows: reads as pixel art at small sizes
    void blob(float cx, float cy, float rx, float ry, u32 c) {
        int y0 = (int)floorf(cy - ry), y1 = (int)ceilf(cy + ry); for (int y = y0; y < y1; y++) { float t = (y + 0.5f - cy) / ry; if (t * t >= 1) continue; float hw = rx * sqrtf(1 - t * t); float xa = floorf(cx - hw + 0.5f), xb = floorf(cx + hw + 0.5f); if (xb > xa) rect(xa, (float)y, xb - xa, 1, c); }
    }
    void box(float x, float y, float w, float h, u32 c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c); }
    void panel(float x, float y, float w, float h, u32 fill = 0, u32 edge = 0) {
        if (!fill) fill = COL_PANEL; if (!edge) edge = COL_EDGE; rect(x + 1, y + 1, w - 2, h - 2, fill);
        rect(x + 2, y, w - 4, 1, edge); rect(x + 2, y + h - 1, w - 4, 1, cmix(edge, COL_INK, 0.4f)); rect(x, y + 2, 1, h - 4, edge); rect(x + w - 1, y + 2, 1, h - 4, edge);
        px(x + 1, y + 1, edge); px(x + w - 2, y + 1, edge); px(x + 1, y + h - 2, cmix(edge, COL_INK, 0.4f)); px(x + w - 2, y + h - 2, cmix(edge, COL_INK, 0.4f));
    }

    // ------------------------------------------------------------ text
    const Glyph& gl(char c) const { u8 k = (u8)c; if (k >= 128 || (!glyph[k].w && c != ' ')) k = '?'; return glyph[k]; }
    int charW(char c) const { return gl(c).w + 1; }
    int textW(const char* s, int sc = 1) const { int w = 0; for (; *s; s++) w += charW(*s); return tmax(0, w - 1) * sc; }
    // style 0: plain with a soot drop shadow. 1: flat, no shadow. 2: ember gradient with a soot outline. 3: like 2 plus heat shimmer.
    int text(float x, float y, const char* s, u32 col, int sc = 1, int style = 0) {
        x = floorf(x); y = floorf(y); float x0 = x; u32 top = cmix(col, HEX(0xfff4c0), 0.55f), bot = cmix(col, HEX(0x8a1c08), 0.35f);
        if (style >= 2) {
            // soot outline for the whole string first, then the ember-coloured letters over it
            for (int pass = 0; pass < 2; pass++) { float xx = x;
                for (const char* p = s; *p; p++) { const Glyph& g = gl(*p);
                    for (int c = 0; c < g.w; c++) { float wy = style == 3 ? floorf(sinf(time * 4 + (xx + c * sc) * 0.3f) * 1.2f + 0.5f) : 0;
                        for (int r = 0; r < g.rows; r++) { if (!(g.bits[r] >> c & 1)) continue; float px0 = xx + c * sc, py0 = y + r * sc + wy;
                            if (pass == 0) { rect(px0 - 1, py0 - 1, (float)sc + 2, (float)sc + 2, calpha(COL_INK, CA(col))); rect(px0 + 1, py0 + 1, (float)sc + 1, (float)sc + 1, calpha(COL_INK, CA(col))); }
                            else rect(px0, py0, (float)sc, (float)sc, calpha(cmix(top, bot, r / 6.0f), CA(col))); } }
                    xx += (g.w + 1) * sc; } }
            return (int)(textW(s, sc) + sc);
        }
        for (const char* p = s; *p; p++) {
            const Glyph& g = gl(*p);
            {
                for (int pass = style == 1 ? 1 : 0; pass < 2; pass++) for (int r = 0; r < g.rows; r++) {
                    u32 c = pass == 0 ? calpha(COL_INK, CA(col) * 3 / 4) : col; u16 b = g.bits[r]; int cx = 0; float o = pass == 0 ? (float)sc : 0;
                    while (b >> cx) { if (!(b >> cx & 1)) { cx++; continue; } int st = cx; while (b >> cx & 1) cx++; rect(x + st * sc + o * 0, y + r * sc + o, (cx - st) * (float)sc, (float)sc, c); }
                }
            }
            x += (g.w + 1) * sc;
        }
        return (int)(x - x0);
    }
    int textR(float xr, float y, const char* s, u32 col, int sc = 1, int style = 0) { int w = textW(s, sc); text(xr - w, y, s, col, sc, style); return w; }
    int textC(float xc, float y, const char* s, u32 col, int sc = 1, int style = 0) { int w = textW(s, sc); text(xc - w / 2, y, s, col, sc, style); return w; }
    int textf(float x, float y, u32 col, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return text(x, y, b, col); }
    int wrap(float x, float y, float w, const char* s, u32 col, int lh = 11) {
        std::string line, word; int yy = 0; auto flush = [&]() { text(x, y + yy, line.c_str(), col); yy += lh; line.clear(); };
        for (const char* p = s;; p++) {
            if (*p == ' ' || *p == 0 || *p == '\n') { std::string t = line.empty() ? word : line + " " + word; if (textW(t.c_str()) > w && !line.empty()) { flush(); line = word; } else line = t; word.clear(); if (*p == '\n') flush(); if (!*p) break; }
            else word += *p;
        }
        if (!line.empty()) flush(); return yy;
    }
    int wrapH(float w, const char* s, int lh = 11) {
        std::string line, word; int yy = 0;
        for (const char* p = s;; p++) {
            if (*p == ' ' || *p == 0 || *p == '\n') { std::string t = line.empty() ? word : line + " " + word; if (textW(t.c_str()) > w && !line.empty()) { yy += lh; line = word; } else line = t; word.clear(); if (*p == '\n') { yy += lh; line.clear(); } if (!*p) break; }
            else word += *p;
        }
        if (!line.empty()) yy += lh; return yy;
    }

    // ------------------------------------------------------------ resource icons (5x5 pixel art)
    void icon(float x, float y, int r) {
        x = floorf(x); y = floorf(y);
        switch (r) {
        case R_EMBER: rect(x + 2, y, 1, 1, HEX(0xffe080)); rect(x + 1, y + 1, 3, 1, HEX(0xffb040)); rect(x, y + 2, 5, 1, HEX(0xff8a30)); rect(x + 1, y + 3, 3, 1, HEX(0xe05a20)); rect(x + 2, y + 4, 1, 1, HEX(0xa03010)); break;
        case R_WOOD: rect(x, y + 1, 5, 3, HEX(0x8a5a32)); rect(x, y + 1, 5, 1, HEX(0xb98a5a)); rect(x + 4, y + 1, 1, 3, HEX(0xe0b880)); rect(x + 4, y + 2, 1, 1, HEX(0x8a5a32)); break;
        case R_STONE: rect(x + 1, y + 1, 3, 1, HEX(0xc8c4c0)); rect(x, y + 2, 5, 2, HEX(0x9a9690)); rect(x + 1, y + 4, 3, 1, HEX(0x6a6660)); break;
        case R_IRON: rect(x, y + 1, 5, 3, HEX(0x6a7078)); rect(x, y + 1, 5, 1, HEX(0xa8b0b8)); rect(x + 1, y + 3, 2, 1, HEX(0xc87a5a)); break;
        case R_GLASS: rect(x + 2, y, 1, 5, HEX(0x8ce8f0)); rect(x + 1, y + 1, 3, 3, HEX(0x5cc0d8)); rect(x + 2, y + 1, 1, 1, HEX(0xffffff)); break;
        }
    }
    // a cost line: icons and amounts, red where you're short
    int costLine(float x, float y, const Game& g, const double* c, bool showAll = true) {
        float x0 = x; for (int r = 0; r < N_RES; r++) { if (c[r] <= 0) continue; bool ok = g.P.res[r] >= c[r] - 1e-9; bool over = r > 0 && c[r] > g.cap[r] + 1e-9; icon(x, y + 1, r); x += 7; x += text(x, y, fmtN(c[r]), over ? HEX(0xff4fa0) : ok ? COL_TEXT : COL_BAD) + 5; }
        (void)showAll; return (int)(x - x0);
    }

    // ------------------------------------------------------------ input
    bool inClip(float x, float y) const { return x >= cx0 && y >= cy0 && x < cx1 && y < cy1; }
    bool hover(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h && inClip(mx, my); }
    void setTip(const std::string& s) { tip = s; }

    // style 0 normal, 1 primary (fire), 2 small chip, 3 toggle on
    bool button(float x, float y, float w, float h, const char* label, bool enabled = true, int style = 0, const char* tipText = 0) {
        bool hv = hover(x, y, w, h), dn = hv && down && enabled; u32 top, bot, edge, tc;
        if (!enabled) { top = HEX(0x231a17); bot = HEX(0x1b1412); edge = HEX(0x33261f); tc = HEX(0x6e5c4e); }
        else if (style == 1) { top = HEX(0xf09a3c); bot = HEX(0xb04a1c); edge = HEX(0xffd27a); tc = HEX(0x2a0c02); }
        else if (style == 3) { top = HEX(0x3c6a8a); bot = HEX(0x24445c); edge = HEX(0x8cc8f0); tc = HEX(0xe8f6ff); }
        else { top = HEX(0x4a3226); bot = HEX(0x30201a); edge = HEX(0x7a5440); tc = COL_TEXT; }
        if (hv && enabled) { top = cmix(top, HEX(0xffffff), 0.12f); bot = cmix(bot, HEX(0xffffff), 0.08f); }
        if (dn) { u32 t = top; top = bot; bot = t; }
        rect(x + 1, y + 1, w - 2, h - 2, edge); vgrad(x + 2, y + 2, w - 4, h - 4, top, bot); rect(x, y + 2, 1, h - 4, cmix(edge, COL_INK, 0.5f)); rect(x + w - 1, y + 2, 1, h - 4, cmix(edge, COL_INK, 0.5f));
        rect(x + 2, y, w - 4, 1, cmix(edge, COL_INK, 0.5f)); rect(x + 2, y + h - 1, w - 4, 1, cmix(edge, COL_INK, 0.7f));
        int tw = textW(label); float ty = y + (h - 7) / 2 + (dn ? 1 : 0); text(x + (w - tw) / 2, ty, label, tc, 1, 1);
        if (hv && tipText && *tipText) setTip(tipText);
        if (hv && pressed && !consumed) { consumed = true; if (enabled) { sfx(S_CLICK, 0.5f); return true; } sfx(S_ERR, 0.25f); }
        return false;
    }
    void bar(float x, float y, float w, float h, double frac, u32 fill, u32 back = 0) {
        if (!back) back = HEX(0x0c0908); rect(x, y, w, h, back); float fw = (float)clampd(frac, 0, 1) * (w - 2); if (fw > 0) vgrad(x + 1, y + 1, fw, h - 2, cmix(fill, HEX(0xffffff), 0.3f), cmul(fill, 0.7f));
    }
    void drawTip() {
        if (tip.empty()) return; int tw = 200; int h = wrapH((float)tw - 10, tip.c_str()) + 7; float x = mx + 10, y = my + 12; if (x + tw > W - 2) x = mx - tw - 6; if (y + h > H - 2) y = my - h - 4; if (x < 2) x = 2; if (y < 2) y = 2;
        noClip(); rect(x + 2, y + 2, (float)tw, (float)h, calpha(COL_INK, 160)); panel(x, y, (float)tw, (float)h, HEX(0x1a1210), HEX(0xb06a30)); wrap(x + 5, y + 4, (float)tw - 10, tip.c_str(), COL_TEXT);
    }
};
