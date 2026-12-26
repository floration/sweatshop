// ui.h - turns "a lump of clay here, some words there" into quads, and knows where the mouse is.
// Everything is measured in units of 1/720 of the window height (or 1/1280 of its width when that is the tighter one).
#pragma once
#include "base.h"
#include "atlas.h"
#include "coil.h"
#ifndef UIV_DEFINED
#include "render.h"
#endif

static u32 C(u32 hex, float a = 1) { return (hex >> 16 & 255) | (hex & 0xff00) | (hex & 255) << 16 | (u32)(clampf(a, 0, 1) * 255 + 0.5f) << 24; }
static u32 mixC(u32 a, u32 b, float t) { u32 r = 0; for (int i = 0; i < 32; i += 8) { const float x = (float)(a >> i & 255), y = (float)(b >> i & 255); r |= (u32)(x + (y - x) * t + 0.5f) << i; } return r; }
static u32 fade(u32 c, float a) { return (c & 0xffffff) | (u32)((c >> 24) * clampf(a, 0, 1) + 0.5f) << 24; }

static const u32 INK = 0xff24304a, MUTE = 0xff4a647c, CREAM = 0xffcff0ff, PAPER = 0xffb4dcf2, RED = 0xff4b3de2, GOLD = 0xff3ab6f4, GREEN = 0xff4ac06c, WHITE = 0xffffffff, DULL = 0xffa2bdce;

struct Input { float mx = -999, my = -999; bool down = false, hit = false, rel = false; };

struct Ui {
    std::vector<UiV> v; float scale = 1, W = 1280, H = 720, ox = 0, oy = 0, time = 0, dt = 0; Input in; bool blocked = false, over = false; std::string tip; float holdT = 0; bool holdFire = false; int denied = 0, clicked = 0;
    std::vector<std::string>* tooLong = 0;      // the self test collects words that do not fit

    void begin(float pw, float ph, float t, float d) { v.clear(); scale = tmin(pw / 1280, ph / 720); W = pw / scale; H = ph / scale; time = t; dt = d; ox = oy = 0; tip.clear(); over = false; denied = clicked = 0; if (in.down) { holdT += d; } else holdT = 0; holdFire = false; if (holdT > 0.40f) { holdT -= 0.07f; holdFire = true; } }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, float m, float a = 0, float b = 0, float r = 0, float s = 0, float t = 0) {
        x += ox; y += oy; const float X0 = x * scale, Y0 = y * scale, X1 = (x + w) * scale, Y1 = (y + h) * scale; if (X1 < 0 || Y1 < 0 || X0 > W * scale || Y0 > H * scale || v.size() + 6 > Renderer::MAX_V) return;
        const UiV A = { X0, Y0, u0, v0, c, m, a, b, r, s, t }, B = { X1, Y0, u1, v0, c, m, a, b, r, s, t }, D = { X0, Y1, u0, v1, c, m, a, b, r, s, t }, E = { X1, Y1, u1, v1, c, m, a, b, r, s, t }; const UiV q[6] = { A, B, D, B, E, D }; v.insert(v.end(), q, q + 6);
    }
    void backdrop(u32 c) { quad(0, 0, W, H, 0, 0, 1, 1, c, 4); }
    void clay(float x, float y, float w, float h, u32 c, float r = 10, float seed = 1, float press = 0) { const float p = 2; quad(x - p, y - p, w + p * 2, h + p * 2, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, 0, w / 2, h / 2, tmin(r, tmin(w, h) / 2 - 1.5f), seed, press); }
    void softBox(float x, float y, float w, float h, float r, float blur, u32 c) { quad(x - blur, y - blur, w + blur * 2, h + blur * 2, -w / 2 - blur, -h / 2 - blur, w / 2 + blur, h / 2 + blur, c, 5, w / 2, h / 2, r, blur, 0); }
    void flat(float x, float y, float w, float h, float r, u32 c) { quad(x, y, w, h, -w / 2, -h / 2, w / 2, h / 2, c, 6, w / 2, h / 2, tmin(r, tmin(w, h) / 2), 0, 0); }
    void blob(float x, float y, float rx, float ry, u32 c) { quad(x - rx, y - ry, rx * 2, ry * 2, -1, -1, 1, 1, c, 3); }
    void lump(float x, float y, float w, float h, u32 c, float r = 12, float seed = 1) { softBox(x + 3, y + 5, w, h, r, 9, C(0x5a3a20, 0.30f)); clay(x, y, w, h, c, r, seed); }
    // a picture from the sheet, standing on its anchor
    void spr(int id, float x, float y, float s = 1, float sy = 0, bool flip = false, u32 c = WHITE, float white = 0) {
        const Spr& p = SPR[id]; if (sy == 0) sy = s; const float w = p.w * p.k * s, h = p.h * p.k * sy, l = flip ? x - p.ox * s - w : x + p.ox * s; float u0 = (float)p.x / ATLAS_W, u1 = (float)(p.x + p.w) / ATLAS_W; if (flip) std::swap(u0, u1); quad(l, y + p.oy * sy, w, h, u0, (float)p.y / ATLAS_H, u1, (float)(p.y + p.h) / ATLAS_H, c, 2, 0, 0, 0, white, 0);
    }
    // the same, but centered on a spot and fitted into a square of that size
    void icon(int id, float cx, float cy, float size, u32 c = WHITE) { const Spr& p = SPR[id]; const float s = size / (tmax(p.w, p.h) * p.k); spr(id, cx - (p.ox + p.w * p.k / 2) * s, cy - (p.oy + p.h * p.k / 2) * s, s, 0, false, c); }

    static float wide(const char* s, float size) { float w = 0; for (; *s; s++) { const int k = (u8)*s - 32; w += (k >= 0 && k < 95 ? COIL[k].wide : 2.6f) + 2.9f; } return tmax(0.0f, w - 2.9f) * size / 10; }
    // y is the middle of the capital letters. al: 0 left, 0.5 middle, 1 right. maxw: shrink to fit
    float text(float x, float y, float size, const char* s, u32 c = INK, float al = 0, float maxw = 0) {
        float w = wide(s, size); if (maxw > 0 && w > maxw) { const float f = maxw / w; if (f < 0.78f && tooLong) { char b[300]; snprintf(b, sizeof b, "%.0f%% \"%s\"", f * 100, s); if (std::find(tooLong->begin(), tooLong->end(), b) == tooLong->end()) tooLong->push_back(b); } size *= f; w = maxw; }
        x -= w * al; const float u = size / 10, base = y + size / 2;
        for (; *s; s++) { const int k = (u8)*s - 32; if (k < 0 || k >= 95) { if (tooLong) tooLong->push_back(std::string("no such letter in: ") + s); continue; } const CoilG& g = COIL[k]; if (g.w) quad(x - COIL_PAD * u, base - 13.6f * u, g.w / COIL_K * u, COIL_RH / COIL_K * u, (float)g.x / COIL_W, (float)g.y / COIL_H, (float)(g.x + g.w) / COIL_W, (float)(g.y + COIL_RH) / COIL_H, c, 1, 0, 0, 0, size, 0); else if (k && tooLong) tooLong->push_back(std::string("no such letter in: ") + s); x += (g.wide + 2.9f) * u; }
        return w;
    }
    float text(float x, float y, float size, const std::string& s, u32 c = INK, float al = 0, float maxw = 0) { return text(x, y, size, s.c_str(), c, al, maxw); }
    void loud(float x, float y, float size, const std::string& s, u32 c, float al = 0.5f, float a = 1) { if (size < 20) for (int i = 0; i < 8; i++) text(x + cosf(i * 0.785f) * size * 0.13f, y + sinf(i * 0.785f) * size * 0.13f, size, s, C(0x5a3418, a * a), al); text(x + size * 0.09f, y + size * 0.12f, size, s, C(0x3a2010, 0.55f * a), al); text(x, y, size, s, fade(c, a), al); }
    // words on several lines, y is the first line. Returns the number of lines
    int wrap(float x, float y, float size, const std::string& s, u32 c, float maxw, int maxl, float al = 0, bool dry = false) {
        std::string line, word; int n = 0; auto put = [&](bool last) { if (line.empty()) return; if (!dry) text(x, y + n * size * 1.62f, size, line, c, al, last ? maxw : 0); n++; line.clear(); };
        for (size_t i = 0; i <= s.size(); i++) { if (i < s.size() && s[i] != ' ' && s[i] != '\n') { word += s[i]; continue; } if (!word.empty()) { const std::string t = line.empty() ? word : line + " " + word; if (!line.empty() && n < maxl - 1 && wide(t.c_str(), size) > maxw) { put(false); line = word; } else line = t; word.clear(); } if (i < s.size() && s[i] == '\n') put(true); } put(true); return n;
    }
    bool inside(float x, float y, float w, float h) const { return !blocked && in.mx >= x && in.my >= y && in.mx < x + w && in.my < y + h; }
    bool hover(float x, float y, float w, float h, const std::string& t) { if (!inside(x, y, w, h)) return false; if (!t.empty()) tip = t; return true; }
    // a clay button. Draws the lump; the caller writes on it
    bool button(float x, float y, float w, float h, u32 c, bool on, float seed, bool repeat = false, float r = 10) {
        const bool o = inside(x, y, w, h), p = o && in.down && on; if (o) over = true; softBox(x + 2, y + 3, w, h, r, 5, C(0x5a3a20, on ? 0.28f : 0.12f)); clay(x, y + (p ? 1.5f : 0), w, h, o && on ? mixC(c, WHITE, 0.16f) : c, r, seed, p ? 1.0f : 0); if (!o) return false; if (in.hit) { if (on) clicked++; else denied++; } return on && (in.hit || (repeat && in.down && holdFire));
    }
    void bar(float x, float y, float w, float h, float f, u32 c) { flat(x, y, w, h, h / 2, C(0x5a3a20, 0.28f)); f = clampf(f, 0, 1); if (f > 0) clay(x + 1, y + 1, tmax(h - 2, (w - 2) * f), h - 2, c, h / 2, 3); }
    void drawTip() {
        if (tip.empty()) return; const float s = 9, w0 = 270; int n = wrap(0, 0, s, tip, INK, w0, 12, 0, true); float w = w0; if (n == 1) w = wide(tip.c_str(), s); const float bw = w + 28, bh = n * s * 1.62f + 18; float x = in.mx + 16, y = in.my + 18; if (x + bw > W - 6) x = in.mx - bw - 10; if (y + bh > H - 6) y = in.my - bh - 8; x = tmax(6.0f, x); y = tmax(6.0f, y); lump(x, y, bw, bh, C(0xfff6de), 9, 5); wrap(x + 14, y + 9 + s * 0.8f, s, tip, INK, w0, 12);
    }
};
