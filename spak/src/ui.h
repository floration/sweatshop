// ui.h - immediate mode UI drawn as triangles over the scene: panels, text from the font atlas, buttons, bars, tips.
#pragma once
#include "render.h"

struct Rect { float x, y, w, h; bool in(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };
struct Col { float r, g, b, a; };
static inline Col C4(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col CV(vec3 v, float a = 1) { Col c = { v.x, v.y, v.z, a }; return c; }
static inline Col cmul(Col c, float k) { return C4(c.r * k, c.g * k, c.b * k, c.a); }
static const Col UI_BG = { 0.035f, 0.05f, 0.075f, 0.88f }, UI_BG2 = { 0.07f, 0.095f, 0.13f, 0.92f }, UI_LINE = { 0.22f, 0.42f, 0.58f, 0.7f };
static const Col UI_TXT = { 0.88f, 0.93f, 0.98f, 1 }, UI_DIM = { 0.55f, 0.63f, 0.72f, 1 }, UI_ACC = { 0.35f, 0.85f, 1.0f, 1 }, UI_BAD = { 1.0f, 0.38f, 0.32f, 1 }, UI_GOOD = { 0.45f, 1.0f, 0.55f, 1 }, UI_WARN = { 1.0f, 0.78f, 0.3f, 1 };

struct UI {
    FrameDesc* f = 0; FontAtlas* fa = 0; float W = 1, H = 1; float mx = 0, my = 0; bool down = false, pressed = false, released = false, rpressed = false; float wheel = 0;
    bool captured = false; bool clickUsed = false; std::vector<std::string> tip; Col tipCol = UI_TXT;
    float scale = 1;

    void begin(FrameDesc* fd, FontAtlas* a, float w, float h, float x, float y, bool dn, bool pr, bool rl, bool rp, float wh) {
        f = fd; fa = a; W = w; H = h; mx = x; my = y; down = dn; pressed = pr; released = rl; rpressed = rp; wheel = wh; captured = false; clickUsed = false; tip.clear(); tipCol = UI_TXT;
    }
    void vtx(float x, float y, float u, float v, Col c) { UiV q = { x / W * 2 - 1, y / H * 2 - 1, u, v, c.r, c.g, c.b, c.a }; f->ui.push_back(q); }
    void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, Col c) {
        vtx(x0, y0, u0, v0, c); vtx(x1, y0, u1, v0, c); vtx(x1, y1, u1, v1, c); vtx(x0, y0, u0, v0, c); vtx(x1, y1, u1, v1, c); vtx(x0, y1, u0, v1, c);
    }
    void rect(Rect r, Col c) { quad(r.x, r.y, r.x + r.w, r.y + r.h, -1, -1, -1, -1, c); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { vtx(x0, y0, -1, -1, c); vtx(x1, y1, -1, -1, c); vtx(x2, y2, -1, -1, c); }
    void border(Rect r, Col c, float t = 1) { rect(Rect{ r.x, r.y, r.w, t }, c); rect(Rect{ r.x, r.y + r.h - t, r.w, t }, c); rect(Rect{ r.x, r.y, t, r.h }, c); rect(Rect{ r.x + r.w - t, r.y, t, r.h }, c); }
    void line(float x0, float y0, float x1, float y1, Col c, float t = 1.5f) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return; float nx = -dy / l * t * 0.5f, ny = dx / l * t * 0.5f;
        tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c); tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
    }
    void circle(float cx, float cy, float r, Col c, int seg = 20) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c); } }
    void panel(Rect r, Col bg = UI_BG, Col ln = UI_LINE) {
        rect(r, bg); border(r, ln); rect(Rect{ r.x, r.y, r.w, 2 }, C4(ln.r, ln.g, ln.b, 1));
        if (r.in(mx, my)) captured = true;
    }
    float textW(const std::string& s, int font = FONT_BODY) const { float w = 0; for (char c : s) { if (c < 32 || c > 126) continue; w += fa->f[font].g[c - 32].adv; } return w; }
    float lineH(int font = FONT_BODY) const { return (float)fa->f[font].lineH; }
    // align: 0 left, 1 centre, 2 right. y is the top of the line.
    float text(float x, float y, const std::string& s, Col c, int font = FONT_BODY, int align = 0) {
        float w = textW(s, font); if (align == 1) x -= w * 0.5f; else if (align == 2) x -= w;
        x = floorf(x + 0.5f); y = floorf(y + 0.5f);
        for (char ch : s) { if (ch < 32 || ch > 126) continue; const GlyphInfo& g = fa->f[font].g[ch - 32];
            if (ch != ' ') quad(x - 2, y - 1, x - 2 + g.w, y - 1 + g.h, g.u0, g.v0, g.u1, g.v1, c);
            x += g.adv; }
        return w;
    }
    void textShadow(float x, float y, const std::string& s, Col c, int font = FONT_BODY, int align = 0) { text(x + 1, y + 1, s, C4(0, 0, 0, c.a * 0.7f), font, align); text(x, y, s, c, font, align); }
    std::vector<std::string> wrap(const std::string& s, float width, int font = FONT_BODY) const {
        std::vector<std::string> out; std::string line, word;
        auto flush = [&]() { if (!word.empty()) { std::string t = line.empty() ? word : line + " " + word; if (textW(t, font) > width && !line.empty()) { out.push_back(line); line = word; } else line = t; word.clear(); } };
        for (char c : s) { if (c == ' ') flush(); else if (c == '\n') { flush(); out.push_back(line); line.clear(); } else word += c; }
        flush(); if (!line.empty()) out.push_back(line); return out;
    }
    float para(float x, float y, float width, const std::string& s, Col c, int font = FONT_BODY) { auto ls = wrap(s, width, font); for (auto& l : ls) { text(x, y, l, c, font); y += lineH(font); } return y; }
    bool hover(Rect r) const { return r.in(mx, my); }
    bool click(Rect r) { if (pressed && !clickUsed && r.in(mx, my)) { clickUsed = true; return true; } return false; }
    bool button(Rect r, const std::string& label, bool sel = false, bool enabled = true, Col acc = UI_ACC, int font = FONT_BODY) {
        bool h = hover(r) && enabled;
        Col bg = sel ? C4(acc.r * 0.35f, acc.g * 0.35f, acc.b * 0.35f, 0.95f) : (h ? C4(0.12f, 0.17f, 0.23f, 0.95f) : C4(0.06f, 0.085f, 0.115f, 0.92f));
        rect(r, bg); border(r, sel ? acc : (h ? cmul(acc, 0.8f) : C4(0.2f, 0.3f, 0.4f, 0.8f)));
        if (r.in(mx, my)) captured = true;
        text(r.x + r.w * 0.5f, r.y + (r.h - lineH(font)) * 0.5f, label, enabled ? (sel ? C4(1, 1, 1) : UI_TXT) : UI_DIM, font, 1);
        return enabled && click(r);
    }
    void bar(Rect r, float frac, Col c, Col bg = C4(0.02f, 0.03f, 0.05f, 0.9f)) { rect(r, bg); rect(Rect{ r.x + 1, r.y + 1, (r.w - 2) * clampf(frac, 0, 1), r.h - 2 }, c); }
    void setTip(const std::vector<std::string>& lines) { tip = lines; }
    void drawTip() {
        if (tip.empty()) return;
        float w = 0; for (auto& s : tip) w = tmax(w, textW(s, FONT_SMALL)); w += 16; float h = tip.size() * lineH(FONT_SMALL) + 12;
        float x = mx + 18, y = my + 18; if (x + w > W - 4) x = mx - w - 8; if (y + h > H - 4) y = my - h - 8;
        rect(Rect{ x, y, w, h }, C4(0.02f, 0.03f, 0.05f, 0.95f)); border(Rect{ x, y, w, h }, UI_LINE);
        for (size_t i = 0; i < tip.size(); i++) { const std::string& s = tip[i]; Col c = i == 0 ? UI_ACC : UI_TXT; if (!s.empty() && s[0] == '!') { text(x + 8, y + 6 + i * lineH(FONT_SMALL), s.substr(1), UI_BAD, FONT_SMALL); continue; } if (!s.empty() && s[0] == '~') { text(x + 8, y + 6 + i * lineH(FONT_SMALL), s.substr(1), UI_DIM, FONT_SMALL); continue; } text(x + 8, y + 6 + i * lineH(FONT_SMALL), s, c, FONT_SMALL); }
    }
};
