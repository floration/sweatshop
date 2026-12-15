// ui.h - 2D drawing straight onto the low-res picture: the hand-drawn "Hardhat" stencil font (font_hardhat.h),
// rectangles, panels and hazard stripes.
#pragma once
#include "render.h"
#include "font_hardhat.h"

struct PixFont { int h; int adv[96]; u32 rows[96][12]; };
static PixFont g_pf;
static void loadPixFont() {
    memset(&g_pf, 0, sizeof g_pf); g_pf.h = 9; g_pf.adv[0] = HARDHAT_SPACE;
    for (const HardhatGlyph& G : HARDHAT) { int c = (u8)G.c - 32; if (c < 0 || c > 95) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '/' || !*p) { r++; x = 0; if (!*p) break; continue; } if (*p == '#' && r < 12) g_pf.rows[c][r] |= 1u << x; x++; w = tmax(w, x); }
        g_pf.adv[c] = w + 1; }
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static inline Col shade(Col c, float k) { return C(c.r * k, c.g * k, c.b * k, c.a); }
static const Col WHITE = { 1, 1, 1, 1 }, PAPER = { .96f, .93f, .84f, 1 }, INK = { .08f, .07f, .06f, 1 }, HAZARD = { 1.0f, .78f, .1f, 1 }, ORANGE = { 1.0f, .5f, .12f, 1 },
                 MONEY = { .45f, .95f, .4f, 1 }, SKY = { .45f, .78f, 1.0f, 1 }, GREY = { .6f, .6f, .58f, 1 }, RED = { 1.0f, .3f, .22f, 1 }, STEEL = { .22f, .24f, .27f, 1 };

static int fontChar(char ch) { if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A'; int c = (u8)ch - 32; return (c >= 0 && c < 96) ? c : 0; }

struct Ui {
    std::vector<UiV>* v; int W, H;
    void rect(float x, float y, float w, float h, Col c) { if (w <= 0 || h <= 0) return; UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a bolted steel plate: dark body, rim, rivets in the corners
    void panel(float x, float y, float w, float h, Col body, Col rim) {
        x = floorf(x); y = floorf(y); w = floorf(w); h = floorf(h);
        rect(x + 1, y, w - 2, h, rim); rect(x, y + 1, w, h - 2, rim); rect(x + 2, y + 2, w - 4, h - 4, body);
        Col rv = lerpc(rim, WHITE, .35f); rect(x + 3, y + 3, 2, 2, rv); rect(x + w - 5, y + 3, 2, 2, rv); rect(x + 3, y + h - 5, 2, 2, rv); rect(x + w - 5, y + h - 5, 2, 2, rv);
    }
    // yellow-and-black hazard stripes in a strip
    void hazard(float x, float y, float w, float h, float a = 1, float scroll = 0) {
        x = floorf(x); y = floorf(y); rect(x, y, w, h, fade(INK, a)); float s = h * 1.0f; int o = (int)scroll % (int)(2 * s);
        for (float px = x - 2 * s - h + o; px < x + w; px += 2 * s) { for (int r = 0; r < (int)h; r++) { float a0 = px + (h - r), a1 = a0 + s; a0 = tmax(a0, x); a1 = tmin(a1, x + w); if (a1 > a0) rect(a0, y + r, a1 - a0, 1, fade(HAZARD, a)); } }
    }
    void bar(float x, float y, float w, float h, float frac, Col c, Col back) { rect(x, y, w, h, back); rect(x, y, floorf(w * clampf(frac, 0, 1)), h, c); rect(x, y, floorf(w * clampf(frac, 0, 1)), 1, lerpc(c, WHITE, .4f)); }
    void disc(float cx, float cy, float r, Col c) { int n = 18; for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    static int width(const char* s, int k = 1) { int w = 0; for (const char* p = s; *p; p++) w += g_pf.adv[fontChar(*p)]; return tmax(0, w - 1) * k; }
    void runs(u32 m, float x, float y, int k, float h, Col c) { for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y, (float)(e - i) * k, h, c); i = e; } }
    // shadow first, then the letters; big text is spray-painted: the lower half of every glyph a shade darker
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x); y = floorf(y);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) { Col cc = pass ? c : C(0.03f, 0.02f, 0.02f, c.a * .8f); float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            Col low = (pass && k >= 2) ? shade(c, .78f) : cc;
            for (const char* p = s; *p; p++) { int ch = fontChar(*p);
                for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[ch][r]; if (!m) continue; runs(m, ox, oy + r * k, k, (float)k, r >= 5 ? low : cc); }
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
