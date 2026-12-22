// ui.h - input state and the few widgets everything is made of: buttons, bar sliders, pop-up lists, name fields.
#pragma once
#include "draw.h"
#include "audio.h"
#include <functional>

struct Input { float px, py, wheel; bool ld, rd, md, lp, lr, rp, rr, mp; std::vector<int> keys; std::string chars; };
static Input in;
static Draw g;
static float MX, MY, LW, LH;
static double g_time;
static int g_active;                                     // the widget holding the mouse
static std::string g_hint;
static bool g_test, g_modal;                             // g_modal: a pop-up is open, everything beneath it is asleep

// warm paper, hairlines, and soft black ink for every word. Color is only for marks and washes, never for text
static const Col BG = hexc(0xF2EFE8), PANEL = hexc(0xFBFAF6), WELL = hexc(0xF5F2EB), RAISE = hexc(0xFFFFFF), EDGE = hexc(0xDAD4C7), INK = hexc(0x23211E), DIM = hexc(0x3D3A35), FAINT = hexc(0xB3ADA1), ACC = hexc(0xC2A05A), PLAYC = hexc(0x5B9A82), RED = hexc(0xC0564A);
static Col wash(Col c, float t) { return mixc(RAISE, c, t); }

static const char* F(const char* fmt, ...) { static char b[16][160]; static int n; n = (n + 1) & 15; va_list a; va_start(a, fmt); vsnprintf(b[n], sizeof b[n], fmt, a); va_end(a); return b[n]; }
static bool inside(Rc r) { return MX >= r.x && MY >= r.y && MX < r.x + r.w && MY < r.y + r.h; }
static Rc g_clip = { -1e6f, -1e6f, 2e6f, 2e6f };                     // scrolled panels: nothing outside this can be clicked
static bool hot(Rc r, int id = 0) { return !g_modal && inside(r) && inside(g_clip) && (!g_active || g_active == id); }

// undo lives in main.cpp
static void snap();
static void mark();
static void wheelSnap(int id) { static int last; static double at = -9; if (id != last || g_time - at > 0.8) snap(); last = id; at = g_time; }

static bool button(int id, Rc r, const char* t, bool on = false, const char* hint = 0, Col c = ACC, bool enabled = true) {
    bool h = enabled && hot(r, id); if (h && hint) g_hint = hint; if (h && in.lp) g_active = id;
    Col base = on ? wash(c, h ? 0.46f : 0.38f) : h ? wash(INK, g_active == id ? 0.12f : 0.05f) : enabled ? RAISE : PANEL; g.panel(r.x, r.y, r.w, r.h, 4, base, on ? wash(c, 0.85f) : EDGE);
    g.text(r.x + r.w / 2, r.y + floorf((r.h - g.capH) / 2), t, enabled ? INK : FAINT, 1); return h && in.lp;
}
static bool slider(int id, Rc r, const char* label, const char* val, float& t, float def, Col c, float step = 0.02f, const char* hint = 0) {
    bool h = hot(r, id), ch = false; if (h) g_hint = hint ? hint : "Drag or roll the wheel. Right-click puts it back";
    if (h && in.lp) { g_active = id; snap(); }
    if (g_active == id) { float n = clampf((MX - r.x - 2) / (r.w - 4), 0, 1); if (fabsf(n - def) < 0.012f && def > 0.01f && def < 0.99f) n = def; if (n != t) { t = n; ch = true; } }
    else if (h && in.wheel != 0) { wheelSnap(id); t = clampf(t + in.wheel * step, 0, 1); in.wheel = 0; ch = true; }
    if (h && in.rp) { snap(); t = def; ch = true; }
    // the words, and under them a hairline with a bead on it
    const bool lit = h || g_active == id; const float a = def == 0.5f ? tmin(t, 0.5f) : 0, b = def == 0.5f ? tmax(t, 0.5f) : t, iw = r.w - 4, ly = r.y + r.h - 2;
    if (lit) g.panel(r.x, r.y, r.w, r.h, 3, wash(c, 0.10f), alpha(EDGE, 0)); g.rect(r.x + 2, ly, iw, 1, EDGE); if (b - a > 0.001f) g.rect(r.x + 2 + a * iw, ly - 0.5f, (b - a) * iw, 2, c); g.disc(r.x + 2 + clampf(t * iw, 2, iw - 2), ly + 0.5f, lit ? 3.5f : 2.5f, c);
    const float ty = r.y + floorf((r.h - g.capH) / 2) - 1; g.text(r.x + 3, ty, label, DIM); g.text(r.x + r.w - 3, ty, val, INK, 2); if (ch) mark(); return ch;
}

struct Popup { bool open, fresh; float x, y; std::vector<std::string> items; std::vector<Col> tint; int cur; std::function<void(int)> pick; };
static Popup g_pop;
static void popup(float x, float y, const std::vector<std::string>& items, int cur, std::function<void(int)> pick, const std::vector<Col>& tint = std::vector<Col>()) { g_pop.open = g_pop.fresh = true; g_pop.x = x; g_pop.y = y; g_pop.items = items; g_pop.cur = cur; g_pop.pick = pick; g_pop.tint = tint; }
static void popupFrame() {
    if (!g_pop.open) return; int n = (int)g_pop.items.size(), rows = tmin(n, 21), cols = (n + rows - 1) / rows; float cw = 0; for (auto& s : g_pop.items) cw = tmax(cw, (float)g.textW(s.c_str())); cw = tmax(cw + 18, 54.0f);
    float w = cw * cols + 6, h = rows * 16.0f + 6, x = floorf(clampf(g_pop.x, 4, tmax(4.0f, LW - w - 4))), y = floorf(clampf(g_pop.y, 4, tmax(4.0f, LH - h - 4))); g.shadow(x, y, w, h, 5); g.panel(x, y, w, h, 5, RAISE, EDGE); int over = -1;
    for (int i = 0; i < n; i++) { Rc r = { x + 3 + i / rows * cw, y + 3 + i % rows * 16.0f, cw, 16 }; bool hv = inside(r); if (hv) { over = i; g.panel(r.x, r.y, r.w, r.h, 3, wash(ACC, 0.30f), alpha(ACC, 0)); } else if (i == g_pop.cur) g.panel(r.x, r.y, r.w, r.h, 3, WELL, alpha(ACC, 0)); if (!g_pop.tint.empty()) g.disc(r.x + 4.5f, r.y + 8.5f, 2, g_pop.tint[i]); g.text(r.x + 9, r.y + 4, g_pop.items[i].c_str(), INK); }
    if (g_pop.fresh) { g_pop.fresh = false; return; }    // the click that opened it doesn't also pick from it
    if (in.lp || in.rp) { bool l = in.lp; g_pop.open = false; if (l && over >= 0) { auto f = g_pop.pick; f(over); } in.lp = in.rp = false; }
}
static bool drop(int id, Rc r, const char* label, const char* val, const char* hint) {
    bool h = hot(r, id); if (h) g_hint = hint; if (h && in.lp) g_active = id; g.panel(r.x, r.y, r.w, r.h, 4, h ? wash(INK, 0.05f) : RAISE, EDGE); float ty = r.y + floorf((r.h - g.capH) / 2);
    g.text(r.x + 5, ty, label, DIM); float lw = *label ? g.textW(label) + 6.0f : 0; g.text(r.x + 5 + lw, ty, g.fit(val, r.w - lw - 20).c_str(), INK);
    float tx = r.x + r.w - 9, my = r.y + floorf(r.h / 2) - 1; for (int i = 0; i < 3; i++) g.rect(tx - 2 + i, my + i, 5.0f - 2 * i, 1, DIM); return h && in.lp;
}

struct Edit { int id; std::string s; size_t cap; };
static Edit g_edit;
// a name as it goes on screen: the ones that came with a sound or a new sequence read like the rest, typed ones stay exactly as typed
static const char* shown(const char* name, bool typed) { return typed ? F("\1%s", name) : name; }
// returns true when a new name has been typed in
static bool nameField(int id, Rc r, char* dst, size_t cap, const char* hint, bool typed) {
    bool h = hot(r, id), done = false; if (h) g_hint = hint; bool me = g_edit.id == id;
    if (me) {
        for (char c : in.chars) { if (c == 8) { if (!g_edit.s.empty()) g_edit.s.pop_back(); } else if (c >= 32 && c < 127 && g_edit.s.size() + 1 < cap) g_edit.s += c; }
        bool esc = false, ok = in.lp && !h; for (int k : in.keys) { esc |= k == VK_ESCAPE; ok |= k == VK_RETURN; }
        if (ok) { if (!g_edit.s.empty() && g_edit.s != Draw::cased(shown(dst, typed))) { snap(); snprintf(dst, cap, "%s", g_edit.s.c_str()); mark(); done = true; } g_edit.id = 0; } else if (esc) g_edit.id = 0; me = g_edit.id == id;
    } else if (h && in.lp) { g_edit.id = id; g_edit.s = Draw::cased(shown(dst, typed)); g_edit.cap = cap; me = true; g_active = id; }
    g.panel(r.x, r.y, r.w, r.h, 4, me ? RAISE : WELL, me ? ACC : h ? FAINT : EDGE); std::string t = me ? "\1" + g_edit.s : std::string(shown(dst, typed)); float ty = r.y + floorf((r.h - g.capH) / 2); g.text(r.x + 5, ty, t.c_str(), INK);
    if (me && fmod(g_time, 1.0) < 0.55) g.rect(r.x + 6 + g.textW(t.c_str()), ty - 1, 1, g.capH + 2.0f, ACC); return done;
}
