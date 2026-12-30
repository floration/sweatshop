// ui.h - immediate-mode drawing. What people tell you is typed on slips of paper from a pad; what you press are the keys of a switchboard.
// Laid out on a screen 720 units tall, drawn at the window's own size.
#pragma once
#include "render.h"

static const u32 INK = HEX(0xe9e2d2), DIMC = HEX(0x94a0a3), AMB = HEX(0xffb04a), PANEL = HEX(0x14181a, .95f), PAPER = HEX(0xe2d7bd), PINK = HEX(0x2a2520), PDIM = HEX(0x7c7160), STAMP = HEX(0xa8281e);
static const u32 JOBC[4] = { HEX(0xffb04a), HEX(0xa9dc4e), HEX(0x6cc4ff), HEX(0xf2f4ff) }, JOBP[4] = { HEX(0xa85a14), HEX(0x4f7216), HEX(0x23608c), HEX(0x4a4a52) };   // warehouse, gas, cable, elevators: as light, and as ink on paper
struct Input { float mx = 0, my = 0; bool ld = false, lh = false, rd = false, rh = false, key[256] = {}, hit[256] = {}; int wheel = 0; };

struct UI {
    static const int TYPED = 3;
    std::vector<UiV>* v = 0; Font* fo = 0; Input* in = 0; float W = 1280, S = 1; bool used = false, clicked = false, over = false;   // over: the mouse is on a panel, so not on the city
    void begin(std::vector<UiV>* o, Font* f, Input* i, float w, float s) { v = o; fo = f; in = i; W = w; S = s; used = clicked = over = false; }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c, const float* q, u32 t) { if (!(c >> 24)) return; UiV p[4] = { {x, y, u0, v0, c}, {x + w, y, u1, v0, c}, {x + w, y + h, u1, v1, c}, {x, y + h, u0, v1, c} }; for (UiV& k : p) { memcpy(k.q, q, 16); k.t = t; } for (int i : { 0, 1, 2, 0, 2, 3 }) v->push_back(p[i]); }
    void shape(float x, float y, float w, float h, u32 c, float a, float b, float cc, float d, u32 t, float p = 1) { float q[4] = { a, b, cc, d }; quad(x - p, y - p, w + 2 * p, h + 2 * p, -w / 2 - p, -h / 2 - p, w / 2 + p, h / 2 + p, c, q, t); }
    void rr(float x, float y, float w, float h, float r, u32 c, float soft = 0, bool line = false) { shape(x, y, w, h, c, w / 2, h / 2, r, soft, line ? 4 : 0, soft > 0 ? soft : 1); }
    void rect(float x, float y, float w, float h, u32 c) { rr(x, y, w, h, 0, c); }
    void sign(float x, float y, float r, int job, u32 c) { shape(x - r, y - r, 2 * r, 2 * r, c, r, (float)job, 0, 0, 3, r * .2f); }   // the sign of a job, centered
    // everything drawn since `from`, turned round a point, made bigger, moved and faded
    size_t mark() const { return v->size(); }
    void turn(size_t from, float cx, float cy, float ang, float sc = 1, float dx = 0, float dy = 0, float al = 1) { const float c = cosf(ang) * sc, s = sinf(ang) * sc; for (size_t i = from; i < v->size(); i++) { UiV& p = (*v)[i]; const float x = p.x - cx, y = p.y - cy; p.x = cx + x * c - y * s + dx; p.y = cy + x * s + y * c + dy; if (al < 1) p.c = withA(p.c, (p.c >> 24) / 255.f * al); } }
    void slip(float x, float y, float w, float h, float seed = 0) { rr(x + 3, y + 8, w, h, 3, HEX(0, .55f), 22); rr(x + 1, y + 2, w, h, 2, HEX(0, .40f), 4); shape(x, y, w, h, PAPER, w / 2, h / 2, seed, 0, 7); if (hov(x, y, w, h)) over = true; }
    void rule(float x, float y, float w, bool dots = false) { if (!dots) rect(x, y, w, 1.2f, withA(PINK, .55f)); else for (float i = 0; i < w; i += 5) rect(x + i, y, 2, 1.1f, withA(PINK, .45f)); }
    void stamp(float cx, float cy, const char* s, float sz, float ang, float sc, float al) { const size_t k = mark(); const float w = fo->width(s, sz, 0) + 26, h = sz * .7f + 24; shape(cx - w / 2, cy - h / 2, w, h, STAMP, w / 2, h / 2, 5, 0, 8); put(cx - w / 2 + 13 + sz * .02f, cy - sz * .35f, s, sz, STAMP, 0, 9); turn(k, cx, cy, ang, sc, 0, 0, al * .86f); }
    float put(float x, float y, const char* s, float sz, u32 c, int f, u32 ty = 1) {   // y is the top of the capitals
        float u = fo->unit(sz, f), base = y + fo->cap[f] * u, q[4] = { 2 * Font::RNG * u * S, 0, 0, 0 }, x0 = x; for (; *s; s++) { const Font::G& g = fo->g[f][Font::up(f, *s)]; if (g.w) quad(x + g.ox * u, base - g.oy * u, g.w * u, g.h * u, g.x / (float)Font::AW, g.y / (float)Font::AH, (g.x + g.w) / (float)Font::AW, (g.y + g.h) / (float)Font::AH, c, q, ty); x += g.adv * u; } return x - x0;
    }
    float text(float x, float y, const std::string& str, float sz, u32 c, int al = 0, int face = -1) { int f = face < 0 ? Font::faceOf(sz) : face; float w = fo->width(str.c_str(), sz, f); if (al == 1) x -= w / 2; if (al == 2) x -= w; put(x, y, str.c_str(), sz, c, f); return w; }
    float neon(float x, float y, const char* s, float sz, u32 c, u32 core, float on = 1) { put(x, y, s, sz, withA(c, .55f * on), 0, 2); put(x, y, s, sz, cmix(HEX(0x3a3128), c, on), 0); return put(x, y, s, sz, withA(core, .85f * on), 2); }
    float width(const std::string& s, float sz, int face = -1) { return fo->width(s.c_str(), sz, face); }
    // text in lines no wider than w. Returns the height; only measures it if draw is false
    float para(float x, float y, float w, const std::string& s, float sz, u32 c, bool draw = true, float gap = 1.42f, int face = -1) {
        std::string line, word; float h = 0; auto flush = [&]() { if (line.empty()) return; if (draw) text(x, y + h, line, sz, c, 0, face); h += sz * gap; line.clear(); }; for (size_t i = 0; i <= s.size(); i++) { char k = i < s.size() ? s[i] : ' '; if (k != ' ' && k != '\n') { word += k; continue; } if (!word.empty()) { std::string t = line.empty() ? word : line + " " + word; if (width(t, sz, face) > w) { flush(); line = word; } else line = t; word.clear(); } if (k == '\n') flush(); } flush(); return h;
    }
    float typed(float x, float y, float w, const std::string& s, float sz, bool draw = true) { return para(x, y, w, s, sz, PINK, draw, 1.46f, TYPED); }
    bool hov(float x, float y, float w, float h) const { return in->mx >= x && in->my >= y && in->mx < x + w && in->my < y + h; }
    bool hit(bool hv) { if (hv && in->lh && !used) { used = clicked = true; return true; } return false; }
    // a key of the switchboard: it has a side, and goes down when it is pressed
    bool btn(float x, float y, float w, float h, const std::string& s, bool main = false, float sz = 17, bool on = true) {
        const bool hv = on && hov(x, y, w, h + 4); if (hv) over = true; const float d = !on ? 2.5f : hv && in->ld ? 3.0f : 0; const u32 face = main ? hv ? HEX(0xf7b65c) : HEX(0xe59f3e) : hv ? HEX(0x4a4f50) : HEX(0x35393a), side = main ? HEX(0x7d4a14) : HEX(0x101213);
        rr(x - 2, y + 3, w + 4, h + 5, 7, HEX(0, .55f), 7); rr(x, y + 4, w, h, 5, side); rr(x, y + d, w, h, 5, on ? face : HEX(0x26292a)); rr(x + 1, y + d + 1, w - 2, h - 2, 4, HEX(0xffffff, on ? main ? .22f : .10f : .03f), 0, true); text(x + w / 2, y + d + h / 2 - sz * .35f, s, sz, main ? HEX(0x241504) : on ? INK : withA(DIMC, .38f), 1, 1); return hit(hv);
    }
    // on paper: a printed box to tick, or just a word
    bool pbtn(float x, float y, float w, float h, const std::string& s, u32 c, bool main = true, float sz = 17) { const bool hv = hov(x, y, w, h); if (hv) over = true; if (main) rr(x, y, w, h, 2.5f, hv ? cmix(c, HEX(0), .28f) : c); else rr(x, y, w, h, 2.5f, withA(PINK, hv ? .85f : .45f), 0, true); if (!main && hv) rr(x, y, w, h, 2.5f, withA(PINK, .08f)); text(x + w / 2, y + h / 2 - sz * .35f, s, sz, main ? HEX(0xf4ecd8) : PINK, 1, 1); return hit(hv); }
    // only a word, with a small lamp in front that lights up
    bool link(float x, float y, const std::string& s, float sz) { const float w = width(s, sz, 1); const bool hv = hov(x - 22, y - sz * .5f, w + 40, sz * 1.7f); if (hv) over = true; rr(x - 19, y + sz * .35f - 4.5f, 9, 9, 4.5f, hv ? AMB : HEX(0x4a4236)); if (hv) rr(x - 27, y + sz * .35f - 12.5f, 25, 25, 12.5f, withA(AMB, .5f), 12); text(x, y, s, sz, hv ? HEX(0xfff2d8) : withA(INK, .82f), 0, 1); return hit(hv); }
    float slider(float x, float y, float w, float f, int id, int& drag) { bool hv = hov(x - 8, y - 4, w + 16, 26); if (hv) over = true; rr(x, y + 7.5f, w, 3, 1.5f, withA(PINK, .45f)); for (int i = 0; i <= 10; i++) rect(x + w * i / 10 - .5f, y + 1, 1, 5, withA(PINK, .4f)); rr(x + w * f - 5, y - 1, 10, 20, 2.5f, hv || drag == id ? HEX(0) : PINK); if (in->lh && !used && hv) { drag = id; used = true; } if (!in->ld && drag == id) drag = 0; if (drag == id) f = clampf((in->mx - x) / w, 0, 1); return f; }
};
