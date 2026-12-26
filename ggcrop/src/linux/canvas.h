// The picture of the window on Linux. Same as in canvas.h, only that the letters come ready drawn out of font.inc
#pragma once
#include "../picture.h"

struct Glyph { uint16_t c; uint8_t advance; int8_t x, y; uint8_t h; uint16_t rows[12]; };      // the leftmost pixel of a row is the highest bit
static const Glyph kGlyphs[] = {
#include "font.inc"
};

struct Canvas2D {
    Bitmap bits = {};
    HDC dc = &bits;
    uint32_t* px = 0;
    int w = 0, h = 0, scale = 1;            // scale: screen pixels per pixel of ours, always whole

    void resize(int nw, int nh) {
        if (nw == w && nh == h) return;
        w = nw;
        h = nh;
        pixels.assign((size_t)w * h, 0);
        px = pixels.data();
        bits = { px, w, h };
    }
    void setScale(int s) { scale = s; }

    // nothing is drawn left or right of these
    void clip(int l, int r) { clipL = l; clipR = r; }
    void noClip() { clipL = 0; clipR = INT_MAX; }

    void rect(int l, int t, int r, int b, uint32_t color) {
        l = std::max({ 0, clipL, l });
        r = std::min({ w, clipR, r });
        t = std::max(0, t);
        b = std::min(h, b);
        if (l < r) for (int y = t; y < b; y++) std::fill_n(px + (size_t)y * w + l, r - l, color);
    }
    void rect(const RECT& r, uint32_t color) { rect(r.left, r.top, r.right, r.bottom, color); }

    void image(const Picture& p, const Box4& to) {
        int l = std::max({ 0, clipL, (int)to.left }), r = std::min({ w, clipR, (int)to.right }), b = std::min<int>(h, to.bottom);
        if (l >= r || p.w < 1 || p.h < 1) return;
        columns.resize(r - l);
        for (int x = l; x < r; x++) columns[x - l] = (int)((int64_t)(x - to.left) * p.w / to.w());
        for (int y = std::max<int>(0, to.top); y < b; y++) {
            const uint32_t* from = &p.px[(size_t)((int64_t)(y - to.top) * p.h / to.h()) * p.w];
            uint32_t* o = px + (size_t)y * w + l;
            if (p.w == to.w()) memcpy(o, from + columns[0], (size_t)(r - l) * 4);
            else for (int c : columns) *o++ = from[c];
        }
    }

    int charWidth(Font f, wchar_t c) const { return glyph(c).advance * scale * (f + 1); }
    int textWidth(Font f, const std::wstring& s) const { int n = 0; for (wchar_t c : s) n += charWidth(f, c); return n; }
    void text(Font f, int x, int y, const std::wstring& s, uint32_t color) {
        const int k = scale * (f + 1);
        y += 3 * scale;                     // the letters sit high in their line
        for (wchar_t c : s) {
            const Glyph& g = glyph(c);
            for (int j = 0; j < g.h; j++) for (int i = 0; i < 16; i++) {
                if (!(g.rows[j] >> (15 - i) & 1)) continue;
                int l = x + (g.x + i) * k, t = y + (g.y + j) * k;
                rect(l, t, l + k, t + k, color);
            }
            x += g.advance * k;
        }
    }
    // cut off with dots if it is too long
    std::wstring fit(Font f, const std::wstring& s, int room) const {
        if (textWidth(f, s) <= room) return s;
        room -= textWidth(f, L"...");
        size_t n = 0;
        while (n < s.size() && (room -= charWidth(f, s[n])) >= 0) n++;
        return s.substr(0, n) + L"...";
    }
    void finish() {}

private:
    std::vector<uint32_t> pixels;
    std::vector<int> columns;               // of an image: which one goes where
    int clipL = 0, clipR = INT_MAX;

    // letters the font does not have become question marks
    static const Glyph& glyph(wchar_t c) {
        auto find = [](uint32_t c) { return std::lower_bound(std::begin(kGlyphs), std::end(kGlyphs), c, [](const Glyph& g, uint32_t c) { return g.c < c; }); };
        auto g = find((uint32_t)c);
        return g != std::end(kGlyphs) && g->c == (uint32_t)c ? *g : *find('?');
    }
};
