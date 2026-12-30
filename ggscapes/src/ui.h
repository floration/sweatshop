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
    bool down, pressed, released, dbl, rpressed, rdown, ctrl, shift;
    std::vector<int> chars, keys; // letters typed, and keys pressed
    bool key(int k) const {
        for (int q : keys)
            if (q == k) return true;
        return false;
    }
};
static vec3 hsv(float h, float s, float v) {
    auto f = [&](float n) {
        float k = fmodf(n + h * 6, 6.0f);
        return v - v * s * clampf(tmin(k, 4 - k), 0, 1);
    };
    return V(f(5), f(3), f(1));
}
static void toHsv(vec3 c, float& h, float& s, float& v) {
    float hi = tmax(c.x, tmax(c.y, c.z)), lo = tmin(c.x, tmin(c.y, c.z)), d = hi - lo;
    v = hi;
    s = hi > 0 ? d / hi : 0;
    if (d < 1e-5f) return; // a gray keeps the hue it had
    h = (hi == c.x ? (c.y - c.z) / d : hi == c.y ? 2 + (c.z - c.x) / d : 4 + (c.x - c.y) / d) / 6;
    if (h < 0) h += 1;
}
struct Ui {
    std::vector<UiV> v;
    Datum font;
    float k; // size of one design pixel
    Input in;
    float cx0, cy0, cx1, cy1;
    std::string active, editing, text, tip;
    bool captured; // the mouse is over a panel or held by a control
    std::string picking; // the color that is open for choosing
    float ph = 0, ps = 0, pv = 0;
    std::string next, nextText;
    bool seen = false; // the line being typed in was on show

    // ---- for whoever cannot see the window (ai.h): every control that was drawn, also those that are scrolled out of sight, and every word
    struct Ctl {
        std::string id, kind, label, value, section;
        float x, y, w, h, x0, y0, x1, y1; // where it is, and the part of the window it can show in
        float lo, hi, step;
        const char* const* names;
        int layer, region; // region: which panel to scroll to get to it
        bool on;
    };
    struct Word {
        float x, y;
        int layer;
        std::string t;
    };
    bool record = false;
    int layer = 0, region = 0;
    std::string section;
    std::vector<Ctl> ctl;
    std::vector<Word> words;
    void mark(const std::string& id, const char* kind, const std::string& label, const std::string& value, float x, float y, float w, float h, bool on = false) {
        if (record) ctl.push_back({ id, kind, label, value, section, x, y, w, h, cx0, cy0, cx1, cy1, 0, 0, 0, 0, layer, region, on });
    }
    void name(const char* kind, const std::string& label, const std::string& value = "", bool on = false) { // the last one is this
        if (!record || ctl.empty()) return;
        Ctl& c = ctl.back();
        c.kind = kind, c.label = label, c.value = value, c.on = on;
    }

    void begin(const Input& i) {
        in = i;
        v.clear();
        ctl.clear();
        words.clear();
        section.clear();
        layer = region = 0;
        captured = false;
        noClip();
        if (!in.down && !in.released) active.clear();
        if (!seen) editing.clear();
        if (!next.empty()) {
            editing = next;
            text = nextText;
            next.clear();
        }
        seen = false;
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
    void shade(float x, float y, float w, float h, Col a, Col b, Col c, Col d) { // corners: top left, top right, bottom right, bottom left
        float X0 = tmax(x, cx0), Y0 = tmax(y, cy0), X1 = tmin(x + w, cx1), Y1 = tmin(y + h, cy1);
        if (X1 <= X0 || Y1 <= Y0) return;
        auto at = [&](float px, float py) {
            float u = (px - x) / w, t = (py - y) / h;
            auto m = [&](float p, float q, float r, float s) { return lerpf(lerpf(p, q, u), lerpf(s, r, u), t); };
            UiV k = { px, py, 0, 0, 0, m(a.r, b.r, c.r, d.r), m(a.g, b.g, c.g, d.g), m(a.b, b.b, c.b, d.b), 1 };
            return k;
        };
        UiV q[4] = { at(X0, Y0), at(X1, Y0), at(X1, Y1), at(X0, Y1) };
        static const int ix[6] = { 0, 1, 2, 0, 2, 3 };
        for (int i : ix) v.push_back(q[i]);
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c, float a = 1) { // soft edged
        float t0 = 0, t1 = 1, p[4] = { x0 - x1, x1 - x0, y0 - y1, y1 - y0 }, q0[4] = { x0 - cx0, cx1 - x0, y0 - cy0, cy1 - y0 };
        for (int i = 0; i < 4; i++) {
            if (p[i] == 0) {
                if (q0[i] < 0) return;
                continue;
            }
            float t = q0[i] / p[i];
            if (p[i] < 0) t0 = tmax(t0, t);
            else t1 = tmin(t1, t);
        }
        if (t0 >= t1) return;
        float ex = x1 - x0, ey = y1 - y0;
        x1 = x0 + ex * t1;
        y1 = y0 + ey * t1;
        x0 += ex * t0;
        y0 += ey * t0;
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
        if (record && !t.empty()) words.push_back({ x - (align == 2), y, layer, t });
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
    void wrap(float x, float& y, float w, const std::string& t, int size, Col c, float lead, bool draw = true) { // or only how far down it would go
        std::string ln, word;
        auto flush = [&]() {
            if (draw) write(x, y, ln, size, c);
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
        mark(id, "button", "", "", x, y, w, h);
        if (o && in.pressed) active = id;
        return active == id && in.released && o;
    }
    bool button(const std::string& id, float x, float y, float w, float h, const std::string& label, bool on = false, bool strong = false) {
        bool o = over(x, y, w, h), held = active == id && in.down && o, r = hit(id, x, y, w, h);
        name("button", label, "", on);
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
        name("switch", label, on ? "on" : "off", on);
        y += h;
        return r;
    }
    static std::string num(float v, float step) {
        char b[32];
        snprintf(b, sizeof b, step >= 1 ? "%.0f" : step >= .1f ? "%.1f" : "%.2f", v);
        return b;
    }
    // Drag along the row. Double click types a number, right click goes back to the default.
    bool slider(const std::string& id, float x, float& y, float w, const std::string& label, float& val, float lo, float hi, float step, float def, const char* const* names = 0, const char* reads = 0) {
        float h = 27 * k, ty = R(y + h - 7 * k), old = val;
        bool o = over(x, y, w, h);
        if (o && in.rpressed) val = def;
        if (o && in.dbl) {
            editing = id;
            text = num(val, step);
            active.clear();
        } else if (o && in.pressed && editing != id)
            active = id;
        // a very long range moves slowly near nothing and faster further out
        bool deep = (hi - lo) / step > 2500;
        float side = lo < 0 ? .5f : 0;
        auto place = [&](float v1) {
            if (!deep) return (v1 - lo) / (hi - lo);
            if (lo < 0 && v1 < 0) return side - side * cbrtf(v1 / lo);
            float from = tmax(lo, 0.0f);
            return side + (1 - side) * cbrtf((v1 - from) / (hi - from));
        };
        if (active == id && in.down) {
            float q = clampf((in.x - x) / w, 0, 1), from = tmax(lo, 0.0f);
            if (!deep) val = lo + (hi - lo) * q;
            else if (q < side) val = lo * powf((side - q) / side, 3);
            else val = from + (hi - from) * powf((q - side) / (1 - side), 3);
        }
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
        if (val != old && val != def) val = clampf(floorf(val / step + .5f) * step, lo, hi); // a value nobody touched stays exactly what it is
        bool live = active == id || editing == id;
        seen = seen || editing == id;
        float t = clampf(place(val), 0, 1), d = clampf(place(clampf(def, lo, hi)), 0, 1);
        write(x, y + 15 * k, label, BODY, INK);
        std::string sv = editing == id ? text + "_" : reads ? reads : names ? names[(int)(val + .5f)] : num(val, step);
        write(x + w, y + 15 * k, sv, BODY, live ? MARK : SOFT, 2, w - font.width(label.c_str(), BODY) - 8 * k);
        rect(x, ty, w, 2 * k, RULE);
        rect(x, ty, w * t, 2 * k, live || o ? MARK : INK);
        rect(x + w * d, ty - 2 * k, k, 6 * k, SOFT);
        rect(x + w * t - 2 * k, ty - 3 * k, 4 * k, 8 * k, live || o ? MARK : INK);
        if (record) {
            mark(id, "slider", label, names ? names[(int)(val + .5f)] : num(val, step), x, y, w, h);
            Ctl& c = ctl.back();
            c.lo = lo, c.hi = hi, c.step = step, c.names = names;
        }
        y += h;
        return val != old;
    }
    // A line to type in. True when it was changed: Enter, or a click somewhere else. Esc leaves it as it was.
    bool field(const std::string& id, float x, float y, float w, float h, std::string& val, const char* empty, size_t most = 40) {
        bool ed = editing == id, o = over(x, y, w, h), done = false;
        if (ed) {
            for (int c : in.chars) {
                if (c == 8 && !text.empty()) text.pop_back();
                if (c >= 32 && c < 127 && text.size() < most) text += (char)c;
                if (c == 13) done = true;
                if (c == 27) {
                    editing.clear();
                    return false;
                }
            }
            if (in.pressed && !o) done = true;
            if (done) {
                done = val != text;
                val = text;
                editing.clear();
            }
        } else if (o && in.pressed) { // from the next frame on, so that whatever was being typed elsewhere is kept first
            next = id;
            nextText = val;
        }
        ed = editing == id;
        seen = seen || ed;
        mark(id, "text", empty, val, x, y, w, h);
        rect(x, y, w, h, WHITE);
        frame(x, y, w, h, k, ed ? MARK : o ? SOFT : RULE);
        std::string t = ed ? text + "_" : val;
        while (ed && t.size() > 2 && font.width(t.c_str(), BODY) > w - 14 * k) t.erase(0, 1);
        write(x + 7 * k, mid(y, h, BODY), t.empty() ? empty : t, BODY, t.empty() ? SOFT : INK, 0, w - 12 * k);
        return done;
    }
    static Col col(vec3 c) {
        Col k = { clampf(c.x, 0, 1), clampf(c.y, 0, 1), clampf(c.z, 0, 1) };
        return k;
    }
    // A color: click it and a field of shades, a strip of hues and its number open underneath
    bool color(const std::string& id, float x, float& y, float w, const std::string& label, float* c, const float* def = 0) {
        float h = 26 * k, sw = 58 * k;
        vec3 was = V(c[0], c[1], c[2]);
        bool o = over(x, y, w, h), open = picking == id;
        if (o && in.rpressed && def) memcpy(c, def, 12);
        if (hit(id, x, y, w, h)) {
            picking = open ? "" : id;
            open = !open;
            if (open) {
                ph = 0;
                toHsv(was, ph, ps, pv);
            }
        }
        if (record) {
            char b[16];
            snprintf(b, sizeof b, "#%06x", (unsigned)((u32)(clampf(c[0], 0, 1) * 255 + .5f) << 16 | (u32)(clampf(c[1], 0, 1) * 255 + .5f) << 8 | (u32)(clampf(c[2], 0, 1) * 255 + .5f)));
            name("color", label, b, open);
        }
        write(x, mid(y, h, BODY), label, BODY, INK, 0, w - sw - 8 * k);
        rect(x + w - sw, y + 4 * k, sw, h - 8 * k, col(V(c[0], c[1], c[2])));
        frame(x + w - sw, y + 4 * k, sw, h - 8 * k, k, open || o ? MARK : SOFT);
        y += h;
        if (open) {
            vec3 now = hsv(ph, ps, pv);
            if (len(now - V(c[0], c[1], c[2])) > .004f) toHsv(V(c[0], c[1], c[2]), ph, ps, pv);
            float sh = 96 * k;
            mark(id + "sv", "area", label + ": shades, gray to full from left to right, dark at the bottom", "", x, y, w, sh);
            mark(id + "h", "area", label + ": hues", "", x, y + sh + 4 * k, w, 18 * k);
            const int N = 24;
            for (int i = 0; i < N; i++) {
                Col a = col(hsv(ph, i / (float)N, 1)), b = col(hsv(ph, (i + 1) / (float)N, 1)), z = { 0, 0, 0 };
                shade(x + w * i / N, y, w / N + .5f, sh, a, b, z, z);
                Col p = col(hsv(i / (float)N, 1, 1)), q = col(hsv((i + 1) / (float)N, 1, 1));
                shade(x + w * i / N, y + sh + 6 * k, w / N + .5f, 14 * k, p, q, q, p);
            }
            if (in.pressed && over(x, y, w, sh)) active = id + "sv";
            if (in.pressed && over(x, y + sh + 4 * k, w, 18 * k)) active = id + "h";
            bool moved = false;
            if (active == id + "sv" && in.down) {
                ps = clampf((in.x - x) / w, 0, 1);
                pv = 1 - clampf((in.y - y) / sh, 0, 1);
                moved = true;
            }
            if (active == id + "h" && in.down) {
                ph = clampf((in.x - x) / w, 0, .9999f);
                moved = true;
            }
            if (moved) {
                now = hsv(ph, ps, pv);
                memcpy(c, &now, 12);
            }
            float mx = x + ps * w, my = y + (1 - pv) * sh;
            frame(mx - 4 * k, my - 4 * k, 8 * k, 8 * k, k, pv > .5f ? INK : WHITE);
            frame(x + ph * w - 2 * k, y + sh + 4 * k, 5 * k, 18 * k, k, INK);
            char b[16];
            snprintf(b, sizeof b, "%06x", (unsigned)((u32)(clampf(c[0], 0, 1) * 255 + .5f) << 16 | (u32)(clampf(c[1], 0, 1) * 255 + .5f) << 8 | (u32)(clampf(c[2], 0, 1) * 255 + .5f)));
            std::string t = b;
            if (field(id + "hex", x, y + sh + 27 * k, 90 * k, 22 * k, t, "", 7)) {
                if (!t.empty() && t[0] == '#') t.erase(0, 1);
                char* e;
                u32 q = (u32)strtoul(t.c_str(), &e, 16);
                if (t.size() == 6 && !*e) {
                    Col n = hex(q);
                    memcpy(c, &n, 12);
                }
            }
            y += sh + 56 * k;
        }
        return len(V(c[0], c[1], c[2]) - was) > 0;
    }
    void heading(float x, float& y, float w, const std::string& t) {
        if (record) section = t;
        y += 12 * k;
        write(x, y + 13 * k, t, HEAD, INK);
        y += 20 * k;
        rect(x, y, w, k, INK);
        y += 5 * k;
    }
};
