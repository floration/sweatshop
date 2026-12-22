#pragma once
// Little immediate-mode widgets for the editor, drawn at 640x360 in the Zelda DX font.
struct UI {
    int mx = -1, my = -1, pmx = 0, pmy = 0; bool l = 0, r = 0, m = 0, lp = 0, rp = 0, mp = 0, lr = 0, shift = 0, ctrl = 0; int wheel = 0; std::string chars; std::vector<int> keys;
    bool held[256] = {}; int hot = 0, id = 0; float dragV = 0; int dragX = 0; int focus = 0; std::string tip; bool eat = false;   // eat: a popup owns the mouse this frame
};
static UI U;
static const u32 K_BG = 0x15181F, K_PAN = 0x20252F, K_BTN = 0x323A48, K_HOV = 0x46526A, K_ON = 0x2E7D5B, K_LINE = 0x0B0D11, K_TXT = 0xD8DEE9, K_DIM = 0x7F8A9C, K_HI = 0xFFD866, K_RED = 0xC8483C;
static bool over(int x, int y, int w, int h) { return !U.eat && U.mx >= x && U.my >= y && U.mx < x + w && U.my < y + h; }
static bool pressed(int k) { for (int q : U.keys) if (q == k) return true; return false; }
static bool key(int k) { return !U.focus && !U.ctrl && pressed(k); }                // a plain shortcut; ignored while typing
static bool ctrlKey(int k) { return U.ctrl && pressed(k); }
static void label(int x, int y, const std::string& s, u32 c = K_DIM) { text(x, y, s, c); }
static bool btn(int x, int y, int w, const std::string& s, bool on = false, const char* tip = 0, int h = 11) {
    bool o = over(x, y, w, h); fill(x, y, w, h, on ? K_ON : o ? K_HOV : K_BTN); Clip c(x, y, w, h); std::string t = fitText(s, w - 2); text(x + (w - textW(t) + 1) / 2, y + (h - 9) / 2, t, on ? 0xFFFFFF : K_TXT); if (o && tip) U.tip = tip;
    if (o && U.lp) { U.focus = 0; sfx(SFX_CLICK); return true; } return false;
}
static bool toggle(int x, int y, int w, const std::string& s, bool& v, const char* tip = 0) { if (btn(x, y, w, s, v, tip)) { v = !v; return true; } return false; }
// a number: drag sideways, roll the wheel, or use the arrows. Returns true when it changed; U.lp-time undo is up to the caller
static bool num(int x, int y, int w, const std::string& s, float& v, float lo, float hi, float step, const char* tip = 0) {
    int id = ++U.id; bool o = over(x, y, w, 11); float v0 = v; fill(x, y, w, 11, o || U.hot == id ? K_HOV : K_BTN); if (o && tip) U.tip = tip; else if (o) U.tip = "Drag sideways or roll the wheel. The arrows step by one.";
    std::string t = fabsf(v - roundf(v)) < .0005f ? sf("%d", (int)roundf(v)) : sf("%.4g", v); text(x + 11, y + 1, fitText(s, w - 25 - textW(t)), K_DIM); text(x + w - 11 - textW(t), y + 1, t, K_TXT); text(x + 2, y + 1, "<", o ? K_HI : K_DIM); text(x + w - 7, y + 1, ">", o ? K_HI : K_DIM);
    if (o && U.lp) { U.focus = 0; if (U.mx < x + 10) v -= step; else if (U.mx >= x + w - 10) v += step; else { U.hot = id; U.dragV = v; U.dragX = U.mx; } }
    if (o && U.wheel) v += U.wheel * step;
    if (U.hot == id) { v = U.dragV + (U.mx - U.dragX) / 2 * step; if (!U.l) U.hot = 0; }
    if (v != v0) v = roundf(v / step) * step;   // only when you move it: just showing a number must not round it
    v = tclamp(v, lo, hi); return v != v0;
}
static bool num(int x, int y, int w, const std::string& s, int& v, int lo, int hi, int step = 1, const char* tip = 0) { float f = (float)v; if (num(x, y, w, s, f, (float)lo, (float)hi, (float)step, tip)) { v = (int)roundf(f); return true; } return false; }
// a value picked with arrows: returns -1, 0 or 1
static int pick(int x, int y, int w, const std::string& s, const std::string& v, const char* tip = 0) {
    bool o = over(x, y, w, 11); fill(x, y, w, 11, o ? K_HOV : K_BTN); int lw = s.empty() ? 0 : textW(s) + 4; text(x + 11, y + 1, s, K_DIM); std::string t = fitText(v, w - 22 - lw); text(x + w - 11 - textW(t), y + 1, t, K_TXT); text(x + 2, y + 1, "<", o ? K_HI : K_DIM); text(x + w - 7, y + 1, ">", o ? K_HI : K_DIM); if (o && tip) U.tip = tip;
    if (o && U.lp) { U.focus = 0; sfx(SFX_CLICK); return U.mx < x + w / 3 ? -1 : 1; } if (o && U.wheel) return U.wheel > 0 ? -1 : 1; return 0;
}
// the clipboard; the tests use one of their own and leave the real one alone
static bool g_ownClip = false; static std::string g_clipText;
static void clipSet(const std::string& s) {
    if (g_ownClip) { g_clipText = s; return; } std::string t; for (char c : s) { if (c == '\n') t += '\r'; t += c; } if (!OpenClipboard(0)) return; EmptyClipboard();
    if (HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, t.size() + 1)) { if (void* p = GlobalLock(m)) { memcpy(p, t.c_str(), t.size() + 1); GlobalUnlock(m); } if (!SetClipboardData(CF_TEXT, m)) GlobalFree(m); } CloseClipboard();
}
static std::string clipGet() {
    if (g_ownClip) return g_clipText; std::string t; if (!OpenClipboard(0)) return t; if (HANDLE m = GetClipboardData(CF_TEXT)) if (const char* p = (const char*)GlobalLock(m)) { size_t n = GlobalSize(m); for (size_t i = 0; i < n && p[i]; i++) t += p[i]; GlobalUnlock(m); } CloseClipboard(); return t;
}
// where you are in the text being typed. cur: the cursor, sel: the other end of what's picked, first and sx: how far it is scrolled,
// back: the cursor before the last change, want: the column up and down try to keep, t: when the cursor last moved
struct EditState { int cur = 0, sel = 0, first = 0, sx = 0, back = 0, want = -1; std::string last; ULONGLONG t = 0; };
static EditState E; static const u32 K_SEL = 0x2F5C8F;
// typing: click to focus, Enter or a click elsewhere to finish. rows > 1 wraps, and there Shift+Enter (a line break in
// U.chars) starts a new page: pages get a number each and a line between them
static bool edit(int x, int y, int w, int rows, std::string& s, size_t maxLen, const char* hint = "", const char* tip = 0) {
    int id = 1000 + ++U.id, h = rows * 10 + 2; bool o = over(x, y, w, h), was = U.focus == id, f = was, ch = false; if (o && tip) U.tip = tip;
    if (was && s != E.last) E.cur = E.sel = tmin(E.back, (int)s.size());   // the last change was turned down (a name that's taken, say)
    struct Ln { int a, b, pg, at; bool wrap; }; std::vector<Ln> L; int gut = 0;   // a..b: its part of s; pg: the page it starts, or 0; at: how far down it is; wrap: the next line is the same sentence
    auto wide = [&](int a, int b) { int q = 0; for (int i = a; i < b; i++) q += g_gw[(unsigned char)s[i]] + 1; return q; };
    auto lay = [&] {
        L.assign(1, { 0, 0, 1, 0, false }); int n = (int)s.size(), ws = 0, page = 1; gut = 0; if (rows == 1) { L[0].b = n; return; } if (s.find('\n') != std::string::npos) gut = 14;   // room for the page numbers
        auto put = [&](int e) { if (L.back().b > L.back().a && wide(L.back().a, e) > w - 8 - gut) { L.back().wrap = true; L.push_back({ ws, ws, 0, L.back().at + 10, false }); } L.back().b = e; ws = e; };
        for (int i = 0; i < n; i++) { if (s[i] == '\n') { put(i); ws = i + 1; L.push_back({ ws, ws, ++page, L.back().at + 14, false }); } else if (s[i] == ' ') put(i + 1); } put(n);
    };
    auto lineOf = [&](int p) { int i = (int)L.size() - 1; while (i > 0 && L[i].a > p) i--; return i; };
    auto lineEnd = [&](int i) { return L[i].wrap && L[i].b > L[i].a ? L[i].b - 1 : L[i].b; };
    auto atX = [&](int i, int px) { int e = lineEnd(i), q = 0; for (int k = L[i].a; k < e; k++) { int cw = g_gw[(unsigned char)s[k]] + 1; if (px < q + cw / 2 + 1) return k; q += cw; } return e; };
    auto shown = [&](int i) { return L[i].at + 10 - L[E.first].at <= rows * 10; };
    auto under = [&] {   // the place in the text under the mouse; past the top or bottom it goes on line by line
        int n = (int)L.size(); E.first = tclamp(E.first, 0, n - 1); int i = E.first; if (rows > 1) { while (i + 1 < n && shown(i + 1) && L[i + 1].at - L[E.first].at <= U.my - y - 1) i++; if (g_tick % 4 == 0) { if (U.my < y) i = tmax(0, E.first - 1); if (U.my >= y + h) i = tmin(n - 1, i + 1); } }
        return atX(i, U.mx - x - 3 - gut + E.sx);
    };
    lay();
    if (U.lp) { if (o) { if (!was) E = EditState(); U.focus = U.hot = id; f = true; E.cur = under(); if (!was || !U.shift) E.sel = E.cur; E.want = -1; E.t = GetTickCount64(); } else if (f) { U.focus = 0; f = false; } }
    else if (f && U.hot == id) { int p = under(); if (p != E.cur) { E.cur = p; E.want = -1; E.t = GetTickCount64(); } }
    if (U.hot == id && !U.l) U.hot = 0;
    if (f) {
        E.back = E.cur; bool brk = false; if (!U.chars.empty() || !U.keys.empty()) E.t = GetTickCount64();
        auto cut = [&](int a, int b) { if (a > b) { int t = a; a = b; b = t; } if (a == b) return false; s.erase(a, b - a); E.cur = E.sel = a; ch = true; lay(); return true; };
        auto put = [&](std::string t) { if (t.empty()) return; cut(E.cur, E.sel); size_t room = s.size() < maxLen ? maxLen - s.size() : 0; if (t.size() > room) t.resize(room); if (t.empty()) return; s.insert(E.cur, t); E.cur = E.sel = E.cur + (int)t.size(); ch = true; lay(); };
        auto go = [&](int p) { E.cur = p; if (!U.shift) E.sel = p; };
        auto word = [&](int d) { int p = E.cur, n = (int)s.size(); auto gap = [&](int i) { return s[i] == ' ' || s[i] == '\n'; }; if (d < 0) { while (p > 0 && gap(p - 1)) p--; while (p > 0 && !gap(p - 1)) p--; } else { while (p < n && !gap(p)) p++; while (p < n && gap(p)) p++; } return p; };
        std::string in; for (char c : U.chars) { if (c == '\n') { if (rows == 1) continue; brk = true; } in += c; } put(in); if (!in.empty()) E.want = -1;
        for (int k : U.keys) {
            int n = (int)s.size(), lo = tmin(E.cur, E.sel), hi = tmax(E.cur, E.sel), i = lineOf(E.cur); if (k != VK_UP && k != VK_DOWN && k != VK_SHIFT && k != VK_CONTROL) E.want = -1;
            if (U.ctrl && k == 'A') { E.sel = 0; E.cur = n; } if (U.ctrl && (k == 'C' || k == 'X') && hi > lo) { clipSet(s.substr(lo, hi - lo)); if (k == 'X') cut(lo, hi); }
            if (U.ctrl && k == 'V') { std::string t; for (char c : clipGet()) if (c == '\n') t += rows > 1 ? '\n' : ' '; else if (c >= 32 && c < 127) t += c; put(t); }
            if (k == VK_LEFT) go(hi > lo && !U.shift ? lo : U.ctrl ? word(-1) : tmax(0, E.cur - 1)); if (k == VK_RIGHT) go(hi > lo && !U.shift ? hi : U.ctrl ? word(1) : tmin(n, E.cur + 1));
            if (k == VK_HOME) go(U.ctrl ? 0 : L[i].a); if (k == VK_END) go(U.ctrl ? n : lineEnd(i));
            if (k == VK_UP || k == VK_DOWN) { if (E.want < 0) E.want = wide(L[i].a, E.cur); int j = i + (k == VK_UP ? -1 : 1); go(j < 0 ? 0 : j >= (int)L.size() ? n : atX(j, E.want)); }
            if (k == VK_BACK && !cut(E.cur, E.sel)) cut(U.ctrl ? word(-1) : tmax(0, E.cur - 1), E.cur); if (k == VK_DELETE && !cut(E.cur, E.sel)) cut(E.cur, U.ctrl ? word(1) : tmin(n, E.cur + 1));
            if ((k == VK_RETURN && !brk) || k == VK_ESCAPE) U.focus = 0;
        }
        U.keys.clear(); U.chars.clear(); E.last = s;
        // keep the cursor in sight
        int i = lineOf(E.cur), cx = wide(L[i].a, E.cur); E.first = tclamp(E.first, 0, i); while (!shown(i)) E.first++; while (E.first > 0 && L.back().at + 10 - L[E.first - 1].at <= rows * 10) E.first--;
        if (rows == 1) { if (cx - E.sx > w - 8) E.sx = cx - w + 8; if (cx < E.sx) E.sx = cx; E.sx = tclamp(E.sx, 0, tmax(0, wide(0, (int)s.size()) - w + 8)); } else E.sx = 0;
    }
    fill(x, y, w, h, f ? 0x0E1420 : 0x181C24); box(x, y, w, h, f ? K_HI : o ? K_HOV : K_BTN); Clip c(x + 1, y + 1, w - 2, h - 2);
    int first = f ? E.first : 0, x0 = x + 3 + gut - (f ? E.sx : 0), lo = f ? tmin(E.cur, E.sel) : 0, hi = f ? tmax(E.cur, E.sel) : 0; if (s.empty() && !f) text(x + 3, y + 1, hint, 0x4A5364);
    for (int i = first; i < (int)L.size() && L[i].at + 10 - L[first].at <= rows * 10; i++) {
        int yy = y + 1 + L[i].at - L[first].at, a = tmax(lo, L[i].a), b = tmin(hi, L[i].b); if (hi > lo && a <= b && hi > L[i].a) { int sw = wide(a, b) + (hi > L[i].b && !L[i].wrap ? 4 : 0); fill(x0 + wide(L[i].a, a) - 1, yy, sw, 10, K_SEL); }   // a picked page break shows as a little more
        text(x0, yy, s.substr(L[i].a, L[i].b - L[i].a), K_TXT); if (!gut || !L[i].pg) continue;
        text(x + 3, yy, sf("%d", L[i].pg), K_HI); if (i > first) fill(x + 1, yy - 3, w - 2, 1, K_DIM);
    }
    if (f && !((GetTickCount64() - E.t) / 350 & 1)) { int i = lineOf(E.cur); fill(x0 + wide(L[i].a, E.cur) - 1, y + 2 + L[i].at - L[first].at, 1, 8, K_HI); }
    return ch;
}
// a scrolling list; returns the row clicked or -1
static int list(int x, int y, int w, int h, int n, int sel, int& scroll, const std::function<std::string(int)>& name, const std::function<void(int, int, int)>& deco = nullptr) {
    int rows = h / 10, hit = -1; fill(x, y, w, h, 0x181C24); if (over(x, y, w, h) && U.wheel) scroll -= U.wheel * 3;
    int id = 3000 + ++U.id; if (n > rows) { int bh = tmax(8, h * rows / n), by = y + (h - bh) * tclamp(scroll, 0, n - rows) / (n - rows); if (over(x + w - 6, y, 6, h) && U.lp) U.hot = id; if (U.hot == id) { scroll = (U.my - y - bh / 2) * (n - rows) / tmax(1, h - bh); if (!U.l) U.hot = 0; } fill(x + w - 5, by, 4, bh, U.hot == id ? K_HI : K_HOV); }
    scroll = tclamp(scroll, 0, tmax(0, n - rows)); Clip c(x, y, w, h);
    for (int i = 0; i < rows && scroll + i < n; i++) { int k = scroll + i, yy = y + i * 10, ww = n > rows ? w - 7 : w; bool o = over(x, yy, ww, 10); if (k == sel) fill(x, yy, ww, 10, K_ON); else if (o) fill(x, yy, ww, 10, K_BTN); text(x + 3, yy, fitText(name(k), ww - 4), k == sel ? 0xFFFFFF : K_TXT); if (deco) deco(k, x, yy); if (o && U.lp) { hit = k; U.focus = 0; } }
    return hit;
}
static void showRow(int k, int h, int& scroll) { int r = h / 10; if (k < scroll) scroll = k; if (k >= scroll + r) scroll = k - r + 1; }
