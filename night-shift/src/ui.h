// ui.h - immediate-mode drawing: dark panels with round corners and one warm accent. Laid out on a screen 720 units tall, drawn at the window's own size.
#pragma once
#include "render.h"

static const u32 INK = HEX(0xe9e2d2), DIMC = HEX(0x94a0a3), AMB = HEX(0xffb04a), BADC = HEX(0xff6a4a), GOODC = HEX(0x9fdc7c), PANEL = HEX(0x10171b, .93f), SLOT = HEX(0x1d282d, .95f);
static const u32 JOBC[4] = { HEX(0xffb04a), HEX(0xa9dc4e), HEX(0x6cc4ff), HEX(0xf2f4ff) };   // warehouse, gas, cable, elevators
struct Input { float mx = 0, my = 0; bool ld = false, lh = false, rd = false, rh = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, S = 1; bool used = false, clicked = false, over = false;   // over: the mouse is on a panel, so not on the city
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = clicked = over = false; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void shape(float x, float y, float w, float h, u32 c, float a, float b, float cc, float d, u32 t, float p = 1) { float q[4] = { a, b, cc, d }; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, t); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { shape(x, y, w, h, c, w / 2, h / 2, r, soft, line ? 4 : 0, soft > 0 ? soft : 1); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void sign(float x, float y, float r, int job, u32 c) { shape(x - r, y - r, 2 * r, 2 * r, c, r, (float)job, 0, 0, 3, r * .2f); }   // the sign of a job, centered
    void panel(float x, float y, float w, float h, float a = 1, float r = 12) { rr(x, y + 4, w, h, r, HEX(0, .45f * a), 18); shape(x, y, w, h, withA(PANEL, .94f * a), w / 2, h / 2, r, tmax(1.0f, 1 / S), 6); if (a > .5f && hov(x, y, w, h)) over = true; }
    float put(float x, float y, const char* s, float sz, u32 c, int f, u32 ty = 1) {   // y is the top of the capitals
        float u = fo->unit(sz, f), base = y + fo->cap[f] * u, q[4] = { 2 * Font::RNG * u * S, 0, 0, 0 }, x0 = x; for (; *s; s++) { const Font::G& g = fo->g[f][Font::up(f, *s)]; if (g.w) quad(x + g.ox * u, base - g.oy * u, g.w * u, g.h * u, g.x / (float)Font::AW, g.y / (float)Font::AH, (g.x + g.w) / (float)Font::AW, (g.y + g.h) / (float)Font::AH, c, q, ty); x += g.adv * u; } return x - x0;
    }
    float text(float x, float y, const std::string& str, float sz, u32 c, int al = 0, int face = -1) { int f = face < 0 ? Font::faceOf(sz) : face; float w = fo->width(str.c_str(), sz, f); if (al == 1) x -= w / 2; if (al == 2) x -= w; put(x, y, str.c_str(), sz, c, f); return w; }
    float neon(float x, float y, const char* s, float sz, u32 c, u32 core, float on = 1) { put(x, y, s, sz, withA(c, .55f * on), 0, 2); put(x, y, s, sz, cmix(HEX(0x3a3128), c, on), 0); return put(x, y, s, sz, withA(core, .85f * on), 2); }
    float width(const std::string& s, float sz, int face = -1) { return fo->width(s.c_str(), sz, face); }
    // text in lines no wider than w. Returns the height; only measures it if draw is false
    float para(float x, float y, float w, const std::string& s, float sz, u32 c, bool draw = true, float gap = 1.42f) {
        std::string line, word; float h = 0; auto flush = [&]() { if (line.empty()) return; if (draw) text(x, y + h, line, sz, c); h += sz * gap; line.clear(); }; for (size_t i = 0; i <= s.size(); i++) { char k = i < s.size() ? s[i] : ' '; if (k != ' ' && k != '\n') { word += k; continue; } if (!word.empty()) { std::string t = line.empty() ? word : line + " " + word; if (width(t, sz) > w) { flush(); line = word; } else line = t; word.clear(); } if (k == '\n') flush(); } flush(); return h;
    }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 17, bool on = true) {
        bool hv = on && hov(x, y, w, h); if (hv) over = true; rr(x, y, w, h, 8, main ? hv ? HEX(0xffc474) : AMB : hv ? HEX(0x33444b) : SLOT); if (!main) rr(x, y, w, h, 8, withA(INK, hv ? .30f : .12f), 0, true); text(x + w / 2, y + h / 2 - sz * .35f, s, sz, main ? HEX(0x1a1208) : on ? INK : withA(DIMC, .45f), 1, 1); if (hv && in->lh && !used) { used = clicked = true; return true; } return false;
    }
    float slider(float x, float y, float w, float f, int id, int& drag) { bool hv = hov(x - 8, y - 4, w + 16, 26); if (hv) over = true; rr(x, y + 6.5f, w, 5, 2.5f, HEX(0x33444b)); rr(x, y + 6.5f, tmax(5.0f, w * f), 5, 2.5f, AMB); rr(x + w * f - 8, y + 1, 16, 16, 8, hv || drag == id ? HEX(0xffd79a) : INK); if (in->lh && !used && hv) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
};
