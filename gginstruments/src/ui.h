// ui.h - the console look and its few controls. Everything is in "panel units": the window is 900 units tall whatever its size.
#pragma once
#include "render.h"

static const u32 C_IVORY = 0xefeadb, C_PANEL = 0x56666f, C_DEEP = 0x1b2226, C_AMBER = 0xf0a83a, C_RED = 0xb5342b, C_BLUE = 0x2f5f8f, C_GREY = 0x8d989c, C_ICE = 0x8fc3e0;

struct Ui {
    std::vector<UiV> v; Font* f = 0; float S = 1, W = 1600, H = 900, mx = 0, my = 0, dy = 0, dx = 0, wheel = 0; bool dn = false, pr = false, rl = false, rpr = false, shift = false; u32 active = 0; int layer = 0, top = 0;
    u32 pid = 0, pdone = 0; float px = 0, py = 0, pw = 0; std::vector<std::string> pit; int pcur = -1, pres = -1;

    void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, u32 c0, u32 c1, float k, float a, float b) { UiV q[4] = { { x0, y0, u0, v0, c0, k, a, b }, { x1, y0, u1, v0, c0, k, a, b }, { x1, y1, u1, v1, c1, k, a, b }, { x0, y1, u0, v1, c1, k, a, b } }; for (int i : { 0, 1, 2, 0, 2, 3 }) v.push_back(q[i]); }
    void rect(float x, float y, float w, float h, u32 c) { quad(x * S, y * S, (x + w) * S, (y + h) * S, 0, 0, 0, 0, c, c, 0, 0, 0); }
    void grad(float x, float y, float w, float h, u32 c0, u32 c1) { quad(x * S, y * S, (x + w) * S, (y + h) * S, 0, 0, 0, 0, c0, c1, 0, 0, 0); }
    void boxK(int kind, float x, float y, float w, float h, float r, u32 c0, u32 c1, float grow) { float hx = w * S / 2, hy = h * S / 2, cx = x * S + hx, cy = y * S + hy, g = grow * S + 1; quad(cx - hx - g, cy - hy - g, cx + hx + g, cy + hy + g, -hx - g, -hy - g, hx + g, hy + g, c0, c1, kind + tmin(r * S, 62.0f) / 64, hx, hy); }
    void rbox(float x, float y, float w, float h, float r, u32 c0, u32 c1) { boxK(2, x, y, w, h, r, c0, c1, 0); }
    void rbox(float x, float y, float w, float h, float r, u32 c) { rbox(x, y, w, h, r, c, c); }
    void edge(float x, float y, float w, float h, float r, u32 c) { boxK(3, x, y, w, h, r, c, c, 0); }
    void shade(float x, float y, float w, float h, float r, float a) { boxK(4, x, y, w, h, r, hexc(0x0a0e10, a), hexc(0x0a0e10, a), r); }
    void disc(float x, float y, float r, u32 c0, u32 c1) { rbox(x - r, y - r, r * 2, r * 2, r, c0, c1); }
    void line(float x0, float y0, float x1, float y1, float w, u32 c) {
        x0 *= S; y0 *= S; x1 *= S; y1 *= S; float ex = x1 - x0, ey = y1 - y0, l = hypotf(ex, ey); if (l < 1e-4f) return; float hw = tmax(0.5f, w * S / 2), g = hw + 1, nx = -ey / l * g, ny = ex / l * g; UiV q[4] = { { x0 + nx, y0 + ny, 0, g, c, 5, hw, 0 }, { x1 + nx, y1 + ny, 0, g, c, 5, hw, 0 }, { x1 - nx, y1 - ny, 0, -g, c, 5, hw, 0 }, { x0 - nx, y0 - ny, 0, -g, c, 5, hw, 0 } }; for (int i : { 0, 1, 2, 0, 2, 3 }) v.push_back(q[i]);
    }
    // size is the height of a capital; align -1 left, 0 middle, 1 right; y is the top of the capitals
    float text(float x, float y, float size, const char* s, u32 c, int align = -1, float bold = 0.62f) {
        float w = f->width(s, size); if (align == 0) x -= w / 2; if (align > 0) x -= w; const float k = size / Font::CAP * S; float X = x * S, Y = y * S, hw = tmax(bold, 0.56f / k);
        for (const char* p = s; *p; p++) { int g = (u8)*p & 127; if (g != ' ') { float u = (float)(g % Font::COLS * Font::CW) / Font::AW, t = (float)(g / Font::COLS * Font::CH) / Font::AH, x0 = X - Font::OX * k, y0 = Y - Font::OY * k; quad(x0, y0, x0 + Font::CW / Font::U * k, y0 + Font::CH / Font::U * k, u, t, u + (float)Font::CW / Font::AW, t + (float)Font::CH / Font::AH, c, c, 1, hw, k); } X += f->adv[g] * k; } return w;
    }
    void textFit(float x, float y, float size, const char* s, u32 c, float maxW, int align = -1) { std::string t = s; if (f->width(s, size) > maxW) { while (t.size() > 1 && f->width((t + "..").c_str(), size) > maxW) t.pop_back(); t += ".."; } text(x, y, size, t.c_str(), c, align); }
    float wrap(float x, float y, float size, const char* s, u32 c, float maxW) { std::string ln, w; for (const char* p = s;; p++) { if (*p && *p != ' ' && *p != '\n') { w += *p; continue; } std::string t = ln.empty() ? w : ln + " " + w; if (!ln.empty() && f->width(t.c_str(), size) > maxW) { text(x, y, size, ln.c_str(), c); y += size * 1.9f; ln = w; } else ln = t; w.clear(); if (!*p || *p == '\n') { text(x, y, size, ln.c_str(), c); y += size * 1.9f; ln.clear(); } if (!*p) break; } return y; }

    bool in(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
    bool hot(float x, float y, float w, float h) const { return layer == top && in(x, y, w, h) && !active; }
    void begin() { v.clear(); layer = 0; }
    void end() { if (!dn) active = 0; pr = rl = rpr = false; dx = dy = wheel = 0; }

    void panel(float x, float y, float w, float h) { grad(x, y, w, h, hexc(0x5d6e77), hexc(0x4b5a62)); rect(x, y, w, 1, hexc(0x8a9aa2)); rect(x, y + h - 1, w, 1, hexc(0x2f3a40)); rect(x, y, 1, h, hexc(0x73848c)); rect(x + w - 1, y, 1, h, hexc(0x323d43)); }
    void head(float x, float y, float w, const char* s) { float tw = text(x, y, 10.5f, s, hexc(C_IVORY), -1, 0.85f); rect(x + tw + 10, y + 5, w - tw - 10, 1, hexc(C_IVORY, 0.35f)); }
    void well(float x, float y, float w, float h, float r = 3) { rbox(x, y, w, h, r, hexc(0x12181b), hexc(C_DEEP)); edge(x, y, w, h, r, hexc(0x0b0f11)); rect(x + r, y + h, w - 2 * r, 1, hexc(0xffffff, 0.16f)); }
    bool button(u32 id, float x, float y, float w, float h, const char* s, bool on = false, u32 col = 0x39464d, float size = 8.6f) {
        bool ho = hot(x, y, w, h), dw = active == id; if (ho && pr) { active = id; dw = true; } u32 a = on ? C_AMBER : col; shade(x, y + 1, w, h, 4, 0.35f); auto li = [](u32 c, float k) { auto f = [&](int s) { return (u32)clampf((c >> s & 255) * k + (k > 1 ? (k - 1) * 40 : 0), 0, 255) << s; }; return f(16) | f(8) | f(0); };
        rbox(x, y, w, h, 3, hexc(li(a, dw ? 0.82f : ho ? 1.32f : 1.14f)), hexc(li(a, dw ? 0.95f : ho ? 1.05f : 0.88f))); rect(x + 3, y + 1, w - 6, 1, hexc(0xffffff, dw ? 0.05f : 0.22f)); text(x + w / 2, y + h / 2 - size / 2 + (dw ? 0.6f : 0), size, s, hexc(on ? 0x1b1509 : C_IVORY), 0, 0.72f); return dw && rl && in(x, y, w, h) && layer == top;
    }
    bool drag(u32 id, bool ho, float& val, float lo, float hi, float perUnit, float def) {   // shared by knobs: up is more, Shift is fine, right-click resets
        if (ho && pr) active = id; if (ho && rpr) { val = def; return true; } float d = active == id ? -dy + dx * 0.5f : 0; if (ho && wheel) d += wheel * 5; if (d == 0) return false; val = clampf(val + d * perUnit * (hi - lo) * (shift ? 0.15f : 1), lo, hi); return true;
    }
    bool knob(u32 id, float cx, float cy, float r, const char* label, float& val, float lo, float hi, const char* shown, u32 cap, float def) {
        bool ho = hot(cx - r - 6, cy - r - 6, r * 2 + 12, r * 2 + 26), ch = drag(id, ho, val, lo, hi, 1 / 170.0f, def); for (int i = 0; i <= 10; i++) { float a = (-0.75f + 1.5f * i / 10) * PI; line(cx + sinf(a) * (r + 3), cy - cosf(a) * (r + 3), cx + sinf(a) * (r + (i % 5 ? 5.5f : 7.5f)), cy - cosf(a) * (r + (i % 5 ? 5.5f : 7.5f)), 1, hexc(C_IVORY, 0.8f)); }
        shade(cx - r, cy - r + 3, r * 2, r * 2, 6, 0.45f); disc(cx, cy, r, hexc(0x3a3f43), hexc(0x141618)); for (int i = 0; i < 16; i++) { float a = TAU * i / 16 + val / (hi - lo) * 1.5f * PI; line(cx + sinf(a) * r * 0.84f, cy - cosf(a) * r * 0.84f, cx + sinf(a) * r * 0.97f, cy - cosf(a) * r * 0.97f, 1, hexc(0x000000, 0.45f)); } auto li = [](u32 c, float k) { auto f = [&](int s) { return (u32)clampf((c >> s & 255) * k, 0, 255) << s; }; return f(16) | f(8) | f(0); };
        disc(cx, cy, r * 0.68f, hexc(li(cap, ho || active == id ? 1.6f : 1.35f)), hexc(li(cap, 0.75f))); float a = (-0.75f + 1.5f * (val - lo) / (hi - lo)) * PI; line(cx + sinf(a) * r * 0.2f, cy - cosf(a) * r * 0.2f, cx + sinf(a) * r * 0.92f, cy - cosf(a) * r * 0.92f, 2, hexc(0xffffff)); text(cx, cy + r + 9, 7.6f, label, hexc(C_IVORY), 0); text(cx, cy + r + 21, 7.6f, shown, hexc(C_AMBER), 0); return ch;
    }
    bool slider(u32 id, float x, float y, float w, const char* label, float& val, float lo, float hi, const char* shown, float def) {
        bool ho = hot(x - 4, y - 2, w + 8, 27), ch = false; if (ho && pr) active = id; if (ho && rpr) { val = def; ch = true; } if (active == id && (pr || dx != 0)) { val = shift ? clampf(val + dx / w * 0.15f * (hi - lo), lo, hi) : lerpf(lo, hi, clampf((mx - x - 6) / (w - 12), 0, 1)); ch = true; }
        text(x, y, 8, label, hexc(C_IVORY)); text(x + w, y, 8, shown, hexc(C_AMBER), 1); rbox(x, y + 16, w, 4, 2, hexc(0x12181b)); rect(x + 2, y + 20, w - 4, 1, hexc(0xffffff, 0.14f)); float t = (val - lo) / (hi - lo), kx = x + 6 + (w - 12) * t; shade(kx - 6, y + 13, 12, 11, 4, 0.4f); rbox(kx - 6, y + 12, 12, 12, 2, hexc(ho || active == id ? 0xffffff : 0xe6e0cf), hexc(0xa9a494)); rect(kx - 0.75f, y + 13, 1.5f, 10, hexc(C_RED)); return ch;
    }
    // returns the picked entry, or -1
    int combo(u32 id, float x, float y, float w, const char* shown, const std::vector<std::string>& items, int cur, float h = 22) {
        bool ho = hot(x, y, w, h); well(x, y, w, h); if (ho || active == id) edge(x, y, w, h, 3, hexc(C_IVORY, 0.55f)); textFit(x + 8, y + h / 2 - 4.2f, 8.4f, shown, hexc(C_IVORY), w - 28); float ax = x + w - 12, ay = y + h / 2 - 1.5f; line(ax - 3.5f, ay, ax, ay + 3.5f, 1.4f, hexc(C_AMBER)); line(ax, ay + 3.5f, ax + 3.5f, ay, 1.4f, hexc(C_AMBER));
        if (ho && pr) { active = 0xffffffff; pid = id; pit = items; pcur = cur; px = x; pw = w; float hh = items.size() * 21.0f + 8; py = y + h + 2; if (py + hh > H - 6) py = tmax(6.0f, y - hh - 2 > 6 ? y - hh - 2 : H - 6 - hh); top = 3; pr = false; } if (pdone == id) { pdone = 0; return pres; } return -1;
    }
    void popup() {   // the open list, drawn above everything
        if (!pid) return; layer = 3; float w = pw; for (auto& s : pit) w = tmax(w, f->width(s.c_str(), 8.4f) + 34); float x = tmin(px, W - w - 6), hh = pit.size() * 21.0f + 8; shade(x, py + 3, w, hh, 14, 0.6f); rbox(x, py, w, hh, 4, hexc(0x232c31), hexc(0x1b2226)); edge(x, py, w, hh, 4, hexc(C_IVORY, 0.4f));
        for (int i = 0; i < (int)pit.size(); i++) { float y = py + 4 + i * 21.0f; bool ho = in(x + 3, y, w - 6, 21); if (ho) rbox(x + 3, y, w - 6, 21, 2, hexc(C_BLUE)); if (i == pcur) disc(x + 12, y + 10.5f, 2.5f, hexc(C_AMBER), hexc(C_AMBER)); text(x + 21, y + 6.3f, 8.4f, pit[i].c_str(), hexc(C_IVORY)); if (ho && pr) { pdone = pid; pres = i; pid = 0; active = 0xffffffff; pr = false; return; } } if (pr) { pid = 0; active = 0xffffffff; pr = false; }
    }
    void plotLine(const std::vector<P2>& p, float w, u32 c) { for (size_t i = 1; i < p.size(); i++) line(p[i - 1].x, p[i - 1].y, p[i].x, p[i].y, w, c); }
};
