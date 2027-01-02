// ui.h - immediate-mode drawing. Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 PAPER = HEX(0xf0ebdc), INK = HEX(0x1b1e20), DIMC = HEX(0x9aa09c), RED = HEX(0xe0452e), AMBER = HEX(0xf0a62a), WHITE = HEX(0xffffff), GREEN = HEX(0x7cc46a);
struct Input { float mx = 0, my = 0, rx = 0, ry = 0, wheel = 0; bool ld = false, lh = false, rd = false, rh = false, key[256] = {}, hit[256] = {}; void used() { rx = ry = wheel = 0; lh = rh = false; memset(hit, 0, sizeof hit); } };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, H = 720, S = 1; bool used = false;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = false; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void disc(float x, float y, float r, u32 c, bool line = false) { rr(x - r, y - r, r * 2, r * 2, r, c, 0, line); }
    float text(float x, float y, const char* s, float sz, u32 c, int al = 0, float heavy = 0) {   // y is the top of the capitals
        float u = Font::unit(sz), w = fo->width(s, sz); if (al == 1) x -= w / 2; if (al == 2) x -= w; float rng = 2 * Font::RNG * u * S, q[4] = { rng, heavy * rng * 0.16f, 0, 0 };
        for (; *s; s++) { int g = Font::up(*s); if (g != ' ' && fo->adv[g] > 0) { float a = (float)((g - 32) % 16 * Font::CW) / Font::AW, b = (float)((g - 32) / 16 * Font::CH) / Font::AH; quad(x - Font::OX * u, y - Font::OY * u, Font::CW / Font::U * u, Font::CH / Font::U * u, a, b, a + (float)Font::CW / Font::AW, b + (float)Font::CH / Font::AH, c, q, 1); } x += fo->adv[g] * u; } return w;
    }
    float text(float x, float y, const std::string& s, float sz, u32 c, int al = 0, float heavy = 0) { return text(x, y, s.c_str(), sz, c, al, heavy); }
    float over(float x, float y, const std::string& s, float sz, u32 c, int al = 0, float a = 1) { text(x, y + sz * .06f, s, sz, HEX(0x000000, .55f * a), al, 2.2f); return text(x, y, s, sz, withA(c, a), al, .5f); }   // straight on the picture
    float width(const std::string& s, float sz) { return fo->width(s.c_str(), sz); }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    void card(float x, float y, float w, float h) { rr(x + 2, y + 8, w - 4, h - 2, 5, HEX(0x000000, .5f), 18); rr(x, y, w, h, 5, PAPER); rr(x + 7, y + 7, w - 14, h - 14, 3, HEX(0x1b1e20, .8f), 0, true); }
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 18) { bool hv = hov(x, y, w, h); u32 bg = main ? INK : HEX(0xd9d2be); if (hv) bg = main ? HEX(0x3a4044) : WHITE; rr(x, y, w, h, 4, bg); text(x + w / 2, y + h / 2 - sz * .35f, s, sz, main ? PAPER : INK, 1, .4f); if (hv && in->lh && !used) { used = true; return true; } return false; }
    float slider(float x, float y, float w, float f, int id, int& drag) { rr(x, y + 6, w, 4, 2, HEX(0x1b1e20, .25f)); rr(x, y + 6, w * f, 4, 2, INK); disc(x + w * f, y + 8, 8, INK); if (in->lh && !used && hov(x - 10, y - 4, w + 20, 26)) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
};
