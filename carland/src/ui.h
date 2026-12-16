// ui.h - 2D drawing straight onto the picture: "Redline", CARLAND's own hand-drawn pixel font (font_redline.h),
// rectangles, slanted panels, lines and discs.
#pragma once
#include "render.h"
#include "font_redline.h"

struct PixFont { int adv[95]; u32 rows[95][REDLINE_ROWS]; };
static PixFont g_pf;
static void loadPixFont() {
    memset(&g_pf, 0, sizeof g_pf); g_pf.adv[0] = REDLINE_SPACE;
    for (const RedlineGlyph& G : REDLINE) { int c = (u8)G.c - 32; if (c < 0 || c > 94) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '/' || !*p) { r++; x = 0; if (!*p) break; continue; } if (*p == '#' && r < REDLINE_ROWS) g_pf.rows[c][r] |= 1u << x; x++; w = tmax(w, x); }
        g_pf.adv[c] = w + 2; }
    for (int c = 'a'; c <= 'z'; c++) { int s = c - 32, d = c - 'a' + 'A' - 32; g_pf.adv[s] = g_pf.adv[d]; memcpy(g_pf.rows[s], g_pf.rows[d], sizeof g_pf.rows[d]); }   // lower case is drawn with the capitals
    LOG("hud font: Redline (built in)");
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static const Col WHITE = { 1, 1, 1, 1 }, BLACK = { 0, 0, 0, 1 }, INK = { 0.04f, 0.05f, 0.07f, 1 }, RED = { 1.0f, 0.22f, 0.16f, 1 }, ORANGE = { 0.95f, 0.33f, 0.22f, 1 }, GOLD = { 0.96f, 0.8f, 0.48f, 1 },   // noir: lipstick red and champagne
                 CYAN = { 0.2f, 0.88f, 0.8f, 1 }, LIME = { 0.55f, 1.0f, 0.3f, 1 }, GREY = { 0.62f, 0.64f, 0.68f, 1 }, DIM = { 0.4f, 0.42f, 0.46f, 1 }, PANEL = { 0.02f, 0.03f, 0.05f, 0.86f }, PINK = { 1.0f, 0.35f, 0.6f, 1 };

struct Ui {
    std::vector<UiV>* v; float W, H;
    void rect(float x, float y, float w, float h, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a; b.x += w; d.x += w; d.y += h; e.y += h; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void grad(float x, float y, float w, float h, Col top, Col bot) { UiV a = { x, y, top.r, top.g, top.b, top.a }, b = a, d = { x + w, y + h, bot.r, bot.g, bot.b, bot.a }, e = d; b.x += w; e.x = x; v->push_back(a); v->push_back(b); v->push_back(d); v->push_back(a); v->push_back(d); v->push_back(e); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { UiV a = { x0, y0, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = x1; b.y = y1; d.x = x2; d.y = y2; v->push_back(a); v->push_back(b); v->push_back(d); }
    void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a parallelogram panel leaning forward like the font, with a bright edge on the left
    void slant(float x, float y, float w, float h, Col body, Col edge, float lean = -1) {
        if (lean < 0) lean = h * 0.25f; quad(x + lean, y, x + w + lean, y, x + w, y + h, x, y + h, body);
        if (edge.a > 0) { float e = tmax(2.0f, h * 0.08f); quad(x + lean, y, x + lean + e, y, x + e, y + h, x, y + h, edge); }
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f; quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c); }
    void disc(float cx, float cy, float r, Col c, int n = 20) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void ring(float cx, float cy, float r0, float r1, float a0, float a1, Col c, int n = 32) { for (int i = 0; i < n; i++) { float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n; quad(cx + cosf(t0) * r0, cy + sinf(t0) * r0, cx + cosf(t0) * r1, cy + sinf(t0) * r1, cx + cosf(t1) * r1, cy + sinf(t1) * r1, cx + cosf(t1) * r0, cy + sinf(t1) * r0, c); } }
    static int width(const char* s, int k = 1) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.adv[ch]; } return w * k; }
    void runs(u32 m, float x, float y, int k, float h, Col c) { for (int i = 0; i < 32 && m >> i;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y, (float)(e - i) * k, h, c); i = e; } }
    // text: k is the pixel size. A drop shadow, and from size 3 up a hot top edge on every stroke.
    void text(float x, float y, const char* s, Col c, int k = 2, bool shadow = true) {
        x = floorf(x); y = floorf(y);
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
