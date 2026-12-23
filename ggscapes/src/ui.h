// ui.h - the interface: immediate mode, colored like a sea chart. Everything is axis-aligned quads, clipped here on the processor.
#pragma once
#include "font_datum.h"
#include "render.h"

struct Col {
    float r, g, b;
};
static Col hex(u32 c) {
    Col k = { (c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f };
    return k;
}
static const Col PANEL = hex(0xDDE5E2), PANEL2 = hex(0xCBD6D4), INK = hex(0x16262F), SOFT = hex(0x4C6068), RULE = hex(0xA6B6B7), WATER = hex(0xA5CCDA),
                 MARK = hex(0xA01E68), LAND = hex(0xEFE3B8), WHITE = hex(0xF7FAF8);
enum { SMALL, BODY, HEAD, TITLE };

struct Input {
    float x, y, wheel;
    bool down, pressed, released, dbl, rpressed, rdown;
    std::vector<int> chars;
};
struct Ui {
    std::vector<UiV> v;
    Datum font;
    float k; // size of one design pixel
    Input in;
    float cx0, cy0, cx1, cy1;
    std::string active, editing, text, tip;
    bool captured; // the mouse is over a panel or held by a control

    void begin(const Input& i) {
        in = i;
        v.clear();
        captured = false;
        noClip();
        if (!in.down && !in.released) active.clear();
    }
    void noClip() {
        cx0 = cy0 = -1e9f;
        cx1 = cy1 = 1e9f;
    }
    void clip(float x, float y, float w, float h) {
        cx0 = x;
        cy0 = y;
        cx1 = x + w;
        cy1 = y + h;
    }
    bool over(float x, float y, float w, float h) const {
        return in.x >= tmax(x, cx0) && in.y >= tmax(y, cy0) && in.x < tmin(x + w, cx1) && in.y < tmin(y + h, cy1);
    }
    void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, float mode, Col c, float a) {
        float X0 = tmax(x0, cx0), Y0 = tmax(y0, cy0), X1 = tmin(x1, cx1), Y1 = tmin(y1, cy1);
        if (X1 <= X0 || Y1 <= Y0) return;
        float du = (u1 - u0) / (x1 - x0), dv = (v1 - v0) / (y1 - y0);
        UiV q[4] = { { X0, Y0, u0 + (X0 - x0) * du, v0 + (Y0 - y0) * dv, mode, c.r, c.g, c.b, a }, { X1, Y0, u0 + (X1 - x0) * du, v0 + (Y0 - y0) * dv, mode, c.r, c.g, c.b, a },
                     { X1, Y1, u0 + (X1 - x0) * du, v0 + (Y1 - y0) * dv, mode, c.r, c.g, c.b, a }, { X0, Y1, u0 + (X0 - x0) * du, v0 + (Y1 - y0) * dv, mode, c.r, c.g, c.b, a } };
        static const int ix[6] = { 0, 1, 2, 0, 2, 3 };
        for (int i : ix) v.push_back(q[i]);
    }
    static float R(float a) { return floorf(a + .5f); }
    void rect(float x, float y, float w, float h, Col c, float a = 1) { quad(R(x), R(y), R(x + w), R(y + h), 0, 0, 0, 0, 0, c, a); }
    void frame(float x, float y, float w, float h, float t, Col c) {
        t = tmax(1.0f, R(t));
        rect(x, y, w, t, c);
        rect(x, y + h - t, w, t, c);
        rect(x, y + t, t, h - 2 * t, c);
        rect(x + w - t, y + t, t, h - 2 * t, c);
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c, float a = 1) { // soft edged, not clipped
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
        if (l < .01f) return;
        float e = w * .5f + 1, nx = -dy / l * e, ny = dx / l * e;
        UiV q[4] = { { x0 + nx, y0 + ny, e, w * .5f, 3, c.r, c.g, c.b, a }, { x1 + nx, y1 + ny, e, w * .5f, 3, c.r, c.g, c.b, a },
                     { x1 - nx, y1 - ny, -e, w * .5f, 3, c.r, c.g, c.b, a }, { x0 - nx, y0 - ny, -e, w * .5f, 3, c.r, c.g, c.b, a } };
        static const int ix[6] = { 0, 1, 2, 0, 2, 3 };
        for (int i : ix) v.push_back(q[i]);
    }
    // y is the line the letters stand on. align: 0 left, 1 middle, 2 right
    float write(float x, float y, const std::string& t, int size, Col c, int align = 0, float maxW = 0) {
        const Datum::Size& z = font.s[size];
        std::string s = t;
        float w = font.width(s.c_str(), size);
        if (maxW > 0 && w > maxW) {
            while (!s.empty() && font.width((s + "...").c_str(), size) > maxW) s.pop_back();
            s += "...";
            w = font.width(s.c_str(), size);
        }
        if (align) x -= align == 1 ? (w - z.gap) * .5f : w - z.gap;
        float px = R(x);
        y = R(y);
        for (char ch : s) {
            const Datum::G& g = z.g[(u8)ch & 127];
            float gx = R(px) + g.ox, gy = y + g.oy - 1;
            if (ch != ' ') quad(gx, gy, gx + g.w, gy + g.h, g.u0, g.v0, g.u1, g.v1, 1, c, 1);
            px += g.adv;
        }
        return w;
    }
    float mid(float y, float h, int size) const { return y + (h + font.s[size].cap) * .5f; } // baseline that centers capitals in a row
    void wrap(float x, float& y, float w, const std::string& t, int size, Col c, float lead) {
        std::string ln, word;
        auto flush = [&]() {
            write(x, y, ln, size, c);
            y += lead;
            ln.clear();
        };
        for (size_t i = 0; i <= t.size(); i++) {
            if (i < t.size() && t[i] != ' ') {
                word += t[i];
                continue;
            }
            if (!ln.empty() && font.width((ln + " " + word).c_str(), size) > w) flush();
            ln += (ln.empty() ? "" : " ") + word;
            word.clear();
        }
        if (!ln.empty()) flush();
    }
    bool hit(const std::string& id, float x, float y, float w, float h) { // pressed and let go in the same place
        bool o = over(x, y, w, h);
        if (o && in.pressed) active = id;
        return active == id && in.released && o;
    }
    bool button(const std::string& id, float x, float y, float w, float h, const std::string& label, bool on = false, bool strong = false) {
        bool o = over(x, y, w, h), held = active == id && in.down && o, r = hit(id, x, y, w, h);
        Col face = on ? INK : strong ? MARK : held ? WATER : o ? WHITE : PANEL2;
        rect(x, y, w, h, face);
        if (!on && !strong) frame(x, y, w, h, k, o ? SOFT : RULE);
        write(x + w * .5f, mid(y, h, BODY), label, BODY, on || strong ? WHITE : INK, 1, w - 6 * k);
        return r;
    }
    int segments(const std::string& id, float x, float y, float w, float h, const char* const* names, int n, int cur) {
        float total = 0, at = x;
        std::vector<float> ws(n);
        for (int i = 0; i < n; i++) total += ws[i] = font.width(names[i], BODY) + 14 * k;
        int r = -1;
        for (int i = 0; i < n; i++) {
            float ww = ws[i] * w / total;
            if (button(id + names[i], at, y, ww + (i < n - 1 ? k : 0), h, names[i], i == cur) && i != cur) r = i;
            at += ww;
        }
        return r;
    }
    bool toggle(const std::string& id, float x, float& y, float w, const std::string& label, bool& on) {
        float h = 24 * k, s = 13 * k;
        bool o = over(x, y, w, h), r = hit(id, x, y, w, h);
        write(x, mid(y, h, BODY), label, BODY, INK);
        rect(x + w - s, y + (h - s) * .5f, s, s, on ? INK : WHITE);
        frame(x + w - s, y + (h - s) * .5f, s, s, k, o ? MARK : SOFT);
        if (on) rect(x + w - s + 4 * k, y + (h - s) * .5f + 4 * k, s - 8 * k, s - 8 * k, LAND);
        if (r) on = !on;
        y += h;
        return r;
    }
    static std::string num(float v, float step) {
        char b[32];
        snprintf(b, sizeof b, step >= 1 ? "%.0f" : step >= .1f ? "%.1f" : "%.2f", v);
        return b;
    }
    // Drag along the row. Double click types a number, right click goes back to the default.
    bool slider(const std::string& id, float x, float& y, float w, const std::string& label, float& val, float lo, float hi, float step, float def, const char* const* names = 0) {
        float h = 27 * k, ty = R(y + h - 7 * k), old = val;
        bool o = over(x, y, w, h);
        if (o && in.rpressed) val = def;
        if (o && in.dbl) {
            editing = id;
            text = num(val, step);
            active.clear();
        } else if (o && in.pressed && editing != id)
            active = id;
        if (active == id && in.down) val = lo + (hi - lo) * clampf((in.x - x) / w, 0, 1);
        if (editing == id) {
            for (int c : in.chars) {
                if (c == 8 && !text.empty()) text.pop_back();
                if ((c >= '0' && c <= '9') || c == '.' || c == '-') text += (char)c;
                if (c == 13) {
                    if (!text.empty()) val = strtof(text.c_str(), 0);
                    editing.clear();
                    break;
                }
                if (c == 27) editing.clear();
            }
            if (in.pressed && !o) editing.clear();
        }
        val = clampf(lo + floorf((val - lo) / step + .5f) * step, lo, hi);
        bool live = active == id || editing == id;
        float t = (val - lo) / (hi - lo), d = (def - lo) / (hi - lo);
        write(x, y + 15 * k, label, BODY, INK);
        std::string sv = editing == id ? text + "_" : names ? names[(int)(val + .5f)] : num(val, step);
        write(x + w, y + 15 * k, sv, BODY, live ? MARK : SOFT, 2, w - font.width(label.c_str(), BODY) - 8 * k);
        rect(x, ty, w, 2 * k, RULE);
        rect(x, ty, w * t, 2 * k, live || o ? MARK : INK);
        rect(x + w * d, ty - 2 * k, k, 6 * k, SOFT);
        rect(x + w * t - 2 * k, ty - 3 * k, 4 * k, 8 * k, live || o ? MARK : INK);
        y += h;
        return val != old;
    }
    void heading(float x, float& y, float w, const std::string& t) {
        y += 12 * k;
        write(x, y + 13 * k, t, HEAD, INK);
        y += 20 * k;
        rect(x, y, w, k, INK);
        y += 5 * k;
    }
};
