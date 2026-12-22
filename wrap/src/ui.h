// ui.h - immediate-mode drawing in the style of printed museum labels: ivory card, ink, burgundy, a little brass.
// Everything is laid out on a screen 720 units tall and drawn at the window's own resolution.
#pragma once
#include "render.h"

static const u32 PAPER = HEX(0xf4eedf), PAPER2 = HEX(0xe9dfca), INK = HEX(0x2b2320), DIMC = HEX(0x7d6f5f), RED = HEX(0x8c2b38), GREEN = HEX(0x3b7049), BRASSC = HEX(0xb08a45);
struct Input { float mx = 0, my = 0, dx = 0, dy = 0; bool ld = false, lh = false, rd = false, rh = false, md = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, H = 720, S = 1, cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0; bool over = false, used = false; std::string tip; int snd = -1; float time = 0;
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; over = used = false; tip.clear(); snd = -1; noClip(); }
    void noClip() { cx0 = cy0 = -99; cx1 = W + 99; cy1 = H + 99; }
    void clip(float x, float y, float w, float h) { cx0 = x; cy0 = y; cx1 = x + w; cy1 = y + h; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) {
        float a = tmax(x, cx0), b = tmax(y, cy0), d = tmin(x + w, cx1), e = tmin(y + h, cy1); if (d <= a || e <= b || !(c >> 24)) return; float U0 = lerpf(u0, u1, (a - x) / w), U1 = lerpf(u0, u1, (d - x) / w), V0 = lerpf(v0, v1, (b - y) / h), V1 = lerpf(v0, v1, (e - y) / h);
        UiV p[4] = { {a, b, U0, V0, c}, {d, b, U1, V0, c}, {d, e, U1, V1, c}, {a, e, U0, V1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } v->push_back(p[0]); v->push_back(p[1]); v->push_back(p[2]); v->push_back(p[0]); v->push_back(p[2]); v->push_back(p[3]);
    }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { float q[4] = { w / 2, h / 2, r, soft }, p = soft > 0 ? soft : 1; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, line ? 4 : 0); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void star(float x, float y, float r, u32 c, float fill = 1) { float q[4] = { r, lerpf(-r, r, fill), 0, 0 }; quad(x - r - 1, y - r - 1, 2 * r + 2, 2 * r + 2, -r - 1, -r - 1, r + 1, r + 1, c, q, 5); }
    void stars(float x, float y, float r, float n) { for (int i = 0; i < 5; i++) star(x + r + i * r * 2.15f, y + r, r, HEX(0xc9962e), clampf(n - i, 0, 1)); }
    void thumb(int m, float x, float y, float s, u32 c = ~0u, bool sil = false) { float u = (float)(m % Renderer::TCOL * Renderer::TC) / Renderer::TW, w = (float)(m / Renderer::TCOL * Renderer::TC) / Renderer::TH, e = 1.0f / Renderer::TW, q[4] = { sil ? 1.f : 0.f, 0, 0, 0 }; quad(x, y, s, s, u + e, w + e, u + (float)Renderer::TC / Renderer::TW - e, w + (float)Renderer::TC / Renderer::TH - e, c, q, 2); }
    void liveImg(float x, float y, float s) { float q[4] = {}; quad(x, y, s, s, 0, 0, 1, 1, ~0u, q, 3); }

    // y is the top of the capitals
    float text(float x, float y, const char* s, float sz, u32 c, int al = 0) {
        float u = Font::unit(sz), w = fo->width(s, sz); if (al == 1) x -= w / 2; if (al == 2) x -= w; float q[4] = { 2 * Font::RNG * u * S, sz * S < 19 ? 0.16f : 0.04f, 0, 0 };
        for (; *s; s++) { int g = (u8)*s & 127; if (g != ' ' && fo->adv[g] > 0) { float a = (float)((g - 32) % 16 * Font::CW) / Font::AW, b = (float)((g - 32) / 16 * Font::CH) / Font::AH; quad(x - Font::OX * u, y - Font::OY * u, Font::CW / Font::U * u, Font::CH / Font::U * u, a, b, a + (float)Font::CW / Font::AW, b + (float)Font::CH / Font::AH, c, q, 1); } x += fo->adv[g] * u; } return w;
    }
    float text(float x, float y, const std::string& s, float sz, u32 c, int al = 0) { return text(x, y, s.c_str(), sz, c, al); }
    float width(const std::string& s, float sz) { return fo->width(s.c_str(), sz); }
    // shrinks to fit
    void textFit(float x, float y, const std::string& s, float sz, u32 c, float w, int al = 0) { float k = width(s, sz); if (k > w) { float n = sz * w / k; y += (sz - n) * 0.35f; sz = n; } text(x, y, s, sz, c, al); }
    float wrap(float x, float y, float w, const std::string& s, float sz, u32 c, bool dry = false, int al = 0) {
        std::string ln, wd; float yy = 0, lh = sz * 1.28f; auto fl = [&]() { if (!dry) text(al ? x + w / 2 : x, y + yy, ln, sz, c, al); yy += lh; ln.clear(); }; for (size_t i = 0; i <= s.size(); i++) { char k = i < s.size() ? s[i] : 0; if (k == ' ' || k == 0 || k == '\n') { std::string t = ln.empty() ? wd : ln + " " + wd; if (width(t, sz) > w && !ln.empty()) { fl(); ln = wd; } else ln = t; wd.clear(); if (k == '\n') fl(); } else wd += k; } if (!ln.empty()) fl(); return yy;
    }
    bool hov(float x, float y, float w, float h) const { float a = in->mx, b = in->my; return a >= x && b >= y && a < x + w && b < y + h && a >= cx0 && b >= cy0 && a < cx1 && b < cy1; }
    bool click(float x, float y, float w, float h) { if (in->lh && !used && hov(x, y, w, h)) { used = true; return true; } return false; }
    // an ivory card with a printed double border
    void card(float x, float y, float w, float h, bool trim = true) { rr(x + 2, y + 5, w - 4, h, 8, HEX(0x0a0806, 0.5f), 16); rr(x, y, w, h, 5, PAPER); if (trim) { rr(x + 4, y + 4, w - 8, h - 8, 3, BRASSC, 0, true); } if (hov(x, y, w, h)) over = true; }
    void rule(float x, float y, float w) { rect(x, y, w, 1, HEX(0xcbbda2)); }
    // style 0 plain, 1 burgundy, 2 selected, 3 quiet
    bool btn(float x, float y, float w, float h, const std::string& s, bool on = true, int st = 0, const char* t = 0, float sz = 15) {
        bool hv = hov(x, y, w, h), dn = hv && in->ld && on; u32 bg = st == 1 ? RED : st == 2 ? INK : PAPER2, fg = st == 1 || st == 2 ? PAPER : INK; if (!on) { bg = HEX(0xe6deCf); fg = HEX(0xa89c8a); } else if (hv) bg = cmix(bg, st == 1 || st == 2 ? HEX(0xffffff) : HEX(0xc9a968), st == 1 || st == 2 ? 0.14f : 0.35f);
        if (on && !dn) rr(x, y + 2, w, h, 4, HEX(0x3a2a18, 0.28f)); float o = dn ? 1.5f : 0; rr(x, y + o, w, h, 4, bg); if (st == 0 || st == 3 || !on) rr(x, y + o, w, h, 4, on ? HEX(0xb8a888) : HEX(0xd2c8b6), 0, true); textFit(x + w / 2, y + o + h / 2 - sz * 0.35f, s, sz, fg, w - 10, 1);
        if (hv && t) tip = t; if (hv && in->lh && !used) { used = true; snd = on ? 0 : 1; return on; } return false;
    }
    void bar(float x, float y, float w, float h, float f, u32 c) { rr(x, y, w, h, h / 2, HEX(0xd6c9b0)); if (f > 0.01f) rr(x, y, tmax(h, w * clampf(f, 0, 1)), h, h / 2, c); }
    float slider(float x, float y, float w, float f, int id, int& drag) { rr(x, y + 6, w, 4, 2, HEX(0xcbbda2)); rr(x, y + 6, w * f, 4, 2, RED); rr(x + w * f - 7, y + 1, 14, 14, 7, INK); if (in->lh && !used && hov(x - 8, y - 4, w + 16, 24)) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
    void drawTip() { if (tip.empty()) return; noClip(); float w = tmin(270.0f, width(tip, 14) + 22), h = wrap(0, 0, w - 18, tip, 14, INK, true) + 12, x = in->mx + 14, y = in->my + 16; if (x + w > W - 6) x = W - 6 - w; if (y + h > H - 6) y = in->my - h - 8; rr(x + 1, y + 3, w, h, 4, HEX(0, 0.45f), 8); rr(x, y, w, h, 4, INK); wrap(x + 10, y + 9, w - 18, tip, 14, PAPER); }
};
