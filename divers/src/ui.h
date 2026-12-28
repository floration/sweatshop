// ui.h - HUD drawing in internal pixels (top-left origin): boxes, lines, discs and text in one of the fonts of type.h.
#pragma once
#include "base.h"
#include "render.h"
#include "type.h"

struct Col { float r, g, b, a; };
static inline Col C4(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col C3(vec3 v, float a = 1) { return C4(v.x, v.y, v.z, a); }

struct Ui {
    std::vector<UiV>* out; int W, H; std::vector<UiV>* txt; int S; Type type;      // txt: the letters, drawn last and in window pixels. S: how many of those make an internal one
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) {
        UiV v[3] = { { x0, y0, c.r, c.g, c.b, c.a }, { x1, y1, c.r, c.g, c.b, c.a }, { x2, y2, c.r, c.g, c.b, c.a } }; out->insert(out->end(), v, v + 3);
    }
    void quad4(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); }
    void rect(float x, float y, float w, float h, Col c) { if (x <= 0 && y <= 0 && w >= W && h >= H) for (UiV& v : *txt) { v.r += (c.r - v.r) * c.a; v.g += (c.g - v.g) * c.a; v.b += (c.b - v.b) * c.a; }      // a veil over everything also lies over the words that are there already
        quad4(x, y, x + w, y, x + w, y + h, x, y + h, c); }
    void rectV(float x, float y, float w, float h, Col top, Col bot) {
        UiV v[6] = { { x, y, top.r, top.g, top.b, top.a }, { x + w, y, top.r, top.g, top.b, top.a }, { x + w, y + h, bot.r, bot.g, bot.b, bot.a },
                     { x, y, top.r, top.g, top.b, top.a }, { x + w, y + h, bot.r, bot.g, bot.b, bot.a }, { x, y + h, bot.r, bot.g, bot.b, bot.a } };
        out->insert(out->end(), v, v + 6);
    }
    void frame(float x, float y, float w, float h, Col c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c); }
    void line(float x0, float y0, float x1, float y1, float th, Col c) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * th * 0.5f, ny = dx / l * th * 0.5f;
        quad4(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
    }
    void disc(float cx, float cy, float r, Col c, int seg = 20) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void ringO(float cx, float cy, float r, float th, Col c, int seg = 28) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; line(cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, th, c); } }

    // ---- text: positions and sizes are internal pixels like everything else, but the letters are set in window pixels (S of them to one)
    const Font& font() const { return fonts()[type.font]; }
    int dot1(int sc) const { const Font& f = font(); if (f.own) return S * sc; return (int)tmax(1.0f, floorf(tmin(8.2f * S * sc / f.cap, 7.3f * S * sc / f.wide) + 0.3f)); }      // window pixels to one of the font's, so that a line is about as high and as long as in Drop Zone
    int run(const char* s) const { int w = 0; for (const char* p = s; *p; p++) if (*p > 0) w += font().g[(int)*p].adv; return font().own && w ? w - 1 : w; }
    int textW(const char* s, int sc) const { return (run(s) * dot1(sc) + S - 1) / S; }
    void put(const std::vector<Box>& v, float x, float y, int px, float e, Col c, bool lit) {
        for (const Box& b : v) { Col k = c; if (lit && b.y < 2) k = C4(c.r * 0.7f + 0.3f, c.g * 0.7f + 0.3f, c.b * 0.7f + 0.3f, c.a); else if (lit && b.y >= 5) k = C4(c.r * 0.78f, c.g * 0.72f, c.b * 0.7f, c.a);
            float x0 = x + b.x * px - e, y0 = y + b.y * px - e, x1 = x + (b.x + b.w) * px + e, y1 = y + (b.y + b.h) * px + e; UiV q[6] = { { x0, y0, k.r, k.g, k.b, k.a }, { x1, y0, k.r, k.g, k.b, k.a }, { x1, y1, k.r, k.g, k.b, k.a }, { x0, y0, k.r, k.g, k.b, k.a }, { x1, y1, k.r, k.g, k.b, k.a }, { x0, y1, k.r, k.g, k.b, k.a } }; txt->insert(txt->end(), q, q + 6); }
    }
    static Col paint(int i, float a) { const Paint& p = g_paint[i]; return C4(p.r, p.g, p.b, a); }
    // align: 0 left, 1 centre, 2 right. bare: only the fill
    // nothing sits behind the words, so they carry a stroke and a shadow of their own
    void text(float x, float y, const char* s, int sc, Col c, int align = 0, bool dressed = true) {
        const Font& f = font(); int px = dot1(sc), w = run(s); x = floorf(x); y = floorf(y); float room = (align == 1 ? 2 * tmin(x, W - x) : align == 2 ? x : W - x) * S; while (px > 1 && w * px > room) px--;      // too long for the screen: smaller
        float X = x * S, Y = y * S + floorf((7 * sc * S - f.cap * px) * 0.5f); if (align) X -= align == 2 ? (float)(w * px) : f.own ? floorf(w * sc * 0.5f) * S : floorf(w * px * 0.5f);
        Col in = c; if (type.fill >= 0) { float k = tmin(1.0f, tmax(c.r, tmax(c.g, c.b)) * 1.04f); if (k < 0.8f) k *= 0.8f; in = paint(type.fill, c.a); in.r *= k; in.g *= k; in.b *= k; }      // what the game shows darker stays darker
        bool edge = type.stroke >= 0; float e = f.own && edge ? (float)S : 0;
        for (int pass = dressed ? 0 : 2; pass < 3; pass++) { if (pass == 0 ? type.shade < 0 : pass == 1 && !edge) continue; float pen = X;
            for (const char* p = s; *p; p++) { if (*p <= 0) continue; const Letter& g = f.g[(int)*p]; const std::vector<Box>& sil = edge ? g.all : g.fill;
                if (pass == 0) put(sil, pen + type.sx * px, Y + type.sy * px, px, e + type.grow * px, paint(type.shade, c.a), false); else if (pass == 1) put(sil, pen, Y, px, e, paint(type.stroke, c.a), false); else put(g.fill, pen, Y, px, 0, in, f.own); pen += g.adv * px; } }
    }
    void textf(float x, float y, int sc, Col c, int align, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); text(x, y, b, sc, c, align); }
};
