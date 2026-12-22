#pragma once
// Drawing into the 640x360 picture: cards from goochie's sprite pack, the table, and the Determination font.
static const u8 ART[] = {
#include "art.inc"
};
static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
static const int CW = 48, CH = 64, SHW = 672, SHH = 448;
struct Theme { const char* name; u32 felt[3], text, dim, accent, panel, edge, hover; };
static const Theme THEMES[3] = {
    { "Paper",   { 0x2F4F4A, 0x37594F, 0x416555 }, 0xEFE6D6, 0xA9B7A4, 0xF0C35A, 0x263F3D, 0x1A2B2C, 0x4C7562 },
    { "Night",   { 0x171427, 0x1D1A30, 0x232039 }, 0xE8E6F5, 0x8C8AB0, 0xF7AC37, 0x26243A, 0x0D0B16, 0x393A56 },
    { "Classic", { 0x0C5C33, 0x10693B, 0x157543 }, 0xFFFFFF, 0xA8D8B8, 0xFFE04A, 0x084726, 0x04260F, 0x1C8A50 },
};
static u32 g_sheet[3][SHW * SHH], g_face[3], g_table[3][W * H];
static int g_theme = 0, g_tier = 0;   // g_tier decides the suit colors
static const Theme& T() { return THEMES[g_theme]; }
// the sheets print two suits per color. g_ink is what they use; the easy tier has six colors of its own
static u32 g_ink[3][6];
static const u32 EASY_INK[3][6] = {
    { 0x3E7A34, 0x302C2E, 0xA93B3B, 0xC8701E, 0x394778, 0x8A3F96 },
    { 0x5FD35A, 0x18B4F5, 0xF0484F, 0xFF9AD8, 0xFFD23C, 0xAE86FF },
    { 0x0A9430, 0x000000, 0xFF0000, 0xFF8A00, 0x0028FF, 0xA818D8 },
};
static u32 suitInk(int suit) { return g_tier == EASY ? EASY_INK[g_theme][suit] : g_tier == EXTREME ? g_ink[g_theme][suitColor(EXTREME, suit) * 2] : g_ink[g_theme][suit]; }

// ---- board patterns ----
enum { PAT_FELT, PAT_PLAIN, PAT_CHECKS, PAT_STRIPES, PAT_DIAMONDS, PAT_DOTS, PAT_SUITS, PAT_WEAVE, PAT_WAVES, PAT_BRICKS, PATTERNS };
static const char* const PAT_NAMES[PATTERNS] = { "Felt", "Plain", "Checkers", "Stripes", "Diamonds", "Dots", "Suits", "Weave", "Waves", "Bricks" };
static int g_pattern = 0;
static u32 mix(u32 a, u32 b, float t);
// 1: lighter than the board, -1: darker, 0: the board itself
static int motif(int pat, int x, int y) {
    switch (pat) {
    case PAT_CHECKS: return (x / 32 + (y + 12) / 32) & 1;
    case PAT_STRIPES: return ((x + y) / 16) & 1;
    case PAT_DIAMONDS: { int dx = abs(x % 32 - 16) * 3, dy = abs((y + 12) % 48 - 24) * 2, u = abs((x + 16) % 32 - 16) * 3, v = abs((y + 36) % 48 - 24) * 2; if (abs(u + v - 48) < 3 && (y & 3) < 2) return -1; return dx + dy < 46; }
    case PAT_DOTS: { int row = y / 14, dx = (x + (row & 1) * 14) % 28 - 14, dy = y % 14 - 7; return dx * dx + dy * dy <= 10; }
    case PAT_SUITS: {   // the little corner suits of the cards
        int row = y / 30, gx = x + (row & 1) * 20, cx = gx / 40, i = gx % 40 - 14, j = y % 30 - 9; if (i < 0 || j < 0 || i >= 12 || j >= 12) return 0;
        return g_sheet[0][((cx + row * 2) % 6 * CH + 3 + j) * SHW + 33 + i] == g_ink[0][(cx + row * 2) % 6];
    }
    case PAT_WEAVE: { int t = (x / 16 + (y + 4) / 16) & 1 ? x % 16 : (y + 4) % 16; return t == 0 ? -1 : t % 5 != 0; }
    case PAT_WAVES: for (int r = y / 8 + 2; r >= y / 8; r--) { int dx = (x + (r & 1) * 16) % 32 - 16, dy = r * 8 - y; float d = sqrtf((float)(dx * dx + dy * dy)); if (d < 16) return d >= 14.5f || (d >= 9 && d < 10.5f) || (d >= 4 && d < 5.5f); } return 0;
    case PAT_BRICKS: { int row = y / 16; return y % 16 == 0 || (x + (row & 1) * 16) % 32 == 0 ? -1 : y % 16 == 1 || (x + (row & 1) * 16) % 32 == 1; }
    }
    return 0;
}
// the table: three close shades, brightest in the middle, blended with an ordered dither, and the pattern worked into it
static void buildTables() {
    static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float dx = (x - W / 2) / 360.f, dy = (y - H / 2) / 250.f, v = 2.15f - 2.f * sqrtf(dx * dx + dy * dy); int m = motif(g_pattern, x, y);
        int k = g_pattern == PAT_PLAIN ? 1 : tclamp((int)floorf(tclamp(v, 0.f, 1.99f) + (B[(y / 2 % 4) * 4 + x / 2 % 4] + .5f) / 16), 0, 2);
        for (int t = 0; t < 3; t++) { u32 c = THEMES[t].felt[k]; g_table[t][y * W + x] = m > 0 ? mix(c, THEMES[t].text, .075f) : m < 0 ? mix(c, THEMES[t].edge, .4f) : c; }
    }
}

static void initArt() {
    const u8* p = ART;
    for (int t = 0; t < 3; t++) {
        u32 pal[16] = {}; int n = *p++; for (int i = 0; i < n; i++) { pal[i] = p[0] << 16 | p[1] << 8 | p[2]; p += 3; }
        for (int o = 0; o < SHW * SHH;) { int len = (*p >> 4) + 1, c = *p & 15; p++; while (len--) g_sheet[t][o++] = pal[c]; }
        g_face[t] = g_sheet[t][6 * CH * SHW + 13 * CW + SHW * 32 + 24];
        for (int u = 0; u < 6; u++) {   // the color of a suit: whatever its big K is mostly drawn in
            u32 col[16]; int cnt[16] = {}, nc = 0, best = 0; for (int y = 24; y < 54; y++) for (int x = 8; x < 40; x++) { u32 c = g_sheet[t][(u * CH + y) * SHW + 12 * CW + x]; if (c == g_face[t]) continue; int k = 0; while (k < nc && col[k] != c) k++; if (k == nc) col[nc++] = c; cnt[k]++; }
            for (int k = 1; k < nc; k++) if (cnt[k] > cnt[best]) best = k; g_ink[t][u] = nc ? col[best] : 0;
        }
    }
    buildTables();
}
static u32 mix(u32 a, u32 b, float t) { int k = (int)(tclamp(t, 0.f, 1.f) * 256); u32 rb = ((a & 0xFF00FF) * (256 - k) + (b & 0xFF00FF) * k) >> 8 & 0xFF00FF, g = ((a & 0xFF00) * (256 - k) + (b & 0xFF00) * k) >> 8 & 0xFF00; return rb | g; }
static inline void put(int x, int y, u32 c) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) FB[y * W + x] = c; }
static void rect(int x, int y, int w, int h, u32 c, float a = 1) {
    int x1 = tmin(W, x + w), y1 = tmin(H, y + h); x = tmax(0, x); y = tmax(0, y);
    for (int j = y; j < y1; j++) for (int i = x; i < x1; i++) FB[j * W + i] = a >= 1 ? c : mix(FB[j * W + i], c, a);
}
static void frame(int x, int y, int w, int h, u32 c, int t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
static void drawTable() { memcpy(FB, g_table[g_theme], sizeof FB); }

// cell = column + 14 * row on the sheet; sq squashes the width for the flip
static void drawCell(int x, int y, int cell, float sq = 1) {
    const u32* s = &g_sheet[g_theme][(cell / 14) * CH * SHW + (cell % 14) * CW]; int w = tclamp((int)(CW * sq + .5f), 2, CW); x += (CW - w) / 2;
    int suit = cell / 14; u32 ink = suit < 6 ? g_ink[g_theme][suit] : 0, want = suit < 6 ? suitInk(suit) : 0;
    for (int j = 0; j < CH; j++) {
        if ((unsigned)(y + j) >= (unsigned)H) continue; bool rim = j < 2 || j >= CH - 2;   // black themes draw the border in the same color as the clubs
        for (int i = 0; i < w; i++) if ((unsigned)(x + i) < (unsigned)W) { int sx = w == CW ? i : i * CW / w; u32 c = s[j * SHW + sx]; if (c == ink && !rim && sx >= 2 && sx < CW - 2) c = want; FB[(y + j) * W + x + i] = c; }
    }
}
static int faceCell(int suit, int rank) { return suit * 14 + rank; }
static int backCell(int back) { return 6 * 14 + back; }
static void shadow(int x, int y, int w, int h, float a = .35f) { rect(x, y, w, h, 0, a); }
// an empty place: an outline, with the ace's big pip pressed into the table when a suit is given
static u32 slotColor() { return g_theme == 1 ? 0x34324F : mix(T().felt[1], T().edge, .45f); }
static void drawSlot(int x, int y, int suit = -1) {
    u32 dk = slotColor(); rect(x, y, CW, CH, T().edge, .18f); frame(x, y, CW, CH, dk, 2);
    if (suit < 0) return; const u32* s = &g_sheet[g_theme][suit * CH * SHW];
    for (int j = 18; j < CH - 4; j++) for (int i = 4; i < CW - 4; i++) if (s[j * SHW + i] != g_face[g_theme]) put(x + i, y + j - 7, dk);
}

// ---- font: Determination at its 12px base size, no smoothing ----
struct PixFont { bool ok; int h, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void initFont() {
    const int px = 12; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) {
            size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); size_t s = t + so + of; if (nid != 1 || s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; }
        }
    }
    DWORD nf = 0; AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf);
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) return;
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0); SetBkMode(dc, OPAQUE);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_pf.ok = !_wcsicmp(got, face); g_pf.h = tmin((int)tm.tmHeight, 32); g_pf.top = 99;
    for (int c = 0; c < 95; c++) {
        memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0;
        for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (((u32*)bits)[y * 64 + x] & 0xFFFFFF) { m |= 1u << x; right = tmax(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) g_pf.top = tmin(g_pf.top, y); }
        g_pf.adv[c] = tmin(tmax((int)sz.cx, right ? right + 1 : 0), 32);
    }
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}
static int textW(const char* s, int k = 1) { int w = 0; for (; *s; s++) if (*s >= 32 && *s < 127) w += g_pf.adv[*s - 32]; return w * k; }
// y is the top of the capitals, which are 9 pixels tall
static void text(int x, int y, const char* s, u32 c, int k = 1, bool shade = true) {
    for (int pass = shade ? 0 : 1; pass < 2; pass++) {
        int ox = x + (pass ? 0 : k), oy = y - g_pf.top * k + (pass ? 0 : k);
        for (const char* p = s; *p; p++) {
            if (*p < 32 || *p > 126) continue; int ch = *p - 32;
            for (int r = 0; r < g_pf.h; r++) for (int i = 0; i < 32; i++) if (g_pf.rows[ch][r] >> i & 1) rect(ox + i * k, oy + r * k, k, k, pass ? c : T().edge);
            ox += g_pf.adv[ch] * k;
        }
    }
}
static void textC(int cx, int y, const char* s, u32 c, int k = 1) { text(cx - textW(s, k) / 2, y, s, c, k); }
