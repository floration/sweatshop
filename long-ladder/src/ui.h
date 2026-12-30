// ui.h - immediate-mode drawing: paper signs with dark ink, like the notices nailed up round the town.
// Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 PAPER = HEX(0xfbf3df), PAPER2 = HEX(0xeadcb8), INK = HEX(0x23323f), DIMC = HEX(0x6c7680), SUNNY = HEX(0xf4b92e), REDC = HEX(0xdc3d2a), BLUEC = HEX(0x2b63b8), GREENC = HEX(0x4f9a4a);
struct Input { float mx = 0, my = 0; bool ld = false, lh = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, S = 1; bool used = false, clicked = false;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = clicked = false; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void disc(float x, float y, float r, u32 c) { rr(x - r, y - r, r * 2, r * 2, r, c); }
    // y is the top of the capitals; heavy makes the pen fatter (0 to 1)
    float text(float x, float y, const std::string& str, float sz, u32 c, int al = 0, float heavy = 0) {
        const char* s = str.c_str(); float u = Font::unit(sz), w = fo->width(s, sz); if (al == 1) x -= w / 2; if (al == 2) x -= w; float rng = 2 * Font::RNG * u * S, q[4] = { rng, heavy * rng * 0.16f, 0, 0 };
        for (; *s; s++) { int g = Font::up(*s); if (g != ' ' && fo->adv[g] > 0) { float a = (float)((g - 32) % 16 * Font::CW) / Font::AW, b = (float)((g - 32) / 16 * Font::CH) / Font::AH; quad(x - Font::OX * u, y - Font::OY * u, Font::CW / Font::U * u, Font::CH / Font::U * u, a, b, a + (float)Font::CW / Font::AW, b + (float)Font::CH / Font::AH, c, q, 1); } x += fo->adv[g] * u; } return w;
    }
    void lit(float x, float y, const std::string& s, float sz, u32 c, int al = 0, float a = 1) { float o = tmax(1.0f, sz * .07f); text(x + o, y + o, s, sz, withA(INK, .75f * a), al, .9f); text(x, y, s, sz, withA(c, a), al, .5f); }
    float width(const std::string& s, float sz) { return fo->width(s.c_str(), sz); }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    void card(float x, float y, float w, float h, float a = 1) { rr(x + 3, y + 8, w - 6, h, 12, HEX(0x14202a, .40f * a), 16); rr(x, y, w, h, 10, withA(PAPER, a)); }
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 18) { bool hv = hov(x, y, w, h), dn = hv && in->ld; u32 bg = main ? SUNNY : PAPER2; if (hv) bg = cmix(bg, HEX(0xffffff), .35f); float o = dn ? 2.5f : 0; if (!dn) rr(x, y + 3.5f, w, h, 8, main ? HEX(0xb8801a) : HEX(0xb9a67c)); rr(x, y + o, w, h, 8, bg); text(x + w / 2, y + o + h / 2 - sz * .35f, s, sz, INK, 1, .3f); if (hv && in->lh && !used) { used = clicked = true; return true; } return false; }
    float slider(float x, float y, float w, float f, int id, int& drag) { rr(x, y + 6, w, 5, 2.5f, withA(DIMC, .4f)); rr(x, y + 6, w * f, 5, 2.5f, SUNNY); disc(x + w * f, y + 8.5f, 8, INK); if (in->lh && !used && hov(x - 8, y - 4, w + 16, 26)) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
    // a key cap with its letter
    float cap(float x, float y, const std::string& s, float a = 1, bool hot = false) { float w = tmax(26.0f, width(s, 14) + 16); rr(x, y + 2.5f, w, 26, 6, withA(INK, .55f * a)); rr(x, y, w, 26, 6, withA(hot ? SUNNY : PAPER, a)); text(x + w / 2, y + 8, s, 14, withA(INK, a), 1, .4f); return w; }
    // a ladder lying in the page, red at the right end, blue at the left
    void ladder(float x, float y, float w, float h, int rungs) { float t = h * .16f; for (int k = 0; k < rungs; k++) { float X = x + w * (k + .5f) / rungs; rect(X - t * .4f, y + t * .5f, t * .8f, h - t, HEX(0xe6b878)); } for (int s = 0; s < 2; s++) { float Y = s ? y + h - t : y; rr(x, Y, w, t, t * .3f, HEX(0xd9a05c)); rr(x, Y, w * .06f, t, t * .3f, BLUEC); rr(x + w * .94f, Y, w * .06f, t, t * .3f, REDC); } }
};
