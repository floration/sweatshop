// ui.h - the immediate-mode toolkit every editor is made of. Popups (lists, icon sheets, the color picker) hand their
// result back to the widget that opened them on the next frame, so nothing holds a pointer into data that may move.
#pragma once
#include "fonts.h"
#include "audio.h"

static const Col INK = { 226, 226, 222, 255 }, DIM = { 138, 138, 142, 255 }, PANEL = { 15, 15, 18, 236 }, FIELD = { 36, 36, 41, 255 }, HOT = { 60, 60, 67, 255 }, LINE = { 74, 74, 82, 255 }, SEL = { 222, 222, 216, 255 }, BLACK = { 8, 8, 10, 255 };

struct Ui {
    float mx = 0, my = 0, dx = 0, dy = 0, wheel = 0; bool down[3] = {}, hit[3] = {}, up[3] = {}; std::string chars; bool key[256] = {}, khit[256] = {}; bool blocked = false, over = false; float time = 0;
    u32 active = 0; float pressX = 0, accum = 0; bool moved = false;
    u32 edit = 0; std::string buf; Rect editR = {}; bool commit = false, editSeen = false;
    enum { POP_NONE, POP_LIST, POP_ICON, POP_COLOR }; int pop = 0; u32 popId = 0, resId = 0; int res = 0; Rect popR = {}; std::vector<std::string> items; int popSel = 0; float popScroll = 0; float hsv[3] = {}; u8 pcol[4] = {}; bool popFresh = false; std::string tip, find;

    static u32 id(const std::string& s, float x, float y) { u32 h = 2166136261u; for (char c : s) h = (h ^ (u8)c) * 16777619u; return (h ^ ((u32)(int)x * 73856093u) ^ ((u32)(int)y * 19349663u)) | 1; }
    void begin() { blocked = pop && popR.has(mx, my); over = blocked || active; tip.clear(); commit = edit && hit[0] && !editR.has(mx, my); editSeen = false; if (pop && hit[0] && !popR.has(mx, my) && !popFresh) { pop = 0; for (bool& b : hit) b = false; blocked = true; } popFresh = false; }
    bool in(Rect r) { return !blocked && r.has(mx, my) && G.clip.has(mx, my); }
    void solid(Rect r) { if (r.has(mx, my)) over = true; }   // stops clicks reaching the 3D view behind
    bool typing() { return edit != 0 || (pop == POP_LIST || pop == POP_ICON); }
    bool ctrl() { return key[VK_CONTROL]; } bool shift() { return key[VK_SHIFT]; }

    void panel(float x, float y, float w, float h, const char* title = 0) { Rect r = { x, y, w, h }; solid(r); G.rect(x, y, w, h, PANEL); G.box(x, y, w, h, LINE); if (title) { G.grad(x + 1, y + 1, w - 2, 12, C(70, 70, 77), C(34, 34, 39)); G.text(x + 5, y + 2, title, INK, 1); } }
    bool button(float x, float y, float w, const std::string& s, int icon = 0, bool on = false, const char* hint = 0) {
        Rect r = { x, y, w, 13 }; bool h = in(r); if (h) over = true; if (h && hint) tip = hint; Col t = on ? SEL : h ? C(92, 92, 100) : C(58, 58, 65), b = on ? C(168, 168, 164) : h ? C(56, 56, 62) : C(34, 34, 39); G.grad(x, y, w, 13, t, b); G.box(x, y, w, 13, on ? SEL : LINE); Col k = on ? BLACK : INK;
        float tw = (float)G.textW(s), iw = icon ? 10.f : 0.f, tx = x + floorf((w - tw - iw - (icon && s.size() ? 2 : 0)) / 2); if (icon) { G.icon(tx + (s.empty() ? 1 : 0), y + 2, icon, k); tx += 12; } if (s.size()) G.text(tx, y + 3, tw > w - 4 ? G.fit(s, w - 4 - iw) : s, k); if (h && hit[0]) { A.ui(S_TICK, .3f); return true; } return false;
    }
    bool iconBtn(float x, float y, int icon, const char* hint, bool on = false) { return button(x, y, 14, "", icon, on, hint); }
    bool check(float x, float y, float w, const std::string& s, bool& v) { Rect r = { x, y, w, 12 }; bool h = in(r); if (h) over = true; G.rect(x, y + 1, 10, 10, h ? HOT : FIELD); G.box(x, y + 1, 10, 10, LINE); if (v) G.icon(x + 1, y + 1, 13, INK); G.textFit(x + 14, y + 2, w - 14, s, h ? INK : DIM); if (h && hit[0]) { v = !v; A.ui(S_TICK, .3f); return true; } return false; }

    // a text box; live edits. Enter, Escape or a click elsewhere ends it
    bool textCore(u32 i, Rect r, std::string& s, bool live, bool multi = false) {
        bool h = in(r), ch = false; if (h) over = true; if (edit != i && h && hit[0]) { edit = i; buf = s; editR = r; commit = false; }
        G.rect(r.x, r.y, r.w, r.h, edit == i ? BLACK : h ? HOT : FIELD); G.box(r.x, r.y, r.w, r.h, edit == i ? SEL : LINE);
        if (edit == i) { editSeen = true; editR = r; for (char c : chars) { if (c == 8) { if (buf.size()) buf.pop_back(); } else if (c == 13) { if (multi && shift()) buf += '\n'; else commit = true; } else if (c == 27) commit = true; else if (c >= 32 && c < 127 && buf.size() < 400) buf += c; } if (live && buf != s) { s = buf; ch = true; } if (commit) { if (buf != s) { s = buf; ch = true; } edit = 0; commit = false; } }
        const std::string& d = edit == i ? buf : s; std::string v = d; for (char& c : v) if (c == '\n') c = '/'; while (v.size() && G.textW(v) > r.w - 8) { if (edit == i) v.erase(0, 1); else v.pop_back(); } G.text(r.x + 3, r.y + 2, v, INK); if (edit == i && fmodf(time, 1) < .5f) G.rect(r.x + 4 + G.textW(v), r.y + 2, 1, 9, INK); return ch;
    }
    bool field(float x, float y, float w, const std::string& label, std::string& s, bool multi = false) { float lw = label.size() ? 44.f : 0.f; if (lw) G.textFit(x, y + 2, lw - 2, label, DIM); Rect r = { x + lw, y, w - lw, 12 }; return textCore(id("t" + label, x, y), r, s, true, multi); }
    // drag sideways to change (Shift = fine), or click to type a number
    bool num(float x, float y, float w, const std::string& label, float& v, float sp, float lo, float hi, const char* fmt = "%.2f") {
        float lw = label.size() ? tmin(w * .5f, 62.f) : 0; u32 i = id("n" + label, x, y); Rect r = { x + lw, y, w - lw, 12 }; if (lw) G.textFit(x, y + 2, lw - 2, label, DIM);
        if (edit == i) { std::string s = buf, old = buf; char o[40]; snprintf(o, 40, "%g", v); std::string cur = o; if (textCore(i, r, cur, false)) { float q = (float)atof(cur.c_str()); q = clampf(q, lo, hi); bool ch = q != v; v = q; return ch; } return false; }
        bool h = in(r), ch = false; if (h) over = true; if (h && hit[0]) { active = i; pressX = mx; moved = false; }
        if (active == i) { over = true; if (fabsf(mx - pressX) > 2) moved = true; if (moved && dx != 0) { float q = clampf(v + dx * sp * (shift() ? .1f : 1), lo, hi); ch = q != v; v = q; } if (up[0]) { active = 0; if (!moved) { edit = i; char b[40]; snprintf(b, 40, "%g", v); buf = b; editR = r; editSeen = true; } } }
        G.rect(r.x, y, r.w, 12, h || active == i ? HOT : FIELD); if (hi - lo < 1e4f) G.rect(r.x, y + 10, r.w * clampf((v - lo) / (hi - lo), 0, 1), 2, C(150, 150, 152)); G.box(r.x, y, r.w, 12, LINE); char b[40]; snprintf(b, 40, fmt, v); G.textFit(r.x + 3, y + 2, r.w - 4, b, INK); return ch;
    }
    bool numi(float x, float y, float w, const std::string& label, int& v, int lo, int hi) { static float acc = 0; static u32 last = 0; u32 i = id("n" + label, x, y); if (last != i && active == i) { last = i; acc = (float)v; } float f = active == i ? acc : (float)v; if (num(x, y, w, label, f, .12f, (float)lo, (float)hi, "%.0f")) { if (active == i) acc = f; int q = clampi((int)floorf(f + .5f), lo, hi); if (q != v) { v = q; return true; } } if (active != i && last == i) last = 0; return false; }
    bool vec(float x, float y, float w, const char* label, vec3& v, float sp, float lo = -9999, float hi = 9999) { static const Col AX[3] = { {214,96,88,255},{112,190,104,255},{104,140,224,255} }; G.textFit(x, y + 2, 40, label, DIM); float cw = floorf((w - 42) / 3); bool ch = false; for (int k = 0; k < 3; k++) { char n[2] = { 0, 0 }; float cx = x + 42 + k * cw; std::string key = std::string(label) + (char)('x' + k); u32 save = id(key, cx, y); (void)save; (void)n; ch |= num(cx, y, cw - 1, "", v[k], sp, lo, hi); G.rect(cx, y, 2, 12, AX[k]); } return ch; }

    void openPop(int kind, u32 i, Rect at, float w, float h) { pop = kind; popId = i; popFresh = true; popScroll = 0; find.clear(); popR = Rect{ clampf(at.x, 2, tmax(2.f, R.W - w - 2)), at.y + at.h, w, h }; if (popR.y + h > R.H - 2) popR.y = tmax(2.f, at.y - h); if (popR.y + h > R.H - 2) popR.h = R.H - 2 - popR.y; }
    bool combo(float x, float y, float w, const std::string& label, int& v, int n, const std::function<std::string(int)>& name, int first = 0) {   // first = -1 adds a "none" entry
        float lw = label.size() ? tmin(w * .4f, 54.f) : 0; u32 i = id("c" + label, x, y); Rect r = { x + lw, y, w - lw, 12 }; if (lw) G.textFit(x, y + 2, lw - 2, label, DIM); bool h = in(r); if (h) over = true; G.rect(r.x, y, r.w, 12, h ? HOT : FIELD); G.box(r.x, y, r.w, 12, LINE); G.textFit(r.x + 3, y + 2, r.w - 16, v < first || v >= n ? "none" : v < 0 ? "none" : name(v), INK); G.icon(r.x + r.w - 10, y + 2, 19, DIM);
        if (h && hit[0]) { items.clear(); for (int k = first; k < n; k++) items.push_back(k < 0 ? "none" : name(k)); popSel = v - first; float ph = tmin(tmin(210.f, R.H - 8.f), items.size() * 11.f + 18); openPop(POP_LIST, i, r, tmax(r.w, 110.f), ph); popScroll = tmax(0.f, popSel * 11.f - ph / 2); }
        if (resId == i) { resId = 0; int q = res + first; if (q != v) { v = q; return true; } } return false;
    }
    bool combo(float x, float y, float w, const std::string& label, int& v, const char* const* names, int n) { return combo(x, y, w, label, v, n, [=](int i) { return std::string(names[i]); }); }
    int menu(float x, float y, float w, const std::string& s, int icon, int n, const std::function<std::string(int)>& name) {   // a button that opens a list; returns the choice or -1
        u32 i = id("m" + s, x, y); if (button(x, y, w, s, icon)) { items.clear(); for (int k = 0; k < n; k++) items.push_back(name(k)); popSel = -1; openPop(POP_LIST, i, Rect{ x, y, w, 13 }, tmax(w, 120.f), tmin(tmin(230.f, R.H - 8.f), n * 11.f + 18)); } if (resId == i) { resId = 0; return res; } return -1;
    }
    bool iconPick(float x, float y, float w, const std::string& label, int& v) { G.textFit(x, y + 2, 40, label, DIM); u32 i = id("i" + label, x, y); if (button(x + 54, y, w - 54, ICONS[v].name, v)) { items.clear(); for (int k = 0; k < ICON_COUNT; k++) items.push_back(ICONS[k].name); popSel = v; openPop(POP_ICON, i, Rect{ x + 54, y, w - 54, 13 }, 214, 228); } if (resId == i) { resId = 0; if (res != v) { v = res; return true; } } return false; }
    static void toHsv(const u8* c, float* h) { float r = c[0] / 255.f, g = c[1] / 255.f, b = c[2] / 255.f, mx = tmax(r, tmax(g, b)), mn = tmin(r, tmin(g, b)), d = mx - mn; h[2] = mx; h[1] = mx > 0 ? d / mx : 0; if (d > 0) { float q = mx == r ? (g - b) / d : mx == g ? 2 + (b - r) / d : 4 + (r - g) / d; h[0] = q / 6; if (h[0] < 0) h[0] += 1; } }
    static void toRgb(const float* h, u8* c) { float q = h[0] * 6, f = q - floorf(q), v = h[2], p = v * (1 - h[1]), s = v * (1 - h[1] * f), t = v * (1 - h[1] * (1 - f)), r, g, b; switch ((int)q % 6) { case 0: r = v; g = t; b = p; break; case 1: r = s; g = v; b = p; break; case 2: r = p; g = v; b = t; break; case 3: r = p; g = s; b = v; break; case 4: r = t; g = p; b = v; break; default: r = v; g = p; b = s; } c[0] = (u8)(r * 255 + .5f); c[1] = (u8)(g * 255 + .5f); c[2] = (u8)(b * 255 + .5f); }
    void swatch(float x, float y, float w, float h, const u8* c) { for (int j = 0; j * 4 < h; j++) for (int k = 0; k * 4 < w; k++) if (c[3] < 255) G.rect(x + k * 4, y + j * 4, tmin(4.f, w - k * 4), tmin(4.f, h - j * 4), (j + k) & 1 ? C(110, 110, 110) : C(60, 60, 60)); G.rect(x, y, w, h, C(c)); G.box(x, y, w, h, LINE); }
    bool color(float x, float y, float w, const std::string& label, u8* c) {
        G.textFit(x, y + 2, w - 40, label, DIM); u32 i = id("k" + label, x, y); Rect r = { x + w - 38, y, 38, 12 }; bool h = in(r); if (h) over = true; swatch(r.x, r.y, r.w, r.h, c); if (h) G.box(r.x, r.y, r.w, r.h, SEL);
        if (h && hit[0]) { memcpy(pcol, c, 4); toHsv(c, hsv); openPop(POP_COLOR, i, r, 124, 148); } if (pop == POP_COLOR && popId == i && memcmp(pcol, c, 4)) { memcpy(c, pcol, 4); return true; } return false;
    }
    bool colorf(float x, float y, float w, const std::string& label, float* c, int n = 3) { u8 b[4] = { 0, 0, 0, 255 }; float k = 1; for (int i = 0; i < 3; i++) k = tmax(k, c[i]); for (int i = 0; i < n; i++) b[i] = (u8)(clampf(c[i] / (i < 3 ? k : 1), 0, 1) * 255 + .5f); if (!color(x, y, w, label, b)) return false; for (int i = 0; i < n; i++) c[i] = b[i] / 255.f; return true; }
    // a scrolling list; returns true when the choice changed
    bool list(Rect r, int n, int& sel, float& scroll, const std::function<std::string(int)>& name, const std::function<int(int)>& icon = nullptr) {
        solid(r); G.rect(r.x, r.y, r.w, r.h, C(9, 9, 11, 235)); G.box(r.x, r.y, r.w, r.h, LINE); bool ch = false; float total = n * 11.f, view = r.h - 2; if (in(r) && wheel != 0) { scroll -= wheel * 33; wheel = 0; } scroll = clampf(scroll, 0, tmax(0.f, total - view)); G.push(Rect{ r.x + 1, r.y + 1, r.w - 2, r.h - 2 });
        for (int i = tmax(0, (int)(scroll / 11)); i < n && i * 11 - scroll < view; i++) { Rect q = { r.x + 1, r.y + 1 + i * 11 - floorf(scroll), r.w - 2, 11 }; bool h = in(q); if (i == sel) G.rect(q.x, q.y, q.w, q.h, SEL); else if (h) G.rect(q.x, q.y, q.w, q.h, HOT); float tx = q.x + 3; Col k = i == sel ? BLACK : INK; if (icon) { int ic = icon(i); if (ic) G.icon(tx, q.y + 1, ic, i == sel ? BLACK : DIM); tx += 12; } G.textFit(tx, q.y + 1, r.x + r.w - tx - 6, name(i), k); if (h && hit[0] && sel != i) { sel = i; ch = true; A.ui(S_TICK, .2f); } }
        if (total > view) { float bh = tmax(8.f, view * view / total); G.rect(r.x + r.w - 4, r.y + 1 + (view - bh) * scroll / (total - view), 2, bh, DIM); } G.pop(); return ch;
    }
    void popups() {
        if (!pop) return; bool b = blocked; blocked = false; Rect r = popR; G.rect(r.x + 3, r.y + 3, r.w, r.h, C(0, 0, 0, 120)); G.rect(r.x, r.y, r.w, r.h, C(20, 20, 24)); G.box(r.x, r.y, r.w, r.h, SEL);
        if (pop == POP_LIST || pop == POP_ICON) {
            for (char c : chars) { if (c == 8) { if (find.size()) find.pop_back(); } else if (c == 27) { pop = 0; blocked = b; return; } else if (c >= 32 && c < 127) find += (char)tolower(c); } std::vector<int> v; for (int i = 0; i < (int)items.size(); i++) { std::string l = items[i]; for (char& c : l) c = (char)tolower((u8)c); if (l.find(find) != std::string::npos) v.push_back(i); }
            G.icon(r.x + 4, r.y + 3, 24, DIM); G.text(r.x + 16, r.y + 3, find.size() ? find : "type to search", find.size() ? INK : DIM); int pick = -1; for (char c : chars) if (c == 13 && v.size()) pick = v[0];
            if (pop == POP_LIST) { int s = -1; for (int i = 0; i < (int)v.size(); i++) if (v[i] == popSel) s = i; int s0 = s; if (popFresh) for (bool& h : hit) h = false; Rect q = { r.x + 1, r.y + 14, r.w - 2, r.h - 15 }; bool click = in(q) && hit[0]; list(q, (int)v.size(), s, popScroll, [&](int i) { return items[v[i]]; }); if (s != s0) pick = v[s]; else if (click && s >= 0) pick = v[s]; }
            else { const float S = 21; int cols = (int)((r.w - 6) / S); Rect q = { r.x + 2, r.y + 14, r.w - 4, r.h - 28 }; if (in(q) && wheel != 0) popScroll -= wheel * S * 2; wheel = 0; popScroll = clampf(popScroll, 0, tmax(0.f, ((v.size() + cols - 1) / cols) * S - q.h)); std::string nm = popSel >= 0 ? items[popSel] : ""; G.push(q); for (int i = 0; i < (int)v.size(); i++) { Rect c = { q.x + 1 + i % cols * S, q.y + i / cols * S - floorf(popScroll), S - 1, S - 1 }; bool h = in(c); if (v[i] == popSel) G.box(c.x, c.y, c.w, c.h, SEL); if (h) { G.rect(c.x, c.y, c.w, c.h, HOT); nm = items[v[i]]; if (hit[0] && !popFresh) pick = v[i]; } G.bigIcon(c.x + 3, c.y + 3, 14, v[i], INK, INK); } G.pop(); G.text(r.x + 5, r.y + r.h - 12, nm, INK); }
            if (pick >= 0) { res = pick; resId = popId; pop = 0; A.ui(S_TICK, .3f); }
        } else if (pop == POP_COLOR) {
            float x = r.x + 6, y = r.y + 6; const int N = 16; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float h[3] = { hsv[0], (i + .5f) / N, 1 - (j + .5f) / N }; u8 c[4] = { 0,0,0,255 }; toRgb(h, c); G.rect(x + i * 6, y + j * 6, 6, 6, C(c)); } for (int j = 0; j < 24; j++) { float h[3] = { j / 24.f, 1, 1 }; u8 c[4] = { 0,0,0,255 }; toRgb(h, c); G.rect(x + 100, y + j * 4, 12, 4, C(c)); }
            static int grab = 0; if (hit[0] && !popFresh) { grab = Rect{ x, y, 96, 96 }.has(mx, my) ? 1 : Rect{ x + 100, y, 12, 96 }.has(mx, my) ? 2 : Rect{ x, y + 100, 112, 9 }.has(mx, my) ? 3 : 0; if (Rect{ x, y + 114, 112, 10 }.has(mx, my)) { static const u8 PAL[8][3] = { {0,0,0},{70,70,74},{140,140,144},{205,205,205},{255,255,255},{180,60,50},{70,120,170},{225,185,90} }; int k = clampi((int)((mx - x) / 14), 0, 7); memcpy(pcol, PAL[k], 3); toHsv(pcol, hsv); } } if (!down[0]) grab = 0;
            if (grab == 1) { hsv[1] = clampf((mx - x) / 96, 0, 1); hsv[2] = 1 - clampf((my - y) / 96, 0, 1); toRgb(hsv, pcol); } if (grab == 2) { hsv[0] = clampf((my - y) / 96, 0, .999f); toRgb(hsv, pcol); } if (grab == 3) pcol[3] = (u8)(clampf((mx - x) / 112, 0, 1) * 255);
            G.box(x + hsv[1] * 96 - 2, y + (1 - hsv[2]) * 96 - 2, 5, 5, hsv[2] > .5f ? BLACK : INK); G.rect(x + 99, y + hsv[0] * 96, 14, 1, INK); G.rect(x, y + 100, 112, 9, FIELD); G.rect(x, y + 100, 112 * pcol[3] / 255.f, 9, C(150, 150, 152)); G.text(x + 2, y + 100, "alpha", BLACK);
            { static const u8 PAL[8][3] = { {0,0,0},{70,70,74},{140,140,144},{205,205,205},{255,255,255},{180,60,50},{70,120,170},{225,185,90} }; for (int k = 0; k < 8; k++) { G.rect(x + k * 14, y + 114, 13, 10, C(PAL[k][0], PAL[k][1], PAL[k][2])); G.box(x + k * 14, y + 114, 13, 10, LINE); } } char t[48]; snprintf(t, 48, "%d %d %d %d", pcol[0], pcol[1], pcol[2], pcol[3]); G.text(x, y + 127, t, INK); for (char c : chars) if (c == 27 || c == 13) pop = 0;
        }
        blocked = b;
    }
    void end() { popups(); if (edit && !editSeen) edit = 0; if (!down[0]) active = 0; if (tip.size() && !pop) { float w = G.textW(tip) + 8.f, x = clampf(mx + 8, 2, R.W - w - 2), y = my + 14 > R.H - 14 ? my - 16 : my + 14; G.rect(x, y, w, 13, C(235, 235, 228)); G.text(x + 4, y + 2, tip, BLACK); } }
};
static Ui U;

// stacks widgets down a column
struct Lay {
    float x, y, w; void gap(float h = 4) { y += h; }
    void head(const char* s) { y += 3; G.rect(x, y + 5, w, 1, LINE); float tw = (float)G.textW(s, 1); G.rect(x + 6, y, tw + 6, 11, C(24, 24, 28)); G.text(x + 9, y, s, INK, 1); y += 13; }
    void text(const std::string& s, Col c = DIM) { size_t p = 0; std::string l; auto flush = [&]() { if (l.size()) { G.text(x, y + 1, l, c); y += 11; } l.clear(); }; while (p < s.size()) { size_t e = s.find(' ', p); if (e == std::string::npos) e = s.size(); std::string wd = s.substr(p, e - p); if (l.size() && G.textW(l + " " + wd) > w) flush(); l += (l.size() ? " " : "") + wd; p = e + 1; } flush(); }
    bool num(const std::string& s, float& v, float sp, float lo, float hi, const char* f = "%.2f") { bool r = U.num(x, y, w, s, v, sp, lo, hi, f); y += 13; return r; }
    bool numi(const std::string& s, int& v, int lo, int hi) { bool r = U.numi(x, y, w, s, v, lo, hi); y += 13; return r; }
    bool vec(const char* s, vec3& v, float sp, float lo = -9999, float hi = 9999) { bool r = U.vec(x, y, w, s, v, sp, lo, hi); y += 13; return r; }
    bool check(const std::string& s, bool& v) { bool r = U.check(x, y, w, s, v); y += 13; return r; }
    bool combo(const std::string& s, int& v, const char* const* n, int c) { bool r = U.combo(x, y, w, s, v, n, c); y += 13; return r; }
    bool combo(const std::string& s, int& v, int n, const std::function<std::string(int)>& f, int first = 0) { bool r = U.combo(x, y, w, s, v, n, f, first); y += 13; return r; }
    bool color(const std::string& s, u8* c) { bool r = U.color(x, y, w, s, c); y += 13; return r; }
    bool colorf(const std::string& s, float* c, int n = 3) { bool r = U.colorf(x, y, w, s, c, n); y += 13; return r; }
    bool field(const std::string& s, std::string& v, bool multi = false) { bool r = U.field(x, y, w, s, v, multi); y += 13; return r; }
    bool icon(const std::string& s, int& v) { bool r = U.iconPick(x, y, w, s, v); y += 14; return r; }
    bool button(const std::string& s, int ic = 0, bool on = false, const char* hint = 0) { bool r = U.button(x, y, w, s, ic, on, hint); y += 15; return r; }
    int row(std::initializer_list<const char*> b) { int n = (int)b.size(), i = 0, r = -1; float cw = (w - (n - 1) * 2) / n; for (const char* s : b) { if (U.button(floorf(x + i * (cw + 2)), y, floorf(cw), s)) r = i; i++; } y += 15; return r; }
};
