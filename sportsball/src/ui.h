// ui.h - 2D drawing on a canvas that is always 720 units tall: slanted glossy panels and the Scorebug font.
// Font pixels snap to whole screen pixels; a stem is two font pixels, so it is even at 720, 1080, 1440 and 2160 lines.
#pragma once
#include "render.h"

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col C3(const float* c, float a = 1) { return C(c[0], c[1], c[2], a); }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static inline float lum(Col c) { return c.r * .3f + c.g * .59f + c.b * .11f; }
static const Col WHITE = { 1, 1, 1, 1 }, GRAY = { .66f, .70f, .76f, 1 }, GOLD = { 1, .80f, .25f, 1 }, INK = { .03f, .04f, .07f, 1 }, AMBER = { 1, .55f, .12f, 1 }, GREEN = { .35f, .95f, .45f, 1 }, RED = { 1, .30f, .22f, 1 }, CYAN = { .45f, .85f, 1, 1 };

struct Ui {
    std::vector<UiV>* v; float s, W; static constexpr float H = 720;
    void q4(const float* x, const float* y, const Col* c) { static const int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int k = 0; k < 6; k++) { int i = ix[k]; UiV a = { x[i] * s, y[i] * s, c[i].r * c[i].a, c[i].g * c[i].a, c[i].b * c[i].a, c[i].a }; v->push_back(a); } }
    // slant: how far the top edge is pushed right
    void grad(float x, float y, float w, float h, Col top, Col bot, float slant = 0) { float X[4] = { x + slant, x + w + slant, x + w, x }, Y[4] = { y, y, y + h, y + h }; Col c[4] = { top, top, bot, bot }; q4(X, Y, c); }
    void gradH(float x, float y, float w, float h, Col l, Col r, float slant = 0) { float X[4] = { x + slant, x + w + slant, x + w, x }, Y[4] = { y, y, y + h, y + h }; Col c[4] = { l, r, r, l }; q4(X, Y, c); }
    void rect(float x, float y, float w, float h, Col c, float slant = 0) { grad(x, y, w, h, c, c, slant); }
    // glossy plate, the way every menu looked in 2008: gradient body, a bright top half, thin light edges
    void plate(float x, float y, float w, float h, Col base, float slant = 0, float gloss = 1) {
        rect(x + 3, y + 4, w, h, C(0, 0, 0, .35f * base.a), slant); grad(x, y, w, h, mixc(base, C(1, 1, 1, base.a), .14f), mixc(base, C(0, 0, 0, base.a), .45f), slant);
        float hh = h * .46f, sl = slant; grad(x + sl * .54f, y, w, hh, C(1, 1, 1, .20f * gloss * base.a), C(1, 1, 1, .05f * gloss * base.a), slant * .46f);
        rect(x + slant, y, w, 1.4f, C(1, 1, 1, .45f * base.a)); rect(x, y + h - 1.2f, w, 1.2f, C(0, 0, 0, .5f * base.a)); }
    void ring(float cx, float cy, float r, float th, Col c, int n = 40) { for (int i = 0; i < n; i++) { float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n; float X[4] = { cx + cosf(a) * r, cx + cosf(b) * r, cx + cosf(b) * (r - th), cx + cosf(a) * (r - th) }, Y[4] = { cy + sinf(a) * r, cy + sinf(b) * r, cy + sinf(b) * (r - th), cy + sinf(a) * (r - th) }; Col k[4] = { c, c, c, c }; q4(X, Y, k); } }
    void disc(float cx, float cy, float r, Col c, int n = 20) { for (int i = 0; i < n; i++) { float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n; float X[4] = { cx, cx + cosf(a) * r, cx + cosf(b) * r, cx }, Y[4] = { cy, cy + sinf(a) * r, cy + sinf(b) * r, cy }; Col k[4] = { c, c, c, c }; q4(X, Y, k); } }
    void line(float x0, float y0, float x1, float y1, float th, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return; float nx = -dy / l * th * .5f, ny = dx / l * th * .5f; float X[4] = { x0 + nx, x1 + nx, x1 - nx, x0 - nx }, Y[4] = { y0 + ny, y1 + ny, y1 - ny, y0 - ny }; Col k[4] = { c, c, c, c }; q4(X, Y, k); }
    static float width(const char* t, float k = 1) { float w = 0; for (; *t; t++) w += (g_font.get(*t).w + 2) * k; return w > 0 ? w - 2 * k : 0; }
    void glyphs(float x, float y, const char* t, Col c, float k, bool shine) {
        float px = floorf(x * s + .5f), py = floorf(y * s + .5f), cell = k * s; Col lo = shine ? mixc(c, C(0, 0, 0, c.a), .22f) : c;
        for (; *t; t++) { const FontGlyph& g = g_font.get(*t);
            for (int r = 0; r < 14; r++) { int m = g.row[r]; if (!m) continue; int r1 = r + 1; while (r1 < 14 && g.row[r1] == m && !(shine && r1 == 7)) r1++; float y0 = py + floorf(r * cell + .5f), y1 = py + floorf(r1 * cell + .5f); Col cc = r >= 7 ? lo : c;
                for (int b = 0; b < g.w;) { if (!(m >> b & 1)) { b++; continue; } int e = b; while (e < g.w && (m >> e & 1)) e++; float x0 = px + floorf(b * cell + .5f), x1 = px + floorf(e * cell + .5f); float X[4] = { x0 / s, x1 / s, x1 / s, x0 / s }, Y[4] = { y0 / s, y0 / s, y1 / s, y1 / s }; Col k4[4] = { cc, cc, cc, cc }; q4(X, Y, k4); b = e; } r = r1 - 1; }
            px += floorf((g.w + 2) * cell + .5f); }
    }
    // align: 0 left, 1 center, 2 right
    void text(float x, float y, const char* t, Col c, float k = 1, int align = 0) { x -= align == 1 ? width(t, k) * .5f : align == 2 ? width(t, k) : 0; float o = tmax(1.0f, k * .9f); if (lum(c) > .25f) glyphs(x + o, y + o, t, C(0, 0, 0, .65f * c.a), k, false); glyphs(x, y, t, c, k, k >= 1.5f); }
    void textf(float x, float y, Col c, float k, int align, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x, y, b, c, k, align); }
    // shrinks to fit a width
    void fit(float x, float y, const char* t, Col c, float k, int align, float maxW) { float w = width(t, k); if (w > maxW) { float k2 = k * maxW / w; y += (k - k2) * 7; k = k2; } text(x, y, t, c, k, align); }
};
