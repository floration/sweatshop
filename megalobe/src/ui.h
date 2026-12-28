// ui.h - flat shapes and letters. Everything is laid out in 1080 lines, whatever the window is.
#pragma once
#include "render.h"

struct Col { float r, g, b, a; };
static inline Col hexC(u32 h, float a = 1) { Col c = { (h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f, a }; return c; }
static const u32 U_PAPER = 0xf4efe2, U_AMBER = 0xffb23e, U_TEAL = 0x5fe0cc, U_BLUE = 0x6cb8ff, U_INK = 0x0d1116, U_RED = 0xff5a3c;

struct Ui {
    std::vector<UiV>* v = 0;
    float W = 1920, H = 1080, k = 1;
    void begin(std::vector<UiV>& o, int w, int h) { v = &o; o.clear(); k = h / 1080.0f; W = w / k; }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, Col c) { const float p[3][2] = { { ax, ay }, { bx, by }, { cx, cy } }; for (auto& q : p) { UiV u = { q[0] * k, q[1] * k, c.r, c.g, c.b, c.a }; v->push_back(u); } }
    void rect(float x, float y, float w, float h, Col c) { tri(x, y, x + w, y, x + w, y + h, c); tri(x, y, x + w, y + h, x, y + h, c); }
    void line(float ax, float ay, float bx, float by, float w, Col c) { float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l < .01f) return; const float nx = -dy / l * w / 2, ny = dx / l * w / 2; tri(ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, c); tri(ax + nx, ay + ny, bx - nx, by - ny, ax - nx, ay - ny, c); }
    void diamond(float x, float y, float r, Col c) { tri(x, y - r, x + r, y, x, y + r, c); tri(x, y - r, x, y + r, x - r, y, c); }
    float px(float s) const { return tmax(1.0f, floorf(s * k + .5f)) / k; } // letters are made of whole pixels
    float width(const char* s, float size) const { return textW(s) * px(size); }
    void letters(float x, float y, const char* s, float p, Col c) {
        x = floorf(x * k + .5f) / k; y = floorf(y * k + .5f) / k;
        for (; *s; s++) {
            const Glyph* g = glyphOf(*s);
            if (g) for (int r = 0; r < 9; r++) for (int u = 0; u < g->w;) { if (!(g->r[r] >> (7 - u) & 1)) { u++; continue; } int e = u; while (e < g->w && (g->r[r] >> (7 - e) & 1)) e++; rect(x + u * p, y + r * p, (e - u) * p, p, c); u = e; }
            x += ((g ? g->w : 3) + 2) * p;
        }
    }
    void text(float x, float y, const char* s, float size, Col c, int align = 0) { // size: one of the nine rows
        const float p = px(size), o = tmax(1.0f, floorf(p * k * .5f)) / k;
        if (align) x -= textW(s) * p * (align == 1 ? .5f : 1);
        letters(x + o, y + o, s, p, hexC(0, c.a * .6f)); letters(x, y, s, p, c);
    }
    void textf(float x, float y, float size, Col c, int align, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x, y, b, size, c, align); }
};
