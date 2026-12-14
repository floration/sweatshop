// ui.h - 2D drawing: Claudette's own hand-drawn pixel font "Whisker" (font_whisker.h), and rectangles,
// straight onto the low-res picture.
#pragma once
#include "render.h"
#include "font_whisker.h"

static const int SLANT[32] = { 2, 2, 2, 1, 1, 1, 0, 0, 0, -1, -1 };   // Whisker's stepped italic: a pixel over every three rows
struct PixFont { bool ok; int h, base, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void loadPixFont(int) {
    memset(&g_pf, 0, sizeof g_pf); g_pf.h = 11; g_pf.top = 0; g_pf.base = 9; g_pf.adv[0] = WHISKER_SPACE;
    for (const WhiskerGlyph& G : WHISKER) { int c = (u8)G.c - 32; if (c < 0 || c > 94) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '/' || !*p) { r++; x = 0; if (!*p) break; continue; } if (*p == '#' && r < 32) g_pf.rows[c][r] |= 1u << x; x++; w = tmax(w, x); }
        g_pf.adv[c] = w + 1; }
    g_pf.ok = true; LOG("hud font: Whisker (built in)");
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
    static int width(const char* s, int k = 1) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.adv[ch]; } return w * k; }
    void runs(u32 m, float x, float y, int k, float h, Col c) { for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y, (float)(e - i) * k, h, c); i = e; } }
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x); y = floorf(y);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0.06f, 0.03f, 0.1f, c.a * .85f); float ox = x + (pass ? 0 : k), oy = y - g_pf.top * k + (pass ? 0 : k);   /* capitals start exactly at y */
            Col shine = lerpc(c, C(1, 1, 1, c.a), .55f); bool gloss = pass && k >= 2;   // big text gets a glossy top edge on every stroke
            for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue;
                for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[ch][r]; if (!m) continue; float sx = ox + (float)(SLANT[r] * k);   // every glyph leans forward, like it's rolling
                    runs(m, sx, oy + r * k, k, (float)k, cc);
                    if (gloss) runs(m & ~(r ? g_pf.rows[ch][r - 1] : 0u), sx, oy + r * k, k, (float)(k / 2), shine); }
                ox += g_pf.adv[ch] * k; } }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
    float para(float x, float y, float w, const char* s, Col c, int k, float lh, int align = 0) {
        std::string line, word; const char* p = s;
        auto flush = [&]() { float xx = align == 1 ? x + (w - width(line.c_str(), k)) / 2 : x; text(xx, y, line.c_str(), c, k); y += lh; line.clear(); };
        while (true) { char ch = *p; if (ch == ' ' || ch == '\n' || ch == 0) { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { flush(); line = word; } else if (!word.empty()) line = t; word.clear(); if (ch == '\n') { flush(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) flush(); return y;
    }
};
