// font.h - bakes a heavy GDI font (Arial Black) into a 1024x1024 coverage atlas at startup.
#pragma once
#include "base.h"

struct Glyph { float u0, v0, u1, v1, w, h, adv; };
struct Font {
    static const int AW = 1024, AH = 1024, PAD = 4, EM = 64;
    Glyph g[96]; float asc = 0; std::vector<u8> pix;
    void build() {
        pix.assign((size_t)AW * AH, 0);
        HDC dc = CreateCompatibleDC(0);
        BITMAPINFO bi; memset(&bi, 0, sizeof bi); bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = AW; bi.bmiHeader.biHeight = -AH; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
        if (!bm || !bits) fatal("Could not create the font bitmap");
        HGDIOBJ oldB = SelectObject(dc, bm); memset(bits, 0, (size_t)AW * AH * 4);
        HFONT f = CreateFontA(-EM, 0, 0, 0, FW_HEAVY, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial Black");
        HGDIOBJ oldF = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT);
        TEXTMETRICA tm; GetTextMetricsA(dc, &tm); asc = (float)tm.tmAscent;
        int rowH = tm.tmHeight + PAD * 2, x = 0, y = 0;
        for (int c = 32; c < 128; c++) {
            char ch = (char)c; SIZE s; GetTextExtentPoint32A(dc, &ch, 1, &s); int w = s.cx + PAD * 2 + 6;   // a little extra: heavy glyphs overhang
            if (x + w > AW) { x = 0; y += rowH; }
            TextOutA(dc, x + PAD, y + PAD, &ch, 1);
            Glyph& G = g[c - 32]; G.u0 = x / (float)AW; G.v0 = y / (float)AH; G.u1 = (x + w) / (float)AW; G.v1 = (y + rowH) / (float)AH; G.w = (float)w; G.h = (float)rowH; G.adv = (float)s.cx; x += w;
        }
        GdiFlush(); const u8* p = (const u8*)bits;
        for (int i = 0; i < AW * AH; i++) pix[i] = tmax(p[i * 4], tmax(p[i * 4 + 1], p[i * 4 + 2]));
        SelectObject(dc, oldF); SelectObject(dc, oldB); DeleteObject(f); DeleteObject(bm); DeleteDC(dc);
        LOG("font: ascent %d, height %d, atlas rows used %d", tm.tmAscent, tm.tmHeight, y + rowH);
    }
};
