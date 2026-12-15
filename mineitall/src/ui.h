// ui.h - immediate-mode drawing: rectangles, the Facet font, buttons, tooltips and scroll panels.
#pragma once
#include "base.h"
#include "render.h"
#include "game.h"
#include "font_facet.h"

// the palette
static const u32 COL_BG = HEX(0x14100d), COL_PANEL = HEX(0x241c16), COL_PANEL2 = HEX(0x2e241c), COL_EDGE = HEX(0x4a3a2c), COL_EDGE_HI = HEX(0x6c5440);
static const u32 COL_TEXT = HEX(0xe8dcc8), COL_DIM = HEX(0x8c7c68), COL_GOLD = HEX(0xf0c050), COL_GOOD = HEX(0x8cdc6c), COL_BAD = HEX(0xf06850), COL_BLUE = HEX(0x8cc8f0), COL_INK = HEX(0x0a0806);

struct Glyph { int w, top, rows; u16 bits[10]; };

struct UI {
    std::vector<UiV> v; int W, H;
    float mx, my; bool down, pressed, rpressed, released; int wheel; bool shift, ctrl;
    bool consumed;              // a click was used by a widget this frame
    int cx0, cy0, cx1, cy1;     // clip rectangle
    std::string tip; int tipCol;
    Glyph glyph[128];
    int hoverId, frameN;

    void initFont() {
        memset(glyph, 0, sizeof glyph);
        for (size_t i = 0; i < sizeof FACET / sizeof FACET[0]; i++) {
            Glyph& g = glyph[(u8)FACET[i].c]; const char* s = FACET[i].g; int row = 0, col = 0; g.w = 0;
            for (; *s; s++) { if (*s == '/') { row++; col = 0; continue; } if (*s == '#') g.bits[row] |= (u16)(1 << col); col++; g.w = tmax(g.w, col); }
            g.rows = row + 1;
        }
        glyph[' '].w = FACET_SPACE - 1;
    }
    void begin(int w, int h) { v.clear(); W = w; H = h; consumed = false; noClip(); tip.clear(); frameN++; }
    void clip(int x0, int y0, int x1, int y1) { cx0 = tmax(0, x0); cy0 = tmax(0, y0); cx1 = tmin(W, x1); cy1 = tmin(H, y1); }
    void noClip() { cx0 = 0; cy0 = 0; cx1 = W; cy1 = H; }

    void rect(float x, float y, float w, float h, u32 c) {
        float x0 = tmax(x, (float)cx0), y0 = tmax(y, (float)cy0), x1 = tmin(x + w, (float)cx1), y1 = tmin(y + h, (float)cy1); if (x1 <= x0 || y1 <= y0 || CA(c) == 0) return;
        UiV a = { x0, y0, c }, b = { x1, y0, c }, cc = { x1, y1, c }, d = { x0, y1, c }; v.push_back(a); v.push_back(b); v.push_back(cc); v.push_back(a); v.push_back(cc); v.push_back(d);
    }
    void vgrad(float x, float y, float w, float h, u32 top, u32 bot) {
        float x0 = tmax(x, (float)cx0), y0 = tmax(y, (float)cy0), x1 = tmin(x + w, (float)cx1), y1 = tmin(y + h, (float)cy1); if (x1 <= x0 || y1 <= y0) return;
        u32 t = cmix(top, bot, (y0 - y) / h), b2 = cmix(top, bot, (y1 - y) / h); UiV a = { x0, y0, t }, b = { x1, y0, t }, cc = { x1, y1, b2 }, d = { x0, y1, b2 }; v.push_back(a); v.push_back(b); v.push_back(cc); v.push_back(a); v.push_back(cc); v.push_back(d);
    }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, u32 c) { UiV a = { ax, ay, c }, b = { bx, by, c }, d = { cx, cy, c }; v.push_back(a); v.push_back(b); v.push_back(d); }
    void box(float x, float y, float w, float h, u32 c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c); }
    // a panel: dark fill, a bevelled edge, the corners cut like the font
    void panel(float x, float y, float w, float h, u32 fill = 0, u32 edge = 0) {
        if (!fill) fill = COL_PANEL; if (!edge) edge = COL_EDGE; rect(x + 1, y + 1, w - 2, h - 2, fill);
        rect(x + 2, y, w - 3, 1, cmix(edge, HEX(0xffffff), 0.12f)); rect(x + 1, y + h - 1, w - 3, 1, cmix(edge, COL_INK, 0.4f)); rect(x, y + 2, 1, h - 3, edge); rect(x + w - 1, y + 1, 1, h - 3, edge);
        rect(x + 1, y + 1, 1, 1, edge); rect(x + w - 2, y + h - 2, 1, 1, edge);
    }

    // ------------------------------------------------------------ text
    int charW(char c) const { u8 k = (u8)c; if (k >= 128 || (!glyph[k].w && c != ' ')) k = '?'; return glyph[k].w + 1; }
    int textW(const char* s, int sc = 1) const { int w = 0; for (; *s; s++) w += charW(*s); return tmax(0, w - 1) * sc; }
    // style: 0 plain with a drop shadow, 1 no shadow, 2 metallic sheen (lighter top rows, darker bottom) with shadow
    int text(float x, float y, const char* s, u32 col, int sc = 1, int style = 0) {
        float x0 = x; for (; *s; s++) {
            u8 k = (u8)*s; if (k >= 128 || (!glyph[k].w && *s != ' ')) k = '?'; const Glyph& g = glyph[k];
            for (int pass = (style == 1 ? 1 : 0); pass < 2; pass++) {
                for (int r = 0; r < g.rows; r++) {
                    u32 c = col; if (pass == 0) c = calpha(COL_INK, CA(col) * 3 / 4); else if (style == 2) c = r <= 1 ? cmix(col, HEX(0xffffff), 0.45f) : r >= 5 ? cmix(col, COL_INK, 0.3f) : col;
                    u16 b = g.bits[r]; int cx = 0; float oy = pass == 0 ? (float)sc : 0, ox = pass == 0 ? (sc > 1 ? (float)sc : 0) : 0;
                    while (b >> cx) { if (!(b >> cx & 1)) { cx++; continue; } int st = cx; while (b >> cx & 1) cx++; rect(x + st * sc + ox, y + r * sc + oy, (cx - st) * (float)sc, (float)sc, c); }
                }
            }
            x += (g.w + 1) * sc;
        }
        return (int)(x - x0);
    }
    int textR(float xr, float y, const char* s, u32 col, int sc = 1, int style = 0) { int w = textW(s, sc); text(xr - w, y, s, col, sc, style); return w; }
    int textC(float xc, float y, const char* s, u32 col, int sc = 1, int style = 0) { int w = textW(s, sc); text(xc - w / 2, y, s, col, sc, style); return w; }
    int textf(float x, float y, u32 col, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return text(x, y, b, col); }
    // word-wrapped; returns the height used
    int wrap(float x, float y, float w, const char* s, u32 col, int lh = 10) {
        std::string line, word; int yy = 0; auto flush = [&]() { text(x, y + yy, line.c_str(), col); yy += lh; line.clear(); };
        for (const char* p = s;; p++) {
            if (*p == ' ' || *p == 0 || *p == '\n') { std::string t = line.empty() ? word : line + " " + word; if (textW(t.c_str()) > w && !line.empty()) { flush(); line = word; } else line = t; word.clear(); if (*p == '\n') flush(); if (!*p) break; }
            else word += *p;
        }
        if (!line.empty()) flush(); return yy;
    }
    int wrapH(float w, const char* s, int lh = 10) {
        std::string line, word; int yy = 0;
        for (const char* p = s;; p++) {
            if (*p == ' ' || *p == 0 || *p == '\n') { std::string t = line.empty() ? word : line + " " + word; if (textW(t.c_str()) > w && !line.empty()) { yy += lh; line = word; } else line = t; word.clear(); if (*p == '\n') { yy += lh; line.clear(); } if (!*p) break; }
            else word += *p;
        }
        if (!line.empty()) yy += lh; return yy;
    }

    // ------------------------------------------------------------ input
    bool inClip(float x, float y) const { return x >= cx0 && y >= cy0 && x < cx1 && y < cy1; }
    bool hover(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h && inClip(mx, my); }
    bool clicked(float x, float y, float w, float h) { if (!consumed && pressed && hover(x, y, w, h)) { consumed = true; return true; } return false; }
    void setTip(const std::string& s, int col = 0) { tip = s; tipCol = col; }

    // a button: style 0 normal, 1 primary (gold), 2 small chip, 3 toggle-on chip, 4 danger. Disabled buttons still show tooltips.
    bool button(float x, float y, float w, float h, const char* label, bool enabled = true, int style = 0, const char* tipText = 0) {
        bool hv = hover(x, y, w, h), dn = hv && down && enabled;
        u32 top, bot, edge, tc;
        if (!enabled) { top = HEX(0x2a221c); bot = HEX(0x221b16); edge = HEX(0x3a2e24); tc = HEX(0x6a5c4c); }
        else if (style == 1) { top = HEX(0xd8a440); bot = HEX(0x9c6a24); edge = HEX(0xf4d27a); tc = HEX(0x1c1206); }
        else if (style == 3) { top = HEX(0x4c8a3c); bot = HEX(0x2e5a26); edge = HEX(0x86c86c); tc = HEX(0xeaffdc); }
        else if (style == 4) { top = HEX(0x8a3a2c); bot = HEX(0x5c2418); edge = HEX(0xc8604c); tc = HEX(0xffe0d8); }
        else { top = HEX(0x5a4634); bot = HEX(0x3c2e22); edge = HEX(0x8a6c50); tc = COL_TEXT; }
        if (hv && enabled) { top = cmix(top, HEX(0xffffff), 0.12f); bot = cmix(bot, HEX(0xffffff), 0.08f); }
        if (dn) { u32 t = top; top = bot; bot = t; }
        rect(x + 1, y + 1, w - 2, h - 2, edge); vgrad(x + 2, y + 2, w - 4, h - 4, top, bot); rect(x, y + 2, 1, h - 4, cmix(edge, COL_INK, 0.5f)); rect(x + w - 1, y + 2, 1, h - 4, cmix(edge, COL_INK, 0.5f));
        rect(x + 2, y, w - 4, 1, cmix(edge, COL_INK, 0.5f)); rect(x + 2, y + h - 1, w - 4, 1, cmix(edge, COL_INK, 0.7f));
        int tw = textW(label); float ty = y + (h - 7) / 2 + (dn ? 1 : 0); text(x + (w - tw) / 2, ty, label, tc, 1, style == 1 || !enabled ? 1 : 0);
        if (hv && tipText && *tipText) setTip(tipText);
        if (hv && pressed && !consumed) { consumed = true; if (enabled) { sfx(S_CLICK, 0.5f); return true; } sfx(S_ERR, 0.25f); }
        return false;
    }
    float btnW(const char* label, float minW = 0) const { return tmax(minW, (float)textW(label) + 10); }

    void bar(float x, float y, float w, float h, double frac, u32 fill, u32 back = 0) {
        if (!back) back = HEX(0x120e0a); rect(x, y, w, h, back); float fw = (float)clampd(frac, 0, 1) * (w - 2); if (fw > 0) { vgrad(x + 1, y + 1, fw, h - 2, cmix(fill, HEX(0xffffff), 0.25f), cmul(fill, 0.7f)); }
    }
    void swatch(float x, float y, u32 col) { rect(x, y, 5, 5, cmul(col, 0.6f)); rect(x, y, 4, 4, col); rect(x, y, 1, 1, calpha(col, 0)); rect(x + 1, y + 1, 1, 1, cmix(col, HEX(0xffffff), 0.5f)); }

    void drawTip() {
        if (tip.empty()) return; int tw = 190; int h = wrapH((float)tw - 8, tip.c_str()) + 6; float x = mx + 10, y = my + 12; if (x + tw > W - 2) x = mx - tw - 6; if (y + h > H - 2) y = my - h - 4; if (x < 2) x = 2; if (y < 2) y = 2;
        noClip(); rect(x + 2, y + 2, (float)tw, (float)h, calpha(COL_INK, 160)); panel(x, y, (float)tw, (float)h, HEX(0x1c1612), COL_GOLD); wrap(x + 4, y + 4, (float)tw - 8, tip.c_str(), COL_TEXT);
    }
};
