// font.h - rasterises three Windows fonts (body, small, title) into one greyscale atlas with GDI at startup.
#pragma once
#include "base.h"
#include <windows.h>

struct GlyphInfo { float u0, v0, u1, v1; int w, h, adv; };
struct FontFace { GlyphInfo g[96]; int lineH; };
enum { FONT_BODY, FONT_SMALL, FONT_TITLE, FONT_COUNT };

struct FontAtlas {
    int W = 1024, H = 512; std::vector<u8> pix; FontFace f[FONT_COUNT];
    void build() {
        pix.assign((size_t)W * H, 0);
        HDC dc = CreateCompatibleDC(0);
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        void* bits = 0; HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ oldB = SelectObject(dc, bmp);
        memset(bits, 0, (size_t)W * H * 4);
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
        struct Spec { int h, weight; const char* face; } sp[FONT_COUNT] = { { 19, FW_SEMIBOLD, "Segoe UI" }, { 15, FW_NORMAL, "Segoe UI" }, { 46, FW_BOLD, "Bahnschrift" } };
        int x = 2, y = 2, rowH = 0;
        for (int k = 0; k < FONT_COUNT; k++) {
            HFONT fnt = CreateFontA(-sp[k].h, 0, 0, 0, sp[k].weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, sp[k].face);
            HGDIOBJ oldF = SelectObject(dc, fnt);
            TEXTMETRICA tm; GetTextMetricsA(dc, &tm); f[k].lineH = tm.tmHeight;
            for (int c = 32; c < 128; c++) {
                char ch = (char)c; SIZE sz; GetTextExtentPoint32A(dc, &ch, 1, &sz);
                int gw = sz.cx + 4, gh = tm.tmHeight + 2;
                if (x + gw >= W) { x = 2; y += rowH + 2; rowH = 0; }
                if (y + gh >= H) break;
                TextOutA(dc, x + 2, y + 1, &ch, 1);
                GlyphInfo& gi = f[k].g[c - 32]; gi.u0 = (float)x / W; gi.v0 = (float)y / H; gi.u1 = (float)(x + gw) / W; gi.v1 = (float)(y + gh) / H; gi.w = gw; gi.h = gh; gi.adv = sz.cx;
                x += gw + 2; rowH = tmax(rowH, gh);
            }
            SelectObject(dc, oldF); DeleteObject(fnt);
        }
        GdiFlush();
        const u8* src = (const u8*)bits; for (size_t i = 0; i < (size_t)W * H; i++) pix[i] = src[i * 4 + 1];
        SelectObject(dc, oldB); DeleteObject(bmp); DeleteDC(dc);
    }
};
