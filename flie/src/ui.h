// ui.h - 2D drawing on the low-res picture: FLIE's own pixel font "Rivet" (font_rivet.h), rectangles, dials,
// and immediate-mode buttons for the hangar menus.
#pragma once
#include "render.h"
#include "font_rivet.h"

struct PixFont { int h; int adv[96]; u32 rows[96][10]; };
static PixFont g_pf;
static void loadPixFont() {
    memset(&g_pf, 0, sizeof g_pf); g_pf.h = 8; g_pf.adv[0] = RIVET_SPACE;
    for (const RivetGlyph& G : RIVET) { int c = (u8)G.c - 32; if (c < 0 || c > 94) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '/' || !*p) { r++; x = 0; if (!*p) break; continue; } if (*p == '#' && r < 10) g_pf.rows[c][r] |= 1u << x; x++; w = tmax(w, x); }
        g_pf.adv[c] = w + 1; }
    for (int c = 'a'; c <= 'z'; c++) { int d = c - 32, s = c - 'a' + 'A' - 32; g_pf.adv[d] = g_pf.adv[s]; memcpy(g_pf.rows[d], g_pf.rows[s], sizeof g_pf.rows[s]); }
    LOG("hud font: Rivet (built in)");
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static const Col WHITE = { 1, 1, 1, 1 }, CREAM = { .98f, .94f, .84f, 1 }, INK = { .07f, .08f, .10f, 1 }, AMBER = { 1.0f, .72f, .22f, 1 }, GOLD = { 1.0f, .84f, .3f, 1 },
                 GREEN = { .45f, .95f, .55f, 1 }, SKY = { .5f, .78f, 1.0f, 1 }, GREY = { .58f, .6f, .62f, 1 }, RED = { 1.0f, .34f, .28f, 1 }, OLIVE = { .32f, .36f, .24f, 1 },
                 PANEL = { .09f, .1f, .11f, .92f }, RIM = { .55f, .5f, .38f, 1 };

struct Ui {
    std::vector<UiV>* v; int W, H; float mx, my; bool click, down, rclick; int hot;   // mouse in UI pixels
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f; quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a riveted panel: dark body, brass rim, clipped corners, rivets in the corners
    void panel(float x, float y, float w, float h, Col body = PANEL, Col rim = RIM) {
        x = floorf(x); y = floorf(y); w = floorf(w); h = floorf(h);
        rect(x + 2, y, w - 4, h, rim); rect(x, y + 2, w, h - 4, rim); rect(x + 1, y + 1, w - 2, h - 2, rim);
        rect(x + 2, y + 2, w - 4, h - 4, body);
        Col rv = lerpc(rim, WHITE, 0.3f); rect(x + 3, y + 3, 1, 1, rv); rect(x + w - 4, y + 3, 1, 1, rv); rect(x + 3, y + h - 4, 1, 1, rv); rect(x + w - 4, y + h - 4, 1, 1, rv);
    }
    void disc(float cx, float cy, float r, Col c, int n = 24) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void ring(float cx, float cy, float r0, float r1, Col c, int n = 32) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; quad(cx + cosf(a0) * r0, cy + sinf(a0) * r0, cx + cosf(a0) * r1, cy + sinf(a0) * r1, cx + cosf(a1) * r1, cy + sinf(a1) * r1, cx + cosf(a1) * r0, cy + sinf(a1) * r0, c); } }
    static int width(const char* s, int k = 1) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.adv[ch]; } return w * k; }
    void runs(u32 m, float x, float y, int k, Col c) { for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y, (float)(e - i) * k, (float)k, c); i = e; } }
    void glyphs(float x, float y, const char* s, Col c, int k) { for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; for (int r = 0; r < 10; r++) if (g_pf.rows[ch][r]) runs(g_pf.rows[ch][r], x, y + r * k, k, c); x += g_pf.adv[ch] * k; } }
    // style 0: drop shadow; 1: full dark outline (for text over the 3D view); 2: flat
    void text(float x, float y, const char* s, Col c, int k = 1, int style = 0) {
        x = floorf(x); y = floorf(y); Col sh = C(0.02f, 0.02f, 0.03f, c.a * 0.85f);
        if (style == 0) glyphs(x + k, y + k, s, sh, k);
        if (style == 1) { for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) glyphs(x + dx * k, y + dy * k, s, sh, k); }
        glyphs(x, y, s, c, k);
        if (k >= 2) { Col hi = lerpc(c, WHITE, 0.45f); for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue; u32 m = g_pf.rows[ch][0]; if (m) for (int i = 0; i < 32 && m >> i; i++) if (m >> i & 1) rect(x + i * k, y, (float)k, 1, hi); x += g_pf.adv[ch] * k; } }   // a polished top edge on big letters
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k); }
    void textfo(float x, float y, Col c, int k, int align, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k, 1); }
    float para(float x, float y, float w, const char* s, Col c, int k, float lh, int align = 0) {
        std::string line, word; const char* p = s;
        auto flush = [&]() { float xx = align == 1 ? x + (w - width(line.c_str(), k)) / 2 : x; text(xx, y, line.c_str(), c, k); y += lh; line.clear(); };
        while (true) { char ch = *p; if (ch == ' ' || ch == '\n' || ch == 0) { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { flush(); line = word; } else if (!word.empty()) line = t; word.clear(); if (ch == '\n') { flush(); } if (!ch) break; } else word += ch; p++; }
        if (!line.empty()) flush(); return y;
    }
    bool over(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
    // a clickable button; returns true on the click
    bool button(float x, float y, float w, float h, const char* label, bool enabled = true, bool selected = false, Col accent = AMBER) {
        bool ov = enabled && over(x, y, w, h);
        Col body = selected ? lerpc(PANEL, accent, 0.35f) : ov ? C(.2f, .2f, .18f, .95f) : C(.12f, .13f, .13f, .95f), rim = !enabled ? C(.3f, .3f, .3f, 1) : (ov || selected) ? accent : RIM;
        rect(x + 1, y, w - 2, h, rim); rect(x, y + 1, w, h - 2, rim); rect(x + 1, y + 1, w - 2, h - 2, body);
        Col tc = !enabled ? GREY : (ov || selected) ? lerpc(accent, WHITE, 0.4f) : CREAM;
        text(x + floorf((w - width(label)) / 2), y + floorf((h - 7) / 2), label, tc, 1);
        if (ov) hot = 1;
        return ov && click;
    }
};
