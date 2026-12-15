// ui.h - HUD drawing in internal pixels (top-left origin): boxes, lines, discs and the Drop Zone font.
// Text gets a lit top edge, a darker foot and a hard drop shadow, like a 32-bit era HUD.
#pragma once
#include "base.h"
#include "render.h"
#include "font.h"

struct Col { float r, g, b, a; };
static inline Col C4(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col C3(vec3 v, float a = 1) { return C4(v.x, v.y, v.z, a); }

struct Ui {
    std::vector<UiV>* out; int W, H;
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) {
        UiV v[3] = { { x0, y0, c.r, c.g, c.b, c.a }, { x1, y1, c.r, c.g, c.b, c.a }, { x2, y2, c.r, c.g, c.b, c.a } }; out->insert(out->end(), v, v + 3);
    }
    void quad4(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, Col c) { tri(x0, y0, x1, y1, x2, y2, c); tri(x0, y0, x2, y2, x3, y3, c); }
    void rect(float x, float y, float w, float h, Col c) { quad4(x, y, x + w, y, x + w, y + h, x, y + h, c); }
    void rectV(float x, float y, float w, float h, Col top, Col bot) {
        UiV v[6] = { { x, y, top.r, top.g, top.b, top.a }, { x + w, y, top.r, top.g, top.b, top.a }, { x + w, y + h, bot.r, bot.g, bot.b, bot.a },
                     { x, y, top.r, top.g, top.b, top.a }, { x + w, y + h, bot.r, bot.g, bot.b, bot.a }, { x, y + h, bot.r, bot.g, bot.b, bot.a } };
        out->insert(out->end(), v, v + 6);
    }
    void frame(float x, float y, float w, float h, Col c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y + 1, 1, h - 2, c); rect(x + w - 1, y + 1, 1, h - 2, c); }
    void panel(float x, float y, float w, float h, float a = 0.72f) {
        rectV(x, y, w, h, C4(0.05f, 0.07f, 0.14f, a), C4(0.02f, 0.03f, 0.07f, a));
        frame(x, y, w, h, C4(0.95f, 0.62f, 0.15f, a)); frame(x + 1, y + 1, w - 2, h - 2, C4(0, 0, 0, a * 0.6f));
    }
    void line(float x0, float y0, float x1, float y1, float th, Col c) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * th * 0.5f, ny = dx / l * th * 0.5f;
        quad4(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
    }
    void disc(float cx, float cy, float r, Col c, int seg = 20) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void ringO(float cx, float cy, float r, float th, Col c, int seg = 28) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; line(cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, th, c); } }

    static int glyphW(const Glyph* g) { return (int)strlen(g->rows[0]); }
    int textW(const char* s, int sc) { int w = 0; for (const char* p = s; *p; p++) { const Glyph* g = findGlyph(*p); w += (g ? glyphW(g) : 3) + 1; } return w > 0 ? (w - 1) * sc : 0; }
    // align: 0 left, 1 centre, 2 right
    void text(float x, float y, const char* s, int sc, Col c, int align = 0, bool shadow = true) {
        x = floorf(x); y = floorf(y); if (align == 1) x -= floorf(textW(s, sc) * 0.5f); else if (align == 2) x -= textW(s, sc);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            float px = x + (pass == 0 ? sc : 0), py = y + (pass == 0 ? sc : 0);
            for (const char* p = s; *p; p++) {
                const Glyph* g = findGlyph(*p); if (!g) { px += 4 * sc; continue; } int gw = glyphW(g);
                for (int row = 0; row < 7; row++) {
                    Col k = c; if (pass == 0) k = C4(0.02f, 0.02f, 0.05f, c.a * 0.85f);
                    else if (row < 2) k = C4(c.r * 0.7f + 0.3f, c.g * 0.7f + 0.3f, c.b * 0.7f + 0.3f, c.a);
                    else if (row >= 5) k = C4(c.r * 0.78f, c.g * 0.72f, c.b * 0.7f, c.a);
                    const char* r = g->rows[row]; int run = -1;
                    for (int i = 0; i <= gw; i++) { bool on = i < gw && r[i] == '#'; if (on && run < 0) run = i; if (!on && run >= 0) { rect(px + run * sc, py + row * sc, (i - run) * sc, sc, k); run = -1; } }
                }
                px += (gw + 1) * sc;
            }
        }
    }
    void textf(float x, float y, int sc, Col c, int align, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); text(x, y, b, sc, c, align); }
};
