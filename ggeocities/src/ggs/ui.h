// ui.h - the interface: immediate mode, made like a circuit board. Green lacquer, cream print, copper runs and tinned pads.
#pragma once
#include "render.h"

struct Col {
    float r, g, b;
};
static Col hex(u32 c) {
    Col k = { (c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f };
    return k;
}
static Col mixc(Col a, Col b, float t) {
    Col k = { lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t) };
    return k;
}
// the same Windows 95 grays as the rest of ggeocities. MARK is the yellow of whatever is chosen, LITE the letters on dark ground.
static const Col BOARD = hex(0x007878), PANEL = hex(0xC0C0C0), PANEL2 = hex(0xB4B4B4), RAISED = hex(0xD4D4D4), EDGE = hex(0x808080), INK = hex(0x000000), SOFT = hex(0x484848), COPPER = hex(0x000080),
                 GOLD = hex(0x0000C8), RED = hex(0xC00000), DARK = hex(0x000000), LITE = hex(0xFFFFFF), MARK = hex(0xFFFF80), FIELD = hex(0xFFFFFF);
enum { SMALL, BODY, HEAD, TITLE };
static const Col KINDC[3] = { hex(0xFFFFFF), hex(0xFF6040), hex(0xFFE000) };

struct Input {
    float x = 0, y = 0, wheel = 0;
    bool down = false, pressed = false, released = false, dbl = false, rpressed = false, rdown = false, mdown = false, mpressed = false, ctrl = false, shift = false;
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
    Trace font;
    float k = 1; // size of one design pixel
    Input in;
    float cx0, cy0, cx1, cy1;
    std::string active, editing, text, tip;
    std::string picking; // the color that is open for choosing
    float ph = 0, ps = 0, pv = 0;
    std::string next, nextText;
    bool seen = false;    // the line being typed in was on show
    bool blocked = false; // a window lies on top: what is underneath does not react

    void begin(const Input& i) {
        in = i;
        v.clear();
        tip.clear();
        blocked = false;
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
    void type(const std::string& id, const std::string& t) { // from the next frame on
        next = id;
        nextText = t;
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
        return !blocked && in.x >= tmax(x, cx0) && in.y >= tmax(y, cy0) && in.x < tmin(x + w, cx1) && in.y < tmin(y + h, cy1);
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
    void plate(float x, float y, float w, float h, Col c, float = 4, float a = 1) { rect(x, y, w, h, c, a); }
    void outlined(float x, float y, float w, float h, Col face, Col rim, float = 4) {
        x = R(x), y = R(y), w = R(w), h = R(h);
        rect(x, y, w, h, rim);
        rect(x + k, y + k, w - 2 * k, h - 2 * k, face);
    }
    void bevel(float x, float y, float w, float h, Col face, bool in) { // raised or sunk, the way Windows 95 drew it
        x = R(x), y = R(y), w = R(w), h = R(h);
        const Col hi = hex(0xFFFFFF), lo = hex(0x808080), k0 = hex(0x000000);
        rect(x, y, w, h, face);
        rect(x, y, w, k, in ? lo : hi);
        rect(x, y, k, h, in ? lo : hi);
        rect(x, y + h - k, w, k, in ? hi : k0);
        rect(x + w - k, y, k, h, in ? hi : k0);
        if (in) {
            rect(x + k, y + k, w - 2 * k, k, k0);
            rect(x + k, y + k, k, h - 2 * k, k0);
        } else {
            rect(x + k, y + h - 2 * k, w - 2 * k, k, lo);
            rect(x + w - 2 * k, y + k, k, h - 2 * k, lo);
        }
    }
    void banner(float x, float y, float w, float h, const std::string& t) { // a title bar, navy into sky blue
        const Col a = hex(0x000080), b = hex(0x1084D0);
        shade(x, y, w, h, a, b, b, a);
        write(x + 5 * k, mid(y, h, BODY), t, BODY, LITE, 0, w - 8 * k);
    }
    void kindDot(float x, float y, float r, Col c) {
        dot_(x, y, r + k, DARK);
        dot_(x, y, r, c);
    }
    // a select box. The open list lies over everything else and is drawn last (drop)
    struct Drop {
        std::string id, got;
        std::vector<std::string> names;
        float x = 0, y = 0, w = 0, top = 0;
        int cur = 0, picked = 0;
        bool fresh = false;
    } dd;
    bool select(const std::string& id, float x, float& y, float w, const std::string& label, const std::vector<std::string>& names, int& v, float lw = -1) {
        const float h = 18 * k;
        if (lw < 0) lw = R(w * .38f);
        const float bx = x + lw, bw = w - lw;
        bool ch = false;
        if (dd.got == id) {
            ch = v != dd.picked;
            v = dd.picked;
            dd.got.clear();
        }
        const bool o = over(bx, y, bw, h);
        const int n = (int)names.size();
        if (!label.empty()) write(x, mid(y, h, BODY), label, BODY, INK, 0, lw - 4 * k);
        bevel(bx, y, bw, h, o ? hex(0xFFFFE0) : FIELD, true);
        write(bx + 5 * k, mid(y, h, BODY), v >= 0 && v < n ? names[v] : "", BODY, INK, 0, bw - 24 * k);
        bevel(bx + bw - 16 * k, y + 2 * k, 14 * k, h - 4 * k, PANEL, false);
        for (int i = 0; i < 4; i++) rect(bx + bw - (12.5f - i) * k, y + (7 + i) * k, (7 - 2 * i) * k, k, INK);
        if (hit(id, bx, y, bw, h)) {
            dd.id = id;
            dd.names = names;
            dd.x = bx;
            dd.y = y + h;
            dd.w = bw;
            for (const std::string& s : names) dd.w = tmax(dd.w, font.width(s.c_str(), BODY) + 24 * k);
            dd.cur = v;
            dd.top = -1;
            dd.fresh = true;
        }
        y += h + 4 * k;
        return ch;
    }
    void drop(float W, float H) {
        if (dd.id.empty()) return;
        const float row = 15 * k;
        const int n = (int)dd.names.size(), rows = tmin(n, tmax(4, (int)((H - 20 * k) / row) - 2));
        const float h = rows * row + 2 * k, x = clampf(dd.x, 2, W - dd.w - 2), y = tmax(2.0f, dd.y + h > H - 4 ? (dd.y - h - 18 * k > 0 ? dd.y - h - 18 * k : H - h - 4) : dd.y);
        if (dd.top < 0) dd.top = (float)(dd.cur - rows / 2);
        const bool in_ = over(x, y, dd.w, h);
        dd.top = clampf(dd.top - in.wheel * 3, 0, (float)(n - rows));
        rect(x + 3 * k, y + 3 * k, dd.w, h, DARK, .45f);
        outlined(x, y, dd.w, h, FIELD, INK);
        for (int i = 0; i < rows; i++) {
            const int q = i + (int)dd.top;
            const float ry = y + k + i * row;
            const bool o = over(x, ry, dd.w, row);
            if (o || (q == dd.cur && !in_)) rect(x + k, ry, dd.w - 2 * k, row, COPPER);
            write(x + 5 * k, mid(ry, row, BODY), dd.names[q], BODY, o || (q == dd.cur && !in_) ? LITE : INK, 0, dd.w - 14 * k);
            if (o && in.pressed && !dd.fresh) {
                dd.got = dd.id;
                dd.picked = q;
            }
        }
        if (n > rows) rect(x + dd.w - 5 * k, y + k + (h - 2 * k) * dd.top / n, 4 * k, (h - 2 * k) * rows / n, EDGE);
        if ((in.pressed && !dd.fresh) || in.rpressed || in.key(VK_ESCAPE)) dd.id.clear();
        dd.fresh = false;
    }
    void dot_(float x, float y, float r, Col c, bool ring = false) { quad(x - r, y - r, x + r, y + r, -1, -1, 1, 1, 5, c, ring ? -1.0f : 1.0f); }
    void shade(float x, float y, float w, float h, Col a, Col b, Col c, Col d) { // corners: top left, top right, bottom right, bottom left
        float X0 = tmax(x, cx0), Y0 = tmax(y, cy0), X1 = tmin(x + w, cx1), Y1 = tmin(y + h, cy1);
        if (X1 <= X0 || Y1 <= Y0) return;
        auto at = [&](float px, float py) {
            float u = (px - x) / w, t = (py - y) / h;
            auto m = [&](float p, float q, float r, float s) { return lerpf(lerpf(p, q, u), lerpf(s, r, u), t); };
            UiV e = { px, py, 0, 0, 0, m(a.r, b.r, c.r, d.r), m(a.g, b.g, c.g, d.g), m(a.b, b.b, c.b, d.b), 1 };
            return e;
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
        const Trace::Size& z = font.s[size];
        std::string s = t;
        float w = font.width(s.c_str(), size);
        if (maxW > 0 && w > maxW) {
            while (!s.empty() && font.width((s + "..").c_str(), size) > maxW) s.pop_back();
            s += "..";
            w = font.width(s.c_str(), size);
        }
        if (align) x -= align == 1 ? (w - z.gap) * .5f : w - z.gap;
        float px = R(x);
        y = R(y);
        for (char ch : s) {
            const Trace::G& g = z.g[(u8)ch & 127];
            float gx = R(px) + g.ox, gy = y + g.oy - 1;
            if (ch != ' ') quad(gx, gy, gx + g.w, gy + g.h, g.u0, g.v0, g.u1, g.v1, 1, c, 1);
            px += g.adv;
        }
        return w;
    }
    float mid(float y, float h, int size) const { return y + (h + font.s[size].cap) * .5f; } // baseline that centers capitals in a row
    void wrap(float x, float& y, float w, const std::string& t, int size, Col c, float lead, bool show = true) {
        std::string ln, word;
        auto flush = [&]() {
            if (show) write(x, y, ln, size, c);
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
        bevel(x, y, w, h, strong ? RED : on ? MARK : o ? RAISED : PANEL, on || held);
        write(x + w * .5f, mid(y, h, BODY) + (held ? k : 0), label, BODY, strong ? LITE : INK, 1, w - 6 * k);
        return r;
    }
    int segments(const std::string& id, float x, float y, float w, float h, const std::vector<std::string>& names, int cur) {
        float total = 0, at = x;
        int n = (int)names.size();
        std::vector<float> ws(n);
        for (int i = 0; i < n; i++) total += ws[i] = font.width(names[i].c_str(), BODY) + 14 * k;
        int r = -1;
        for (int i = 0; i < n; i++) {
            float ww = ws[i] * w / total;
            if (button(id + names[i], at, y, ww - (i < n - 1 ? 2 * k : 0), h, names[i], i == cur) && i != cur) r = i;
            at += ww;
        }
        return r;
    }
    bool toggle(const std::string& id, float x, float& y, float w, const std::string& label, bool& on) { // a small switch
        float h = 19 * k, sh = 12 * k, sy = R(y + (h - sh) * .5f);
        bool o = over(x, y, w, h), r = hit(id, x, y, w, h);
        bevel(x, sy, sh, sh, o ? hex(0xFFFFE0) : FIELD, true);
        if (on) rect(x + 4 * k, sy + 4 * k, 5 * k, 5 * k, COPPER);
        write(x + sh + 6 * k, mid(y, h, BODY), label, BODY, INK, 0, w - sh - 8 * k);
        if (r) on = !on;
        y += h;
        return r;
    }
    static std::string num(float v, float step) {
        char b[32];
        snprintf(b, sizeof b, step >= 1 ? "%.0f" : step >= .1f ? "%.1f" : step >= .01f ? "%.2f" : "%.3f", v);
        return b;
    }
    // Drag along the row. Double click types a number, right click goes back to the default.
    bool slider(const std::string& id, float x, float& y, float w, const std::string& label, float& val, float lo, float hi, float step, float def) {
        float h = 29 * k, ty = R(y + h - 7 * k), old = val;
        bool o = over(x, y, w, h);
        if (o && in.rpressed) val = def;
        if (o && in.dbl) {
            editing = id;
            text = num(val, step);
            active.clear();
        } else if (o && in.pressed && editing != id)
            active = id;
        if (active == id && in.down) {
            val = lo + (hi - lo) * clampf((in.x - x - 5 * k) / (w - 10 * k), 0, 1);
            val = clampf(floorf(val / step + .5f) * step, tmin(lo, hi), tmax(lo, hi));
        }
        if (editing == id) {
            for (int c : in.chars) {
                if (c == 8 && !text.empty()) text.pop_back();
                if ((c >= '0' && c <= '9') || c == '.' || c == '-') text += (char)c;
                if (c == 13) {
                    if (!text.empty()) val = strtof(text.c_str(), 0); // typed numbers may go past the ends
                    editing.clear();
                    break;
                }
                if (c == 27) editing.clear();
            }
            if (in.pressed && !o) editing.clear();
        }
        bool live = active == id || editing == id;
        seen = seen || editing == id;
        float t = clampf((val - lo) / (hi - lo), 0, 1), d = clampf((def - lo) / (hi - lo), 0, 1), tx = x + 5 * k, tw = w - 10 * k;
        std::string sv = editing == id ? text + "_" : num(val, step);
        write(x, y + 14 * k, label, BODY, INK, 0, w - font.width(sv.c_str(), BODY) - 8 * k);
        write(x + w, y + 14 * k, sv, BODY, live ? GOLD : SOFT, 2);
        rect(tx, ty - k, tw, k, EDGE);
        rect(tx, ty, tw, k, LITE);
        rect(tx + tw * d, ty - 4 * k, k, 8 * k, EDGE);
        bevel(tx + tw * t - 4 * k, ty - 6 * k, 8 * k, 12 * k, live || o ? MARK : RAISED, false);
        y += h;
        return val != old;
    }
    // A line to type in. True when it was changed: Enter, or a click somewhere else. Esc leaves it as it was.
    bool field(const std::string& id, float x, float y, float w, float h, std::string& val, const char* empty, size_t most = 60, bool live = false) {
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
            if (live && val != text) {
                val = text;
                if (!done) {
                    seen = true;
                    done = false;
                    drawField(id, x, y, w, h, val, empty, true, o);
                    return true;
                }
            }
            if (done) {
                done = val != text;
                val = text;
                editing.clear();
            }
        } else if (o && in.pressed) // from the next frame on, so that whatever was being typed elsewhere is kept first
            type(id, val);
        ed = editing == id;
        seen = seen || ed;
        drawField(id, x, y, w, h, val, empty, ed, o);
        return done;
    }
    void drawField(const std::string&, float x, float y, float w, float h, const std::string& val, const char* empty, bool ed, bool o) {
        bevel(x, y, w, h, o && !ed ? hex(0xFFFFE0) : FIELD, true);
        std::string t = ed ? text + "_" : val;
        while (ed && t.size() > 2 && font.width(t.c_str(), BODY) > w - 14 * k) t.erase(0, 1);
        write(x + 7 * k, mid(y, h, BODY), t.empty() ? empty : t, BODY, t.empty() ? SOFT : INK, 0, w - 12 * k);
    }
    static Col col(vec3 c) {
        Col q = { clampf(c.x, 0, 1), clampf(c.y, 0, 1), clampf(c.z, 0, 1) };
        return q;
    }
    // A color: click it and a field of shades, a strip of hues and its number open underneath
    bool color(const std::string& id, float x, float& y, float w, const std::string& label, float* c, const float* def = 0) {
        float h = 27 * k, sw = 58 * k;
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
        write(x, mid(y, h, BODY), label, BODY, INK, 0, w - sw - 8 * k);
        outlined(x + w - sw, y + 4 * k, sw, h - 8 * k, col(V(c[0], c[1], c[2])), open || o ? INK : EDGE);
        y += h;
        if (open) {
            vec3 now = hsv(ph, ps, pv);
            if (len(now - V(c[0], c[1], c[2])) > .004f) toHsv(V(c[0], c[1], c[2]), ph, ps, pv);
            float sh = 96 * k;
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
            dot_(mx, my, 6 * k, pv > .5f ? DARK : LITE, true);
            rect(x + ph * w - k, y + sh + 4 * k, 3 * k, 18 * k, INK);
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
};
