#pragma once
// Everything that puts pixels in the 640x360 picture: font, weapons, and the ground.
static const u8 FONT_TTF[] = {
#include "font_doublehomicide.inc"
};

// ---- the font: Double Homicide, a pixel font with a 16px base size, no smoothing ----
struct PixFont { int h, top, base; int adv[95]; bool has[95]; u32 rows[95][32]; };   // top, base: first and last row of the capitals
static PixFont g_pf;
static void loadFont(PixFont& g_font, const u8* d, size_t N, int px) {
    g_font = PixFont();
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue;
        size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) {
            size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); size_t s = t + so + of; if (nid != 1 || s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; }
        }
    }
    DWORD nf = 0; HANDLE res = AddFontMemResourceEx((void*)d, (DWORD)N, 0, &nf);
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) return;
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0); SetBkMode(dc, OPAQUE);
    TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_font.h = tmin((int)tm.tmHeight, 32); g_font.top = 99;
    for (int c = 0; c < 95; c++) {
        memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0;
        for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (((u32*)bits)[y * 64 + x] & 0xFFFFFF) { m |= 1u << x; right = tmax(right, x + 1); } g_font.rows[c][y] = m; if (c == 'H' - 32 && m) { g_font.top = tmin(g_font.top, y); g_font.base = y; } }
        WORD gi = 0; GetGlyphIndicesW(dc, &wc, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS); g_font.has[c] = gi != 0xFFFF;
        g_font.adv[c] = tmin(tmax((int)sz.cx, right ? right + 1 : 0), 32);
    }
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); if (res) RemoveFontMemResourceEx(res);
}
static void initFont() { loadFont(g_pf, FONT_TTF, sizeof FONT_TTF, 16); }
static inline int fl0(float v) { return (int)floorf(v); }
static int textW(const char* s, int k = 1) { const PixFont& f = g_pf; int w = 0; for (; *s; s++) if (*s >= 32 && *s < 127) w += f.adv[*s - 32]; return tmax(0, w - 1) * k; }
static void glyphs(int x, int y, const char* s, u32 c, int k) {
    const PixFont& f = g_pf; y -= f.top * k;
    for (; *s; s++) {
        if (*s < 32 || *s > 126) continue; int ch = *s - 32;
        for (int r = 0; r < f.h; r++) for (u32 m = f.rows[ch][r]; m; m &= m - 1) { int i = ctz(m); if (k == 1) pset(x + i, y + r, c); else rectFill(x + i * k, y + r * k, k, k, c); }
        x += f.adv[ch] * k;
    }
}
// y is the top of the capitals, which are 11 pixels tall. All text has a hard bright red shadow down to the right and never
// an outline
static u32 textShadow() { return SPIDER_PAL[11]; }
static void text(int x, int y, const char* s, u32 c, int k = 1) {
    if (c >> 24) c = TK(7);   // only a soil's lightest color stands out against the red
    glyphs(x + k, y + k, s, textShadow(), k); glyphs(x, y, s, c, k); }
static void textC(int cx, int y, const char* s, u32 c, int k = 1) { text(cx - textW(s, k) / 2, y, s, c, k); }
// the big title: the letters are windows onto a stack of color bars that keeps rolling, one color per scanline pair
static void titleBars(int cx, int y, const char* s, int k, float time) {
    static const u8 BAR[16] = { 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 5, 5, 6, 6, 7 };
    int x = cx - textW(s, k) / 2; glyphs(x + k, y + k, s, textShadow(), k); const PixFont& f = g_pf; y -= f.top * k;
    for (; *s; s++) {
        int ch = *s - 32; if (ch < 0 || ch > 94) continue;
        for (int r = 0; r < f.h * k; r++) { u32 c = TK(BAR[(r / 2 + (int)(time * 7)) & 15]); for (u32 m = f.rows[ch][r / k]; m; m &= m - 1) rectFill(x + ctz(m) * k, y + r, k, 1, c); }
        x += f.adv[ch] * k;
    }
}

// ---- weapons ----
enum { W_SHOTGUN, W_ROCKET, W_GRENADE, W_RAIL, WEAPONS };
static const char* const WNAME[WEAPONS] = { "Shotgun", "Rocket", "Grenade", "Railgun" };
// About 18 pixels long, pointing along a, in the colors of a player (HUE_PAL): 0 to 2 bone, 3 nearly black, 4 to 11 their color
// from dark to bright
static void drawItem(int w, float x, float y, float a, float t, const u32* S) {
    float c = cosf(a), s = sinf(a);
    auto L = [&](float a0, float b0, float a1, float b1, float th, int col) { lineThick(x + a0 * c - b0 * s, y + a0 * s + b0 * c, x + a1 * c - b1 * s, y + a1 * s + b1 * c, th, S[col]); };
    auto O = [&](float a0, float b0, float r, int col) { circleFill(x + a0 * c - b0 * s, y + a0 * s + b0 * c, r, S[col]); };
    switch (w) {
    case W_SHOTGUN:   // two sawed-off barrels on a bone
        L(-3, 2, -9, 5, 5.4f, 3); O(-9, 5, 3.2f, 3); L(-3, 0, 9, 0, 7.6f, 3); L(-3, 2, -9, 5, 3, 1); O(-9, 4.4f, 1.9f, 0); O(-8.4f, 6.4f, 1.5f, 1);
        L(-2, -1.7f, 8, -1.7f, 2, 10); L(-2, 1.6f, 8, 1.6f, 2, 8); L(-1, -2.4f, 7, -2.4f, .9f, 11); L(3, -2.6f, 3, 2.6f, 1.4f, 5); L(8, -2.5f, 8, 2.5f, 1.2f, 0); break;
    case W_ROCKET:   // a spine with a drill for a head
        for (int i = 0; i < 4; i++) O(-6.f + i * 2.8f, 0, 3.4f, 3); for (int i = 0; i < 4; i++) L(-6.f + i * 2.8f, -3, -6.f + i * 2.8f, 3, 1.6f, i & 1 ? 9 : 11); L(-7, 0, 3, 0, 1.6f, 1);
        for (int i = 0; i < 6; i++) { float h = 3.4f - i * 0.5f; L(4.f + i, -h, 4.f + i, h, 1.3f, ((int)(i + t * 0.6f) % 3) == 0 ? 7 : 11); } break;
    case W_GRENADE: {   // a tumor full of bone splinters
        static const float P[7][2] = { { .1f, 7.2f }, { 1.05f, 6.2f }, { 1.8f, 7.6f }, { 2.9f, 6.4f }, { 3.7f, 7.4f }, { 4.6f, 6 }, { 5.5f, 7 } }; for (auto& p : P) L(0, 0, cosf(p[0]) * p[1], sinf(p[0]) * p[1], 2.8f, 3); O(0, 0, 5, 3); O(1.6f, 1, 4.2f, 3);
        for (auto& p : P) L(cosf(p[0]) * 3, sinf(p[0]) * 3, cosf(p[0]) * p[1], sinf(p[0]) * p[1], 1.2f, p[1] > 7 ? 0 : 1); O(0, 0, 4, 7); O(1.6f, 1, 3, 8); circleFill(x - .6f, y - .8f, 2.9f, S[9]); circleFill(x - 1.1f, y - 1.3f, 1.7f, S[11]); break; }
    case W_RAIL:   // two long rails with vertebrae between them
        L(-9, 1, -2, 0, 7, 3); L(-4, -2.4f, 11, -2.4f, 3.6f, 3); L(-4, 2.4f, 11, 2.4f, 3.6f, 3); L(-8, 1, -2, 0, 4.2f, 7); L(-7, -.4f, -2, -1, 1.3f, 10); L(-5, 3, -7, 7, 3.6f, 3); L(-5, 3, -6.6f, 6.4f, 1.6f, 1);
        L(-3, -2.4f, 10, -2.4f, 1.6f, 0); L(-3, 2.4f, 10, 2.4f, 1.6f, 1); for (int i = 0; i < 4; i++) L(-1.f + i * 3, -1.2f, -1.f + i * 3, 1.4f, 1.5f, ((int)(t * .2f) + i) % 4 == 0 ? 0 : 11); break;
    }
}

// What makes the islands thick. Below and to the left of every edge, away from the light, follow a few pixels
// in the two darkest shades of the soil, over the sky and over the walls of tunnels. They touch the soil itself: an edge that has
// a side gets no light and no outline (see moonlight.h), because a line between the two looks like a gap. What stands on the ground gets only one.
static void drawSide(u32* out, int camx, int y, int wy) {
    static const int SX[THICK + 1] = { 0, 0, 1, 1, 2, 2, 3, 3 }, SHADE[THICK + 1] = { 0, 1, 1, 1, 1, 1, 0, 0 };
    for (int x = 0; x < W; x += 64) {
        int wx = x + camx; u64 open = ~g_solid.get64(wx, wy);
        for (int k = 1; k <= THICK && open && wy - k >= 0; k++) { const u8* look = &g_look[y + THICK - k][x + SX[k]]; for (u64 v = open & g_solid.get64(wx + SX[k], wy - k); v; v &= v - 1) {
            int i = ctz(v); if (x + i >= W) break; bool thing = (look[i] & G_THING) != 0; if (thing && k > 1) continue;
            open &= ~(1ull << i); int s = SHADE[k]; if (s && k > 2 && (hash2(wrapX(wx + i + SX[k]), wy >> 2) & 3) == 0) s--; out[x + i] = TK(thing ? 0 : s);
        } }
    }
}
// The rows y0 to y1 - 1 of the ground, 64 pixels at a time, after lookAt. Shadows are the masks shifted by a few pixels and combined
static void drawGround(int camx, int camy, int y0, int y1) {
    for (int y = y0; y < y1; y++) {
        int wy = y + camy; if (wy < 0) continue; if (wy >= WH) break; u32* out = &FB[y * W]; const u8* look = g_look[y + THICK];
        for (int x = 0; x < W; x += 64) {
            int wx = x + camx; u64 s = g_solid.get64(wx, wy), b = g_back.get64(wx, wy) & ~s; if (!(s | b)) continue; u64 burn = g_burn.get64(wx, wy);
            u64 sh = b & (g_solid.get64(wx - 1, wy - 1) | g_solid.get64(wx - 3, wy - 3) | g_solid.get64(wx - 5, wy - 5));
            // scorched earth is a mask too: black wherever this row of the char pattern has a bit
            static const u64 CHAR[4] = { 0x7777777777777777ull, 0x5555555555555555ull, 0xDDDDDDDDDDDDDDDDull, 0x5555555555555555ull }; int rot = wx & 3; u64 ch = CHAR[wy & 3]; if (rot) ch = ch >> rot | ch << (64 - rot); u64 ink = burn & ch;
            for (u64 v = s; v; v &= v - 1) { int i = ctz(v); if (x + i >= W) break; out[x + i] = TK(ink >> i & 1 ? 0 : look[x + i] & G_SHADE); }
            for (u64 v = b; v; v &= v - 1) { int i = ctz(v); if (x + i >= W) break; out[x + i] = TK(!((sh | burn) >> i & 1) && look[x + i] & G_WALL); }
        }
        drawSide(out, camx, y, wy);
    }
}
