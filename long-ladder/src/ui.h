// ui.h - immediate-mode drawing in OPERAND's manner: dark slate panels with two corners cut off, amber for what is lit.
// Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 INK = HEX(0xf2eddE), DIMC = HEX(0xa8a89e), AMB = HEX(0xffb833), BADC = HEX(0xff5c3d), GOODC = HEX(0x73eb80), PANEL = HEX(0x0b0e11, .88f), LINEC = HEX(0xf2e6bf, .22f), SLOT = HEX(0x212528, .92f);
struct Input { float mx = 0, my = 0; bool ld = false, lh = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, S = 1; bool used = false, clicked = false;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = clicked = false; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void panel(float x, float y, float w, float h, float a = 1, float cut = 9) { float q[4] = { w / 2, h / 2, cut, tmax(1.0f, 1 / S) }; quad(x - 1, y - 1, w + 2, h + 2, -w / 2 - 1, -h / 2 - 1, w / 2 + 1, h / 2 + 1, withA(PANEL, .88f * a), q, 6); }
    // y is the top of the capitals. The face follows from the size unless one is asked for: 0 Warroom, 1 Tactician bold, 2 regular
    float put(float x, float y, const char* s, float sz, u32 c, int f) {
        float u = fo->unit(sz, f), base = y + fo->cap[f] * u, q[4] = { 2 * Font::RNG * u * S, 0, 0, 0 }, x0 = x; for (; *s; s++) { const Font::G& g = fo->g[f][Font::up(f, *s)]; if (g.w) quad(x + g.ox * u, base - g.oy * u, g.w * u, g.h * u, g.x / (float)Font::AW, g.y / (float)Font::AH, (g.x + g.w) / (float)Font::AW, (g.y + g.h) / (float)Font::AH, c, q, 1); x += g.adv * u; } return x - x0;
    }
    float text(float x, float y, const std::string& str, float sz, u32 c, int al = 0, int face = -1) {
        int f = face < 0 ? Font::faceOf(sz) : face; float w = fo->width(str.c_str(), sz, f), d = tmax(1.0f, tmin(2.0f, sz * .05f)); if (al == 1) x -= w / 2; if (al == 2) x -= w; put(x + d, y + d, str.c_str(), sz, HEX(0, .65f * (c >> 24) / 255.0f), f); put(x, y, str.c_str(), sz, c, f); return w;
    }
    float width(const std::string& s, float sz, int face = -1) { return fo->width(s.c_str(), sz, face); }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    // the bare slot of a button or a row in a list
    void slot(float x, float y, float w, float h, bool hot, bool lit, bool bar = true) { rect(x, y, w, h, hot ? HEX(0x4d4021, .95f) : lit ? HEX(0x3d331a, .95f) : SLOT); float e = tmax(1.0f, .67f); rect(x, y, w, e, hot || lit ? withA(AMB, .55f) : LINEC); rect(x, y + h - e, w, e, HEX(0, .45f)); if (bar) rect(x, y, hot ? 5.f : 3.f, h, hot || lit ? AMB : LINEC); }
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 18, bool left = false) { bool hv = hov(x, y, w, h); slot(x, y, w, h, hv, main); text(left ? x + (hv ? 20 : 16) : x + w / 2, y + h / 2 - sz * .35f, s, sz, hv || main ? AMB : INK, left ? 0 : 1, 1); if (hv && in->lh && !used) { used = clicked = true; return true; } return false; }
    float slider(float x, float y, float w, float f, int id, int& drag) { bool hv = hov(x - 8, y - 4, w + 16, 26); rect(x, y + 7.5f, w, 3, LINEC); rect(x, y + 7.5f, w * f, 3, AMB); rect(x + w * f - 3.5f, y + 1, 7, 16, hv || drag == id ? AMB : INK); if (in->lh && !used && hv) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
    float capW(const std::string& s) { return tmax(24.0f, width(s, 14, 1) + 14); }
    float cap(float x, float y, const std::string& s, bool hot = false) { float w = capW(s); rect(x, y, w, 24, HEX(0x3a4045)); slot(x, y, w, 24, false, hot, false); if (!hot) rect(x, y, w, 24, HEX(0x50585e, .55f)); text(x + w / 2, y + 7.1f, s, 14, hot ? AMB : INK, 1, 1); return w; }   // a key with its letter
};
