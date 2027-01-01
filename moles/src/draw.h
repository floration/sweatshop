#pragma once
// Everything that puts pixels in the 640x360 picture: font, sprites, icons, sky and the ground.
static const u8 FONT_TTF[] = {
#include "font_unbalanced.inc"
};
static const u8 FONT_TTF_B[] = {
#include "font_doublehomicide.inc"
};

// ---- fonts: one per theme, no smoothing. The mole hill has Unbalanced, the skull spider Double Homicide. Both are pixel fonts with a 16px base size ----
struct PixFont { int h, top, base; int adv[95]; bool has[95]; u32 rows[95][32]; };   // top, base: first and last row of the capitals
static PixFont g_fonts[2];
#define g_pf g_fonts[g_theme]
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
static void initFont() { loadFont(g_fonts[0], FONT_TTF, sizeof FONT_TTF, 16); loadFont(g_fonts[1], FONT_TTF_B, sizeof FONT_TTF_B, 16); }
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
// y is the top of the capitals, which are 8 pixels tall in Unbalanced and 11 in Double Homicide
// All text has a hard shadow down to the right and never an outline: bright red in the spider theme, the same in every layer.
// The mole's 22 colors have no red, so there it is the dark one
static u32 textShadow() { return g_theme ? SPIDER_PAL[11] : INK; }
static void text(int x, int y, const char* s, u32 c, int k = 1) {
    if (g_theme && c >> 24) c = TK(7);   // only a layer's lightest color stands out against the red
    glyphs(x + k, y + k, s, textShadow(), k); glyphs(x, y, s, c, k); }
static void textC(int cx, int y, const char* s, u32 c, int k = 1) { text(cx - textW(s, k) / 2, y, s, c, k); }
// the big title: the letters are windows onto a stack of color bars that keeps rolling, one color per scanline pair
static void titleBars(int cx, int y, const char* s, int k, float time) {
    static const u32 BAR[16] = { WHITE, YELLOW, YELLOW, CREAM, PEACH, PEACH, PINK, ROSE, ORCHID, PURPLE, INDIGO, BLUE, AZURE, SKY, CYAN, CYAN };
    int x = cx - textW(s, k) / 2; glyphs(x + k, y + k, s, textShadow(), k); const PixFont& f = g_pf; y -= f.top * k;
    for (; *s; s++) {
        int ch = *s - 32; if (ch < 0 || ch > 94) continue;
        for (int r = 0; r < f.h * k; r++) { u32 c = BAR[(r / 2 + (int)(time * 7)) & 15]; if (g_theme) c = TK(5 + shadeOf(c) * 3 / 8); for (u32 m = f.rows[ch][r / k]; m; m &= m - 1) rectFill(x + ctz(m) * k, y + r, k, 1, c); }
        x += f.adv[ch] * k;
    }
}

// ---- the mole ----
static const u32 HAT = YELLOW, HAT_DARK = PEACH;
static const char* const MOLE_ART[14] = {
    ".......uttt.........",
    "......uttttty.......",
    ".....uttttttyy......",
    "....kuuuuuuuuuu.....",
    "...kblllllbbbk......",
    "..kblllllbbbbkkk....",
    "..kblllbbbbebbbbkk..",
    ".kbblbbbbbbbbbbbbnn.",
    ".kbbbbbbbbbbbbbbknn.",
    ".kdbbbbbbbbbbbkkk...",
    "kpkdbbbbbbbbbk......",
    "kkkddbbbbbbddk......",
    "..kddddddddddk......",
    "...kkkkkkkkkk.......",
};
static u32 moleColor(char ch) {
    switch (ch) {
    case 'k': return INK; case 'b': return NAVY; case 'l': return BLUE; case 'd': return SLATE;
    case 'p': return PEACH; case 'q': return ROSE; case 'n': return PINK; case 'e': return WHITE;
    case 't': return HAT; case 'u': return HAT_DARK; case 'y': return WHITE;
    }
    return 0;
}
static void paw(float x, float y, float a, bool big) {
    float c = cosf(a), s = sinf(a);
    circleFill(x, y, big ? 3.9f : 3.1f, INK); circleFill(x, y, big ? 2.9f : 2.1f, PEACH);
    for (int i = -1; i <= 1; i++) { float px = x + c * 3.2f - s * i * 2.1f, py = y + s * 3.2f + c * i * 2.1f; pset((int)floorf(px), (int)floorf(py), WHITE); pset((int)floorf(px + c), (int)floorf(py + s), WHITE); }
}
// x, y: body center on the picture. ang tilts the body the way it faces; step swings the feet; dig (0..1) swings the paws
static void drawMole(float x, float y, int face, float ang, float step, float dig, float aim, bool blink, bool flash) {
    float ca = cosf(ang), sa = sinf(ang); int R = 14;
    float hop = step != 0 ? fabsf(sinf(step)) * 1.3f : 0; y -= hop;
    // feet go behind the body
    for (int i = 0; i < 2; i++) {
        float lx = (i ? 3.5f : -3.5f) + (step != 0 ? sinf(step + i * PI) * 2.f : 0), ly = 6 + (step != 0 ? tmin(0.f, cosf(step + i * PI)) * 1.5f + hop : 0);
        float fx = x + (lx * ca - ly * sa) * face, fy = y + lx * sa + ly * ca;
        rectFill((int)floorf(fx) - 2, (int)floorf(fy) - 1, 5, 2, INK); rectFill((int)floorf(fx) - 1, (int)floorf(fy) - 1, 3, 1, PEACH);
    }
    int ix = (int)floorf(x), iy = (int)floorf(y);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float u = (float)(i * face), v = (float)j; int sx = (int)floorf(u * ca + v * sa + 8.5f), sy = (int)floorf(-u * sa + v * ca + 8.5f);
        if (sx < 0 || sx >= 20 || sy < 0 || sy >= 14) continue; char ch = MOLE_ART[sy][sx]; if (ch == '.') continue;
        if (ch == 'e' && blink) ch = 'l';
        pset(ix + i, iy + j, flash ? WHITE : moleColor(ch));
    }
    if (dig >= 0) {
        for (int i = 0; i < 2; i++) { float sw = sinf(dig * TAU + i * PI), a = aim + sw * 0.7f, d = 8.5f + cosf(dig * TAU + i * PI) * 2; paw(x + cosf(a) * d, y + sinf(a) * d, a, true); }
    } else {
        float lx = 3, ly = 3; paw(x + (lx * ca - ly * sa) * face, y + lx * sa + ly * ca, face > 0 ? 0.6f : PI - 0.6f, false);
    }
}

// ---- what lives in the caves ----
enum { E_BEETLE, E_BAT, E_SPIDER, E_WEASEL, ENEMIES, E_ROCKETEER = ENEMIES, E_GRENADIER, E_GUNNER, KINDS };   // the last three: theme 1, humans.h
static const char* const BEETLE_ART[9] = {
    "....kkkkkkk.....",
    "..kkgGGggkgkk...",
    ".kgGGgggkgggkkk.",
    ".kgGggggkggdkook",
    "kgggggggkgddkoek",
    "kgggggggkgddkook",
    "kdgggggddkddkkkh",
    ".kkkkkkkkkkkk.h.",
    "................",
};
static const char* const WEASEL_ART[10] = {
    "...................kk.kk....",
    "..................kopkopk...",
    ".kk...kkkkkkkkkkkkoooooookk.",
    "kbbk.kOOOOOOOOOOOoooooewoook",
    "kbbookoooooooooooooooooooonn",
    ".koooooooooooooooooooccccckn",
    "..kkooooooooooooooocccwkwk..",
    "....kooooccccccccccckkkkk...",
    "....kkkkkkkkkkkkkkkkk.......",
    "............................",
};
// the same things in the other theme (skull.h)
static void drawCritterB(int kind, float x, float y, int face, float ang, float t, bool idle, bool flash); static void drawCoffin(float x, float y, bool open, float t);
static void drawItemB(int w, float x, float y, float a, float t); static void drawSkyB(int camx, int camy, float time);
static u32 critterColor(char ch) {
    switch (ch) {
    case 'k': return INK; case 'g': return GREEN; case 'G': return MINT; case 'd': return SEA; case 'o': return PEACH; case 'O': return CREAM;
    case 'c': return WHITE; case 'p': return ROSE; case 'n': return PINK; case 'e': return PINK; case 'w': return WHITE; case 'h': return CREAM; case 'b': return PURPLE;
    }
    return 0;
}
static void drawArt(const char* const* art, int w, int h, float x, float y, int face, float ang, bool flash) {
    float ca = cosf(ang), sa = sinf(ang); int R = tmax(w, h) / 2 + 2, ix = fl0(x), iy = fl0(y);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float u = i * ca + j * sa, v = -i * sa + j * ca; int sx = (int)floorf(u * face + w * 0.5f), sy = (int)floorf(v + h * 0.5f);
        if (sx < 0 || sx >= w || sy < 0 || sy >= h || art[sy][sx] == '.') continue; pset(ix + i, iy + j, flash ? WHITE : critterColor(art[sy][sx]));
    }
}
// ang turns the whole animal (its belly faces the surface it is on); t runs its legs and wings
static void drawCritter(int kind, float x, float y, int face, float ang, float t, bool idle, bool flash) {
    if (g_theme) { drawCritterB(kind, x, y, face, ang, t, idle, flash); return; }
    float ca = cosf(ang), sa = sinf(ang); u32 W1 = WHITE;
    auto P = [&](float a, float b, float& ox, float& oy) { a *= face; ox = x + a * ca - b * sa; oy = y + a * sa + b * ca; };
    auto L = [&](float a0, float b0, float a1, float b1, float th, u32 c) { float px, py, qx, qy; P(a0, b0, px, py); P(a1, b1, qx, qy); lineThick(px, py, qx, qy, th, flash ? W1 : c); };
    auto O = [&](float a, float b, float r, u32 c) { float px, py; P(a, b, px, py); circleFill(px, py, r, flash ? W1 : c); };
    switch (kind) {
    case E_BEETLE:
        for (int i = 0; i < 3; i++) { float s = idle ? 0 : sinf(t + i * 2.1f) * 2; L(-4.f + i * 4, 2, -5.f + i * 4 + s, 5, 3, INK); L(-4.f + i * 4, 2, -5.f + i * 4 + s, 5, 1.6f, MINT); }
        drawArt(BEETLE_ART, 16, 9, x, y, face, ang, flash); break;
    case E_WEASEL:
        for (int i = 0; i < 4; i++) { float s = idle ? 0 : sinf(t + (i & 1 ? PI : 0) + (i > 1 ? 0.7f : 0)) * 3.5f, a = i < 2 ? -7.f + i * 2 : 4.f + (i - 2) * 2; L(a, 1, a + s, 5.5f, 3, INK); }
        drawArt(WEASEL_ART, 28, 10, x, y, face, ang, flash);
        for (int i = 0; i < 4; i++) { float s = idle ? 0 : sinf(t + (i & 1 ? PI : 0) + (i > 1 ? 0.7f : 0)) * 3.5f, a = i < 2 ? -7.f + i * 2 : 4.f + (i - 2) * 2; L(a + s * .3f, 2, a + s, 5.5f, 1.6f, i & 1 ? ROSE : PEACH); }
        if (idle) L(8, -1.5f, 10.5f, -1.5f, 1.2f, INK); break;
    case E_SPIDER:
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; i++) {
            float w = idle ? 0 : sinf(t + i * 1.7f + s) * 1.6f, kx = s * (4.f + i * 1.6f), kn = idle ? -3.f - i * 0.6f : -5.f - (i & 1) * 1.5f, ex = s * (4.5f + i * 2.4f) + w;
            L(s * 2.f, 0, kx, kn, 1.5f, CREAM); L(kx, kn, ex, idle ? 2.5f : 5.5f, 1.4f, PEACH);
        }
        O(-3, -1, 5, INK); O(-3, -1, 4, CREAM); O(-4, -2.4f, 1.6f, WHITE); O(-3, 1, 1.5f, PINK);
        O(3, 0.5f, 3.7f, INK); O(3, 0.5f, 2.7f, CREAM); O(4.2f, -0.4f, 0.8f, PINK); O(4.6f, 1.6f, 0.8f, PINK); O(2.4f, -0.6f, 0.7f, PINK); break;
    case E_BAT:
        if (idle) { for (int s = -1; s <= 1; s += 2) { float br = sinf(t * 0.2f) * 0.4f; triFill(x, y - 5, x + s * (4.6f + br), y - 3, x + s * 1.f, y + 6, flash ? W1 : s < 0 ? PURPLE : ORCHID); } circleFill(x, y + 5, 2.6f, INK); circleFill(x, y + 5, 1.8f, flash ? W1 : PINK); pset(fl0(x) - 1, fl0(y) + 7, INK); pset(fl0(x) + 1, fl0(y) + 7, INK); break; }
        for (int s = -1; s <= 1; s += 2) {
            float f = sinf(t * 1.4f) * 6; u32 c = flash ? W1 : s < 0 ? PURPLE : ORCHID;
            lineThick(x + s * 2.f, y - 1, x + s * 7.f, y - 2 - f * 0.8f, 3, INK); lineThick(x + s * 7.f, y - 2 - f * 0.8f, x + s * 13.f, y + 1 - f * 0.3f, 3, INK);
            triFill(x + s * 2.f, y - 1, x + s * 7.f, y - 2 - f * 0.8f, x + s * 5.f, y + 4 - f * 0.3f, c); triFill(x + s * 7.f, y - 2 - f * 0.8f, x + s * 13.f, y + 1 - f * 0.3f, x + s * 5.f, y + 4 - f * 0.3f, c);
        }
        triFill(x - 4, y - 7, x - 1, y - 3, x - 4, y - 1, INK); triFill(x + 4, y - 7, x + 1, y - 3, x + 4, y - 1, INK); circleFill(x, y, 4.2f, INK); circleFill(x, y, 3.2f, flash ? W1 : PINK);
        rectFill(fl0(x) - 2, fl0(y) - 1, 1, 2, YELLOW); rectFill(fl0(x) + 1, fl0(y) - 1, 1, 2, YELLOW); pset(fl0(x) - 1, fl0(y) + 2, W1); pset(fl0(x) + 1, fl0(y) + 2, W1); break;
    }
}
// an earthworm about 22 pixels long: ringed, shiny along the back, bunching up and stretching as it goes
static void drawWorm(float x, float y, int face, float t, float size) {
    static const u32 SKIN[4] = { ORCHID, ROSE, PINK, CREAM }; const int N = 23; float px[N], py[N];
    for (int i = 0; i < N; i++) { float u = i / (N - 1.f) - 0.5f; px[i] = x + face * u * (19 + sinf(t * 3) * 2.5f) * size; py[i] = y + sinf(u * 8.5f - t * 3) * 2.4f * size * (i > 15 ? 1 - (i - 15) * 0.09f : 1); }
    auto R = [&](int i) { return (i < 4 ? 0.9f + i * 0.3f : i > 19 ? 2.7f : i > 11 && i < 16 ? 2.4f : 2.0f) * size; };
    for (int i = 0; i < N; i++) { float r = R(i); for (int b = fl0(py[i] - r); b <= fl0(py[i] + r); b++) for (int a = fl0(px[i] - r); a <= fl0(px[i] + r); a++) { float dx = a + 0.5f - px[i], dy = b + 0.5f - py[i]; if (dx * dx + dy * dy <= r * r) { rectFill(a - 1, b, 3, 1, INK); rectFill(a, b - 1, 1, 3, INK); } } }
    for (int i = 0; i < N; i++) {
        float r = R(i); bool band = i > 11 && i < 16, ring = i % 4 == 0 && i < 19;   // the saddle near the head, and the rings
        for (int b = fl0(py[i] - r); b <= fl0(py[i] + r); b++) for (int a = fl0(px[i] - r); a <= fl0(px[i] + r); a++) { float dx = a + 0.5f - px[i], dy = b + 0.5f - py[i]; if (dx * dx + dy * dy > r * r) continue; float v = -dy / r; pset(a, b, band ? (v > 0.2f ? CREAM : PEACH) : SKIN[(v > 0.5f ? 3 : v > -0.4f ? 2 : 1) - ring]); }
    }
    int hx = fl0(px[N - 1]), hy = fl0(py[N - 1]); rectFill(hx + face, hy - 1, 1, 2, INK); rectFill(hx - face, hy - 1, 1, 2, INK);
}
static void drawCrate(float x, float y, bool open, float t) {
    if (g_theme) { drawCoffin(x, y, open, t); return; }
    int ix = fl0(x), iy = fl0(y); rectFill(ix - 7, iy - 5, 15, 11, INK); rectFill(ix - 6, iy - 4, 13, 9, PEACH); rectFill(ix - 6, iy - 4, 13, 1, CREAM); rectFill(ix - 6, iy + 1, 13, 1, PURPLE); for (int i = 0; i < 13; i += 2) { pset(ix - 6 + i, iy + 2, ROSE); pset(ix - 6 + i, iy + 4, ROSE); if (i < 12) pset(ix - 5 + i, iy + 3, ROSE); }
    if (open) { rectFill(ix - 5, iy - 5, 11, 4, INK); return; }
    glow(ix + .5f, iy - 2.5f, 15 + sinf(t * 4) * 2, YELLOW, 0.5f); rectFill(ix - 7, iy - 5, 15, 11, INK); rectFill(ix - 6, iy - 1, 13, 6, PEACH); for (int j = 0; j < 4; j++) for (int i = j & 1; i < 13; i += 2) pset(ix - 6 + i, iy + 1 + j, ROSE);
    rectFill(ix - 7, iy - 7, 15, 5, INK); rectFill(ix - 6, iy - 6, 13, 3, CREAM); rectFill(ix - 1, iy - 5, 3, 5, INK); rectFill(ix, iy - 4, 1, 3, YELLOW);
}

// ---- weapons ----
enum { W_PEPPER, W_ACID, W_TURNIP, W_ACORN, W_DRILL, W_SEED, W_TNT, W_AUGER, W_ROPE, W_PACK, WEAPONS };
static const char* const WNAME[WEAPONS] = { "Pepper Gun", "Acid Spray", "Turnip Rocket", "Acorn Grenade", "Drill Rocket", "Seed Bomb", "Dynamite", "Auger", "Root Rope", "Dirt Packer" };
static const int WAMMO[WEAPONS] = { -1, -1, -1, -1, 5, 3, 2, 5, -1, -1 }, WCOOL[WEAPONS] = { 26, 60, 45, 45, 50, 60, 60, 20, 0, 0 };
static const int HP_MAX = 1000, DIG_STROKE = 10;   // your health also pays for everything: 1 for this many ticks of digging, and for a use of each weapon:
static const int WCOST[WEAPONS] = { 10, 50, 10, 10, 10, 10, 10, 10, 0, 0 };

// about 14 pixels long, pointing along a
static void drawItem(int w, float x, float y, float a, float t) {
    if (g_theme) { drawItemB(w, x, y, a, t); return; }
    float c = cosf(a), s = sinf(a);
    auto L = [&](float a0, float b0, float a1, float b1, float th, u32 col) { lineThick(x + a0 * c - b0 * s, y + a0 * s + b0 * c, x + a1 * c - b1 * s, y + a1 * s + b1 * c, th, col); };
    auto O = [&](float a0, float b0, float r, u32 col) { circleFill(x + a0 * c - b0 * s, y + a0 * s + b0 * c, r, col); };
    switch (w) {
    case W_ACID:   // a flask of it
        O(-2, 0, 5.4f, INK); L(-2, 0, 7, 0, 5, INK); O(-2, 0, 4.4f, WHITE); L(2, 0, 6, 0, 3, WHITE); O(-2.6f, 0, 3.4f, GREEN); O(-3, -1, 1.6f, MINT); L(6, -2, 6, 2, 1.4f, PEACH); break;
    case W_TURNIP:
        L(-3, 0, -8, -3, 2.2f, GREEN); L(-3, 0, -8, 3, 2.2f, MINT); L(-3, 0, -9, 0, 1.6f, GREEN);
        O(0, 0, 5, INK); O(4, 0, 2.5f, INK); O(0, 0, 4, WHITE); O(-1.6f, 0, 2.7f, PINK); L(2, 0, 7, 0, 2, WHITE); break;
    case W_ACORN:
        O(1, 0, 4.6f, INK); O(-2, 0, 4.6f, INK); O(1.2f, 0, 3.6f, PEACH); O(2, -1.2f, 1.2f, YELLOW); L(-3.6f, -3.6f, -3.6f, 3.6f, 3.4f, PURPLE); L(-5, 0, -8, 0, 1.6f, ORCHID); break;
    case W_PEPPER:
        L(-7, 0, 7, 0, 5, INK); L(-6, 0, 7, 0, 3, PINK); L(-4, -1, 5, -1, 1, WHITE); L(-7, 0, -5, 0, 4, GREEN); L(-5, 1, -7, 6, 3, PEACH); break;
    case W_DRILL: {
        L(-7, 0, 1, 0, 7, INK); L(-6, 0, 1, 0, 5, PEACH); L(-6, -1.4f, 1, -1.4f, 1.2f, YELLOW);
        for (int i = 0; i < 7; i++) { float h = 3.4f - i * 0.45f; L(1.f + i, -h, 1.f + i, h, 1.3f, ((int)(i + t * 0.6f) % 3) == 0 ? BLUE : SKY); } break; }
    case W_SEED:
        O(0, 0, 5.4f, INK); O(0, 0, 4.4f, GREEN); for (int i = 0; i < 6; i++) O(cosf(i * 1.047f) * 2.6f, sinf(i * 1.047f) * 2.6f, 1.1f, YELLOW); O(0, 0, 1.1f, YELLOW); break;
    case W_TNT:
        L(-6, 0, 5, 0, 7, INK); for (int i = -1; i <= 1; i++) L(-5, i * 1.9f, 4, i * 1.9f, 1.8f, i < 0 ? PINK : i ? ORCHID : ROSE); L(-1.5f, -3, -1.5f, 3, 1.8f, CREAM); L(5, 0, 8, -2, 1.3f, WHITE); break;
    case W_AUGER:
        L(-7, -4, -7, 4, 2.4f, INK); L(-7, -3, -7, 3, 1.3f, PEACH); L(-6, 0, 8, 0, 2, BLUE);
        for (int i = 0; i < 4; i++) L(-3.f + i * 3, -3.2f, -1.f + i * 3, 3.2f, 1.6f, SKY); break;
    case W_ROPE:
        for (int i = 0; i < 12; i++) { float u = i - 7.f; O(u, sinf(i * 0.9f) * 2, 1.4f, i & 1 ? CREAM : PEACH); } L(5, 0, 8, -3, 1.6f, MINT); L(5, 0, 8, 3, 1.6f, MINT); break;
    case W_PACK:
        O(-2, 1, 5, INK); O(3, 2, 4, INK); O(-2, 1, 4, CREAM); O(3, 2, 3, PEACH); O(-3, -1, 1.5f, WHITE); O(3, 1, 1, CREAM); break;
    }
}

// ---- sky: dithered bands and three rows of hills ----
// A cloud is a heap of balls lit from the upper left. The dither belongs to the cloud and drifts along with it.
struct Cloud { int w, h; std::vector<u32> px; }; static const int CLOUDS = 9; static Cloud g_clouds[CLOUDS];
static void makeCloud(int id) {
    static const u32 R[6] = { INDIGO, BLUE, AZURE, SKY, WHITE, WHITE }; struct Puff { float x, y, z, r; }; std::vector<Puff> p;
    uint32_t s = hash2(id, 977) | 1; for (int i = 0; i < 5; i++) xrand(s); float big = 0.55f + 0.45f * id / (CLOUDS - 1), len = (95 + frand(s) * 75) * big; Cloud& c = g_clouds[id]; c.w = (int)len + 72; c.h = (int)(96 * big) + 12; c.px.assign(c.w * c.h, 0);
    float base = c.h - 12.f, peak = frange(s, 0.3f, 0.7f); int n = 5 + (int)(len / 30);
    for (int i = 0; i < n; i++) { float f = (i + 0.5f) / n, e = 1 - fabsf(f - peak) / tmax(peak, 1 - peak), r = (12 + 13 * e) * big * frange(s, 0.9f, 1.15f); p.push_back({ 36 + f * len, base - r * 0.6f - e * 12 * big, frange(s, -4, 4), r }); }
    for (int i = 0; i < n * 3; i++) {   // smaller ones: along the top edge, and bulging out of the front
        Puff q = p[i % n]; bool front = i >= n * 2; float a = front ? frange(s, 0, TAU) : frange(s, -PI * 0.95f, -PI * 0.05f), d = q.r * (front ? frange(s, 0.15f, 0.55f) : frange(s, 0.6f, 0.85f)), r = q.r * frange(s, 0.42f, 0.66f);
        p.push_back({ q.x + cosf(a) * d, q.y + sinf(a) * d, q.z + (front ? sqrtf(tmax(0.f, q.r * q.r - d * d)) - r * 0.45f : q.r * 0.25f), r });
    }
    for (int y = 0; y < c.h; y++) for (int x = 0; x < c.w; x++) {
        float in = 0, nx = 0, ny = 0, nz = 0, sum = 0;   // where balls meet, their surfaces melt together: soft folds, no hard seams
        for (auto& q : p) { float dx = x - q.x, dy = y - q.y; if (dy > 0) dy *= 1.4f; float d2 = dx * dx + dy * dy; if (d2 >= q.r * q.r) continue; float hh = sqrtf(q.r * q.r - d2), k = expf((q.z + hh) / (1.5f * big)) * tmin(1.f, hh / 3); in = tmax(in, q.r - sqrtf(d2)); sum += k; nx += k * dx / q.r; ny += k * dy / q.r; nz += k * hh / q.r; }
        if (in <= 0 || sum <= 0 || bayer8(x & 7, y & 7) >= in / 1.6f * 64) continue;   // the rim frays into the sky
        float v = 0.44f + 0.46f * (nx * -0.50f + ny * -0.74f + nz * 0.42f) / sum + 0.20f * (base - y) / base;
        c.px[y * c.w + x] = ramp(R, 6, v, x, y, 1.1f);
    }
}
static void drawSky(int camx, int camy, float time) {
    static bool made = false; if (!made) { made = true; for (int i = 0; i < CLOUDS; i++) makeCloud(i); }
    if (g_theme) { drawSkyB(camx, camy, time); return; }
    static const u32 B[8] = { NAVY, INDIGO, BLUE, AZURE, SKY, CREAM, PEACH, ROSE };
    int up = (int)(camy * 0.35f) + 70 + 1024;
    for (int y = 0; y < H; y++) {
        // flat bands with a dithered seam: every other seam is made of whole scanlines instead of dots
        int yy = y + up; float t = tclamp((yy - 1024) / 44.0f, 0.f, 6.999f); int k = (int)t, f = (int)(((t - k) - 0.3f) / 0.7f * 65), row = bayer8(0, yy);
        for (int x = 0; x < W; x++) FB[y * W + x] = B[k + ((k & 1 ? row + ((x + yy) & 1) * 9 : bayer8(x, yy)) < f)];
    }
    // clouds: small ones far off and slow, big ones closer
    for (int i = 0; i < CLOUDS; i++) {
        uint32_t h = hash2(i, 31); const Cloud& c = g_clouds[i]; float near_ = 0.4f + 0.6f * i / (CLOUDS - 1);
        int cx = fl0(fmodf(i * 397 % 1060 + h % 60 + time * 5 * near_ - camx * 0.12f * near_ + 10600, 1060.f)) - 250, cy = fl0((h >> 10) % 70 + 8 + (1 - near_) * 70 - camy * 0.2f - c.h * 0.4f);
        for (int y = tmax(0, -cy); y < c.h && cy + y < H; y++) for (int x = tmax(0, -cx); x < c.w && cx + x < W; x++) if (u32 p = c.px[y * c.w + x]) FB[(cy + y) * W + cx + x] = p;
    }
    static const u32 HC[3][3] = { { AZURE, BLUE, SKY }, { TEAL, SEA, GREEN }, { NAVY, SLATE, INDIGO } }; static const int HP[3] = { P_SCAN, P_DIAG, P_SCALE };
    static const float PX[3] = { 0.12f, 0.24f, 0.42f };
    for (int l = 0; l < 3; l++) for (int x = 0; x < W; x++) {
        float wx = x + (int)(camx * PX[l]) + l * 777.f, hh = sinf(wx * 0.011f) * 17 + sinf(wx * 0.027f + l) * 9 + sinf(wx * 0.0043f + 2) * 22;
        int bush = (int)(fabsf(sinf(wx * 0.11f)) * (2 + l * 2)); int vy = (int)(camy * (0.3f + l * 0.15f)) + 1024, top = (int)(190 + l * 44 - hh - bush) + 1024 - vy, px = (int)(x + (int)(camx * PX[l]));
        for (int y = tmax(0, top); y < H; y++) { int d = y - top; FB[y * W + x] = d < 2 ? HC[l][2] : HC[l][pattern(HP[l], px, y + vy, 0) == 1 && bayer8(px, y + vy) < d * 3]; }
    }
}

// Fog of war: caves nobody has opened are drifting murk, and it seeps a little into the earth around them. Given a cave,
// paints only what is left of its fog, over the animals and crates in it, so they come through with the dissolve.
static void drawFog(int camx, int camy, float time, const Cave* only = 0) {
    auto murk = [](int x, int y) { u64 f = g_fog.get64(x, y); return g_seeAll ? f : f & ~g_hide.get64(x, y); };   // caves the mole hasn't noticed are drawn as soil
    const u32 hi = g_theme ? TK(1) : PURPLE, mid = g_theme ? TK(1) : GRAPE, lo = g_theme ? TK(0) : INK;
    static float wave[W + 64], wave2[1024];
    for (int x = 0; x < W; x++) wave[x] = sinf((x + camx) * 0.037f + time * 0.5f) * 4;
    for (int i = 0; i < 1024; i++) wave2[i] = sinf((i + camx) * (TAU * 5 / 1024) - time * 0.8f) * 4;
    for (int y = 0; y < H; y++) {
        int wy = y + camy; if (wy < 0 || wy >= WH || (only && (wy < only->y0 || wy > only->y1))) continue; u32* out = &FB[y * W];
        for (int x = 0; x < W; x += 64) {
            int wx = x + camx; if (only && (wx > only->x1 || wx + 63 < only->x0)) continue; u64 f = murk(wx, wy);
            for (u64 v = f; v; v &= v - 1) {
                int i = ctz(v); if (x + i >= W) break; float w = wave[x + i] + wave2[(x + i + wy * 2 + 4096) & 1023] + sinf(wy * 0.09f + time * 0.6f) * 3;
                int k = (int)((5 + w) * 4) - bayer8(wx + i, wy); out[x + i] = k > 22 ? hi : k > 0 ? mid : lo;
            }
            if (only) continue;
            u64 n1 = murk(wx - 2, wy) | murk(wx + 2, wy) | murk(wx, wy - 2) | murk(wx, wy + 2), n2 = murk(wx - 5, wy) | murk(wx + 5, wy) | murk(wx, wy - 5) | murk(wx, wy + 5);
            u64 even = (wy + wx) & 1 ? 0xAAAAAAAAAAAAAAAAull : 0x5555555555555555ull; n1 &= ~f; n2 &= ~f & ~n1 & even;
            for (u64 v = (n1 | n2) & g_solid.get64(wx, wy); v; v &= v - 1) { int i = ctz(v); if (x + i >= W) break; out[x + i] = INK; }
        }
    }
}

// The archipelago: what makes its islands thick. Below and to the left of every edge, away from the light, follow a few pixels
// in the two darkest shades of the soil, over the sky and over the walls of tunnels. They touch the soil itself: an edge that has
// a side gets no light and no outline (see moonlight.h), because a line between the two looks like a gap. What stands on the ground gets only one.
static const int THICK = 7;
static void drawSide(u32* out, int camx, int wy) {
    static const int SX[THICK + 1] = { 0, 0, 1, 1, 2, 2, 3, 3 }, SHADE[THICK + 1] = { 0, 1, 1, 1, 1, 1, 0, 0 };
    for (int x = 0; x < W; x += 64) {
        int wx = x + camx; u64 open = ~g_solid.get64(wx, wy);
        for (int k = 1; k <= THICK && open && wy - k >= 0; k++) for (u64 v = open & g_solid.get64(wx + SX[k], wy - k); v; v &= v - 1) {
            int i = ctz(v); if (x + i >= W) break; int from = wrapX(wx + i + SX[k]); bool thing = g_lay[wy - k][from] == L_PLANT; if (thing && k > 1) continue;
            open &= ~(1ull << i); int s = SHADE[k]; if (s && k > 2 && (hash2(from, wy >> 2) & 3) == 0) s--; out[x + i] = TK(thing ? 0 : s);
        }
    }
}
// The ground, 64 pixels at a time. Edges and shadows are the masks shifted by a pixel or a few and combined.
// Soil the mole hasn't been near is a hatching of slanted lines that slowly thickens and thins.
static void drawGround(int camx, int camy, float time) {
    // (in theme 1 it is blackness with veins in it that swell and shrink, as if something were pumping)
    const u32 thin = SLATE;
    static float haze[W], slant[W + H]; for (int x = 0; x < W; x++) haze[x] = sinf((x + camx) * 0.021f + time * 0.25f) * 11; for (int i = 0; i < W + H; i++) slant[i] = sinf((i + camx + camy) * 0.017f - time * 0.3f) * 10;
    for (int y = 0; y < H; y++) {
        int wy = y + camy; if (wy >= WH + 400) break; u32* out = &FB[y * W];
        if (wy >= 0 && wy < WH) for (int x = 0; x < W; x += 64) {
            int wx = x + camx; u64 s = g_solid.get64(wx, wy), b = g_back.get64(wx, wy) & ~s; if (!(s | b)) continue;
            u64 up = s & ~g_solid.get64(wx, wy - 1), dn = s & ~g_solid.get64(wx, wy + 1), side = s & ~(g_solid.get64(wx - 1, wy) & g_solid.get64(wx + 1, wy));
            u64 cave = up & g_back.get64(wx, wy - 1), burn = g_burn.get64(wx, wy);
            u64 sh = b & (g_solid.get64(wx - 1, wy - 1) | g_solid.get64(wx - 3, wy - 3) | g_solid.get64(wx - 5, wy - 5));
            const u32 *colRow = g_col[wy], *bkRow = g_colBack[wy]; const u8* layRow = g_lay[wy]; auto at = [&](int i) { return wrapX(wx + i); };
            // scorched earth is a mask too: ink wherever this row of the char pattern has a bit
            static const u64 CHAR[4] = { 0x7777777777777777ull, 0x5555555555555555ull, 0xDDDDDDDDDDDDDDDDull, 0x5555555555555555ull }; int rot = wx & 3; u64 ch = CHAR[wy & 3]; if (rot) ch = ch >> rot | ch << (64 - rot); u64 ink = burn & ch, edge = g_isles ? 0 : dn | side; if (g_isles) cave = 0;
            u64 hide = g_seeAll ? 0 : g_hide.get64(wx, wy), dark = g_seeAll ? 0 : (s & g_dark.get64(wx, wy)) | hide; b &= ~hide; float row = 30 + sinf(wy * 0.033f - time * 0.2f) * 9;
            if (g_theme) for (u64 v = dark; v; v &= v - 1) {
                int i = ctz(v), px = wx + i; if (x + i >= W) break; float t = 7 + (row - 30 + haze[x + i] + slant[x + i + y]) * .22f + (g_cloud[(wy >> 1) & DM][(px >> 1) & DM] - 128) * .07f; int c = g_crack[wy & DM][px & DM];
                out[x + i] = TK(c < t * .45f ? 2 : c < t || g_cloud[(wy * 5) & DM][(px * 5) & DM] > 218 ? 1 : 0);
            }
            else for (u64 v = dark; v; v &= v - 1) { int i = ctz(v); if (x + i >= W) break; int line = abs(((wx + i + 2 * wy) & 15) - 8) * 8 + (bayer8(wx + i, wy) >> 3); float t = row + haze[x + i] + slant[x + i + y]; out[x + i] = line < t - 34 ? NAVY : line < t ? thin : PLUM; }
            for (u64 v = s & ~dark; v; v &= v - 1) {
                int i = ctz(v); if (x + i >= W) break; u64 bit = 1ull << i; u32 c = colRow[at(i)];
                if ((cave | edge) & bit) { int l = layRow[at(i)]; c = l >= L_PLANT ? (l == L_GRASS ? c : INK) : LAYER[l].col[cave & ~burn & bit ? 2 : 1]; }
                else if (ink & bit) c = INK;
                out[x + i] = c;
            }
            for (u64 v = b; v; v &= v - 1) { int i = ctz(v); if (x + i >= W) break; out[x + i] = (sh | burn) >> i & 1 ? INK : bkRow[at(i)]; }
        }
        if (g_isles && wy >= 0 && wy < WH) drawSide(out, camx, wy);
    }
    drawFog(camx, camy, time);
}
