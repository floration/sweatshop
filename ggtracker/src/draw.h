// draw.h - turns shapes and text into one list of quads. Coordinates are logical pixels, scaled up by a whole number on
// big screens. Text is Determination at its native 12 px, drawn pixel by pixel as flat quads.
#pragma once
#include "render.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};

struct Rc { float x, y, w, h; };
struct Glyph { std::vector<u8> r; int adv; };             // r = x, y, w, h of every little rectangle

struct Draw {
    std::vector<QV> v; float s; Glyph gl[95]; int capTop, capH; bool fontOk;

    void quad(const float px[4], const float py[4], float u, float w, Col c, Col d, float t, float p1, float p2, float p3) {
        static const int I[6] = { 0, 1, 2, 0, 2, 3 }; static const float U[4] = { -1, 1, 1, -1 }, V[4] = { -1, -1, 1, 1 };
        for (int k = 0; k < 6; k++) { int i = I[k]; QV q = { px[i] * s, py[i] * s, U[i] * u, V[i] * w, c.r, c.g, c.b, c.a, d.r, d.g, d.b, d.a, t, p1, p2, p3 }; v.push_back(q); }
    }
    void box4(float x0, float y0, float x1, float y1, float u, float w, Col c, Col d, float t, float p1 = 0, float p2 = 0, float p3 = 0) { float px[4] = { x0, x1, x1, x0 }, py[4] = { y0, y0, y1, y1 }; quad(px, py, u, w, c, d, t, p1, p2, p3); }
    void rect(float x, float y, float w, float h, Col c) { box4(x, y, x + w, y + h, 1, 1, c, c, 0); }
    void disc(float x, float y, float r, Col c) { if (r < 0.2f) return; float e = r + 1; box4(x - e, y - e, x + e, y + e, e / r, e / r, c, c, 2); }
    void glow(float x, float y, float r, Col c) { box4(x - r, y - r, x + r, y + r, 1, 1, c, c, 4); }
    // a ring, or a slice of one. Angles are clock angles in radians
    void arc(float x, float y, float r0, float r1, float a, float sweep, Col c, bool fade = false) { if (r1 < 0.5f) return; float e = r1 + 1; box4(x - e, y - e, x + e, y + e, e / r1, e / r1, c, c, fade ? 6.0f : 3.0f, clampf(r0 / r1, 0, 1), a, sweep); }
    void ring(float x, float y, float r, float w, Col c) { arc(x, y, r - w * 0.5f, r + w * 0.5f, 0, TAU, c); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) {
        float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy); if (L < 0.01f) return; dx /= L; dy /= L; float hx = L * 0.5f + w * 0.5f, hy = w * 0.5f, ex = hx + 1, ey = hy + 1, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        float px[4], py[4]; static const float U[4] = { -1, 1, 1, -1 }, V[4] = { -1, -1, 1, 1 }; for (int i = 0; i < 4; i++) { px[i] = cx + dx * ex * U[i] - dy * ey * V[i]; py[i] = cy + dy * ex * U[i] + dx * ey * V[i]; }
        quad(px, py, ex / hx, ey / hy, c, c, 8, hy * s, hx * s, hy * s);
    }
    void panel(float x, float y, float w, float h, float r, Col c, Col edge) { float hx = w / 2, hy = h / 2, ex = hx + 1, ey = hy + 1; box4(x - 1, y - 1, x + w + 1, y + h + 1, ex / hx, ey / hy, c, edge, 10, r * s, hx * s, hy * s); }
    void dots(float x, float y, float w, float h, float step, float ox, float oy, Col dot, Col bg) { box4(x, y, x + w, y + h, 1, 1, dot, bg, 13, step * s, ox * s, oy * s); }

    int textW(const char* t) const { int w = 0; for (; *t; t++) { int c = (u8)*t - 32; if (c >= 0 && c < 95) w += gl[c].adv; } return w ? w - 1 : 0; }
    // y is the top of a capital letter; al: 0 left, 1 center, 2 right
    void text(float x, float y, const char* t, Col c, int al = 0) {
        if (al) x -= textW(t) * (al == 1 ? 0.5f : 1.0f); x = floorf(x * s + 0.5f) / s; y = floorf(y * s + 0.5f) / s;
        for (; *t; t++) { int k = (u8)*t - 32; if (k < 0 || k >= 95) continue; const Glyph& g = gl[k]; for (size_t i = 0; i + 3 < g.r.size(); i += 4) rect(x + g.r[i], y + g.r[i + 1] - capTop, g.r[i + 2], g.r[i + 3], c); x += g.adv; }
    }
    std::string fit(const char* t, float w) const { std::string q = t; while (!q.empty() && textW(q.c_str()) > w) q.pop_back(); return q; }

    void initFont() {
        s = 1; capTop = 3; capH = 9; fontOk = false; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF; if (N < 12) fatal("The font is missing from this build.");
        auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); };
        wchar_t face[64] = {}; for (u32 i = 0; i < b16(4); i++) {
            size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4); int best = 0;
            for (u32 k = 0; k < cnt; k++) {
                size_t e = t + 6 + 12 * k; u32 plat = b16(e), ln = b16(e + 8); if (b16(e + 6) != 1) continue; size_t a = t + so + b16(e + 10); if (a + ln > N) continue; int m = 0;
                if (plat == 3 || plat == 0) { for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)b16(a + q); face[m] = 0; best = 2; }
                else if (plat == 1 && best < 1) { for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[a + q]; face[m] = 0; best = 1; }
            }
        }
        DWORD nf = 0; AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf);
        HFONT f = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); HDC dc = CreateCompatibleDC(0);
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 32; bi.bmiHeader.biHeight = -32; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
        if (!f || !bm || !bits) fatal("Could not draw the font."); HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0); SetBkMode(dc, OPAQUE);
        wchar_t got[64] = {}; GetTextFaceW(dc, 64, got); fontOk = face[0] && !_wcsicmp(got, face);
        for (int c = 0; c < 95; c++) {
            memset(bits, 0, 32 * 32 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE z = {}; GetTextExtentPoint32W(dc, &wc, 1, &z); u32 px[32][32]; memcpy(px, bits, sizeof px); int right = 0, top = 99, bot = 0; gl[c].r.clear();
            for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (px[y][x] & 0xffffff) {
                int w = 1, h = 1; while (x + w < 32 && (px[y][x + w] & 0xffffff)) w++;
                for (bool ok = true; ok && y + h < 32;) { for (int k = 0; k < w; k++) ok &= (px[y + h][x + k] & 0xffffff) != 0; if (ok) h++; }
                for (int j = 0; j < h; j++) for (int k = 0; k < w; k++) px[y + j][x + k] = 0;
                u8 q[4] = { (u8)x, (u8)y, (u8)w, (u8)h }; gl[c].r.insert(gl[c].r.end(), q, q + 4); right = tmax(right, x + w); top = tmin(top, y); bot = tmax(bot, y + h);
            }
            gl[c].adv = tmax((int)z.cx, right ? right + 1 : 0); if (c == 'H' - 32 && bot > top) { capTop = top; capH = bot - top; }
        }
        SelectObject(dc, of); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    }
};
