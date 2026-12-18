// canvas.h - the software painter: images (0xAARRGGBB), clipart primitives with black outlines, sprite blits,
// rotation for keyframes, and the Determination pixel font (12px, rasterised once with GDI, no anti-aliasing).
#pragma once
#include "base.h"

static inline u32 RGBc(int r, int g, int b) { return 0xff000000u | (u32)clampi(r, 0, 255) << 16 | (u32)clampi(g, 0, 255) << 8 | (u32)clampi(b, 0, 255); }
static inline int cR(u32 c) { return c >> 16 & 255; } static inline int cG(u32 c) { return c >> 8 & 255; } static inline int cB(u32 c) { return c & 255; } static inline int cA(u32 c) { return c >> 24; }
static inline u32 mixc(u32 a, u32 b, float t) { return RGBc((int)lerpf(cR(a), cR(b), t), (int)lerpf(cG(a), cG(b), t), (int)lerpf(cB(a), cB(b), t)); }
static inline u32 shade(u32 c, float k) { return RGBc((int)(cR(c) * k), (int)(cG(c) * k), (int)(cB(c) * k)); }
static const u32 BLACK = 0xff000000u, WHITE = 0xffffffffu, CLEAR = 0;

struct Img {
    int w = 0, h = 0; std::vector<u32> p;
    int cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0;   // clip rect
    void make(int W, int H, u32 c = 0) { w = W; h = H; p.assign((size_t)W * H, c); noclip(); }
    void noclip() { cx0 = 0; cy0 = 0; cx1 = w; cy1 = h; }
    void clip(int x, int y, int ww, int hh) { cx0 = tmax(0, x); cy0 = tmax(0, y); cx1 = tmin(w, x + ww); cy1 = tmin(h, y + hh); }
    u32 at(int x, int y) const { return (x < 0 || y < 0 || x >= w || y >= h) ? 0 : p[(size_t)y * w + x]; }
    void pset(int x, int y, u32 c) { if (x >= cx0 && y >= cy0 && x < cx1 && y < cy1) p[(size_t)y * w + x] = c; }
    void blend(int x, int y, u32 c, float a) {
        if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1 || a <= 0) return; u32& d = p[(size_t)y * w + x];
        if (a >= 1) { d = c | 0xff000000u; return; } u32 o = mixc(d, c, a); d = (d & 0xff000000u) ? o : ((c & 0xffffff) | ((u32)(a * 255) << 24)); }
    void fill(u32 c) { for (int y = cy0; y < cy1; y++) for (int x = cx0; x < cx1; x++) p[(size_t)y * w + x] = c; }
    void rect(int x, int y, int ww, int hh, u32 c) { int x0 = tmax(x, cx0), y0 = tmax(y, cy0), x1 = tmin(x + ww, cx1), y1 = tmin(y + hh, cy1); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) p[(size_t)j * w + i] = c; }
    void rectA(int x, int y, int ww, int hh, u32 c, float a) { for (int j = y; j < y + hh; j++) for (int i = x; i < x + ww; i++) blend(i, j, c, a); }
    void hline(int x0, int x1, int y, u32 c) { rect(x0, y, x1 - x0 + 1, 1, c); }
    void vline(int x, int y0, int y1, u32 c) { rect(x, y0, 1, y1 - y0 + 1, c); }
    void frame(int x, int y, int ww, int hh, u32 c) { hline(x, x + ww - 1, y, c); hline(x, x + ww - 1, y + hh - 1, c); vline(x, y, y + hh - 1, c); vline(x + ww - 1, y, y + hh - 1, c); }
    void bevel(int x, int y, int ww, int hh, bool raised, u32 lt = WHITE, u32 dk = 0xff808080u) {
        u32 a = raised ? lt : dk, b = raised ? dk : lt; hline(x, x + ww - 1, y, a); vline(x, y, y + hh - 1, a); hline(x, x + ww - 1, y + hh - 1, b); vline(x + ww - 1, y, y + hh - 1, b); }
    void line(float x0, float y0, float x1, float y1, u32 c, float th = 1) {
        float dx = x1 - x0, dy = y1 - y0; int n = (int)tmax(fabsf(dx), fabsf(dy)) + 1; float r = th * 0.5f;
        for (int i = 0; i <= n; i++) { float t = i / (float)n, x = x0 + dx * t, y = y0 + dy * t; if (th <= 1.01f) pset((int)floorf(x + .5f), (int)floorf(y + .5f), c); else disc(x, y, r, c); } }
    void disc(float cx, float cy, float r, u32 c) { ellipse(cx, cy, r, r, c); }
    void ellipse(float cx, float cy, float rx, float ry, u32 c) {
        if (rx <= 0 || ry <= 0) return; int y0 = (int)floorf(cy - ry), y1 = (int)ceilf(cy + ry);
        for (int y = y0; y <= y1; y++) { float t = (y + 0.5f - cy) / ry; if (t * t > 1) continue; float hw = rx * sqrtf(1 - t * t); int a = (int)floorf(cx - hw + 0.5f), b = (int)floorf(cx + hw - 0.5f); if (b >= a) rect(a, y, b - a + 1, 1, c); } }
    void ellipseA(float cx, float cy, float rx, float ry, u32 c, float al) {
        if (rx <= 0 || ry <= 0) return; int y0 = (int)floorf(cy - ry), y1 = (int)ceilf(cy + ry);
        for (int y = y0; y <= y1; y++) { float t = (y + 0.5f - cy) / ry; if (t * t > 1) continue; float hw = rx * sqrtf(1 - t * t); int a = (int)floorf(cx - hw + 0.5f), b = (int)floorf(cx + hw - 0.5f); for (int x = a; x <= b; x++) blend(x, y, c, al); } }
    void ring(float cx, float cy, float r, float th, u32 c, float al = 1) {
        int y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1), x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float d = sqrtf((x + .5f - cx) * (x + .5f - cx) + (y + .5f - cy) * (y + .5f - cy)); if (d <= r && d >= r - th) blend(x, y, c, al); } }
    void poly(const float* xy, int n, u32 c) {   // scanline polygon fill, even-odd
        float ymin = 1e9f, ymax = -1e9f; for (int i = 0; i < n; i++) { ymin = tmin(ymin, xy[i * 2 + 1]); ymax = tmax(ymax, xy[i * 2 + 1]); }
        for (int y = (int)floorf(ymin); y <= (int)ceilf(ymax); y++) { float sy = y + 0.5f; float xs[64]; int k = 0;
            for (int i = 0; i < n && k < 62; i++) { float ax = xy[i * 2], ay = xy[i * 2 + 1], bx = xy[((i + 1) % n) * 2], by = xy[((i + 1) % n) * 2 + 1]; if ((ay <= sy && by > sy) || (by <= sy && ay > sy)) xs[k++] = ax + (sy - ay) / (by - ay) * (bx - ax); }
            std::sort(xs, xs + k); for (int i = 0; i + 1 < k; i += 2) { int a = (int)floorf(xs[i] + 0.5f), b = (int)floorf(xs[i + 1] - 0.5f); if (b >= a) rect(a, y, b - a + 1, 1, c); } } }
    void polyLine(const float* xy, int n, u32 c, bool closed = true) { for (int i = 0; i < n - (closed ? 0 : 1); i++) line(xy[i * 2], xy[i * 2 + 1], xy[((i + 1) % n) * 2], xy[((i + 1) % n) * 2 + 1], c); }
    // clipart helpers: a part with its own black outline
    void oEllipse(float cx, float cy, float rx, float ry, u32 c) { ellipse(cx, cy, rx + 1, ry + 1, BLACK); ellipse(cx, cy, rx, ry, c); }
    void oRect(int x, int y, int ww, int hh, u32 c) { rect(x - 1, y - 1, ww + 2, hh + 2, BLACK); rect(x, y, ww, hh, c); }
    void oPoly(const float* xy, int n, u32 c) { poly(xy, n, c); polyLine(xy, n, BLACK); }
    void outline(u32 c = BLACK) {   // black rim around everything opaque
        std::vector<u32> q = p; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (q[(size_t)y * w + x] >> 24) continue;
            bool n = false; for (int k = 0; k < 4 && !n; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); if (xx >= 0 && yy >= 0 && xx < w && yy < h && (q[(size_t)yy * w + xx] >> 24) > 128) n = true; }
            if (n) p[(size_t)y * w + x] = c; } }
    // sprites: alpha 0 = hole. flags: flip, flash (all white), tint
    void blit(const Img& s, int x, int y, bool flip = false, u32 flash = 0, float alpha = 1) {
        int x0 = tmax(x, cx0), y0 = tmax(y, cy0), x1 = tmin(x + s.w, cx1), y1 = tmin(y + s.h, cy1);
        for (int j = y0; j < y1; j++) { const u32* row = &s.p[(size_t)(j - y) * s.w]; u32* d = &p[(size_t)j * w];
            for (int i = x0; i < x1; i++) { int sx = flip ? s.w - 1 - (i - x) : (i - x); u32 c = row[sx]; u32 a = c >> 24; if (!a) continue;
                if (flash) c = (c & 0xff000000u) | (flash & 0xffffff);
                if (a == 255 && alpha >= 1) d[i] = c; else { float k = a / 255.0f * alpha; d[i] = mixc(d[i], c, k) | 0xff000000u; } } } }
    void blitScaled(const Img& s, float x, float y, float sc, u32 flash = 0) {   // nearest, for big title art
        int W = (int)(s.w * sc), H = (int)(s.h * sc);
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { u32 c = s.at((int)(i / sc), (int)(j / sc)); u32 a = c >> 24; if (a < 128) continue; if (flash) c = 0xff000000u | (flash & 0xffffff); pset((int)x + i, (int)y + j, c | 0xff000000u); } }
    void blitRot(const Img& s, float cx, float cy, float ang, u32 flash = 0) {   // centre-anchored rotation, nearest
        float c = cosf(ang), sn = sinf(ang), R = sqrtf((float)(s.w * s.w + s.h * s.h)) * 0.5f + 1;
        for (int y = (int)(cy - R); y <= (int)(cy + R); y++) for (int x = (int)(cx - R); x <= (int)(cx + R); x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy; float sx = c * dx + sn * dy + s.w * .5f, sy = -sn * dx + c * dy + s.h * .5f;
            u32 v = s.at((int)floorf(sx), (int)floorf(sy)); if ((v >> 24) < 128) continue; if (flash) v = 0xff000000u | (flash & 0xffffff); pset(x, y, v | 0xff000000u); } }
};

// stamp part of src (rows ry0..ry1) into dst, rotated by ang (radians, screen-clockwise) about src pivot (px,py), which lands at (qx,qy)
static void stampRot(Img& dst, const Img& src, int ry0, int ry1, float px, float py, float qx, float qy, float ang) {
    float c = cosf(ang), s = sinf(ang);
    for (int y = 0; y < dst.h; y++) for (int x = 0; x < dst.w; x++) {
        float dx = x + .5f - qx, dy = y + .5f - qy; float sx = c * dx + s * dy + px, sy = -s * dx + c * dy + py;
        int ix = (int)floorf(sx), iy = (int)floorf(sy); if (iy < ry0 || iy > ry1) continue; u32 v = src.at(ix, iy); if ((v >> 24) < 128) continue; dst.p[(size_t)y * dst.w + x] = v; }
}

// ---------------------------------------------------------------- font
static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
struct PixFont { bool ok; int h, base, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void loadPixFont(int px) {
    g_pf.ok = false; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF; if (N < 12) return;
    auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
    wchar_t face[64] = { 0 }; u32 nt = be16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
        for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10); if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
            if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
            else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; } } }
    if (!face[0]) return; DWORD nf = 0; if (!AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return;
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); if (!f) return;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_pf.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 32);
        const u32* px_ = (const u32*)bits; for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (px_[y * 64 + x] & 0xffffff) m |= 1u << x; g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } }
        int right = 0; for (int y = 0; y < 32; y++) for (int x = 31; x >= 0; x--) if (g_pf.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; } if (right) g_pf.adv[c] = tmin(tmax(g_pf.adv[c], right + 1), 32); }
    g_pf.base = bot + 1; g_pf.top = top; SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    g_pf.ok = top < 99; LOG("font: %ls caps %d..%d", face, top, bot);
}
static const int LH = 13;
static int textW(const char* s, int sc = 1) { int w = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c < 0 || c >= 95) c = 0; w += g_pf.adv[c]; } return w * sc; }
// (x, y) is the top of the capitals
static void text(Img& im, int x, int y, const char* s, u32 col, int sc = 1, bool bold = false) {
    if (!g_pf.ok) return; int x0 = x;
    for (; *s; s++) { if (*s == '\n') { x = x0; y += LH * sc; continue; } int c = (u8)*s - 32; if (c < 0 || c >= 95) c = 0;
        for (int r = 0; r < 32; r++) { u32 m = g_pf.rows[c][r]; if (!m) continue; for (int b = 0; b < 32; b++) if (m >> b & 1) { int px = x + b * sc, py = y + (r - g_pf.top) * sc; if (sc == 1) { im.pset(px, py, col); if (bold) im.pset(px + 1, py, col); } else { im.rect(px, py, sc + (bold ? sc / 2 : 0), sc, col); } } }
        x += g_pf.adv[c] * sc + (bold ? 1 : 0); } }
static void textSh(Img& im, int x, int y, const char* s, u32 col, u32 sh = BLACK, int sc = 1, bool bold = false) { text(im, x + sc, y + sc, s, sh, sc, bold); text(im, x, y, s, col, sc, bold); }
static void textOut(Img& im, int x, int y, const char* s, u32 col, u32 ol = BLACK, int sc = 1, bool bold = false) {
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) text(im, x + dx * sc, y + dy * sc, s, ol, sc, bold); text(im, x, y, s, col, sc, bold); }
static void textC(Img& im, int cx, int y, const char* s, u32 col, int sc = 1, bool bold = false) { text(im, cx - textW(s, sc) / 2, y, s, col, sc, bold); }
