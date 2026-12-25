// ui.h - a small immediate mode interface drawn into an RGBA picture (alpha 0 shows the 3D view), text in Determination at 12px
#pragma once
#include "base.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
static constexpr u32 rgb(u32 h, u32 a = 255) { return (h >> 16 & 255) | (h & 0xFF00) | (h & 255) << 16 | a << 24; }
static const u32 U_FACE = rgb(0xC6C3BB), U_LITE = rgb(0xF2F0EA), U_SHADE = rgb(0x8B887F), U_EDGE = rgb(0x3B3A36), U_INK = rgb(0x161512), U_DIM = rgb(0x5E5B53), U_PAPER = rgb(0xFBFAF5), U_ON = rgb(0xE3D9B4), U_TITLE = rgb(0x37474D), U_WHITE = rgb(0xFFFFFF), U_SEL = rgb(0x9C3B2C);

static std::string ttfFace(const u8* d, size_t N) {   // family name out of a font file
    auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; if (N < 12) return ""; std::wstring face; int best = 0; u32 nt = b16(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4);
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = b16(e), lang = b16(e + 4), nid = b16(e + 6), ln = b16(e + 8); size_t s = t + so + b16(e + 10); if (nid != 1 || s + ln > N) continue; int sc = plat == 3 ? (lang == 0x409 ? 4 : 3) : plat == 0 ? 2 : 1; if (sc <= best) continue; best = sc; face.clear(); if (plat == 1) for (u32 q = 0; q < ln; q++) face.push_back(d[s + q]); else for (u32 q = 0; q + 1 < ln; q += 2) face.push_back((wchar_t)b16(s + q)); }
    } return narrow(face);
}
struct PixFont { bool ok = false; int top = 3, adv[95] = {}; u32 rows[95][20] = {}; } g_pf;
static bool loadPixFont() {
    std::string face = ttfFace(FONT_TTF, sizeof FONT_TTF); DWORD nf = 0; if (face.empty() || !AddFontMemResourceEx((void*)FONT_TTF, sizeof FONT_TTF, 0, &nf)) return false;
    HFONT f = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 32; bi.bmiHeader.biHeight = -32; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!f || !bm) return false; HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); const u32* p = (const u32*)bits; int top = 99;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 32 * 32 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0; for (int y = 0; y < 20; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (p[y * 32 + x] & 0xFF00) { m |= 1u << x; right = std::max(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) top = std::min(top, y); } g_pf.adv[c] = std::max((int)sz.cx, right ? right + 1 : 0); }
    g_pf.adv[0] = std::max(5, g_pf.adv[0]); g_pf.top = top < 20 ? top : 3; g_pf.ok = top < 20; SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return g_pf.ok;
}

struct Input {
    int mx = 0, my = 0, wheel = 0, dx = 0, dy = 0; bool down = false, press = false, release = false, rdown = false, rpress = false, rrelease = false, mdown = false, shift = false, ctrl = false, alt = false; std::vector<int> keys; std::string chars; bool held[256] = {};
    bool key(int k) const { return std::find(keys.begin(), keys.end(), k) != keys.end(); }
};

struct UI {
    std::vector<u32> px; int w = 0, h = 0; Input in; int active = 0, focus = 0; bool blocked = false; int cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0; std::string buf, tip;
    int dropId = 0, dropX = 0, dropY = 0, dropW = 0, dropCur = 0, dropResId = 0, dropRes = -1, dropAge = 0, dropTop = 0; std::vector<std::string> dropItems;
    void begin(int W, int H) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); } std::fill(px.begin(), px.end(), 0u); noClip(); blocked = dropId != 0; tip.clear(); if (!in.down && !in.release) active = 0; }
    void clip(int x, int y, int cw, int ch) { cx0 = std::max(0, x); cy0 = std::max(0, y); cx1 = std::min(w, x + cw); cy1 = std::min(h, y + ch); }
    void noClip() { cx0 = cy0 = 0; cx1 = w; cy1 = h; }
    void rect(int x, int y, int rw, int rh, u32 c) { int x0 = std::max(cx0, x), y0 = std::max(cy0, y), x1 = std::min(cx1, x + rw), y1 = std::min(cy1, y + rh); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) px[(size_t)j * w + i] = c; }
    void frame(int x, int y, int rw, int rh, u32 c) { rect(x, y, rw, 1, c); rect(x, y + rh - 1, rw, 1, c); rect(x, y, 1, rh, c); rect(x + rw - 1, y, 1, rh, c); }
    void bevel(int x, int y, int bw, int bh, bool in_, u32 fill = U_FACE) { rect(x, y, bw, bh, fill); u32 a = in_ ? U_SHADE : U_LITE, b = in_ ? U_LITE : U_SHADE; rect(x, y, bw, 1, a); rect(x, y, 1, bh, a); rect(x, y + bh - 1, bw, 1, b); rect(x + bw - 1, y, 1, bh, b); }
    void dot(int x, int y, u32 c) { if (x >= cx0 && y >= cy0 && x < cx1 && y < cy1) px[(size_t)y * w + x] = c; }
    void line(double x0, double y0, double x1, double y1, u32 c, int thick = 1, int dash = 0) {
        double dx = x1 - x0, dy = y1 - y0, t0 = 0, t1 = 1; double P[4] = { -dx, dx, -dy, dy }, Q[4] = { x0 - cx0 + 4, cx1 + 4 - x0, y0 - cy0 + 4, cy1 + 4 - y0 }; for (int i = 0; i < 4; i++) { if (fabs(P[i]) < 1e-9) { if (Q[i] < 0) return; continue; } double r = Q[i] / P[i]; if (P[i] < 0) t0 = std::max(t0, r); else t1 = std::min(t1, r); } if (t0 > t1) return;
        x1 = x0 + dx * t1; y1 = y0 + dy * t1; x0 += dx * t0; y0 += dy * t0; dx = x1 - x0; dy = y1 - y0; int n = std::max(1, (int)std::max(fabs(dx), fabs(dy))); for (int i = 0; i <= n; i++) if (!dash || i / dash % 2 == 0) { int x = (int)floor(x0 + dx * i / n), y = (int)floor(y0 + dy * i / n); if (thick <= 1) dot(x, y, c); else rect(x - thick / 2, y - thick / 2, thick, thick, c); }
    }
    void circle(double x, double y, double r, u32 c) { int n = std::max(12, (int)(r * 7)); for (int i = 0; i < n; i++) { double a = i * 6.2831853 / n; dot((int)floor(x + cos(a) * r + .5), (int)floor(y + sin(a) * r + .5), c); } }
    static int textW(const std::string& s) { int n = 0; for (char ch : s) { int c = (u8)ch - 32; if (c >= 0 && c < 95) n += g_pf.adv[c]; } return n > 0 ? n - 1 : 0; }
    int text(int x, int y, const std::string& s, u32 c = U_INK, int maxW = 9999) { int x0 = x; for (char ch : s) { int k = (u8)ch - 32; if (k < 0 || k >= 95) continue; if (x + g_pf.adv[k] - x0 > maxW + 1) break; for (int j = 0; j < 20; j++) if (u32 m = g_pf.rows[k][j]) for (int i = 0; i < 32; i++) if (m >> i & 1) dot(x + i, y + j - g_pf.top, c); x += g_pf.adv[k]; } return x; }   // y: top of the capitals
    void label(int x, int y, const std::string& s, u32 c = U_WHITE) { rect(x - 3, y - 3, textW(s) + 6, 15, rgb(0x14171A, 215)); text(x, y, s, c); }
    int para(int x, int y, int maxW, const std::string& s, u32 c = U_INK) { std::string l, wd; auto put = [&]() { if (!l.empty()) { text(x, y, l, c); y += 14; } l.clear(); }; for (size_t i = 0; i <= s.size(); i++) { if (i == s.size() || s[i] == ' ' || s[i] == '\n') { if (!l.empty() && textW(l + " " + wd) > maxW) put(); l += (l.empty() ? "" : " ") + wd; wd.clear(); if (i < s.size() && s[i] == '\n') { if (l.empty()) y += 7; put(); } } else wd += s[i]; } put(); return y; }
    bool over(int x, int y, int rw, int rh) const { return !blocked && in.mx >= x && in.my >= y && in.mx < x + rw && in.my < y + rh && in.mx >= cx0 && in.my >= cy0 && in.mx < cx1 && in.my < cy1; }
    static int idOf(int x, int y) { return y * 8192 + x + 1; }
    bool hit(int x, int y, int rw, int rh) { if (!in.press || !over(x, y, rw, rh)) return false; active = idOf(x, y); return true; }

    bool button(int x, int y, int bw, int bh, const std::string& s, bool on = false, const char* t = nullptr, const char* key = nullptr) {
        bool ho = over(x, y, bw, bh), dn = on || (active == idOf(x, y) && in.down); bevel(x, y, bw, bh, dn, on ? U_ON : ho && !active ? rgb(0xD4D1C9) : U_FACE); int o = dn ? 1 : 0; if (key) { text(x + 6 + o, y + (bh - 9) / 2 + o, s, U_INK, bw - 8); text(x + bw - 6 - textW(key) + o, y + (bh - 9) / 2 + o, key, U_DIM); } else text(x + std::max(2, (bw - textW(s)) / 2) + o, y + (bh - 9) / 2 + o, s, U_INK, bw - 3); if (ho && t) tip = t; return hit(x, y, bw, bh);
    }
    void header(int x, int y, int bw, const std::string& s) { rect(x, y, bw, 15, U_TITLE); text(x + 5, y + 3, s, U_WHITE, bw - 8); }
    bool toggle(int x, int y, int bw, const std::string& s, bool& v, const char* t = nullptr) { bool c = hit(x, y, bw, 15); if (c) v = !v; bevel(x, y + 1, 13, 13, true, U_PAPER); if (v) { line(x + 3, y + 7, x + 5, y + 9, U_INK, 2); line(x + 5, y + 9, x + 9, y + 4, U_INK, 2); } text(x + 18, y + 3, s, U_INK, bw - 18); if (t && over(x, y, bw, 15)) tip = t; return c; }
    // opens a list; returns the picked index once, otherwise -1
    int drop(int x, int y, int bw, int bh, const std::vector<std::string>& items, int cur, const char* t = nullptr) {
        int id = idOf(x, y), res = -1; if (dropResId == id) { res = dropRes; dropResId = 0; } bevel(x, y, bw, bh, true, U_PAPER); if (cur >= 0 && cur < (int)items.size()) text(x + 5, y + (bh - 9) / 2, items[cur], U_INK, bw - 24); bevel(x + bw - 16, y + 2, 14, bh - 4, false); for (int i = 0; i < 4; i++) rect(x + bw - 13 + i, y + bh / 2 - 2 + i, 7 - 2 * i, 1, U_INK); if (t && over(x, y, bw, bh)) tip = t;
        if (hit(x, y, bw, bh)) { dropId = id; dropItems = items; dropCur = cur; dropX = x; dropY = y + bh; dropW = bw; for (auto& s : items) dropW = std::max(dropW, textW(s) + 14); dropAge = 0; dropTop = 0; } return res;
    }
    int drop(int x, int y, int bw, int bh, const char* const* names, int n, int cur, const char* t = nullptr) { std::vector<std::string> v; for (int i = 0; i < n; i++) v.push_back(names[i]); return drop(x, y, bw, bh, v, cur, t); }
    void endDrop() {   // drawn last, on top of everything
        if (!dropId) return; blocked = false; noClip(); const int R = 15; int n = (int)dropItems.size(), rows = std::max(1, std::min(n, (h - 40) / R)), th = rows * R + 2, x = std::max(0, std::min(dropX, w - dropW)), y = dropY + th > h ? std::max(0, h - th) : dropY; dropTop = std::max(0, std::min(n - rows, dropTop - in.wheel * 3));
        rect(x + 3, y + 3, dropW, th, rgb(0, 110)); rect(x, y, dropW, th, U_PAPER); frame(x, y, dropW, th, U_EDGE); for (int i = dropTop; i < std::min(n, dropTop + rows); i++) { int cy = y + 1 + (i - dropTop) * R; bool ho = over(x, cy, dropW, R); if (ho) rect(x + 1, cy, dropW - 2, R, U_TITLE); else if (i == dropCur) rect(x + 1, cy, dropW - 2, R, U_ON); text(x + 6, cy + 3, dropItems[i], ho ? U_WHITE : U_INK, dropW - 10); if (ho && in.press && dropAge > 0) { dropResId = dropId; dropRes = i; dropId = 0; active = -1; return; } }
        if (rows < n) { int bh = th * rows / n; rect(x + dropW - 4, y + 1 + (th - 2 - bh) * dropTop / (n - rows), 3, bh, U_SHADE); } if ((in.press && dropAge > 0) || in.key(VK_ESCAPE)) { dropId = 0; active = -1; } dropAge++;
    }
    // a text box. True when the text was changed and is final (Enter, Tab or a click elsewhere); live: true on every key
    bool edit(int x, int y, int bw, std::string& s, bool live = false, const char* ghost = nullptr) {
        int id = idOf(x, y); bool done = false; if (in.press && over(x, y, bw, 17)) { active = id; if (focus != id) { focus = id; buf = s; } } else if (in.press && focus == id) { focus = 0; if (buf != s) { s = buf; done = true; } }
        if (focus == id) { bool ch = false; for (char c : in.chars) { if (c == 8) { if (!buf.empty()) buf.pop_back(), ch = true; } else if (c == 22) { if (OpenClipboard(0)) { if (HANDLE hd = GetClipboardData(CF_TEXT)) if (const char* q = (const char*)GlobalLock(hd)) { for (; *q; q++) if (*q >= 32 && *q < 127) buf += *q; GlobalUnlock(hd); } CloseClipboard(); ch = true; } } else if (c >= 32 && c < 127 && c != '"') buf += c, ch = true; } if (live && ch) { s = buf; done = true; } if (in.key(VK_RETURN) || in.key(VK_TAB)) { focus = 0; if (buf != s) { s = buf; done = true; } } else if (in.key(VK_ESCAPE)) focus = 0; }
        bevel(x, y, bw, 17, true, U_PAPER); const std::string& show = focus == id ? buf : s; size_t k = 0; if (focus == id) while (k < show.size() && textW(show.substr(k)) > bw - 12) k++; if (show.empty() && ghost && focus != id) text(x + 5, y + 4, ghost, U_SHADE, bw - 8); int e = text(x + 5, y + 4, show.substr(k), U_INK, bw - 8); if (focus == id) rect(e + 1, y + 3, 1, 11, U_INK); return done;
    }
    static std::string fmt(double v) { char b[40]; double r = floor(v * 1000 + .5) / 1000; snprintf(b, sizeof b, "%.3f", fabs(r) < 1e-9 ? 0. : r); std::string s = b; while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); return s; }
    bool num(int x, int y, int bw, const char* name, double& v, double step, double lo = -1e9, double hi = 1e9, const char* t = nullptr) {   // type a number, or roll the wheel over it
        int lw = name[0] ? textW(name) + 6 : 0; text(x, y + 4, name, U_DIM); std::string s = fmt(v); bool ch = false; int bx = x + lw, w2 = bw - lw; if (over(x, y, bw, 17)) { if (t) tip = t; if (in.wheel && focus != idOf(bx, y)) { v = std::max(lo, std::min(hi, v + step * in.wheel)); ch = true; s = fmt(v); in.wheel = 0; } } if (edit(bx, y, w2, s)) { char* e; double q = strtod(s.c_str(), &e); if (e != s.c_str()) { v = std::max(lo, std::min(hi, q)); ch = true; } } return ch;
    }
    bool numI(int x, int y, int bw, const char* name, int& v, int lo, int hi, const char* t = nullptr) { double d = v; if (!num(x, y, bw, name, d, 1, lo, hi, t)) return false; v = (int)floor(d + .5); return true; }
    void scrollbar(int x, int y, int bh, int total, int view, int& pos) { int mx = std::max(0, total - view); pos = std::max(0, std::min(mx, pos)); bevel(x, y, 11, bh, true, rgb(0xB4B1A8)); if (!mx) return; int th = std::max(16, bh * view / total), id = idOf(x, y); if (hit(x, y, 11, bh)) active = id; if (active == id && in.down) pos = std::max(0, std::min(mx, (in.my - y - th / 2) * mx / std::max(1, bh - th))); bevel(x, y + (bh - th) * pos / mx, 11, th, false); }
};
static UI ui;
