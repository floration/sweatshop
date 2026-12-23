// font.h - Chopin Light, built into the program. Every letter is drawn 8 times too big, averaged down into an atlas for the size
// of the interface, small sizes at four places between two pixels, so that the spacing stays even.
#pragma once
#include "base.h"

static const u8 FONT_TTF[] = {
#include "font_chopin.inc"
};

struct Font {
    // where a letter is in the atlas, its size, where it goes from the pen on the baseline, and how far the pen moves on
    struct G { float u0, v0, u1, v1, w, h, ox, oy, adv; }; G g[3][128] = {}, sub[3][4][128] = {}; int steps[3] = { 1, 1, 1 };
    float px[3] = {}, em[3] = {}, adv[95] = {}, kern[95][95] = {}, tall = .7f; int W = 2048, H = 2048; std::vector<u8> bits; wchar_t face[64] = {}; bool ready = false, ok = false;

    HFONT make(int h) const { return CreateFontW(-h, 0, 0, 0, FW_DONTCARE, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); }
    static const MAT2& same() { static const MAT2 m = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } }; return m; }
    void load(HDC dc) {
        // the name Windows knows it by stands in the file
        ready = true; const u8* d = FONT_TTF; const size_t N = sizeof FONT_TTF; auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); };
        for (u32 i = 0; i < b16(4); i++) {
            const size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; const size_t t = b32(r + 8); const u32 cnt = b16(t + 2), so = b16(t + 4); int best = 0;
            for (u32 k = 0; k < cnt; k++) {
                const size_t e = t + 6 + 12 * k; const u32 plat = b16(e), ln = b16(e + 8); if (b16(e + 6) != 1) continue; const size_t at = t + so + b16(e + 10); if (at + ln > N) continue; int m = 0;
                if (plat == 3 || plat == 0) { for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)b16(at + q); face[m] = 0; best = 2; }
                else if (plat == 1 && best < 1) { for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[at + q]; face[m] = 0; best = 1; }
            }
        }
        DWORD nf = 0; AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf); const float BIG = 2000; HFONT f = make((int)BIG); if (!f) fatal("Could not draw the font."); HGDIOBJ of = SelectObject(dc, f); wchar_t got[64] = {}; GetTextFaceW(dc, 64, got); ok = face[0] && !_wcsicmp(got, face);
        GLYPHMETRICS gm; if (GetGlyphOutlineW(dc, 'H', GGO_METRICS, &gm, 0, 0, &same()) != GDI_ERROR) tall = gm.gmBlackBoxY / BIG; for (int c = 0; c < 95; c++) { adv[c] = .3f; if (GetGlyphOutlineW(dc, c + 32, GGO_METRICS, &gm, 0, 0, &same()) != GDI_ERROR) adv[c] = gm.gmCellIncX / BIG; }
        DWORD n = GetKerningPairsW(dc, 0, 0); std::vector<KERNINGPAIR> kp(n + 1); n = GetKerningPairsW(dc, n, kp.data()); for (DWORD i = 0; i < n; i++) { const int a = kp[i].wFirst - 32, b = kp[i].wSecond - 32; if (a >= 0 && a < 95 && b >= 0 && b < 95) kern[a][b] = kp[i].iKernAmount / BIG; }
        SelectObject(dc, of); DeleteObject(f);
    }
    // cap height in pixels for each of the three sizes
    void build(float s0, float s1, float s2) {
        px[0] = s0; px[1] = s1; px[2] = s2; HDC dc = CreateCompatibleDC(0); if (!dc) fatal("Could not draw the font."); if (!ready) load(dc);
        const int SS = 8; bits.assign((size_t)W * H, 0); int X = 1, Y = 1, row = 0; std::vector<u8> raw; std::vector<int> cov; GLYPHMETRICS gm;
        for (int z = 0; z < 3; z++) {
            // hairlines thinner than a pixel wash out, so small sizes get a little more weight
            em[z] = px[z] / tall; const int P = steps[z] = px[z] < 14 ? 4 : px[z] < 26 ? 2 : 1, fat = px[z] < 12 ? 3 : px[z] < 16 ? 2 : px[z] < 22 ? 1 : 0; const float dark = px[z] < 22 ? .72f : .88f; HFONT f = make((int)lroundf(em[z] * SS)); HGDIOBJ of = SelectObject(dc, f);
            for (int c = 0; c < 95; c++) {
                for (int p = 0; p < 4; p++) { sub[z][p][c + 32] = G{}; sub[z][p][c + 32].adv = adv[c] * em[z] + .02f * px[z]; } g[z][c + 32] = sub[z][0][c + 32];
                const DWORD sz = GetGlyphOutlineW(dc, c + 32, GGO_BITMAP, &gm, 0, 0, &same()); if (sz == GDI_ERROR || !sz) continue; raw.assign(sz, 0); if (GetGlyphOutlineW(dc, c + 32, GGO_BITMAP, &gm, sz, raw.data(), &same()) == GDI_ERROR) continue;
                const int bw = gm.gmBlackBoxX, bh = gm.gmBlackBoxY, pitch = (bw + 31) / 32 * 4; if ((size_t)pitch * bh > raw.size()) continue;
                for (int p = 0; p < P; p++) {
                    const int X0 = gm.gmptGlyphOrigin.x + p * SS / P, Y0 = -gm.gmptGlyphOrigin.y, x0 = (int)floorf((float)X0 / SS), y0 = (int)floorf((float)Y0 / SS), w = (int)ceilf((float)(X0 + bw + fat) / SS) - x0, h = (int)ceilf((float)(Y0 + bh) / SS) - y0; cov.assign((size_t)w * h, 0);
                    for (int y = 0; y < bh; y++) { int left = 0; for (int x = 0; x < bw + fat; x++) { if (x < bw && (raw[y * pitch + x / 8] >> (7 - x % 8) & 1)) left = fat + 1; if (left > 0) { left--; cov[(Y0 + y - y0 * SS) / SS * w + (X0 + x - x0 * SS) / SS]++; } } }
                    if (X + w + 1 >= W) { X = 1; Y += row + 1; row = 0; } row = tmax(row, h); if (Y + h >= H) fatal("font atlas is full"); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) bits[(size_t)(Y + y) * W + X + x] = (u8)lroundf(255 * powf(cov[y * w + x] / (float)(SS * SS), dark));
                    G& o = sub[z][p][c + 32]; o.u0 = (float)X / W; o.v0 = (float)Y / H; o.u1 = (float)(X + w) / W; o.v1 = (float)(Y + h) / H; o.w = (float)w; o.h = (float)h; o.ox = (float)x0; o.oy = (float)y0; X += w + 1;
                }
                g[z][c + 32] = sub[z][0][c + 32];
            }
            SelectObject(dc, of); DeleteObject(f);
        }
        DeleteDC(dc);
    }
    // how much closer two letters stand than their widths say
    float gap(int z, int a, int b) const { return a < 32 || b < 32 || a > 126 || b > 126 ? 0 : kern[a - 32][b - 32] * em[z]; }
    // the drawing of a letter for a pen at x, which becomes a whole pixel
    const G& place(int z, int c, float& x) const { const int P = steps[z]; const float q = floorf(x * P + .5f) / P; x = floorf(q); return sub[z][clampv((int)((q - x) * P + .5f), 0, P - 1)][c]; }
    float width(int z, const char* s) const { float w = 0; for (int was = 0; *s; was = *s++ & 127) w += g[z][*s & 127].adv + gap(z, was, *s & 127); return w; }
};
