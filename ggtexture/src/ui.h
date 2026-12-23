// ui.h - a small immediate mode UI drawn into an RGBA image (alpha 0 shows the viewport), text in Determination at 12px
#pragma once
#include "stamp.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
static constexpr u32 rgb(u32 h, u32 a = 255) { return (h >> 16 & 255) | (h & 0xFF00) | (h & 255) << 16 | a << 24; }
static const u32 U_BG = rgb(0xD9DBD6), U_BG2 = rgb(0xC9CCC6), U_LINE = rgb(0x8E938B), U_INK = rgb(0x141613), U_DIM = rgb(0x676C64), U_HI = rgb(0xB8F000), U_WHITE = rgb(0xF1F3EE), U_DARK = rgb(0x23262A);

struct PixFont { bool ok = false; int top = 3, adv[95] = {}; u32 rows[95][20] = {}; } g_pf;
static bool loadPixFont() {
    std::string face = ttfFace(FONT_TTF, sizeof FONT_TTF); DWORD nf = 0; if (face.empty() || !AddFontMemResourceEx((void*)FONT_TTF, sizeof FONT_TTF, 0, &nf)) return false; g_faces[FA_PIXEL].gdi = widen(face);
    HFONT f = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 32; bi.bmiHeader.biHeight = -32; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!f || !bm) return false; HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); const u32* p = (const u32*)bits; int top = 99;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 32 * 32 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0; for (int y = 0; y < 20; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (p[y * 32 + x] & 0xFF00) { m |= 1u << x; right = std::max(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) top = std::min(top, y); } g_pf.adv[c] = std::max((int)sz.cx, right ? right + 1 : 0); }
    g_pf.top = top < 20 ? top : 3; g_pf.ok = top < 20; SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return g_pf.ok;
}

struct Input { int mx = 0, my = 0, wheel = 0; bool down = false, press = false, release = false, rdown = false, rpress = false, shift = false, ctrl = false, alt = false; std::vector<int> keys; std::string chars; bool held[256] = {}; bool key(int k) const { return std::find(keys.begin(), keys.end(), k) != keys.end(); } };

struct UI {
    std::vector<u32> px; int w = 0, h = 0; Input in; int active = 0, focus = 0; bool blocked = false; int clipX0 = 0, clipY0 = 0, clipX1 = 0, clipY1 = 0;
    int dropId = 0, dropX = 0, dropY = 0, dropW = 0, dropN = 0, dropCur = 0, dropResId = 0, dropRes = -1, dropAge = 0; std::vector<std::string> dropItems; std::string tip;
    void begin(int W, int H) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); } std::fill(px.begin(), px.end(), 0u); noClip(); blocked = dropId != 0; tip.clear(); if (!in.down && !in.release) active = 0; }
    void clip(int x, int y, int cw, int ch) { clipX0 = std::max(0, x); clipY0 = std::max(0, y); clipX1 = std::min(w, x + cw); clipY1 = std::min(h, y + ch); }
    void noClip() { clipX0 = clipY0 = 0; clipX1 = w; clipY1 = h; }
    void rect(int x, int y, int rw, int rh, u32 c) { int x0 = std::max(clipX0, x), y0 = std::max(clipY0, y), x1 = std::min(clipX1, x + rw), y1 = std::min(clipY1, y + rh); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) px[(size_t)j * w + i] = c; }
    void frame(int x, int y, int rw, int rh, u32 c) { rect(x, y, rw, 1, c); rect(x, y + rh - 1, rw, 1, c); rect(x, y, 1, rh, c); rect(x + rw - 1, y, 1, rh, c); }
    void dot(int x, int y, u32 c) { if (x >= clipX0 && y >= clipY0 && x < clipX1 && y < clipY1) px[(size_t)y * w + x] = c; }
    void line(float x0, float y0, float x1, float y1, u32 c, int dash = 0) { float dx = x1 - x0, dy = y1 - y0; int n = (int)std::max(fabsf(dx), fabsf(dy)); if (n > 20000) return; n = std::max(n, 1); for (int i = 0; i <= n; i++) if (!dash || (i / dash) % 2 == 0) dot((int)floorf(x0 + dx * i / n), (int)floorf(y0 + dy * i / n), c); }
    void image(int x, int y, int iw, int ih, const u32* p) { for (int j = 0; j < ih; j++) for (int i = 0; i < iw; i++) { u32 c = p[j * iw + i]; if (c >> 24) dot(x + i, y + j, c); } }
    static int textW(const char* s) { int n = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c >= 0 && c < 95) n += g_pf.adv[c]; } return n > 0 ? n - 1 : 0; }
    int text(int x, int y, const char* s, u32 c = U_INK, int maxW = 9999) { int x0 = x; for (; *s; s++) { int k = (u8)*s - 32; if (k < 0 || k >= 95) continue; if (x + g_pf.adv[k] - x0 > maxW) break; for (int j = 0; j < 20; j++) if (u32 m = g_pf.rows[k][j]) for (int i = 0; i < 32; i++) if (m >> i & 1) dot(x + i, y + j - g_pf.top, c); x += g_pf.adv[k]; } return x; }   // y: top of the capitals
    bool over(int x, int y, int rw, int rh) const { return !blocked && in.mx >= x && in.my >= y && in.mx < x + rw && in.my < y + rh && in.mx >= clipX0 && in.my >= clipY0 && in.mx < clipX1 && in.my < clipY1; }
    static int idOf(int x, int y) { return y * 8192 + x + 1; }
    bool hit(int x, int y, int rw, int rh) const { return in.press && over(x, y, rw, rh); }

    bool button(int x, int y, int bw, int bh, const char* s, bool on = false, const char* t = nullptr) {
        bool ho = over(x, y, bw, bh) && !active; rect(x, y, bw, bh, on ? U_HI : ho ? U_WHITE : U_BG2); frame(x, y, bw, bh, on ? U_INK : U_LINE); text(x + (bw - textW(s)) / 2, y + (bh - 9) / 2, s, U_INK, bw - 2); if (ho && t) tip = t; if (hit(x, y, bw, bh)) { active = idOf(x, y); focus = 0; return true; } return false;
    }
    void header(int x, int y, int bw, const char* s) { rect(x, y, bw, 15, U_DARK); text(x + 5, y + 3, s, U_WHITE); }
    bool toggle(int x, int y, int bw, const char* s, bool& v) { bool c = hit(x, y, bw, 15); if (c) { v = !v; active = idOf(x, y); focus = 0; } rect(x, y + 2, 11, 11, U_WHITE); frame(x, y + 2, 11, 11, U_LINE); if (v) rect(x + 3, y + 5, 5, 5, U_INK); text(x + 16, y + 3, s, over(x, y, bw, 15) ? U_INK : U_DIM); return c; }
    bool slider(int x, int y, int bw, const char* s, float& v, float a, float b, float step, int dec) {
        int id = idOf(x, y); bool ho = over(x, y, bw, 15), ch = false; if (hit(x, y, bw, 15)) { active = id; focus = 0; } float o = v;
        if (active == id && in.down) v = a + (b - a) * sat((in.mx - x - 1) / (float)(bw - 3)); else if (ho && in.wheel && in.ctrl) v += step * in.wheel; if (v != o) { v = clampf(roundf(v / step) * step, a, b); ch = v != o; }
        rect(x, y, bw, 15, U_WHITE); int f = (int)((bw - 2) * sat((v - a) / (b - a))); rect(x + 1, y + 1, f, 13, active == id ? U_HI : U_BG2); rect(x + 1, y + 13, std::min(f + 2, bw - 2), 1, U_INK); frame(x, y, bw, 15, ho || active == id ? U_INK : U_LINE); char t[32]; snprintf(t, sizeof t, "%.*f", dec, v); text(x + 5, y + 3, s); text(x + bw - 5 - textW(t), y + 3, t); return ch;
    }
    bool sliderI(int x, int y, int bw, const char* s, int& v, int a, int b) { float f = (float)v; if (slider(x, y, bw, s, f, (float)a, (float)b, 1, 0)) { int n = (int)(f + (f < 0 ? -.5f : .5f)); if (n != v) { v = n; return true; } } return false; }
    // opens a list; returns the picked index once, otherwise -1
    int drop(int x, int y, int bw, int bh, const char* label, const std::vector<std::string>& items, int cur) {
        int id = idOf(x, y), res = -1; if (dropResId == id) { res = dropRes; dropResId = 0; } bool ho = over(x, y, bw, bh); rect(x, y, bw, bh, ho || dropId == id ? U_WHITE : U_BG2); frame(x, y, bw, bh, U_LINE); int tx = x + 5; if (label[0]) tx = text(tx, y + (bh - 9) / 2, label, U_DIM) + 5; if (cur >= 0 && cur < (int)items.size()) text(tx, y + (bh - 9) / 2, items[cur].c_str(), U_INK, x + bw - 12 - tx); for (int i = 0; i < 4; i++) rect(x + bw - 12 + i, y + bh / 2 - 2 + i, 7 - 2 * i, 1, U_INK);
        if (hit(x, y, bw, bh)) { dropId = id; dropItems = items; dropCur = cur; dropX = x; dropY = y + bh; dropW = bw; for (auto& s : items) dropW = std::max(dropW, textW(s.c_str()) + 14); dropAge = 0; focus = 0; active = id; } return res;
    }
    int drop(int x, int y, int bw, int bh, const char* label, const char* const* names, int n, int cur) { std::vector<std::string> v; for (int i = 0; i < n; i++) v.push_back(names[i]); return drop(x, y, bw, bh, label, v, cur); }
    void endDrop() {   // drawn last, on top of everything
        if (!dropId) return; blocked = false; noClip(); const int R = 16; int n = (int)dropItems.size(), rows = std::max(1, std::min(n, (h - 20) / R)), cols = (n + rows - 1) / rows, tw = dropW * cols, th = rows * R + 2, x = std::max(0, std::min(dropX, w - tw)), y = dropY + th > h ? std::max(0, h - th) : dropY;
        rect(x + 3, y + 3, tw, th, rgb(0, 90)); rect(x, y, tw, th, U_WHITE); frame(x, y, tw, th, U_INK); for (int i = 0; i < n; i++) { int cx = x + i / rows * dropW, cy = y + 1 + i % rows * R; bool ho = over(cx, cy, dropW, R); if (ho) rect(cx + 1, cy, dropW - 2, R, U_HI); else if (i == dropCur) rect(cx + 1, cy, dropW - 2, R, U_BG2); text(cx + 6, cy + 4, dropItems[i].c_str()); if (ho && in.press && dropAge > 0) { dropResId = dropId; dropRes = i; dropId = 0; active = -1; return; } }
        if ((in.press && dropAge > 0) || in.key(VK_ESCAPE)) { dropId = 0; active = -1; } dropAge++;
    }
    bool field(int x, int y, int bw, char* s, int cap) {
        int id = idOf(x, y); if (in.press) { if (over(x, y, bw, 19)) { focus = id; active = id; } else if (focus == id) focus = 0; } bool ch = false;
        if (focus == id) { size_t n = strlen(s); for (char c : in.chars) { if (c == 8) { if (n) s[--n] = 0, ch = true; } else if (c >= 32 && c < 127 && c != '"' && (int)n < cap - 1) { s[n++] = c; s[n] = 0; ch = true; } } if (in.key(VK_RETURN) || in.key(VK_ESCAPE)) focus = 0; }
        rect(x, y, bw, 19, U_WHITE); frame(x, y, bw, 19, focus == id ? U_INK : U_LINE); const char* p = s; while (*p && textW(p) > bw - 16) p++; int e = text(x + 5, y + 5, p); if (focus == id) rect(e + 1, y + 4, 1, 11, U_INK); return ch;
    }
};
