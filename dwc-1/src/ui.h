// ui.h - immediate-mode drawing in the style of a time card: manila paper, a cut corner, ink stamps.
// Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 PAPER = HEX(0xf2e8cc), PAPER2 = HEX(0xdccfa6), INK = HEX(0x20262a), DIMC = HEX(0x76725e), RED = HEX(0xc42a1c), GREEN = HEX(0x1f6a48), YELLOW = HEX(0xf0c020), WHITE = HEX(0xffffff);
struct Input { float mx = 0, my = 0, rx = 0, ry = 0; bool ld = false, lh = false, rd = false, rh = false, key[256] = {}, hit[256] = {}; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, H = 720, S = 1; bool used = false; int snd = -1;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = false; snd = -1; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void disc(float x, float y, float r, u32 c) { rr(x - r, y - r, r * 2, r * 2, r, c); }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, u32 c) { UiV p[3] = { {ax, ay, 0, 0, c}, {bx, by, 0, 0, c}, {cx, cy, 0, 0, c} }; for (UiV& k : p) { k.q[0] = k.q[1] = 99; k.q[2] = k.q[3] = 0; k.t = 0; v->push_back(k); } }
    // y is the top of the capitals; heavy makes the pen fatter (0 to 1); roll turns the whole line about its middle
    float text(float x, float y, const char* s, float sz, u32 c, int al = 0, float heavy = 0, float roll = 0) {
        float u = Font::unit(sz), w = fo->width(s, sz); if (al == 1) x -= w / 2; if (al == 2) x -= w; float rng = 2 * Font::RNG * u * S, q[4] = { rng, heavy * rng * 0.16f, 0, 0 }, mx = x + w / 2, my = y + sz * .35f, cs = cosf(roll), sn = sinf(roll); size_t from = v->size();
        for (; *s; s++) { int g = Font::up(*s); if (g != ' ' && fo->adv[g] > 0) { float a = (float)((g - 32) % 16 * Font::CW) / Font::AW, b = (float)((g - 32) / 16 * Font::CH) / Font::AH; quad(x - Font::OX * u, y - Font::OY * u, Font::CW / Font::U * u, Font::CH / Font::U * u, a, b, a + (float)Font::CW / Font::AW, b + (float)Font::CH / Font::AH, c, q, 1); } x += fo->adv[g] * u; }
        if (roll != 0) for (size_t i = from; i < v->size(); i++) { UiV& k = (*v)[i]; float X = k.x - mx, Y = k.y - my; k.x = mx + X * cs - Y * sn; k.y = my + X * sn + Y * cs; } return w;
    }
    float text(float x, float y, const std::string& s, float sz, u32 c, int al = 0, float heavy = 0, float roll = 0) { return text(x, y, s.c_str(), sz, c, al, heavy, roll); }
    void shout(float x, float y, const std::string& s, float sz, u32 c, float a = 1, float roll = 0) { float o = sz * .05f; text(x + o, y + o * 1.3f, s, sz, withA(INK, a * .9f), 1, 1.5f, roll); text(x, y, s, sz, withA(c, a), 1, .6f, roll); }
    float width(const std::string& s, float sz) { return fo->width(s.c_str(), sz); }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    // a time card: shadow, paper, one corner cut off, a row of punched slots down the edge if wanted
    void card(float x, float y, float w, float h, bool slots = false) { const float k = 20; rr(x + 1, y + 6, w - 2, h - 2, 3, HEX(0x0a0e0c, .45f), 14); rect(x, y + k, w, h - k, PAPER); rect(x, y, w - k, k + .5f, PAPER); tri(x + w - k, y, x + w, y + k, x + w - k, y + k, PAPER); rect(x, y + h - 3, w, 3, PAPER2); if (slots) for (float q = y + 34; q < y + h - 16; q += 17) rr(x + w - 13, q, 5, 9, 1, HEX(0x181c1a, .82f)); }
    void rule(float x, float y, float w, u32 c = PAPER2) { rect(x, y, w, 1.5f, c); }
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 18) { bool hv = hov(x, y, w, h), dn = hv && in->ld; u32 bg = main ? RED : INK, fg = PAPER; if (hv) bg = cmix(bg, WHITE, .16f); float o = dn ? 2.5f : 0; if (!dn) rr(x, y + 3.5f, w, h, 3, HEX(0x0c0f0e, .7f)); rr(x, y + o, w, h, 3, bg); text(x + w / 2, y + o + h / 2 - sz * .35f, s, sz, fg, 1); if (hv && in->lh && !used) { used = true; snd = 0; return true; } return false; }
    float slider(float x, float y, float w, float f, int id, int& drag) { rr(x, y + 6, w, 5, 1, withA(DIMC, .5f)); rr(x, y + 6, w * f, 5, 1, INK); rr(x + w * f - 5, y - 1, 10, 19, 2, RED); if (in->lh && !used && hov(x - 8, y - 4, w + 16, 26)) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
    // a rubber stamp: a frame and a word, a little crooked
    void stamp(float cx, float cy, const std::string& s, float sz, u32 c, float roll, float k = 1) { text(cx, cy - sz * .35f * k, s, sz * k, c, 1, 1.0f, roll); float w = width(s, sz * k) / 2 + sz * .30f * k, h = sz * .62f * k, t = sz * .06f * k, cs = cosf(roll), sn = sinf(roll); auto P = [&](float X, float Y, float& ox, float& oy) { ox = cx + X * cs - Y * sn; oy = cy + X * sn + Y * cs; }; auto bar = [&](float x0, float y0, float x1, float y1) { float a[8]; P(x0, y0, a[0], a[1]); P(x1, y0, a[2], a[3]); P(x1, y1, a[4], a[5]); P(x0, y1, a[6], a[7]); tri(a[0], a[1], a[2], a[3], a[4], a[5], c); tri(a[0], a[1], a[4], a[5], a[6], a[7], c); }; bar(-w, -h, w, -h + t); bar(-w, h - t, w, h); bar(-w, -h, -w + t, h); bar(w - t, -h, w, h); }
};
