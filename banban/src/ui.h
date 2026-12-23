// ui.h - letters, boxes and slanted plates. All sizes are in 720-line units.
#pragma once
#include "game.h"

struct Ui {
    std::vector<UiV>* o; float k = 1, W = 1280;   // k: pixels per unit
    void tri4(const float (*p)[2], const float (*t)[2], const u32* c, float m, float a, float b, float r) { static const int q[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : q) { UiV v = { p[i][0] * k, p[i][1] * k, t[i][0], t[i][1], c[i], m, a, b, r }; o->push_back(v); } }
    void box(float x, float y, float w, float h, float r, u32 c0, u32 c1) { float p[4][2] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } }, t[4][2] = { { -w / 2, -h / 2 }, { w / 2, -h / 2 }, { w / 2, h / 2 }, { -w / 2, h / 2 } }; u32 c[4] = { c0, c0, c1, c1 }; tri4(p, t, c, 0, w / 2, h / 2, r); }
    void plate(float x, float y, float w, float h, float slant, u32 c0, u32 c1) { float p[4][2] = { { x + slant, y }, { x + w + slant, y }, { x + w, y + h }, { x, y + h } }, t[4][2] = {}; u32 c[4] = { c0, c0, c1, c1 }; tri4(p, t, c, 0, 1e4f, 1e4f, 0); }
    void tile(float x, float y, float w, float h, int layer, u32 col) { float p[4][2] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } }, t[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }; u32 c[4] = { col, col, col, col }; tri4(p, t, c, 2, (float)layer, 0, 0); }
    static float width(int f, float s, const char* t) { float w = 0; for (; *t; t++) if (*t >= 32 && *t < 127) w += g_gl[f][*t - 32].adv; return w * s; }
    void raw(int f, float x, float y, float s, const char* t, u32 c) { for (; *t; t++) { if (*t < 32 || *t > 126) continue; const Glyph& g = g_gl[f][*t - 32]; if (g.w > 0) { float a = x + g.x * s, b = y + g.y * s; float p[4][2] = { { a, b }, { a + g.w * s, b }, { a + g.w * s, b + g.h * s }, { a, b + g.h * s } }, u[4][2] = { { g.u0, g.v0 }, { g.u1, g.v0 }, { g.u1, g.v1 }, { g.u0, g.v1 } }; u32 cc[4] = { c, c, c, c }; tri4(p, u, cc, 1, 0, 0, 0); } x += g.adv * s; } }
    // al: 0 left, 1 center, 2 right
    void text(int f, float x, float y, float s, const char* t, u32 c, int al = 0, bool shadow = true) { if (al) x -= width(f, s, t) * (al == 1 ? 0.5f : 1.0f); if (shadow) { float d = tmax(1.5f, s * 0.055f); raw(f, x + d, y + d, s, t, (c >> 25) << 24 | 0x2a1020); } raw(f, x, y, s, t, c); }
    int wrap(int f, float x, float y, float s, float w, const char* t, u32 c, bool draw = true) { std::string line, word; int n = 0; auto flush = [&]() { if (draw) text(f, x, y + n * s * 1.25f, s, line.c_str(), c, 1); n++; line.clear(); }; for (;; t++) { if (*t == ' ' || !*t) { std::string q = line.empty() ? word : line + " " + word; if (width(f, s, q.c_str()) > w && !line.empty()) { flush(); q = word; } line = q; word.clear(); if (!*t) break; } else word += *t; } if (!line.empty()) flush(); return n; }
    void check(float x, float y, float s, u32 c) { float p[4][2] = { { x, y + s * 0.5f }, { x + s * 0.18f, y + s * 0.34f }, { x + s * 0.44f, y + s * 0.62f }, { x + s * 0.38f, y + s * 0.92f } }, t[4][2] = {}; u32 cc[4] = { c, c, c, c }; tri4(p, t, cc, 0, 1e4f, 1e4f, 0); float q[4][2] = { { x + s * 0.44f, y + s * 0.62f }, { x + s * 0.86f, y + s * 0.10f }, { x + s, y + s * 0.26f }, { x + s * 0.38f, y + s * 0.92f } }; tri4(q, t, cc, 0, 1e4f, 1e4f, 0); }
    void gem(float x, float y, float s, u32 a, u32 b) { float p[4][2] = { { x + s / 2, y }, { x + s, y + s / 2 }, { x + s / 2, y + s }, { x, y + s / 2 } }, t[4][2] = {}; u32 c[4] = { a, b, b, a }; tri4(p, t, c, 0, 1e4f, 1e4f, 0); }
};
