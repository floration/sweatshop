// ui.h - 2D drawing over the finished picture: the hand-drawn "Butterknife" font (font_butterknife.h) with a
// glossy top-to-bottom gradient, a soft drop shadow and, once the kitchen turns, letters that drip.
#pragma once
#include "render.h"
#include "font_butterknife.h"

struct BKFont { int adv[96]; char cell[96][9][8]; int w[96]; };
static BKFont g_bk;
static void loadFont() {
    memset(&g_bk, 0, sizeof g_bk); for (int i = 0; i < 96; i++) for (int r = 0; r < 9; r++) for (int x = 0; x < 8; x++) g_bk.cell[i][r][x] = '.';
    g_bk.adv[0] = BUTTERKNIFE_SPACE;
    for (const BKGlyph& G : BUTTERKNIFE) { int c = (u8)G.c - 32; if (c < 0 || c > 95) continue; int r = 0, x = 0, w = 0;
        for (const char* p = G.g; ; p++) { if (*p == '|' || !*p) { r++; x = 0; if (!*p) break; continue; } if (r < 9 && x < 8) g_bk.cell[c][r][x] = *p; x++; w = tmax(w, x); }
        g_bk.w[c] = w; g_bk.adv[c] = w + 1; }
    LOG("font: Butterknife (built in)");
}

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static inline Col scalec(Col a, float k) { return C(a.r * k, a.g * k, a.b * k, a.a); }
static const Col WHITE = { 1, 1, 1, 1 }, CREAM = { 1.0f, .97f, .9f, 1 }, INK = { .12f, .07f, .06f, 1 }, PINK = { 1.0f, .48f, .62f, 1 }, GOLD = { 1.0f, .8f, .2f, 1 },
                 MINT = { .45f, .92f, .62f, 1 }, SKY = { .45f, .78f, 1.0f, 1 }, GREY = { .62f, .6f, .62f, 1 }, RED = { .95f, .12f, .1f, 1 }, TOMATO = { 1.0f, .36f, .24f, 1 };

struct Ui {
    std::vector<UiV>* v; float W, H; float drip; float t;
    void vtx(float x, float y, Col c) { UiV a = { x, y, c.r, c.g, c.b, c.a }; v->push_back(a); }
    void rect(float x, float y, float w, float h, Col c) { rectG(x, y, w, h, c, c); }
    void rectG(float x, float y, float w, float h, Col top, Col bot) { vtx(x, y, top); vtx(x + w, y, top); vtx(x + w, y + h, bot); vtx(x, y, top); vtx(x + w, y + h, bot); vtx(x, y + h, bot); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { vtx(x0, y0, c); vtx(x1, y1, c); vtx(x2, y2, c); }
    void frame(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a rounded panel with a gloss band across the top: the menus of the era
    void panel(float x, float y, float w, float h, Col body, Col rim, float rad = 10) {
        rrect(x - 2, y - 2, w + 4, h + 4, rad + 2, rim);
        rrect(x, y, w, h, rad, body);
        rrectG(x + 2, y + 2, w - 4, h * 0.45f, rad - 2, C(1, 1, 1, .16f * body.a), C(1, 1, 1, .02f * body.a));
    }
    void rrect(float x, float y, float w, float h, float r, Col c) { rrectG(x, y, w, h, r, c, c); }
    void rrectG(float x, float y, float w, float h, float r, Col top, Col bot) {
        r = tmin(r, tmin(w, h) * 0.5f); if (r < 1) { rectG(x, y, w, h, top, bot); return; }
        auto cAt = [&](float yy) { return lerpc(top, bot, clampf((yy - y) / h, 0, 1)); };
        rectG(x, y + r, w, h - 2 * r, cAt(y + r), cAt(y + h - r));
        // top and bottom strips with rounded ends, as fans
        const int S = 6;
        for (int e = 0; e < 2; e++) {
            float cy = e ? y + h - r : y + r; float sy = e ? 1.0f : -1.0f;
            for (int i = 0; i < S; i++) { float a0 = i * PI / 2 / S, a1 = (i + 1) * PI / 2 / S;
                float y0 = cy + sy * sinf(a0) * r, y1 = cy + sy * sinf(a1) * r;
                float xl0 = x + r - cosf(a0) * r, xl1 = x + r - cosf(a1) * r, xr0 = x + w - r + cosf(a0) * r, xr1 = x + w - r + cosf(a1) * r;
                Col c0 = cAt(y0), c1 = cAt(y1);
                vtx(xl0, y0, c0); vtx(xr0, y0, c0); vtx(xr1, y1, c1); vtx(xl0, y0, c0); vtx(xr1, y1, c1); vtx(xl1, y1, c1); }
        }
    }
    void disc(float cx, float cy, float r, Col c, int n = 24) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void ringArc(float cx, float cy, float r0, float r1, float a0, float a1, Col c, int n = 32) { for (int i = 0; i < n; i++) { float u0 = lerpf(a0, a1, i / (float)n), u1 = lerpf(a0, a1, (i + 1) / (float)n);
        float x0 = cx + cosf(u0) * r0, y0 = cy + sinf(u0) * r0, x1 = cx + cosf(u0) * r1, y1 = cy + sinf(u0) * r1, x2 = cx + cosf(u1) * r1, y2 = cy + sinf(u1) * r1, x3 = cx + cosf(u1) * r0, y3 = cy + sinf(u1) * r0;
        tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); } }
    void star(float cx, float cy, float r, Col c) { for (int i = 0; i < 5; i++) { float a = -PI / 2 + i * 2 * PI / 5, b = a + PI / 5, d = a - PI / 5;
        tri(cx, cy, cx + cosf(a) * r, cy + sinf(a) * r, cx + cosf(b) * r * .45f, cy + sinf(b) * r * .45f, c); tri(cx, cy, cx + cosf(a) * r, cy + sinf(a) * r, cx + cosf(d) * r * .45f, cy + sinf(d) * r * .45f, c); } }

    static int width(const char* s, float k) { int w = 0; for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 95) w += g_bk.adv[ch]; } if (w > 0) w -= 1; return (int)(w * k); }
    void glyphCells(int ch, float ox, float oy, float k, Col top, Col bot, bool drips, int seed) {
        for (int r = 0; r < 9; r++) for (int x = 0; x < 8; x++) { char cc = g_bk.cell[ch][r][x]; if (cc == '.') continue;
            float x0 = ox + x * k, y0 = oy + r * k, x1 = x0 + k, y1 = y0 + k;
            Col ct = lerpc(top, bot, r / 7.0f), cb = lerpc(top, bot, (r + 1) / 7.0f);
            switch (cc) {
            case '#': rectG(x0, y0, k, k, ct, cb); break;
            case 'r': vtx(x1, y0, ct); vtx(x1, y1, cb); vtx(x0, y1, cb); break;
            case '7': vtx(x0, y0, ct); vtx(x1, y1, cb); vtx(x0, y1, cb); break;
            case 'L': vtx(x0, y0, ct); vtx(x1, y0, ct); vtx(x1, y1, cb); break;
            case 'J': vtx(x0, y0, ct); vtx(x1, y0, ct); vtx(x0, y1, cb); break;
            case 'v': vtx(x0, y0, ct); vtx(x1, y0, ct); vtx((x0 + x1) * .5f, y1, cb); break;
            case '^': vtx((x0 + x1) * .5f, y0, ct); vtx(x1, y1, cb); vtx(x0, y1, cb); break;
            }
            if (drips && (cc == '#' || cc == 'J' || cc == 'L' || cc == 'v') && (r == 8 || g_bk.cell[ch][r + 1 < 9 ? r + 1 : 8][x] == '.' || r == 8)) {
                float h = hashf(seed * 13 + x, r, 77); if (h > 0.45f) { float L = drip * (0.5f + h * 3.0f) * k * (0.8f + 0.2f * sinf(t * 2 + h * 9));
                    float dw = k * 0.55f, dx = x0 + (k - dw) * 0.5f; rectG(dx, y1, dw, L, cb, scalec(cb, 0.7f)); vtx(dx, y1 + L, scalec(cb, .7f)); vtx(dx + dw, y1 + L, scalec(cb, .7f)); vtx(dx + dw * .5f, y1 + L + dw * .6f, scalec(cb, .7f)); } }
        }
    }
    // k: pixels per cell. Shadow behind, then a gradient face lighter at the top.
    void text(float x, float y, const char* s, Col c, float k = 3, bool shadow = true, bool drips = false) {
        x = floorf(x); y = floorf(y);
        Col top = lerpc(c, C(1, 1, 1, c.a), .35f), bot = scalec(c, .78f);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            float ox = x, oy = y; Col st = top, sb = bot;
            if (!pass) { float o = tmax(1.0f, floorf(k * .4f)); ox += o; oy += o; st = sb = C(0.03f, 0.01f, 0.02f, c.a * .7f); }
            int i = 0; for (const char* p = s; *p; p++, i++) { int ch = (u8)*p - 32; if (ch < 0 || ch > 95) continue; glyphCells(ch, ox, oy, k, st, sb, drips && drip > 0, i + (int)(size_t)s % 97); ox += g_bk.adv[ch] * k; }
        }
    }
    void textf(float x, float y, Col c, float k, int align, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k, true, drip > 0); }
    // wrapped text; returns the y below the last line
    float para(float x, float y, float w, const char* s, Col c, float k, float lh, int align = 0, int maxChars = 100000) {
        std::string all(s); if ((int)all.size() > maxChars) all.resize(maxChars);
        std::vector<std::string> lines; std::string line, word;
        auto push = [&]() { std::string t = line.empty() ? word : line + " " + word; if (!word.empty() && width(t.c_str(), k) > w && !line.empty()) { lines.push_back(line); line = word; } else if (!word.empty()) line = t; word.clear(); };
        for (size_t i = 0; i <= all.size(); i++) { char ch = i < all.size() ? all[i] : 0; if (ch == ' ' || ch == '\n' || ch == 0) { push(); if (ch == '\n') { lines.push_back(line); line.clear(); } } else word += ch; }
        if (!line.empty()) lines.push_back(line);
        for (auto& l : lines) { float xx = align == 1 ? x + (w - width(l.c_str(), k)) / 2 : x; text(xx, y, l.c_str(), c, k, true, drip > 0); y += lh; }
        return y;
    }
};
