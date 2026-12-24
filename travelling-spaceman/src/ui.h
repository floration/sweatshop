// ui.h - letters, cards and starbursts. All sizes are in 720-line units.
#pragma once
#include "models.h"

static const u32 C_CREAM = rgba(0.985f, 0.945f, 0.85f), C_INK = rgba(0.10f, 0.085f, 0.19f), C_ORANGE = rgba(0.94f, 0.38f, 0.16f), C_TEAL = rgba(0.10f, 0.55f, 0.56f), C_GOLD = rgba(0.98f, 0.76f, 0.30f), C_WHITE = 0xffffffff;
static inline u32 fade(u32 c, float a) { return (c & 0xffffff) | (u32)((c >> 24) * clampf(a, 0, 1) + 0.5f) << 24; }
struct Ui {
    std::vector<UiV>* o = 0; const Font* f = 0; float k = 1, W = 1280;   // k: pixels per unit
    void quad(const float (*p)[2], const float (*t)[2], u32 c, float m, float a, float b, float r) { static const int q[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : q) { UiV v = { p[i][0] * k, p[i][1] * k, t[i][0], t[i][1], c, m, a, b, r }; o->push_back(v); } }
    void box(float x, float y, float w, float h, float r, u32 c) { float p[4][2] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } }, t[4][2] = { { -w / 2, -h / 2 }, { w / 2, -h / 2 }, { w / 2, h / 2 }, { -w / 2, h / 2 } }; quad(p, t, c, 0, w / 2, h / 2, r); }
    void line(float x0, float y0, float x1, float y1, float w, u32 c) { const float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return; const float ux = dx / l, uy = dy / l, a = l / 2 + w / 2, b = w / 2, A = a + 1, B = b + 1, mx = (x0 + x1) / 2, my = (y0 + y1) / 2; static const float s[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } }; float p[4][2], t[4][2]; for (int i = 0; i < 4; i++) { t[i][0] = s[i][0] * A; t[i][1] = s[i][1] * B; p[i][0] = mx + ux * t[i][0] - uy * t[i][1]; p[i][1] = my + uy * t[i][0] + ux * t[i][1]; } quad(p, t, c, 0, a, b, b); }
    // an arrowhead at x, y pointing along ux, uy
    void arrow(float x, float y, float ux, float uy, float s, u32 c) { float p[4][2] = { { x + ux * s, y + uy * s }, { x - ux * s * 0.7f - uy * s * 0.8f, y - uy * s * 0.7f + ux * s * 0.8f }, { x - ux * s * 0.3f, y - uy * s * 0.3f }, { x - ux * s * 0.7f + uy * s * 0.8f, y - uy * s * 0.7f - ux * s * 0.8f } }, t[4][2] = {}; quad(p, t, c, 0, 1e4f, 1e4f, 0); }
    // a leaning card, as on a diner menu
    void card(float x, float y, float w, float h, float lean, u32 c) { float p[4][2] = { { x + lean, y }, { x + w + lean, y }, { x + w, y + h }, { x, y + h } }, t[4][2] = {}; quad(p, t, c, 0, 1e4f, 1e4f, 0); }
    void burst(float x, float y, float r, int points, float inner, float turn, u32 c) { float p[4][2] = { { x - r, y - r }, { x + r, y - r }, { x + r, y + r }, { x - r, y + r } }, t[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } }; quad(p, t, c, 2, (float)points, inner, turn); }
    // s: height of a capital. al: 0 left, 1 center, 2 right
    float text(float x, float y, float s, const char* t, u32 c, int al = 0, float bold = 0) { const float u = s / 8, w = f->width(t, s); if (al) x -= w * (al == 1 ? 0.5f : 1.0f); for (; *t; t++) { const int ch = (u8)*t & 127; if (ch > 32) { const int q = Font::slot(ch), cx = q % Font::COLS * Font::CW, cy = q / Font::COLS * Font::CH; const float a = x - Font::OX * u, b = y - Font::OY * u, ww = Font::CW / Font::U * u, hh = Font::CH / Font::U * u; float p[4][2] = { { a, b }, { a + ww, b }, { a + ww, b + hh }, { a, b + hh } }; const float u0 = cx / (float)Font::AW, v0 = cy / (float)Font::AH, u1 = (cx + Font::CW) / (float)Font::AW, v1 = (cy + Font::CH) / (float)Font::AH; float tt[4][2] = { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 } }; quad(p, tt, c, 1, bold, 0, 0); } x += f->adv[ch] * u; } return w; }
    void shade(float x, float y, float s, const char* t, u32 c, int al = 0, u32 sh = rgba(0.04f, 0.02f, 0.10f, 0.75f)) { text(x + s * 0.10f, y + s * 0.13f, s, t, fade(sh, (c >> 24) / 255.0f), al, 0.05f); text(x, y, s, t, c, al); }
    // breaks lines at w, returns their number
    int wrap(float x, float y, float s, float w, const char* t, u32 c, int al = 0, bool draw = true) { std::string line, word; int n = 0; auto flush = [&] { if (draw) text(x, y + n * s * 1.9f, s, line.c_str(), c, al); n++; line.clear(); }; for (;; t++) { if (*t == ' ' || !*t) { std::string q = line.empty() ? word : line + " " + word; if (f->width(q.c_str(), s) > w && !line.empty()) { flush(); q = word; } line = q; word.clear(); if (!*t) break; } else word += *t; } if (!line.empty()) flush(); return n; }
};
