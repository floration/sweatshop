// ui.h - a small immediate mode interface with a candy gloss, drawn into an RGBA image. Half see-through parts become frosted glass.
#pragma once
#include "art.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
static constexpr u32 rgb(u32 h, u32 a = 255) { return (h >> 16 & 255) | (h & 0xFF00) | (h & 255) << 16 | a << 24; }   // 0xRRGGBB to memory order
static const u32 U_INK = 0x2A2036, U_DIM = 0x51466A, U_WHITE = 0xFFFFFF, U_PEARL = 0xF3EEF8;
static u32 mixc(u32 a, u32 b, float t) { u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (u32)(lerpf((float)(a >> s & 255), (float)(b >> s & 255), sat(t)) + .5f) << s; return o; }
static float luma(u32 c) { return ((c >> 16 & 255) * .3f + (c >> 8 & 255) * .59f + (c & 255) * .11f) / 255; }
static u32 hsvc(float h, float s, float v) { h = fractf(h) * 6; auto q = [&](float n) { float t = fmodf(n + h, 6.f); return v - v * s * std::max(0.f, std::min(std::min(t, 4 - t), 1.f)); }; return (u32)(q(5) * 255 + .5f) << 16 | (u32)(q(3) * 255 + .5f) << 8 | (u32)(q(1) * 255 + .5f); }
static void toHsv(u32 c, float& h, float& s, float& v) { float r = (c >> 16 & 255) / 255.f, g = (c >> 8 & 255) / 255.f, b = (c & 255) / 255.f, mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn; v = mx; s = mx > 0 ? d / mx : 0; if (d > 1e-5f) h = fractf((mx == r ? (g - b) / d : mx == g ? 2 + (b - r) / d : 4 + (r - g) / d) / 6); }

static std::string ttfFace(const u8* d, size_t N) {   // family name out of a font file
    auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; std::wstring face; u32 nt = b16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * (size_t)i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4); for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * (size_t)k; u32 plat = b16(e), nid = b16(e + 6), ln = b16(e + 8); size_t s = t + so + b16(e + 10); if (nid != 1 || s + ln > N || (plat != 3 && !face.empty())) continue; face.clear(); if (plat == 1) for (u32 q = 0; q < ln; q++) face.push_back(d[s + q]); else for (u32 q = 0; q + 1 < ln; q += 2) face.push_back((wchar_t)b16(s + q)); } }
    return narrow(face);
}
struct PixFont { bool ok = false; int top = 3, adv[95] = {}; u32 rows[95][20] = {}; } g_pf;
static bool loadPixFont() {
    std::string face = ttfFace(FONT_TTF, sizeof FONT_TTF); DWORD nf = 0; if (face.empty() || !AddFontMemResourceEx((void*)FONT_TTF, sizeof FONT_TTF, 0, &nf)) return false;
    HFONT f = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 32; bi.bmiHeader.biHeight = -32; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!f || !bm) return false;
    HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); const u32* p = (const u32*)bits; int top = 99;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 32 * 32 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0; for (int y = 0; y < 20; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (p[y * 32 + x] & 0xFF00) { m |= 1u << x; right = std::max(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) top = std::min(top, y); } g_pf.adv[c] = std::max((int)sz.cx, right ? right + 1 : 0); }
    g_pf.top = top < 20 ? top : 3; g_pf.ok = top < 20; SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return g_pf.ok;
}
struct Input { int mx = 0, my = 0, wheel = 0; bool down = false, press = false, release = false, rdown = false, rpress = false, shift = false, ctrl = false; std::vector<int> keys; std::string chars; bool key(int k) const { return std::find(keys.begin(), keys.end(), k) != keys.end(); } };

struct UI {
    std::vector<u32> px; int w = 0, h = 0; Input in; int active = 0, focus = 0; bool blocked = false; u32 accent = 0x9A3CF0; std::vector<RECT> panels; std::string tip;
    int pop = 0, popId = 0, popX = 0, popY = 0, popW = 0, popAge = 0, popCur = 0, popRes = -1, resId = 0; std::vector<std::string> popItems; float hsv[3] = {}; u32 popCol = 0; RECT popBox = {};   // pop: 1 list, 2 color
    void begin(int W, int H) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); } std::fill(px.begin(), px.end(), 0u); panels.clear(); tip.clear(); blocked = pop != 0; if (!in.down && !in.release) active = 0; }
    void dot(int x, int y, u32 c, float a) {   // c 0xRRGGBB over what is there
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return; u32& d = px[(size_t)y * w + x]; if (a >= .999f) { d = rgb(c); return; } float da = (d >> 24) / 255.f, oa = a + da * (1 - a); u32 o = (u32)(oa * 255 + .5f) << 24; for (int s = 0; s < 3; s++) { float sc = (float)(c >> (16 - s * 8) & 255), dc = (float)(d >> (s * 8) & 255); o |= (u32)((sc * a + dc * da * (1 - a)) / oa + .5f) << (s * 8); } d = o;
    }
    template <class F> void round(int x, int y, int rw, int rh, float r, F col) {   // col(x, y, distance to the edge, color, alpha)
        for (int j = 0; j < rh; j++) for (int i = 0; i < rw; i++) { float dx = std::max(0.f, std::max(r - i - .5f, i + .5f - (rw - r))), dy = std::max(0.f, std::max(r - j - .5f, j + .5f - (rh - r))); float e = dx > 0 && dy > 0 ? r - len2(dx, dy) : std::min(std::min(i + .5f, rw - i - .5f), std::min(j + .5f, rh - j - .5f)); if (e <= -.5f) continue; u32 c = 0; float a = 1; col(i, j, e, c, a); dot(x + i, y + j, c, a * sat(e + .5f)); }
    }
    void rect(int x, int y, int rw, int rh, u32 c, float a = 1) { for (int j = 0; j < rh; j++) for (int i = 0; i < rw; i++) dot(x + i, y + j, c, a); }
    void gel(int x, int y, int bw, int bh, float r, u32 c, float press = 0) {   // jelly: bright cap, saturated middle, light coming back out of the bottom
        round(x, y, bw, bh, r, [&](int, int j, float e, u32& o, float&) { float t = (j + .5f) / bh; if (press > 0) t = .25f + t * .75f; u32 b = mixc(mixc(c, 0, .16f), mixc(c, U_WHITE, .32f), powf(t, 1.6f)); if (t < .48f) b = mixc(b, U_WHITE, (.62f - t * .7f) * (1 - press * .6f)); if (e < 1.2f) b = mixc(c, 0x20102A, .42f); else if (e < 2.2f) b = mixc(b, U_WHITE, .35f); o = b; });
    }
    void panel(int x, int y, int pw, int ph) {
        for (int k = 1; k <= 7; k++) round(x - k, y - k + 3, pw + 2 * k, ph + 2 * k, 14.f + k, [&](int, int, float e, u32& o, float& a) { o = 0x100818; a = e < 1.5f ? .1f * (8 - k) / 7 : 0; });
        round(x, y, pw, ph, 14, [&](int i, int j, float e, u32& o, float& a) { float t = (float)j / ph; o = mixc(0xFFFFFF, 0xE9E1F3, t); a = .78f; float s = i * .6f + j; if (s < 150) a += .12f * (1 - s / 150); if (e < 1) { o = 0xFFFFFF; a = 1; } else if (e < 2) { o = 0xFFFFFF; a = .9f; } }); panels.push_back({ x, y, x + pw, y + ph });
    }
    static int textW(const char* s) { int n = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c >= 0 && c < 95) n += g_pf.adv[c]; } return n > 0 ? n - 1 : 0; }
    int text(int x, int y, const char* s, u32 c = U_INK, int maxW = 9999, int k = 1) { int x0 = x; for (; *s; s++) { int g = (u8)*s - 32; if (g < 0 || g >= 95) continue; if (x + g_pf.adv[g] * k - x0 > maxW) break; for (int j = 0; j < 20; j++) if (u32 m = g_pf.rows[g][j]) for (int i = 0; i < 32; i++) if (m >> i & 1) for (int q = 0; q < k * k; q++) dot(x + i * k + q % k, y + (j - g_pf.top) * k + q / k, c, 1); x += g_pf.adv[g] * k; } return x; }   // y: top of the capitals
    bool over(int x, int y, int rw, int rh) const { return !blocked && in.mx >= x && in.my >= y && in.mx < x + rw && in.my < y + rh; }
    bool overPanel() const { if (pop) return true; for (auto& r : panels) if (in.mx >= r.left && in.my >= r.top && in.mx < r.right && in.my < r.bottom) return true; return false; }
    static int idOf(int x, int y) { return y * 8192 + x + 1; }
    bool hit(int x, int y, int rw, int rh) { if (!(in.press && over(x, y, rw, rh))) return false; active = idOf(x, y); focus = 0; return true; }
    bool button(int x, int y, int bw, int bh, const char* s, bool on = false, const char* t = nullptr, bool usable = true) {
        bool ho = usable && over(x, y, bw, bh) && !active, dn = active == idOf(x, y) && in.down; u32 c = on ? accent : ho ? mixc(0xDCD2EA, accent, .28f) : 0xDCD2EA; gel(x, y, bw, bh, std::min(bh / 2.f, 11.f), c, dn ? 1.f : 0.f); u32 tc = !usable ? 0xA79DB8 : on && luma(c) < .55f ? U_WHITE : U_INK; text(x + (bw - textW(s)) / 2, y + (bh - 9) / 2 + dn, s, tc, bw - 4); if (over(x, y, bw, bh) && t) tip = t; return usable && hit(x, y, bw, bh);
    }
    bool toggle(int x, int y, int bw, const char* s, bool& v) { bool c = hit(x, y, bw, 18); if (c) v = !v; gel(x + bw - 34, y + 1, 34, 16, 8, v ? accent : 0xC9BFD8, .5f); gel(x + bw - (v ? 17 : 33), y + 2, 15, 14, 7, 0xF6F2FA); text(x, y + 5, s, over(x, y, bw, 18) ? U_INK : U_DIM); return c; }
    std::string num; int numId = 0;   // the value being typed
    static std::string show(float v, float a, float b) { char c[32]; if (a >= -1 && b <= 1.0001f) snprintf(c, sizeof c, "%d", (int)floorf(v * 100 + .5f)); else if (b - a > 25) snprintf(c, sizeof c, "%d", (int)floorf(v + .5f)); else snprintf(c, sizeof c, b - a > 8 ? "%.1f" : "%.2f", v); return c; }
    void commit(int id, float& v, float a, float b) { char* z; float q = strtof(num.c_str(), &z); if (z != num.c_str() && q == q) v = clampf(a >= -1 && b <= 1.0001f ? q / 100 : q, a, b); numId = 0; if (focus == id) focus = 0; }
    // the number on the right can be clicked and typed over; ranges up to 1 read as percent
    bool slider(int x, int y, int bw, const char* s, float& v, float a, float b, const char* t = nullptr) {
        float was = v; const int nw = 34, nx = x + bw - nw, nid = idOf(x, y) + (1 << 25); bool nh = over(nx, y, nw, 18); if (numId == nid) { if (in.press && !nh) commit(nid, v, a, b); else { for (char c : in.chars) { if (c == 8) { if (!num.empty()) num.pop_back(); } else if (((c >= '0' && c <= '9') || c == '.' || c == '-') && num.size() < 6) num += c; } if (in.key(VK_RETURN)) commit(nid, v, a, b); else if (in.key(VK_ESCAPE)) { numId = 0; focus = 0; } } }
        else if (nh && in.press) { numId = focus = nid; active = nid; num.clear(); } if (nh) tip = "Click to type a number";
        round(nx, y + 1, nw, 16, 5, [&](int, int, float e, u32& c, float& al) { c = numId == nid ? (e < 1 ? accent : 0xFFFFFF) : 0xFFFFFF; al = numId == nid ? 1.f : nh ? .8f : .45f; }); std::string ns = numId == nid ? num + "_" : show(v, a, b); text(nx + nw - 4 - textW(ns.c_str()), y + 5, ns.c_str());
        slide(x, y, bw - nw - 5, s, v, a, b, t); return v != was;
    }
    bool slide(int x, int y, int bw, const char* s, float& v, float a, float b, const char* t = nullptr) {
        int id = idOf(x, y), tx = x + 104, tw = bw - 104; bool ho = over(x, y, bw, 18); if (in.press && over(tx - 6, y, tw + 12, 18)) { active = id; focus = 0; } float o = v; if (active == id && in.down) v = a + (b - a) * sat((in.mx - tx - 6) / (float)(tw - 13)); else if (ho && in.wheel) v = clampf(v + (b - a) * .02f * in.wheel, a, b); if (ho && t) tip = t;
        text(x, y + 5, s, ho || active == id ? U_INK : U_DIM, 102); float f = sat((v - a) / (b - a)); int kx = tx + (int)(f * (tw - 13)); round(tx, y + 6, tw, 7, 3.5f, [&](int i, int j, float e, u32& c, float&) { bool on = tx + i < kx + 6; c = on ? mixc(mixc(accent, U_WHITE, j < 3 ? .5f : .1f), 0, e < 1 ? .25f : 0) : mixc(0xB5A9C8, U_WHITE, j / 9.f); }); gel(kx, y + 2, 14, 14, 7, active == id ? accent : 0xF6F2FA); return v != o;
    }
    bool drop(int x, int y, int bw, const char* label, const std::vector<std::string>& items, int& cur) {
        int id = idOf(x, y); bool ch = false; if (resId == id && popRes >= 0) { ch = popRes != cur; cur = popRes; resId = 0; popRes = -1; } int lw = label[0] ? 104 : 0; if (lw) text(x, y + 7, label, U_DIM); bool ho = over(x + lw, y, bw - lw, 22); gel(x + lw, y, bw - lw, 22, 11, ho ? 0xFFFFFF : 0xE8E0F2); if (cur >= 0 && cur < (int)items.size()) text(x + lw + 10, y + 7, items[cur].c_str(), U_INK, bw - lw - 30); for (int i = 0; i < 4; i++) rect(x + bw - 18 + i, y + 9 + i, 7 - 2 * i, 1, U_INK);
        if (hit(x + lw, y, bw - lw, 22)) { pop = 1; popId = id; popItems = items; popCur = cur; popX = x + lw; popY = y + 24; popW = bw - lw; popAge = 0; isMenu = false; } return ch;
    }
    // one title in the menu bar; returns the picked line or -1. "Text\tKey" puts the key on the right
    int menu(int& x, int y, const char* s, const std::vector<std::string>& items) {
        int id = idOf(x, y), bw = textW(s) + 20, r = -1; if (resId == id && popRes >= 0) { r = popRes; resId = 0; popRes = -1; } bool ho = in.mx >= x && in.mx < x + bw && in.my >= y - 4 && in.my < y + 20, mine = pop == 1 && popId == id; if (ho || mine) gel(x, y, bw, 18, 9, mine ? accent : 0xFFFFFF); text(x + 10, y + 5, s, mine && luma(accent) < .55f ? U_WHITE : U_INK);
        if ((ho && in.press && !pop) || (ho && pop == 1 && isMenu && !mine)) { pop = 1; popId = id; popItems = items; popCur = -1; popX = x; popY = y + 22; popW = 90; popAge = 0; isMenu = true; focus = 0; active = -1; } x += bw + 2; return r;
    }
    bool row(int x, int y, int bw, const char* s, bool on, u32 bead, const char* right = nullptr) {   // a line in a list
        bool ho = over(x, y, bw, 20); if (on) gel(x, y, bw, 20, 9, accent); else if (ho) round(x, y, bw, 20, 9, [](int, int, float, u32& c, float& a) { c = 0xFFFFFF; a = .7f; }); u32 tc = on && luma(accent) < .55f ? U_WHITE : U_INK; int tx = x + 8; if (bead != ~0u) { gel(x + 5, y + 4, 12, 12, 6, bead); tx = x + 23; } text(tx, y + 6, s, tc, bw - (tx - x) - 26); if (right) text(x + bw - 8 - textW(right), y + 6, right, on ? tc : U_DIM); return hit(x, y, bw, 20);
    }
    bool isMenu = false;
    bool drop(int x, int y, int bw, const char* label, const char* const* names, int n, int& cur) { std::vector<std::string> v(names, names + n); return drop(x, y, bw, label, v, cur); }
    bool color(int x, int y, int bw, const char* label, u32& c) {   // a glossy bead that opens the color picker
        int id = idOf(x, y); bool ch = false; if (pop == 2 && popId == id && popCol != c) { c = popCol; ch = true; } text(x, y + 6, label, over(x, y, bw, 20) ? U_INK : U_DIM); gel(x + 104, y, bw - 104, 20, 10, c); if (hit(x, y, bw, 20)) { pop = 2; popId = id; popCol = c; toHsv(c, hsv[0], hsv[1], hsv[2]); popX = x + 104; popY = y + 23; popAge = 0; } return ch;
    }
    bool field(int x, int y, int bw, std::string& s, int cap) {
        int id = idOf(x, y); if (in.press) { if (over(x, y, bw, 22)) { focus = id; active = id; } else if (focus == id) focus = 0; } bool ch = false; if (focus == id) { for (char c : in.chars) { if (c == 8) { if (!s.empty()) { s.pop_back(); ch = true; } } else if (c >= 32 && c < 127 && (int)s.size() < cap) { s += c; ch = true; } } if (in.key(VK_RETURN) || in.key(VK_ESCAPE)) focus = 0; }
        round(x, y, bw, 22, 8, [&](int, int j, float e, u32& c, float&) { c = e < 1 ? (focus == id ? accent : 0xA99DBD) : j < 4 ? 0xE6DEF0 : 0xFFFFFF; }); int q = text(x + 9, y + 7, s.c_str(), U_INK, bw - 18); if (focus == id) rect(q + 1, y + 5, 1, 12, U_INK); return ch;
    }
    void endPop() {   // drawn last, on top of everything
        if (!pop) return; blocked = false;
        if (pop == 1) {
            const int R = 20; int n = (int)popItems.size(), rows = std::max(1, std::min(n, (h - 40) / R)), cols = (n + rows - 1) / rows; for (auto& s : popItems) popW = std::max(popW, textW(s.c_str()) + (s.find('\t') != std::string::npos ? 46 : 24)); int tw = popW * cols + 8, th = rows * R + 8, x = std::max(4, std::min(popX, w - tw - 4)), y = std::max(4, std::min(popY, h - th - 4)); popBox = { x, y, x + tw, y + th }; panel(x, y, tw, th); round(x + 2, y + 2, tw - 4, th - 4, 12, [](int, int, float, u32& c, float& a) { c = 0xFBF8FE; a = 1; });
            for (int i = 0; i < n; i++) { int cx = x + 4 + i / rows * popW, cy = y + 4 + i % rows * R; bool ho = over(cx, cy, popW, R); if (ho || i == popCur) gel(cx, cy, popW, R, 9, ho ? accent : 0xDCD2EA); u32 tc = ho && luma(accent) < .55f ? U_WHITE : U_INK; size_t tb = popItems[i].find('\t'); text(cx + 10, cy + 6, popItems[i].substr(0, tb).c_str(), tc, popW - 12); if (tb != std::string::npos) { std::string k = popItems[i].substr(tb + 1); text(cx + popW - 10 - textW(k.c_str()), cy + 6, k.c_str(), ho ? tc : U_DIM); } if (ho && in.press && popAge > 0) { resId = popId; popRes = i; pop = 0; active = -1; return; } }
        } else {
            int tw = 206, th = 178, x = std::max(4, std::min(popX, w - tw - 4)), y = popY + th > h - 4 ? popY - th - 26 : popY; popBox = { x, y, x + tw, y + th }; panel(x, y, tw, th); int sx = x + 10, sy = y + 10, S = 158, H = 158; if (in.press && over(sx, sy, S, H)) active = -21; if (in.press && over(sx + S + 8, sy, 20, H)) active = -22;
            if (active == -21 && in.down) { hsv[1] = sat((in.mx - sx) / (S - 1.f)); hsv[2] = 1 - sat((in.my - sy) / (H - 1.f)); } if (active == -22 && in.down) hsv[0] = std::min(.9999f, sat((in.my - sy) / (H - 1.f))); if ((active == -21 || active == -22) && in.down) popCol = hsvc(hsv[0], hsv[1], hsv[2]);
            round(sx, sy, S, H, 8, [&](int i, int j, float, u32& c, float&) { c = hsvc(hsv[0], i / (S - 1.f), 1 - j / (H - 1.f)); }); round(sx + S + 8, sy, 20, H, 8, [&](int i, int j, float, u32& c, float&) { c = hsvc(j / (float)H, 1, 1); if (i > 3 && i < 8) c = mixc(c, U_WHITE, .5f); }); gel(sx + (int)(hsv[1] * (S - 1)) - 7, sy + (int)((1 - hsv[2]) * (H - 1)) - 7, 14, 14, 7, popCol); gel(sx + S + 5, sy + (int)(hsv[0] * (H - 1)) - 5, 26, 10, 5, hsvc(hsv[0], 1, 1));
        }
        bool inside = in.mx >= popBox.left && in.my >= popBox.top && in.mx < popBox.right && in.my < popBox.bottom; if ((in.press && popAge > 0 && !inside) || in.key(VK_ESCAPE)) { pop = 0; active = -1; } popAge++;
    }
} ui;
