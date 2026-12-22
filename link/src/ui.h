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
// typing: click to focus, Enter or a click elsewhere to finish. rows > 1 wraps, and there Shift+Enter (a line break in
// U.chars) starts a new page: pages get a number each and a line between them
static bool edit(int x, int y, int w, int rows, std::string& s, size_t maxLen, const char* hint = "", const char* tip = 0) {
    int id = 1000 + ++U.id, h = rows * 10 + 2; bool o = over(x, y, w, h), f = U.focus == id, ch = false; if (U.lp) { if (o) { U.focus = id; f = true; } else if (f) { U.focus = 0; f = false; } } if (o && tip) U.tip = tip;
    if (f) {
        bool brk = false; for (char c : U.chars) { if (c == '\n') { if (rows == 1) continue; brk = true; } if (s.size() < maxLen) { s += c; ch = true; } }
        for (int k : U.keys) { if (k == VK_BACK && !s.empty()) { s.pop_back(); ch = true; } if ((k == VK_RETURN && !brk) || k == VK_ESCAPE) { U.focus = 0; } if (k == VK_DELETE) { s.clear(); ch = true; } }
        U.keys.clear(); U.chars.clear();
    }
    fill(x, y, w, h, f ? 0x0E1420 : 0x181C24); box(x, y, w, h, f ? K_HI : o ? K_HOV : K_BTN); Clip c(x + 1, y + 1, w - 2, h - 2);
    int gut = rows > 1 && s.find('\n') != std::string::npos ? 14 : 0;   // room for the page numbers
    std::vector<std::string> ln(1); std::vector<int> pg(1, 1), at(1, 0); int page = 1; std::string word;   // pg: the page a line starts, or 0; at: how far down it is
    auto down = [&](int p) { at.push_back(at.back() + (p ? 14 : 10)); ln.push_back(""); pg.push_back(p); };
    auto put = [&](const std::string& q) { if (textW(ln.back() + q) > w - 8 - gut && !ln.back().empty()) down(0); ln.back() += q; };
    if (rows > 1) { for (char q : s) { if (q == '\n') { put(word); word.clear(); down(++page); continue; } word += q; if (q == ' ') { put(word); word.clear(); } } put(word); } else ln[0] = s;
    int n = (int)ln.size(), first = 0; if (f) while (at[n - 1] + 10 - at[first] > rows * 10) first++; int sx = rows == 1 && f ? tmin(0, w - 8 - textW(s)) : gut;
    if (s.empty() && !f) text(x + 3, y + 1, hint, 0x4A5364);
    for (int i = first; i < n && at[i] + 10 - at[first] <= rows * 10; i++) {
        int yy = y + 1 + at[i] - at[first]; text(x + 3 + sx, yy, ln[i], K_TXT); if (!gut || !pg[i]) continue;
        text(x + 3, yy, sf("%d", pg[i]), K_HI); if (i > first) fill(x + 1, yy - 3, w - 2, 1, K_DIM);
    }
    if (f && (GetTickCount64() / 350 & 1)) fill(x + 3 + sx + textW(ln.back()), y + 2 + at[n - 1] - at[first], 1, 8, K_HI);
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
