// ui.h - 2D drawing straight onto the low-res picture: rectangles, panels, and Constructor's own hand-drawn
// stencil font "Plate" (font_plate.h).
#pragma once
#include "render.h"
#include "font_plate.h"

struct PixFont { int h; int adv[96]; u32 rows[96][10]; };
static PixFont g_pf;
static void loadPixFont() {
    memset(&g_pf, 0, sizeof g_pf); g_pf.h = 9; g_pf.adv[0] = PLATE_SPACE;
    for (const PlateGlyph& G : PLATE) { int c = (u8)G.c - 32; if (c < 0 || c > 95) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '/' || !*p) { r++; x = 0; if (!*p) break; continue; } if (*p == '#' && r < 10) g_pf.rows[c][r] |= 1u << x; x++; w = tmax(w, x); }
        g_pf.adv[c] = w + 1; }
    for (int c = 'a'; c <= 'z'; c++) if (c != 'x') { memcpy(g_pf.rows[c - 32], g_pf.rows[c - 32 - 32], sizeof g_pf.rows[0]); g_pf.adv[c - 32] = g_pf.adv[c - 64]; }
    LOG("hud font: Plate (built in)");
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static const Col WHITE = { 1, 1, 1, 1 }, PAPER = { .93f, .91f, .84f, 1 }, INK = { .07f, .07f, .08f, 1 }, HAZARD = { 1.0f, .78f, .1f, 1 }, ORANGE = { 1.0f, .5f, .12f, 1 },
                 GREEN = { .45f, .9f, .4f, 1 }, BLUE = { .4f, .7f, 1.0f, 1 }, GREY = { .55f, .56f, .58f, 1 }, RED = { 1.0f, .3f, .22f, 1 }, DARK = { .1f, .1f, .11f, .82f };

struct Ui {
    std::vector<UiV>* v; int W, H;
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a site panel: dark body with a thin rim and hazard-striped corner ticks
    void panel(float x, float y, float w, float h, Col body = DARK, Col rim = C(.35f, .35f, .37f, .9f)) {
        x = floorf(x); y = floorf(y); w = floorf(w); h = floorf(h);
        rect(x, y, w, h, body); frame(x, y, w, h, rim);
        rect(x, y, 4, 1, HAZARD); rect(x, y, 1, 4, HAZARD); rect(x + w - 4, y + h - 1, 4, 1, HAZARD); rect(x + w - 1, y + h - 4, 1, 4, HAZARD);
    }
    void stripes(float x, float y, float w, float h, Col a, Col b) { rect(x, y, w, h, a); for (float s = -h; s < w; s += 6) { float x0 = x + s, x1 = x0 + 3; for (int r = 0; r < (int)h; r++) { float xa = tmax(x, x0 + r), xb = tmin(x + w, x1 + r); if (xb > xa) rect(xa, y + r, xb - xa, 1, b); } } }
    static int width(const char* s, int k = 1) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 95) w += g_pf.adv[ch]; } return w * k; }
    void runs(u32 m, float x, float y, int k, Col c) { for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y, (float)(e - i) * k, (float)k, c); i = e; } }
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x); y = floorf(y);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0.02f, 0.02f, 0.03f, c.a * .9f); float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 95) continue;
                for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[ch][r]; if (m) runs(m, ox, oy + r * k, k, cc); }
                ox += g_pf.adv[ch] * k; } }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
    float para(float x, float y, float w, const char* s, Col c, int k, float lh) {
        std::string line, word; const char* p = s;
        auto flush = [&]() { text(x, y, line.c_str(), c, k); y += lh; line.clear(); };
        while (true) { char ch = *p; if (ch == ' ' || ch == '\n' || ch == 0) { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { flush(); line = word; } else if (!word.empty()) line = t; word.clear(); if (ch == '\n') { flush(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) flush(); return y;
    }
};
