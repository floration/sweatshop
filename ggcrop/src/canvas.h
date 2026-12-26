// The picture of the window: rectangles, pixel font and images, drawn by the CPU into one bitmap.
#pragma once
#include "picture.h"

enum Ink : uint32_t { cBack = 0x191919, cStrip = 0x2c2c2c, cSelected = 0x77746b, cInk = 0xe9e5da, cDim = 0x8d8a82, cRed = 0xd23b2f, cButton = 0x3a3a38, cButtonHot = 0x4b4a47, cWhite = 0xffffff, cBlack = 0 };
enum Font { Small, Big };       // 8 and 16 pixels

struct Box4 : RECT {            // a RECT that knows a few things
    Box4() : RECT{} {}
    Box4(int l, int t, int r, int b) : RECT{ l, t, r, b } {}
    int w() const { return right - left; }
    int h() const { return bottom - top; }
    int midX() const { return (left + right) / 2; }
    int midY() const { return (top + bottom) / 2; }
    bool has(int x, int y) const { return x >= left && x < right && y >= top && y < bottom; }
    Box4 grown(int by) const { return { (int)left - by, (int)top - by, (int)right + by, (int)bottom + by }; }
};

#ifndef _WIN32
#include "linux/canvas.h"
#else
static const unsigned char kFont[] = {
#include "font_nokia.inc"
};

struct Canvas2D {
    HDC dc = CreateCompatibleDC(0);
    uint32_t* px = 0;
    int w = 0, h = 0, scale = 1;            // scale: screen pixels per pixel of ours, always whole

    Canvas2D() { DWORD n; AddFontMemResourceEx((void*)kFont, sizeof kFont, 0, &n); SetBkMode(dc, TRANSPARENT); SetStretchBltMode(dc, COLORONCOLOR); }

    void resize(int nw, int nh) {
        if (nw == w && nh == h) return;
        w = nw;
        h = nh;
        BITMAPINFO bi = header(w, h);
        HBITMAP fresh = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&px, 0, 0);
        DeleteObject(SelectObject(dc, fresh));
    }
    void setScale(int s) {
        scale = s;
        for (int f = 0; f < 2; f++) {
            HFONT old = font[f];
            font[f] = CreateFontW(-8 * scale * (f + 1), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, NONANTIALIASED_QUALITY, 0, L"Nokia Cellphone FC");
            SelectObject(dc, font[f]);
            if (old) DeleteObject(old);
            MAT2 same = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } };
            for (int c = 32; c < 127; c++) {
                GLYPHMETRICS g = {};
                GetGlyphOutlineW(dc, c, GGO_METRICS, &g, 0, 0, &same);
                int ink = c == 32 ? 0 : g.gmptGlyphOrigin.x + (int)g.gmBlackBoxX + scale * (f + 1);
                advance[f][c] = std::max<int>(g.gmCellIncX, ink);
            }
        }
    }

    // nothing is drawn left or right of these
    void clip(int l, int r) { clipL = l; clipR = r; SelectClipRgn(dc, 0); IntersectClipRect(dc, l, 0, r, h); }
    void noClip() { clipL = 0; clipR = INT_MAX; SelectClipRgn(dc, 0); }

    void rect(int l, int t, int r, int b, uint32_t color) {
        if (textPending) { GdiFlush(); textPending = false; }
        l = std::max({ 0, clipL, l });
        r = std::min({ w, clipR, r });
        t = std::max(0, t);
        b = std::min(h, b);
        if (l < r) for (int y = t; y < b; y++) std::fill_n(px + (size_t)y * w + l, r - l, color);
    }
    void rect(const RECT& r, uint32_t color) { rect(r.left, r.top, r.right, r.bottom, color); }

    void image(const Picture& p, const Box4& to) {
        BITMAPINFO bi = header(p.w, p.h);
        StretchDIBits(dc, to.left, to.top, to.w(), to.h(), 0, 0, p.w, p.h, p.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
        textPending = true;
    }

    int charWidth(Font f, wchar_t c) {
        if (c < 127) return advance[f][c];
        SIZE s;
        SelectObject(dc, font[f]);
        GetTextExtentPoint32W(dc, &c, 1, &s);
        return s.cx;
    }
    int textWidth(Font f, const std::wstring& s) { int n = 0; for (wchar_t c : s) n += charWidth(f, c); return n; }
    void text(Font f, int x, int y, const std::wstring& s, uint32_t color) {
        widths.clear();
        for (wchar_t c : s) widths.push_back(charWidth(f, c));
        SelectObject(dc, font[f]);
        SetTextColor(dc, RGB(color >> 16, color >> 8 & 255, color & 255));
        ExtTextOutW(dc, x, y + 3 * scale, 0, 0, s.c_str(), (UINT)s.size(), widths.data());     // the letters sit high in their line
        textPending = true;
    }
    // cut off with dots if it is too long
    std::wstring fit(Font f, const std::wstring& s, int room) {
        if (textWidth(f, s) <= room) return s;
        room -= textWidth(f, L"...");
        size_t n = 0;
        while (n < s.size() && (room -= charWidth(f, s[n])) >= 0) n++;
        return s.substr(0, n) + L"...";
    }
    void finish() { GdiFlush(); textPending = false; }

private:
    HFONT font[2] = {};
    int advance[2][128] = {}, clipL = 0, clipR = INT_MAX;
    bool textPending = false;           // GDI draws later, the bitmap must not be touched before that
    std::vector<int> widths;

    static BITMAPINFO header(int w, int h) { BITMAPINFO b = {}; b.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB }; return b; }
};
#endif
