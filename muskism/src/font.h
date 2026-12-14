// font.h - bakes two GDI fonts (Arial Black for headlines, Segoe UI Bold for body text) into one atlas,
// then turns the coverage into a signed distance field so text stays sharp at every size and can be
// outlined, shadowed and glowed in the shader for free.
#pragma once
#include "base.h"

struct Glyph { float u0, v0, u1, v1, w, h, adv; };
struct Font {
    static const int AW = 1024, AH = 2048, PAD = 11, EM = 72, SPREAD = 8;
    Glyph g[2][96]; float asc[2] = { 0, 0 }; std::vector<u8> pix;

    struct DP { int dx, dy; };
    static void edt(std::vector<DP>& g, int W, int H) {   // 8SSEDT: nearest-seed offsets in two sweeps
        auto d2 = [](const DP& p) { return p.dx * p.dx + p.dy * p.dy; };
        auto cmp = [&](DP& p, int x, int y, int ox, int oy) {
            int nx = x + ox, ny = y + oy; if (nx < 0 || ny < 0 || nx >= W || ny >= H) return;
            DP o = g[(size_t)ny * W + nx]; o.dx += ox; o.dy += oy; if (d2(o) < d2(p)) p = o;
        };
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) { DP p = g[(size_t)y * W + x]; cmp(p, x, y, -1, 0); cmp(p, x, y, 0, -1); cmp(p, x, y, -1, -1); cmp(p, x, y, 1, -1); g[(size_t)y * W + x] = p; }
            for (int x = W - 1; x >= 0; x--) { DP p = g[(size_t)y * W + x]; cmp(p, x, y, 1, 0); g[(size_t)y * W + x] = p; }
        }
        for (int y = H - 1; y >= 0; y--) {
            for (int x = W - 1; x >= 0; x--) { DP p = g[(size_t)y * W + x]; cmp(p, x, y, 1, 0); cmp(p, x, y, 0, 1); cmp(p, x, y, -1, 1); cmp(p, x, y, 1, 1); g[(size_t)y * W + x] = p; }
            for (int x = 0; x < W; x++) { DP p = g[(size_t)y * W + x]; cmp(p, x, y, -1, 0); g[(size_t)y * W + x] = p; }
        }
    }

    void build() {
        size_t N = (size_t)AW * AH; std::vector<u8> cov(N, 0);
        HDC dc = CreateCompatibleDC(0);
        BITMAPINFO bi; memset(&bi, 0, sizeof bi); bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = AW; bi.bmiHeader.biHeight = -AH; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
        if (!bm || !bits) fatal("Could not create the font bitmap");
        HGDIOBJ oldB = SelectObject(dc, bm); memset(bits, 0, N * 4);
        SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT);
        static const char* names[2] = { "Arial Black", "Segoe UI" }; static const int weights[2] = { FW_HEAVY, FW_BOLD };
        int y = 0;
        for (int f = 0; f < 2; f++) {
            HFONT hf = CreateFontA(-EM, 0, 0, 0, weights[f], 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, names[f]);
            HGDIOBJ oldF = SelectObject(dc, hf);
            TEXTMETRICA tm; GetTextMetricsA(dc, &tm); asc[f] = (float)tm.tmAscent;
            int rowH = tm.tmHeight + PAD * 2, x = 0;
            for (int c = 32; c < 128; c++) {
                char ch = (char)c; SIZE s; GetTextExtentPoint32A(dc, &ch, 1, &s); int w = s.cx + PAD * 2 + 6;
                if (x + w > AW) { x = 0; y += rowH; }
                Glyph& G = g[f][c - 32];
                if (y + rowH > AH) { LOG("font atlas overflow at face %d char %d", f, c); memset(&G, 0, sizeof G); continue; }
                TextOutA(dc, x + PAD, y + PAD, &ch, 1);
                G.u0 = x / (float)AW; G.v0 = y / (float)AH; G.u1 = (x + w) / (float)AW; G.v1 = (y + rowH) / (float)AH; G.w = (float)w; G.h = (float)rowH; G.adv = (float)s.cx; x += w;
            }
            y += rowH;
            SelectObject(dc, oldF); DeleteObject(hf);
        }
        GdiFlush(); const u8* p = (const u8*)bits;
        for (size_t i = 0; i < N; i++) cov[i] = tmax(p[i * 4], tmax(p[i * 4 + 1], p[i * 4 + 2]));
        SelectObject(dc, oldB); DeleteObject(bm); DeleteDC(dc);
        // signed distance field
        DP far_ = { 4000, 4000 }, zero = { 0, 0 };
        std::vector<DP> gin(N), gout(N);
        for (size_t i = 0; i < N; i++) { bool in = cov[i] >= 128; gout[i] = in ? zero : far_; gin[i] = in ? far_ : zero; }
        edt(gout, AW, AH); edt(gin, AW, AH);
        pix.assign(N, 0);
        for (size_t i = 0; i < N; i++) {
            float sd;
            if (cov[i] > 0 && cov[i] < 255) sd = .5f - cov[i] / 255.0f;
            else if (cov[i] >= 128) sd = -(sqrtf((float)(gin[i].dx * gin[i].dx + gin[i].dy * gin[i].dy)) - .5f);
            else sd = sqrtf((float)(gout[i].dx * gout[i].dx + gout[i].dy * gout[i].dy)) - .5f;
            float v = .5f - sd / (2.0f * SPREAD); pix[i] = (u8)(clampf(v, 0, 1) * 255 + .5f);
        }
        LOG("font: atlas rows used %d of %d", y, AH);
    }
};
