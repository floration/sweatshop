// canvas.h - software 2D canvas (the whole UI is drawn on the CPU, then shown by vk.h).
#pragma once
#include "base.h"
#include "font_chamfer.h"

static inline u32 RGBu(int r, int g, int b) { return 0xFF000000u | (clampi(r, 0, 255) << 16) | (clampi(g, 0, 255) << 8) | clampi(b, 0, 255); }
static inline u32 RGBf(float r, float g, float b) { return RGBu((int)(r * 255 + 0.5f), (int)(g * 255 + 0.5f), (int)(b * 255 + 0.5f)); }
static inline int CR(u32 c) { return (c >> 16) & 255; }
static inline int CG(u32 c) { return (c >> 8) & 255; }
static inline int CB(u32 c) { return c & 255; }
static inline u32 mixc(u32 a, u32 b, float t) {
    return RGBu((int)lerpf((float)CR(a), (float)CR(b), t), (int)lerpf((float)CG(a), (float)CG(b), t), (int)lerpf((float)CB(a), (float)CB(b), t));
}

// palette: deep-night blues with a sodium-orange accent and a hydrogen-alpha red
namespace pal {
static const u32 bg = 0xFF070A12, panel = 0xFF0E1422, panel2 = 0xFF141C2E, line = 0xFF26324C, line2 = 0xFF3A4A6C;
static const u32 text = 0xFFD6DEEE, dim = 0xFF8A96B2, faint = 0xFF56627E;
static const u32 accent = 0xFFFFB347, accent2 = 0xFFFF7A2F, good = 0xFF7EE08A, bad = 0xFFFF5A5A, ha = 0xFFFF4A5E, oiii = 0xFF4AD8D0, cool = 0xFF7AB8FF;
}

struct Glyph { int w; u16 rows[9]; };

struct Font {
    std::vector<u32> cps; std::vector<Glyph> gl; int unknown = -1;
    void init() {
        for (const GlyphDef& d : CHAMFER_GLYPHS) {
            Glyph g; memset(&g, 0, sizeof g);
            const char* p = d.rows; int row = 0, col = 0, w = 0;
            for (; *p; p++) {
                if (*p == '|') { row++; col = 0; continue; }
                if (row < 9) { if (*p == '#') g.rows[row] |= (u16)(1 << col); col++; if (row == 0) w = col; }
            }
            g.w = w; cps.push_back(d.cp); gl.push_back(g);
            if (d.cp == '?') unknown = (int)gl.size() - 1;
        }
    }
    const Glyph& get(u32 cp) const {
        for (size_t i = 0; i < cps.size(); i++) if (cps[i] == cp) return gl[i];
        return gl[unknown];
    }
};
static Font g_font;

static u32 utf8next(const char*& s) {
    u8 c = (u8)*s++;
    if (c < 0x80) return c;
    int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1; u32 cp = c & (0x3F >> n);
    for (int i = 0; i < n && *s; i++) cp = (cp << 6) | ((u8)*s++ & 0x3F);
    return cp;
}

struct Canvas {
    int w = 0, h = 0; std::vector<u32> px;
    int cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0; // clip
    void init(int W, int H) { w = W; h = H; px.assign(W * H, 0xFF000000); noclip(); }
    void noclip() { cx0 = 0; cy0 = 0; cx1 = w; cy1 = h; }
    void clip(int x, int y, int ww, int hh) { cx0 = tmax(0, x); cy0 = tmax(0, y); cx1 = tmin(w, x + ww); cy1 = tmin(h, y + hh); }
    inline void put(int x, int y, u32 c) { if (x >= cx0 && y >= cy0 && x < cx1 && y < cy1) px[y * w + x] = c; }
    inline void blend(int x, int y, u32 c, float a) {
        if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1 || a <= 0) return;
        u32& d = px[y * w + x]; d = a >= 1 ? c : mixc(d, c, a);
    }
    inline void add(int x, int y, int r, int g, int b) {
        if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return;
        u32& d = px[y * w + x]; d = RGBu(CR(d) + r, CG(d) + g, CB(d) + b);
    }
    void fill(int x, int y, int ww, int hh, u32 c) {
        int x0 = tmax(x, cx0), y0 = tmax(y, cy0), x1 = tmin(x + ww, cx1), y1 = tmin(y + hh, cy1);
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) px[j * w + i] = c;
    }
    void fillA(int x, int y, int ww, int hh, u32 c, float a) {
        int x0 = tmax(x, cx0), y0 = tmax(y, cy0), x1 = tmin(x + ww, cx1), y1 = tmin(y + hh, cy1);
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) px[j * w + i] = mixc(px[j * w + i], c, a);
    }
    void hline(int x0, int x1, int y, u32 c) { for (int x = x0; x <= x1; x++) put(x, y, c); }
    void vline(int x, int y0, int y1, u32 c) { for (int y = y0; y <= y1; y++) put(x, y, c); }
    void rect(int x, int y, int ww, int hh, u32 c) { hline(x, x + ww - 1, y, c); hline(x, x + ww - 1, y + hh - 1, c); vline(x, y, y + hh - 1, c); vline(x + ww - 1, y, y + hh - 1, c); }
    // a panel with the chamfered corners that match the font
    void bevel(int x, int y, int ww, int hh, u32 fillc, u32 edge, int cut = 4) {
        for (int j = 0; j < hh; j++) {
            int l = j < cut ? cut - j : 0, r = (hh - 1 - j) < cut ? cut - (hh - 1 - j) : 0;
            hline(x + l, x + ww - 1 - r, y + j, fillc);
            put(x + l, y + j, edge); put(x + ww - 1 - r, y + j, edge);
        }
        hline(x + cut, x + ww - 1, y, edge); hline(x, x + ww - 1 - cut, y + hh - 1, edge);
    }
    void line(int x0, int y0, int x1, int y1, u32 c) {
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
        for (;;) { put(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
    }
    void lineA(float x0, float y0, float x1, float y1, u32 c, float a) {
        int n = (int)tmax(fabsf(x1 - x0), fabsf(y1 - y0)) + 1;
        for (int i = 0; i <= n; i++) { float t = (float)i / n; blend((int)lerpf(x0, x1, t), (int)lerpf(y0, y1, t), c, a); }
    }
    void circle(int cx, int cy, int r, u32 c) {
        int x = r, y = 0, e = 1 - r;
        while (x >= y) {
            put(cx + x, cy + y, c); put(cx + y, cy + x, c); put(cx - y, cy + x, c); put(cx - x, cy + y, c);
            put(cx - x, cy - y, c); put(cx - y, cy - x, c); put(cx + y, cy - x, c); put(cx + x, cy - y, c);
            y++; if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
        }
    }
    void disc(int cx, int cy, int r, u32 c) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + r) put(cx + i, cy + j, c); }

    int textW(const char* s, int scale = 1) const {
        int x = 0, best = 0;
        while (*s) { u32 cp = utf8next(s); if (cp == '\n') { best = tmax(best, x); x = 0; continue; } x += (g_font.get(cp).w + 1) * scale; }
        best = tmax(best, x); return best > 0 ? best - scale : 0;
    }
    int text(int x, int y, const char* s, u32 c, int scale = 1) {
        int x0 = x;
        while (*s) {
            u32 cp = utf8next(s);
            if (cp == '\n') { x = x0; y += 12 * scale; continue; }
            const Glyph& g = g_font.get(cp);
            for (int r = 0; r < 9; r++) if (g.rows[r]) for (int col = 0; col < g.w; col++) if (g.rows[r] & (1 << col)) {
                if (scale == 1) put(x + col, y + r, c);
                else fill(x + col * scale, y + r * scale, scale, scale, c);
            }
            x += (g.w + 1) * scale;
        }
        return x;
    }
    void textR(int xr, int y, const char* s, u32 c, int scale = 1) { text(xr - textW(s, scale), y, s, c, scale); }
    void textC(int xc, int y, const char* s, u32 c, int scale = 1) { text(xc - textW(s, scale) / 2, y, s, c, scale); }
    // Title text with a little chromatic aberration: red fringe left, blue fringe right, like a cheap achromat.
    void textCA(int x, int y, const char* s, u32 c, int scale = 2) {
        int off = tmax(1, scale / 2);
        // draw fringes additively
        std::vector<u32> save;
        Canvas* self = this;
        auto stamp = [&](int dx, int r, int g, int b) {
            const char* p = s; int xx = x + dx;
            while (*p) {
                u32 cp = utf8next(p); const Glyph& gl = g_font.get(cp);
                for (int rr = 0; rr < 9; rr++) if (gl.rows[rr]) for (int col = 0; col < gl.w; col++) if (gl.rows[rr] & (1 << col))
                    for (int a = 0; a < scale; a++) for (int bb = 0; bb < scale; bb++) self->add(xx + col * scale + bb, y + rr * scale + a, r, g, b);
                xx += (gl.w + 1) * scale;
            }
        };
        stamp(-off, 150, 10, 30); stamp(off, 10, 40, 170);
        text(x, y, s, c, scale);
    }
};
