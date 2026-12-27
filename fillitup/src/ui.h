// ui.h - immediate-mode drawing in the style of a till receipt: white slips with a torn edge, black ink, supermarket red and yellow.
// Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 PAPER = HEX(0xfbfaf4), PAPER2 = HEX(0xecebe2), INK = HEX(0x24262b), DIMC = HEX(0x74767a), RED = HEX(0xd0342c), GREEN = HEX(0x2c8a4a), YEL = HEX(0xffd83a), LINEC = HEX(0xc9c8be);
struct Input { float mx = 0, my = 0, dx = 0, dy = 0; bool ld = false, lh = false, rd = false, rh = false, ru = false, md = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, H = 720, S = 1, cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0; bool over = false, used = false; std::string tip; int snd = -1; float time = 0;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; over = used = false; tip.clear(); snd = -1; noClip(); }
    void noClip() { cx0 = cy0 = -99; cx1 = W + 99; cy1 = H + 99; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) {
        float a = tmax(x, cx0), b = tmax(y, cy0), d = tmin(x + w, cx1), e = tmin(y + h, cy1); if (d <= a || e <= b || !(c >> 24)) return; float U0 = lerpf(u0, u1, (a - x) / w), U1 = lerpf(u0, u1, (d - x) / w), V0 = lerpf(v0, v1, (b - y) / h), V1 = lerpf(v0, v1, (e - y) / h);
        UiV p[4] = { {a, b, U0, V0, c}, {d, b, U1, V0, c}, {d, e, U1, V1, c}, {a, e, U0, V1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } v->push_back(p[0]); v->push_back(p[1]); v->push_back(p[2]); v->push_back(p[0]); v->push_back(p[2]); v->push_back(p[3]);
    }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) { UiV p[3] = { {x0, y0, 0, 0, c}, {x1, y1, 0, 0, c}, {x2, y2, 0, 0, c} }; for (UiV& k : p) { k.q[0] = k.q[1] = 99; k.q[2] = k.q[3] = 0; k.t = 0; v->push_back(k); } }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void thumb(int m, float x, float y, float s, u32 c = ~0u) { float u = (float)(m % Renderer::TCOL * Renderer::TC) / Renderer::TW, w = (float)(m / Renderer::TCOL * Renderer::TC) / Renderer::TH, e = 1.0f / Renderer::TW, q[4] = { 0, 0, 0, 0 }; quad(x, y, s, s, u + e, w + e, u + (float)Renderer::TC / Renderer::TW - e, w + (float)Renderer::TC / Renderer::TH - e, c, q, 2); }
    // y is the top of the capitals
    float text(float x, float y, const char* s, float sz, u32 c, int al = 0) {
        float u = Font::unit(sz), w = fo->width(s, sz); if (al == 1) x -= w / 2; if (al == 2) x -= w; float q[4] = { 2 * Font::RNG * u * S, sz * S < 19 ? 0.10f : 0.0f, 0, 0 };
        for (; *s; s++) { int g = (u8)*s & 127; if (g != ' ' && fo->adv[g] > 0) { float a = (float)((g - 32) % 16 * Font::CW) / Font::AW, b = (float)((g - 32) / 16 * Font::CH) / Font::AH; quad(x - Font::OX * u, y - Font::OY * u, Font::CW / Font::U * u, Font::CH / Font::U * u, a, b, a + (float)Font::CW / Font::AW, b + (float)Font::CH / Font::AH, c, q, 1); } x += fo->adv[g] * u; } return w;
    }
    float text(float x, float y, const std::string& s, float sz, u32 c, int al = 0) { return text(x, y, s.c_str(), sz, c, al); }
    float width(const std::string& s, float sz) { return fo->width(s.c_str(), sz); }
    void textFit(float x, float y, const std::string& s, float sz, u32 c, float w, int al = 0) { float k = width(s, sz); if (k > w) { float n = sz * w / k; y += (sz - n) * 0.35f; sz = n; } text(x, y, s, sz, c, al); }
    float wrap(float x, float y, float w, const std::string& s, float sz, u32 c, bool dry = false, int al = 0) {
        std::string ln, wd; float yy = 0, lh = sz * 1.25f; auto fl = [&]() { if (!dry) text(al ? x + w / 2 : x, y + yy, ln, sz, c, al); yy += lh; ln.clear(); }; for (size_t i = 0; i <= s.size(); i++) { char k = i < s.size() ? s[i] : 0; if (k == ' ' || k == 0 || k == '\n') { std::string t = ln.empty() ? wd : ln + " " + wd; if (width(t, sz) > w && !ln.empty()) { fl(); ln = wd; } else ln = t; wd.clear(); if (k == '\n') fl(); } else wd += k; } if (!ln.empty()) fl(); return yy;
    }
    bool hov(float x, float y, float w, float h) const { float a = in->mx, b = in->my; return a >= x && b >= y && a < x + w && b < y + h && a >= cx0 && b >= cy0 && a < cx1 && b < cy1; }
    bool click(float x, float y, float w, float h) { if (in->lh && !used && hov(x, y, w, h)) { used = true; return true; } return false; }
    // a slip of receipt paper, torn off at the bottom (and at the top if it hangs free)
    void slip(float x, float y, float w, float h, bool top = false) { rr(x + 3, y + 6, w - 6, h, 4, HEX(0x101418, 0.42f), 14); rect(x, y, w, h, PAPER); int n = (int)(w / 9); float s = w / n; for (int i = 0; i < n; i++) { tri(x + i * s, y + h - 0.5f, x + (i + 1) * s, y + h - 0.5f, x + (i + 0.5f) * s, y + h + 5, PAPER); if (top) tri(x + i * s, y + 0.5f, x + (i + 1) * s, y + 0.5f, x + (i + 0.5f) * s, y - 5, PAPER); } if (hov(x, y, w, h + 5)) over = true; }
    void dash(float x, float y, float w) { for (float a = 0; a < w - 3; a += 8) rect(x + a, y, tmin(5.0f, w - a), 1.4f, LINEC); }
    // style 0 plain, 1 red, 2 selected, 3 yellow price tag
    bool btn(float x, float y, float w, float h, const std::string& s, bool on = true, int st = 0, float sz = 15) {
        bool hv = hov(x, y, w, h), dn = hv && in->ld && on; u32 bg = st == 1 ? RED : st == 2 ? INK : st == 3 ? YEL : PAPER2, fg = st == 1 || st == 2 ? PAPER : INK; if (!on) { bg = HEX(0xdfded6); fg = HEX(0xa2a29c); } else if (hv) bg = cmix(bg, HEX(0xffffff), st == 1 || st == 2 ? 0.16f : 0.55f);
        if (on && !dn) rr(x, y + 3, w, h, 5, HEX(0x101418, 0.35f)); float o = dn ? 2.0f : 0; rr(x, y + o, w, h, 5, bg); if (st == 0) rr(x, y + o, w, h, 5, LINEC, 0, true); textFit(x + w / 2, y + o + h / 2 - sz * 0.35f, s, sz, fg, w - 12, 1); if (hv) over = true;
        if (hv && in->lh && !used) { used = true; snd = on ? 0 : 1; return on; } return false;
    }
    float slider(float x, float y, float w, float f, int id, int& drag) { rr(x, y + 6, w, 4, 2, LINEC); rr(x, y + 6, w * f, 4, 2, RED); rr(x + w * f - 7, y + 1, 14, 14, 7, INK); if (in->lh && !used && hov(x - 8, y - 4, w + 16, 24)) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
};
