// ui.h - the interface: white glossy panels on a picture 720 units high. Buttons work with the mouse, the arrow keys and a controller.
#pragma once
#include "render.h"
#include "items.h"
static inline int sheetIcon(int n) { return n - IC0 + ITEMS; }      // where one of the IC_ pictures is on the icon sheet, counted from its first picture

#include "themes.h"

struct Col { float r, g, b, a; u32 id = 0; /* what it was made from, for the themes */ };
static inline Col col(u32 rgb, float a = 1) { return { (rgb >> 16 & 255) / 255.0f, (rgb >> 8 & 255) / 255.0f, (rgb & 255) / 255.0f, a, rgb }; }
static const float IC_ROWS = 17;   // rows of 8 icons, see tools\export.py
static const u32 INK = 0x2f4757, INK2 = 0x6d8796, SKYB = 0x3fa9dc, PANEL = 0xf7fbfd, SOFT = 0xdcebf3, GREENB = 0x4fb06a, GOLDB = 0xe0a42c, REDB = 0xd9564a;

struct Ui {
    struct Hot { float x, y, w, h; int id; }; std::vector<UiV>* v = 0; const Font* f = 0; float W = 1280, H = 720, time = 0; std::vector<Hot> hot, was; int focus = 0; bool click = false, ok = false, pad = false; float mx = -1, my = -1; bool moved = false; int clicked = 0; bool navSound = false;

    void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, Col c, float a, float b, float d, float k) { const UiV q[4] = { { x0, y0, u0, v0, c.r, c.g, c.b, c.a, { a, b, d, k } }, { x1, y0, u1, v0, c.r, c.g, c.b, c.a, { a, b, d, k } }, { x0, y1, u0, v1, c.r, c.g, c.b, c.a, { a, b, d, k } }, { x1, y1, u1, v1, c.r, c.g, c.b, c.a, { a, b, d, k } } }; for (int i : { 0, 1, 2, 2, 1, 3 }) v->push_back(q[i]); }
    int theme = 0; bool raw = false; /* letters out in the world keep their colors */ Hot under[8] = {}; int nUnder = 0;      // the last surfaces, id: their color. White letters on them turn dark when the surface is light
    Col fill(Col c, int kind = 0, bool big = false) const { return theme && c.id ? col(fillIn(THEME[theme], c.id, kind, big), c.a) : c; }
    Col letter(Col c, float x, float y) const { if (!theme || raw || !c.id) return c; if (c.id != 0xffffff) return col(letterIn(THEME[theme], c.id), c.a); for (int i = nUnder - 1; i >= 0 && i >= nUnder - 8; i--) { const Hot& q = under[i & 7]; if (x >= q.x && x <= q.x + q.w && y >= q.y && y <= q.y + q.h) return col(onFill((u32)q.id), c.a); } return c; }
    void box(float x, float y, float w, float h, float r, Col c, int kind = 0) { if (theme) { c = fill(c, kind, tmin(w, h) > 30 && c.a > 0.95f); if ((kind == 0 || kind == 4) && c.id && c.a > 0.5f && w < 1200) under[nUnder++ & 7] = { x, y, w, h, (int)c.id }; } const float e = kind == 3 ? r : 1; quad(x - e, y - e, x + w + e, y + h + e, -w / 2 - e, -h / 2 - e, w / 2 + e, h / 2 + e, c, w / 2, h / 2, tmin(r, tmin(w, h) / 2), (float)kind); }
    void shade(float x, float y, float w, float h, float r, float a) { box(x - 5, y - 2, w + 10, h + 12, r + 8, col(0x12303f, a), 3); }
    void panel(float x, float y, float w, float h, float r = 22, float a = 1) { shade(x, y, w, h, r, 0.34f * a); box(x, y, w, h, r, col(PANEL, 0.97f * a)); box(x, y, w, h, r, col(0xbfe0ee, a), 5); }
    void pill(float x, float y, float w, float h, u32 c = PANEL, float a = 0.96f) { shade(x, y, w, h, h / 2, 0.24f * a); box(x, y, w, h, h / 2, col(c, a), c == PANEL ? 0 : 4); }
    void icon(int n, float x, float y, float s, float a = 1, float flat = 0, u32 c = 0x9fb6c2) {
        const bool mirror = (n >= IC_TOOL && n < IC_HAND && n != IC_TOOL + 4 && n != IC_TOOL + 5 && n != IC_TOOL + 8 && n != IC_TOOL + 9) || n == IC_ANET || n == IC_AROD || n == IC_APICK || n == IC_ADET;     // all tools lean to the right; the shovels already do in the sheet, the cameras stand straight
        if (n >= IC0) n = sheetIcon(n); else if (n >= ITEMS) { n -= ITEMS; const int per = Renderer::KROW * Renderer::KROW, k = n % per; const float w = 1.0f / Renderer::KROW, e = 0.5f / Renderer::KSHEET, px = k % Renderer::KROW * w, py = k / Renderer::KROW * w; quad(x, y, x + s, y + s, px + e, py + e, px + w - e, py + w - e, col(c, a), flat, (float)(n / per), 0, 11); return; }
        const float px = (n % 8) / 8.0f, py = (n / 8) / IC_ROWS, e = 0.5f / 1024, g = 0.5f / (128 * IC_ROWS), u0 = px + e, u1 = px + 0.125f - e; Col q = fill(col(c, a)); quad(x, y, x + s, y + s, mirror ? u1 : u0, py + g, mirror ? u0 : u1, py + 1 / IC_ROWS - g, q, flat, 0, 0, 2); }
    void photo(int n, float x, float y, float w, float a = 1) { quad(x, y, x + w, y + w * 0.75f, 0, 0, 1, 1, col(0xffffff, a), (float)n, 0, 0, 6); }      // 4 wide, 3 high
    void sky(int id, float x, float y, float r, float blur, float a) { quad(x - r * 1.28f, y - r * 1.28f, x + r * 1.28f, y + r * 1.28f, -1.28f, 1.28f, 1.28f, -1.28f, col(0xffffff, a), (float)id, blur, 0, 7); }      // something in the sky around x, y; it gives its own light
    void skyPhoto(int id, float x, float y, float w, float blur, float a = 1) { quad(x, y, x + w, y + w * 0.75f, -1, 0.75f, 1, -0.75f, col(0xffffff, a), (float)id, blur, 0, 10); }
    void glow(float x, float y, float r, Col c, float ring = 0) { quad(x - r, y - r, x + r, y + r, -1, -1, 1, 1, c, ring, 0, 0, 9); }
    void compass(float x, float y, float r, float north, float tilt, float tail, float a = 1) { quad(x - r * 1.4f, y - r * 1.4f, x + r * 1.4f, y + r * 1.4f, -1.4f, 1.4f, 1.4f, -1.4f, col(theme ? THEME[theme].rim : 0xffffff, a), north, tilt, tail, 12); }      // north clockwise from straight up, see compass.glsl
    void stone(float x, float y, float r, float turn, bool perfect, float a = 1) { quad(x - r * 1.3f, y - r * 1.3f, x + r * 1.3f, y + r * 1.3f, -1.3f, 1.3f, 1.3f, -1.3f, col(0xffffff, a), turn, perfect ? 1.0f : 0.0f, 0, 13); }      // a river stone to throw, see stone.glsl
    void porthole(float x, float y, float r, Col c) { quad(0, 0, W, 720, -x, -y, W - x, 720 - y, c, r, 0, 0, 8); }      // everything outside of a circle
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { c = fill(c); const float P[3][2] = { { x0, y0 }, { x1, y1 }, { x2, y2 } }; for (auto& p : P) v->push_back({ p[0], p[1], 0, 0, c.r, c.g, c.b, c.a, { 9999, 9999, 0, 0 } }); }
    // size: capitals are 0.7 of it. y is the baseline. align 0 left, 0.5 middle, 1 right
    float text(const char* s, float x, float y, float size, Col c, float align = 0, float bold = 0) {
        c = letter(c, x, y - size * 0.3f);
        const float k = size / 10, w = f->width(s, size); x -= w * align; for (; *s; s++) { int i = *s - 32; if (i < 0 || i > 94) continue; if (i) { float px = (float)(i % Font::COLS * Font::CELL), py = (float)(i / Font::COLS * Font::CELL), x0 = x - Font::PAD * k, y0 = y - (Font::EM - Font::DESC) * k, e = Font::EM * k; quad(x0, y0, x0 + e, y0 + e, (px + 0.5f) / Font::W, (py + 0.5f) / Font::H, (px + Font::CELL - 0.5f) / Font::W, (py + Font::CELL - 0.5f) / Font::H, c, bold, 0, 0, 1); } x += f->adv[i] * k; } return w;
    }
    void over(const char* s, float x, float y, float size, float align = 0.5f, float a = 1) { text(s, x, y + 1.5f, size, col(0x173544, 0.75f * a), align, 0.26f); const bool r = raw; raw = true; text(s, x, y, size, col(0xffffff, a), align, 0.04f); raw = r; }      // on top of the world
    int para(const char* s, float x, float y, float w, float size, Col c, float align = 0, bool draw = true) {      // broken into lines, returns how many
        std::string line; int n = 0; const char* p = s; auto out = [&]() { if (draw) text(line.c_str(), x, y + n * size * 1.32f, size, c, align); n++; line.clear(); };
        while (*p) { const char* e = p; while (*e && *e != ' ') e++; std::string word(p, e), t = line.empty() ? word : line + " " + word; if (!line.empty() && f->width(t.c_str(), size) > w) { out(); t = word; } line = t; p = e; while (*p == ' ') p++; } if (!line.empty()) out(); return n;
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { c = c.id == 0xffffff ? letter(c, x0, y0) : fill(c); float dx = x1 - x0, dy = y1 - y0, l = hypotf(dx, dy); if (l < 0.01f) return; dx /= l; dy /= l; const float hw = l / 2 + 0.5f, hh = w / 2 + 1, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2; auto P = [&](float a, float b) { return UiV{ cx + dx * a - dy * b, cy + dy * a + dx * b, a, b, c.r, c.g, c.b, c.a, { l / 2 + 0.5f, w / 2, 0, 0 } }; }; const UiV q[4] = { P(-hw, -hh), P(hw, -hh), P(-hw, hh), P(hw, hh) }; for (int i : { 0, 1, 2, 2, 1, 3 }) v->push_back(q[i]); }

    // one frame of input. nx, ny: a step with the arrows or the stick
    void begin(std::vector<UiV>* out, const Font* font, float w, float t, float px, float py, bool mv, bool ck, int nx, int ny, bool okk, bool isPad) {
        nUnder = 0; raw = false; for (Hot& q : under) q = {}; v = out; f = font; W = w; time = t; mx = px; my = py; moved = mv; click = ck; ok = okk; pad = isPad; was.swap(hot); hot.clear(); clicked = 0; navSound = false; if (was.empty()) { return; } const Hot* cur = 0; for (auto& h : was) if (h.id == focus) cur = &h;
        if (moved || click) { for (auto& h : was) if (mx >= h.x && mx < h.x + h.w && my >= h.y && my < h.y + h.h) { if (focus != h.id) navSound = moved; focus = h.id; } }
        else if (!cur) focus = was[was[0].id == 999 && was.size() > 1 ? 1 : 0].id;      // not the close button
        else if (nx || ny) { const float cx = cur->x + cur->w / 2, cy = cur->y + cur->h / 2; float best = 1e9f; int to = focus; for (auto& h : was) { float dx = h.x + h.w / 2 - cx, dy = h.y + h.h / 2 - cy, along = dx * nx + dy * ny, side = fabsf(dx * ny) + fabsf(dy * nx); if (along < 4) continue; float s = along + side * 2.2f; if (s < best) { best = s; to = h.id; } } navSound = to != focus; focus = to; }
    }
    bool zone(int id, float x, float y, float w, float h) { hot.push_back({ x, y, w, h, id }); const bool in = mx >= x && mx < x + w && my >= y && my < y + h, go = (click && in) || (ok && focus == id); if (go) { clicked = id; click = ok = false; } return go; }
    bool on(int id) const { return focus == id; }
    void frame(float x, float y, float w, float h, float r) { const float p = 0.5f + 0.5f * sinf(time * 5); box(x - 3 - p, y - 3 - p, w + 6 + 2 * p, h + 6 + 2 * p, r + 3, col(SKYB, 0.95f), 5); box(x - 2 - p, y - 2 - p, w + 4 + 2 * p, h + 4 + 2 * p, r + 2, col(SKYB, 0.6f), 5); }
    bool button(int id, const char* s, float x, float y, float w, float h, u32 c = SKYB, bool enabled = true, float size = 17) { bool go = zone(id, x, y, w, h); pill(x, y, w, h, enabled ? c : 0xb9c8d0); text(s, x + w / 2, y + h / 2 + size * 0.35f, size, col(0xffffff), 0.5f, 0.03f); if (on(id)) frame(x, y, w, h, h / 2); return go; }
    void key(const char* s, float x, float y, float h) { const float w = tmax(h, f->width(s, h * 0.62f) + h * 0.5f); box(x, y, w, h, h * 0.3f, col(INK)); text(s, x + w / 2, y + h * 0.71f, h * 0.62f, col(0xffffff), 0.5f, 0.03f); }
    float keyW(const char* s, float h) const { return tmax(h, f->width(s, h * 0.62f) + h * 0.5f); }
};
