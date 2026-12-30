// ui.h - 2D drawing on a 900-line virtual screen: Baguette text, rounded panels, lines and dials, all anti-aliased by the shader.
#pragma once
#include "render.h"
#include "font_baguette.h"

struct Stroke { std::vector<vec2> p; };
struct Glyph { float w; std::vector<Stroke> s; };
static Glyph g_font[128];
static void loadFont() {
    for (const BagGlyph& B : BAGUETTE) { Glyph& G = g_font[(int)B.c]; G.w = B.w; Stroke cur; const char* p = B.s;
        while (true) {
            if (*p == ';' || !*p) { if (!cur.p.empty()) G.s.push_back(cur); cur.p.clear(); if (!*p) break; p++; continue; }
            if (*p == ' ') { p++; continue; }
            bool arc = *p == '@'; if (arc) p++; float v[6]; int n = arc ? 6 : 2; for (int i = 0; i < n; i++) { char* e; v[i] = strtof(p, &e); p = e; if (*p == ',') p++; }
            if (!arc) cur.p.push_back(V2(v[0], v[1])); else { int k = tmax(4, (int)(fabsf(v[5] - v[4]) / 15)); for (int i = 0; i <= k; i++) { float a = lerpf(v[4], v[5], i / (float)k) * PI / 180; cur.p.push_back(V2(v[0] + cosf(a) * v[2], v[1] + sinf(a) * v[3])); } }
        } }
    g_font[' '].w = 2.2f;
}
static inline float glyphOf(char ch, const Glyph*& G) { u8 c = (u8)ch; if (c >= 128) c = '?'; float k = 1; if (c >= 'a' && c <= 'z') { c -= 32; k = .77f; } G = &g_font[c]; return k; }

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
// What the panels look like. Each mode of the jewelry bench (Classic, Ethnic, Future) has a look of its own, and wearLook() puts it on. To give a mode
// its own style change its row here: everything on the screen that says CREAM, BRASS, FELT, FELT2 or DIM follows, and so do the corners of the panels.
struct UiLook { Col text, accent, body, body2, dim; float corner, inner; };   // corner: how round a panel is. inner: the same for the thin line inside it, below 0 for no line
static const UiLook LOOKS[3] = { { { .96f, .92f, .82f, 1 }, { .88f, .69f, .36f, 1 }, { .055f, .085f, .08f, .93f }, { .10f, .15f, .14f, .95f }, { .62f, .62f, .57f, 1 }, 10, 7 },   // Classic, and everything outside of the bench
                               { { .96f, .92f, .82f, 1 }, { .88f, .69f, .36f, 1 }, { .055f, .085f, .08f, .93f }, { .10f, .15f, .14f, .95f }, { .62f, .62f, .57f, 1 }, 10, 7 },   // Ethnic
                               { { .96f, .92f, .82f, 1 }, { .88f, .69f, .36f, 1 }, { .055f, .085f, .08f, .93f }, { .10f, .15f, .14f, .95f }, { .62f, .62f, .57f, 1 }, 10, 7 } };  // Future
static UiLook g_look = { { .96f, .92f, .82f, 1 }, { .88f, .69f, .36f, 1 }, { .055f, .085f, .08f, .93f }, { .10f, .15f, .14f, .95f }, { .62f, .62f, .57f, 1 }, 10, 7 }; static Col &CREAM = g_look.text, &BRASS = g_look.accent, &FELT = g_look.body, &FELT2 = g_look.body2, &DIM = g_look.dim;
static inline void wearLook(int mode) { g_look = LOOKS[mode < 0 || mode > 2 ? 0 : mode]; }
static const Col INK = { .13f, .10f, .09f, 1 }, PAPER = { .93f, .89f, .79f, .98f },
                 GOOD = { .47f, .84f, .60f, 1 }, BAD = { .95f, .42f, .34f, 1 }, WARN = { .97f, .76f, .34f, 1 }, RUST = { .62f, .23f, .15f, 1 };
static inline Col scoreCol(float s) { return s >= 80 ? GOOD : s >= 55 ? WARN : BAD; }

struct Ui {
    std::vector<UiV>* v; float s, W, H;   // s: real pixels per virtual unit; H is always 900
    void put(float x, float y, const float* a, float r, float th, float kind, Col c) { UiV q; q.x = x; q.y = y; memcpy(q.a, a, 16); q.b[0] = r; q.b[1] = th; q.b[2] = kind; q.b[3] = 0; q.c[0] = (u8)(clampf(c.r, 0, 1) * 255); q.c[1] = (u8)(clampf(c.g, 0, 1) * 255); q.c[2] = (u8)(clampf(c.b, 0, 1) * 255); q.c[3] = (u8)(clampf(c.a, 0, 1) * 255); v->push_back(q); }
    void quad(float x0, float y0, float x1, float y1, const float* a, float r, float th, float kind, Col c, Col c2) { put(x0, y0, a, r, th, kind, c); put(x1, y0, a, r, th, kind, c); put(x1, y1, a, r, th, kind, c2); put(x0, y0, a, r, th, kind, c); put(x1, y1, a, r, th, kind, c2); put(x0, y1, a, r, th, kind, c2); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) {   // a round-ended line, in virtual units; drawn as an oriented quad
        x0 *= s; y0 *= s; x1 *= s; y1 *= s; float r = w * s * .5f, e = r + 1.5f, dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) { dx = 1; dy = 0; } else { dx /= l; dy /= l; } float a[4] = { x0, y0, x1, y1 };
        float ax = x0 - dx * e, ay = y0 - dy * e, bx = x1 + dx * e, by = y1 + dy * e, nx = -dy * e, ny = dx * e; put(ax + nx, ay + ny, a, r, 0, 1, c); put(bx + nx, by + ny, a, r, 0, 1, c); put(bx - nx, by - ny, a, r, 0, 1, c); put(ax + nx, ay + ny, a, r, 0, 1, c); put(bx - nx, by - ny, a, r, 0, 1, c); put(ax - nx, ay - ny, a, r, 0, 1, c);
    }
    void box(float x, float y, float w, float h, float r, Col c) { box2(x, y, w, h, r, c, c); }
    void box2(float x, float y, float w, float h, float r, Col c, Col c2) { float a[4] = { (x + w / 2) * s, (y + h / 2) * s, w / 2 * s, h / 2 * s }; quad(x * s - 1, y * s - 1, (x + w) * s + 1, (y + h) * s + 1, a, tmin(r, tmin(w, h) / 2) * s, 0, 2, c, c2); }
    void frame(float x, float y, float w, float h, float r, float t, Col c) { float a[4] = { (x + w / 2) * s, (y + h / 2) * s, w / 2 * s, h / 2 * s }; quad(x * s - 1, y * s - 1, (x + w) * s + 1, (y + h) * s + 1, a, tmin(r, tmin(w, h) / 2) * s, tmax(t * s, 1.f), 3, c, c); }
    void glow(float cx, float cy, float rx, float ry, Col c) { float a[4] = { cx * s, cy * s, rx * s, ry * s }; quad((cx - rx) * s, (cy - ry) * s, (cx + rx) * s, (cy + ry) * s, a, 0, 0, 4, c, c); }
    void disc(float cx, float cy, float r, Col c) { line(cx, cy, cx, cy, r * 2, c); }
    void ring(float cx, float cy, float r, float t, Col c) { frame(cx - r, cy - r, r * 2, r * 2, r, t, c); }
    void tri(vec2 p, vec2 q, vec2 r, Col c) { float a[4] = { 0 }; put(p.x * s, p.y * s, a, 0, 0, 0, c); put(q.x * s, q.y * s, a, 0, 0, 0, c); put(r.x * s, r.y * s, a, 0, 0, 0, c); }
    void arc(float cx, float cy, float r, float a0, float a1, float w, Col c) { int n = tmax(1, (int)(fabsf(a1 - a0) / .12f)); for (int i = 0; i < n; i++) { float p = lerpf(a0, a1, i / (float)n), q = lerpf(a0, a1, (i + 1) / (float)n); line(cx + cosf(p) * r, cy + sinf(p) * r, cx + cosf(q) * r, cy + sinf(q) * r, w, c); } }
    void panel(float x, float y, float w, float h, Col body = FELT) { const float r = g_look.corner; box(x + 3, y + 5, w, h, r, C(0, 0, 0, .35f)); box(x, y, w, h, r, body); if (g_look.inner >= 0) frame(x + 4, y + 4, w - 8, h - 8, g_look.inner, 1, fade(BRASS, .5f)); }
    void paper(float x, float y, float w, float h) { box(x + 4, y + 7, w, h, 4, C(0, 0, 0, .4f)); box2(x, y, w, h, 4, PAPER, C(.88f, .83f, .72f, .98f)); }

    static float width(const char* t, float sz) { float w = 0; for (; *t; t++) { const Glyph* G; float k = glyphOf(*t, G); w += (G->w * k + 2.5f) * sz * .1f; } return tmax(0.f, w - .25f * sz); }
    void text(float x, float y, const char* t, float sz, Col c, float wt = 1) {   // y is the top of the capitals, sz their height
        float u = sz * .1f, lw = tmax(sz * .105f * wt, 1.15f / s); x += lw * .5f; for (; *t; t++) { const Glyph* G; float k = glyphOf(*t, G) * u; for (const Stroke& S : G->s) { if (S.p.size() == 1) continue; for (size_t i = 0; i + 1 < S.p.size(); i++) { bool dot = S.p[i].x == S.p[i + 1].x && S.p[i].y == S.p[i + 1].y; line(x + S.p[i].x * k, y + sz - S.p[i].y * k, x + S.p[i + 1].x * k, y + sz - S.p[i + 1].y * k, dot ? lw * 1.35f : lw, c); } } x += G->w * k + 2.5f * u; }
    }
    void textf(float x, float y, float sz, int align, Col c, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); float w = align ? width(b, sz) : 0; text(x - (align == 1 ? w / 2 : align == 2 ? w : 0), y, b, sz, c); }
    void title(float cx, float y, const char* t, float sz, Col c = BRASS) { float x = cx - width(t, sz) / 2; text(x + sz * .03f, y + sz * .05f, t, sz, C(0, 0, 0, .5f), 1.7f); text(x, y, t, sz, lerpc(c, C(.35f, .2f, .05f), .35f), 1.6f); text(x, y - sz * .008f, t, sz, c, 1.0f); text(x - sz * .012f, y - sz * .02f, t, sz, C(1, .97f, .85f), .28f); }
    float para(float x, float y, float w, const char* t, float sz, float lh, Col c, int align = 0) {
        std::string ln, wd; auto flush = [&]() { float ww = align ? width(ln.c_str(), sz) : 0; text(align == 1 ? x + (w - ww) / 2 : x, y, ln.c_str(), sz, c); y += lh; ln.clear(); };
        for (const char* p = t;; p++) { if (*p == ' ' || *p == '\n' || !*p) { std::string q = ln.empty() ? wd : ln + " " + wd; if (!wd.empty()) { if (!ln.empty() && width(q.c_str(), sz) > w) { flush(); ln = wd; } else ln = q; } wd.clear(); if (*p == '\n') flush(); if (!*p) break; } else wd += *p; }
        if (!ln.empty()) flush(); return y;
    }
};
