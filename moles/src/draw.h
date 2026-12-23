#pragma once
// Everything that puts pixels in the 640x360 picture: font, sprites, icons, sky and the ground.
static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};

// ---- font: Determination at its 12px base size, no smoothing ----
struct PixFont { int h, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void initFont() {
    const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF;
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
    DWORD nf = 0; AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf);
    HFONT f = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) return;
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0); SetBkMode(dc, OPAQUE);
    TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_pf.h = tmin((int)tm.tmHeight, 32); g_pf.top = 99;
    for (int c = 0; c < 95; c++) {
        memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0;
        for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (((u32*)bits)[y * 64 + x] & 0xFFFFFF) { m |= 1u << x; right = tmax(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) g_pf.top = tmin(g_pf.top, y); }
        g_pf.adv[c] = tmin(tmax((int)sz.cx, right ? right + 1 : 0), 32);
    }
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}
static const u32 INK = 0xFF000000u | 30 | 20 << 8 | 40 << 16;
static int textW(const char* s, int k = 1) { int w = 0; for (; *s; s++) if (*s >= 32 && *s < 127) w += g_pf.adv[*s - 32]; return tmax(0, w - 1) * k; }
static void glyphs(int x, int y, const char* s, u32 c, int k) {
    y -= g_pf.top * k;
    for (; *s; s++) {
        if (*s < 32 || *s > 126) continue; int ch = *s - 32;
        for (int r = 0; r < g_pf.h; r++) for (u32 m = g_pf.rows[ch][r]; m; m &= m - 1) { int i = ctz(m); if (k == 1) pset(x + i, y + r, c); else rectFill(x + i * k, y + r * k, k, k, c); }
        x += g_pf.adv[ch] * k;
    }
}
// y is the top of the capitals, which are 9 pixels tall
static void text(int x, int y, const char* s, u32 c, int k = 1) { glyphs(x + k, y + k, s, INK, k); glyphs(x, y, s, c, k); }
static void textC(int cx, int y, const char* s, u32 c, int k = 1) { text(cx - textW(s, k) / 2, y, s, c, k); }
// text over the world gets an outline all the way round
static void textO(int cx, int y, const char* s, u32 c, int k = 1) {
    int x = cx - textW(s, k) / 2; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) glyphs(x + i * k, y + j * k, s, INK, k);
    glyphs(x, y, s, c, k);
}

// ---- the mole ----
static const u32 TEAM_COL[2] = { C(250, 190, 62), C(92, 172, 240) }, TEAM_DARK[2] = { C(196, 118, 42), C(52, 104, 190) };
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
static u32 moleColor(char ch, int team) {
    switch (ch) {
    case 'k': return INK; case 'b': return C(84, 76, 104); case 'l': return C(122, 112, 144); case 'd': return C(60, 52, 80);
    case 'p': return C(246, 164, 150); case 'q': return C(206, 112, 116); case 'n': return C(255, 130, 140); case 'e': return C(16, 10, 22);
    case 't': return TEAM_COL[team]; case 'u': return TEAM_DARK[team]; case 'y': return C(255, 250, 200);
    }
    return 0;
}
static void paw(float x, float y, float a, bool big) {
    float c = cosf(a), s = sinf(a);
    circleFill(x, y, big ? 3.9f : 3.1f, INK); circleFill(x, y, big ? 2.9f : 2.1f, C(246, 164, 150));
    for (int i = -1; i <= 1; i++) { float px = x + c * 3.2f - s * i * 2.1f, py = y + s * 3.2f + c * i * 2.1f; pset((int)floorf(px), (int)floorf(py), C(255, 236, 214)); pset((int)floorf(px + c), (int)floorf(py + s), C(255, 236, 214)); }
}
// x, y: body center on the picture. ang tilts the body the way it faces; step swings the feet; dig (0..1) swings the paws
static void drawMole(float x, float y, int face, float ang, int team, float step, float dig, float aim, bool blink, bool flash) {
    float ca = cosf(ang), sa = sinf(ang); int R = 14;
    float hop = step != 0 ? fabsf(sinf(step)) * 1.3f : 0; y -= hop;
    // feet go behind the body
    for (int i = 0; i < 2; i++) {
        float lx = (i ? 3.5f : -3.5f) + (step != 0 ? sinf(step + i * PI) * 2.f : 0), ly = 6 + (step != 0 ? tmin(0.f, cosf(step + i * PI)) * 1.5f + hop : 0);
        float fx = x + (lx * ca - ly * sa) * face, fy = y + lx * sa + ly * ca;
        rectFill((int)floorf(fx) - 2, (int)floorf(fy) - 1, 5, 2, INK); rectFill((int)floorf(fx) - 1, (int)floorf(fy) - 1, 3, 1, C(206, 112, 116));
    }
    int ix = (int)floorf(x), iy = (int)floorf(y);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float u = (float)(i * face), v = (float)j; int sx = (int)floorf(u * ca + v * sa + 8.5f), sy = (int)floorf(-u * sa + v * ca + 8.5f);
        if (sx < 0 || sx >= 20 || sy < 0 || sy >= 14) continue; char ch = MOLE_ART[sy][sx]; if (ch == '.') continue;
        if (ch == 'e' && blink) ch = 'l';
        pset(ix + i, iy + j, flash ? C(255, 255, 255) : moleColor(ch, team));
    }
    if (dig >= 0) {
        for (int i = 0; i < 2; i++) { float sw = sinf(dig * TAU + i * PI), a = aim + sw * 0.7f, d = 8.5f + cosf(dig * TAU + i * PI) * 2; paw(x + cosf(a) * d, y + sinf(a) * d, a, true); }
    } else {
        float lx = 3, ly = 3; paw(x + (lx * ca - ly * sa) * face, y + lx * sa + ly * ca, face > 0 ? 0.6f : PI - 0.6f, false);
    }
}

// ---- weapons ----
enum { W_TURNIP, W_ACORN, W_PEPPER, W_DRILL, W_SEED, W_TNT, W_AUGER, W_ROPE, W_PACK, WEAPONS };
static const char* const WNAME[WEAPONS] = { "Turnip Rocket", "Acorn Grenade", "Pepper Gun", "Drill Rocket", "Seed Bomb", "Dynamite", "Auger", "Root Rope", "Dirt Packer" };
static const int WAMMO[WEAPONS] = { -1, -1, 4, 3, 2, 1, 4, -1, -1 };

// about 14 pixels long, pointing along a
static void drawItem(int w, float x, float y, float a, float t) {
    float c = cosf(a), s = sinf(a);
    auto L = [&](float a0, float b0, float a1, float b1, float th, u32 col) { lineThick(x + a0 * c - b0 * s, y + a0 * s + b0 * c, x + a1 * c - b1 * s, y + a1 * s + b1 * c, th, col); };
    auto O = [&](float a0, float b0, float r, u32 col) { circleFill(x + a0 * c - b0 * s, y + a0 * s + b0 * c, r, col); };
    switch (w) {
    case W_TURNIP:
        L(-3, 0, -8, -3, 2.2f, C(92, 160, 74)); L(-3, 0, -8, 3, 2.2f, C(126, 190, 84)); L(-3, 0, -9, 0, 1.6f, C(92, 160, 74));
        O(0, 0, 5, INK); O(4, 0, 2.5f, INK); O(0, 0, 4, C(246, 236, 226)); O(-1.6f, 0, 2.7f, C(190, 88, 148)); L(2, 0, 7, 0, 2, C(246, 236, 226)); break;
    case W_ACORN:
        O(1, 0, 4.6f, INK); O(-2, 0, 4.6f, INK); O(1.2f, 0, 3.6f, C(214, 148, 74)); O(2, -1.2f, 1.2f, C(248, 200, 124)); L(-3.6f, -3.6f, -3.6f, 3.6f, 3.4f, C(112, 74, 52)); L(-5, 0, -8, 0, 1.6f, C(150, 104, 66)); break;
    case W_PEPPER:
        L(-7, 0, 7, 0, 5, INK); L(-6, 0, 7, 0, 3, C(214, 52, 48)); L(-4, -1, 5, -1, 1, C(255, 134, 106)); L(-7, 0, -5, 0, 4, C(82, 142, 66)); L(-5, 1, -7, 6, 3, C(110, 74, 54)); break;
    case W_DRILL: {
        L(-7, 0, 1, 0, 7, INK); L(-6, 0, 1, 0, 5, C(232, 126, 52)); L(-6, -1.4f, 1, -1.4f, 1.2f, C(255, 190, 110));
        for (int i = 0; i < 7; i++) { float h = 3.4f - i * 0.45f; L(1.f + i, -h, 1.f + i, h, 1.3f, ((int)(i + t * 0.6f) % 3) == 0 ? C(112, 118, 140) : C(214, 220, 232)); } break; }
    case W_SEED:
        O(0, 0, 5.4f, INK); O(0, 0, 4.4f, C(88, 150, 78)); for (int i = 0; i < 6; i++) O(cosf(i * 1.047f) * 2.6f, sinf(i * 1.047f) * 2.6f, 1.1f, C(246, 226, 142)); O(0, 0, 1.1f, C(246, 226, 142)); break;
    case W_TNT:
        L(-6, 0, 5, 0, 7, INK); for (int i = -1; i <= 1; i++) L(-5, i * 1.9f, 4, i * 1.9f, 1.8f, i < 0 ? C(240, 96, 80) : C(200, 56, 56)); L(-1.5f, -3, -1.5f, 3, 1.8f, C(246, 226, 190)); L(5, 0, 8, -2, 1.3f, C(230, 216, 190)); break;
    case W_AUGER:
        L(-7, -4, -7, 4, 2.4f, INK); L(-7, -3, -7, 3, 1.3f, C(196, 120, 66)); L(-6, 0, 8, 0, 2, C(130, 136, 158));
        for (int i = 0; i < 4; i++) L(-3.f + i * 3, -3.2f, -1.f + i * 3, 3.2f, 1.6f, C(222, 228, 238)); break;
    case W_ROPE:
        for (int i = 0; i < 12; i++) { float u = i - 7.f; O(u, sinf(i * 0.9f) * 2, 1.4f, i & 1 ? C(196, 146, 92) : C(160, 110, 70)); } L(5, 0, 8, -3, 1.6f, C(230, 200, 150)); L(5, 0, 8, 3, 1.6f, C(230, 200, 150)); break;
    case W_PACK:
        O(-2, 1, 5, INK); O(3, 2, 4, INK); O(-2, 1, 4, C(150, 97, 62)); O(3, 2, 3, C(120, 74, 48)); O(-3, -1, 1.5f, C(190, 134, 88)); O(3, 1, 1, C(178, 122, 78)); break;
    }
}

// ---- sky: dithered bands and three rows of hills ----
static const int BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
static void drawSky(int camx, int camy, float time) {
    static const u32 B[9] = { C(74, 128, 178), C(94, 150, 190), C(120, 172, 198), C(150, 192, 202), C(182, 210, 202), C(212, 222, 198), C(236, 228, 192), C(248, 226, 180), C(250, 216, 164) };
    for (int y = 0; y < H; y++) {
        float t = tclamp((y + camy * 0.35f + 70) / 42.0f, 0.f, 7.999f); int k = (int)t, f = (int)((t - k) * 16);
        for (int x = 0; x < W; x++) FB[y * W + x] = B[k + (BAYER[(y & 3) * 4 + (x & 3)] < f)];
    }
    for (int i = 0; i < 9; i++) {
        uint32_t h = hash2(i, 31); float cx = fmodf((h % 900) + time * (3 + (i & 3)) - camx * 0.08f + 9000, 900.f) - 130, cy = 10.f + (h >> 10) % 100 - camy * 0.2f;
        for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 5; j++) { uint32_t q = hash2(i * 8 + j, 7); circleFill(cx + j * 15, cy + (q % 5) - pass * 2.f + 2, 6.f + (q >> 4) % 6 + (j == 2) * 4, pass ? C(252, 246, 228) : C(222, 222, 214)); }
    }
    static const u32 HC[3][2] = { { C(146, 182, 168), C(160, 194, 174) }, { C(104, 152, 130), C(120, 168, 136) }, { C(70, 118, 98), C(86, 138, 104) } };
    static const float PX[3] = { 0.12f, 0.24f, 0.42f };
    for (int l = 0; l < 3; l++) for (int x = 0; x < W; x++) {
        float wx = x + (int)(camx * PX[l]) + l * 777.f, hh = sinf(wx * 0.011f) * 17 + sinf(wx * 0.027f + l) * 9 + sinf(wx * 0.0043f + 2) * 22;
        int bush = (int)(fabsf(sinf(wx * 0.11f)) * (2 + l * 2)); int top = (int)(190 + l * 44 - hh - bush - camy * (0.3f + l * 0.15f));
        for (int y = tmax(0, top); y < H; y++) { int d = y - top; FB[y * W + x] = HC[l][d < 3 || (d < 16 && BAYER[(y & 3) * 4 + (x & 3)] > d)]; }
    }
}

static inline u32 mul(u32 c, int k) { return ((((c & 0xFF00FF) * k) >> 8) & 0xFF00FF) | ((((c & 0xFF00) * k) >> 8) & 0xFF00) | 0xFF000000u; }   // k of 256
static inline u32 mixi(u32 a, u32 b, int k) { return (mul(a, 256 - k) & 0xFFFFFF) + (mul(b, k) & 0xFFFFFF) + 0xFF000000u; }

// The ground, 64 pixels at a time. Edges and shadows are the masks shifted by a pixel or a few and combined.
static void drawGround(int camx, int camy, float water, float time) {
    for (int y = 0; y < H; y++) {
        int wy = y + camy; if (wy >= WH + 400) break; u32* out = &FB[y * W];
        if (wy >= 0 && wy < WH) for (int x = 0; x < W; x += 64) {
            int wx = x + camx; u64 s = g_solid.get64(wx, wy), b = g_back.get64(wx, wy) & ~s; if (!(s | b)) continue;
            u64 up = s & ~g_solid.get64(wx, wy - 1), dn = s & ~g_solid.get64(wx, wy + 1), side = s & ~(g_solid.get64(wx - 1, wy) & g_solid.get64(wx + 1, wy));
            u64 cave = up & g_back.get64(wx, wy - 1), burn = g_burn.get64(wx, wy);
            u64 sh = b & (g_solid.get64(wx - 1, wy - 1) | g_solid.get64(wx - 3, wy - 3) | g_solid.get64(wx - 5, wy - 5));
            const u32* col = g_col[wy] + wx; const u32* bk = g_colBack[wy] + wx;
            for (u64 v = s; v; v &= v - 1) {
                int i = ctz(v); if (x + i >= W) break; u64 bit = 1ull << i; u32 c = col[i];
                if (burn & bit) c = mixi(c, C(38, 24, 36), 130);
                if (cave & bit) c = mixi(c, C(255, 214, 150), 80); else if ((dn | side) & bit) c = mul(c, 168);
                out[x + i] = c;
            }
            for (u64 v = b; v; v &= v - 1) { int i = ctz(v); if (x + i >= W) break; u64 bit = 1ull << i; u32 c = bk[i]; if (burn & bit) c = mul(c, 176); if (sh & bit) c = mul(c, 160); out[x + i] = c; }
        }
        // ground water fills whatever is open below its level
        if (wy > water - 4) for (int x = 0; x < W; x++) {
            int wx = x + camx; float top = water + sinf(wx * 0.05f + time * 2) * 1.6f + sinf(wx * 0.021f - time * 1.3f) * 1.4f;
            if (wy < top || g_solid.get(wx, wy)) continue; int d = wy - (int)top;
            out[x] = d < 2 ? C(196, 234, 232) : mixi(out[x], d < 9 ? C(74, 160, 184) : C(38, 96, 146), d < 9 ? 176 : 214);
        }
    }
}
