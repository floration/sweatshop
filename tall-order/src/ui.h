// ui.h - immediate-mode drawing in the style of a 1970s diner menu: cream cards, brown ink, three stripes.
// Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 CREAM = HEX(0xf6ead0), CREAM2 = HEX(0xe8d5ae), INK = HEX(0x3a1c10), DIMC = HEX(0x8a6a4c), RUST = HEX(0xb8461c), ORANGE = HEX(0xe07a22), MUST = HEX(0xe8b03a), OLIVE = HEX(0x6e7a2c);
struct Input { float mx = 0, my = 0, rx = 0, ry = 0; bool ld = false, lh = false, rd = false, rh = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, H = 720, S = 1; bool used = false; int snd = -1;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = false; snd = -1; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void disc(float x, float y, float r, u32 c) { rr(x - r, y - r, r * 2, r * 2, r, c); }
    // y is the top of the capitals; heavy makes the pen fatter (0 to 1)
    float text(float x, float y, const char* s, float sz, u32 c, int al = 0, float heavy = 0) {
        float u = Font::unit(sz), w = fo->width(s, sz); if (al == 1) x -= w / 2; if (al == 2) x -= w; float rng = 2 * Font::RNG * u * S, q[4] = { rng, heavy * rng * 0.16f, 0, 0 };
        for (; *s; s++) { int g = Font::up(*s); if (g != ' ' && fo->adv[g] > 0) { float a = (float)((g - 32) % 16 * Font::CW) / Font::AW, b = (float)((g - 32) / 16 * Font::CH) / Font::AH; quad(x - Font::OX * u, y - Font::OY * u, Font::CW / Font::U * u, Font::CH / Font::U * u, a, b, a + (float)Font::CW / Font::AW, b + (float)Font::CH / Font::AH, c, q, 1); } x += fo->adv[g] * u; } return w;
    }
    float text(float x, float y, const std::string& s, float sz, u32 c, int al = 0, float heavy = 0) { return text(x, y, s.c_str(), sz, c, al, heavy); }
    void shout(float x, float y, const std::string& s, float sz, u32 c, float a = 1) { float o = sz * .05f; text(x + o, y + o * 1.3f, s, sz, withA(INK, a), 1, 1); text(x, y, s, sz, withA(c, a), 1, .6f); }
    float width(const std::string& s, float sz) { return fo->width(s.c_str(), sz); }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    void stripes(float x, float y, float w, float t = 3) { rect(x, y, w, t, RUST); rect(x, y + t * 1.7f, w, t, ORANGE); rect(x, y + t * 3.4f, w, t, MUST); }
    void card(float x, float y, float w, float h) { rr(x + 2, y + 7, w - 4, h, 14, HEX(0x1a0c06, .5f), 16); rr(x, y, w, h, 14, CREAM); rr(x + 7, y + 7, w - 14, h - 14, 9, withA(RUST, .55f), 0, true); }
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 18) { bool hv = hov(x, y, w, h), dn = hv && in->ld; u32 bg = main ? RUST : CREAM2, fg = main ? CREAM : INK; if (hv) bg = cmix(bg, HEX(0xffffff), .18f); float o = dn ? 2.0f : 0; if (!dn) rr(x, y + 3.5f, w, h, h / 2, HEX(0x5a2410, .8f)); rr(x, y + o, w, h, h / 2, bg); text(x + w / 2, y + o + h / 2 - sz * .35f, s, sz, fg, 1); if (hv && in->lh && !used) { used = true; snd = 0; return true; } return false; }
    float slider(float x, float y, float w, float f, int id, int& drag) { rr(x, y + 6, w, 5, 2.5f, withA(DIMC, .5f)); rr(x, y + 6, w * f, 5, 2.5f, ORANGE); disc(x + w * f, y + 8.5f, 8, RUST); if (in->lh && !used && hov(x - 8, y - 4, w + 16, 26)) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
};
