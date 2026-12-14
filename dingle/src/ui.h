// ui.h - a CPU canvas (1600x900 BGRA) that GDI text is coverage-composited into; uploaded as a texture when dirty
#pragma once
#include "base.h"
#include <windows.h>

struct Col { float r, g, b, a; };
static inline Col col(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }

enum FontId { F_HAND, F_HAND_BIG, F_HAND_SMALL, F_PRINT, F_PRINT_SMALL, F_PRINT_BIG, F_TITLE, F_HUD, F_COUNT };

struct Canvas {
    int w = 1600, h = 900;
    uint8_t* px = 0;            // BGRA straight alpha (destination)
    HDC mdc = 0; HBITMAP mbmp = 0; uint8_t* mask = 0;
    HFONT fonts[F_COUNT] = {};
    std::vector<uint8_t> paper; // pre-generated paper texture (one page) RGB

    HFONT mk(const wchar_t* const* faces, int height, int weight, bool italic) {
        for (int i = 0; faces[i]; i++) {
            HFONT f = CreateFontW(-height, 0, 0, 0, weight, italic, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, faces[i]);
            HGDIOBJ o = SelectObject(mdc, f); wchar_t got[64] = {}; GetTextFaceW(mdc, 64, got); SelectObject(mdc, o);
            if (!_wcsicmp(got, faces[i]) || !faces[i + 1]) return f;
            DeleteObject(f);
        }
        return 0;
    }
    // draw into ordinary RAM: the GPU staging buffer is write-combined memory, where every blend's read is very slow
    std::vector<uint8_t> local; uint8_t* dst = 0;
    void upload() { if (dst) memcpy(dst, px, (size_t)w * h * 4); }
    void init(uint8_t* dest) {
        dst = dest; local.assign((size_t)w * h * 4, 0); px = local.data();
        HDC sdc = GetDC(0); mdc = CreateCompatibleDC(sdc); ReleaseDC(0, sdc);
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        mbmp = CreateDIBSection(mdc, &bi, DIB_RGB_COLORS, (void**)&mask, 0, 0);
        SelectObject(mdc, mbmp); SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, RGB(255, 255, 255));
        static const wchar_t* hand[] = { L"Ink Free", L"Segoe Print", L"Comic Sans MS", 0 };
        static const wchar_t* print[] = { L"Georgia", L"Times New Roman", 0 };
        static const wchar_t* title[] = { L"Georgia", L"Times New Roman", 0 };
        fonts[F_HAND] = mk(hand, 27, 400, false);
        fonts[F_HAND_BIG] = mk(hand, 36, 400, false);
        fonts[F_HAND_SMALL] = mk(hand, 22, 400, false);
        fonts[F_PRINT] = mk(print, 20, 400, false);
        fonts[F_PRINT_SMALL] = mk(print, 15, 400, false);
        fonts[F_PRINT_BIG] = mk(print, 28, 400, true);
        fonts[F_TITLE] = mk(title, 64, 400, false);
        fonts[F_HUD] = mk(print, 22, 400, true);
        // paper: 660x780 page
        paper.resize(660 * 780 * 3);
        for (int y = 0; y < 780; y++) for (int x = 0; x < 660; x++) {
            float n = vnoise(x * 0.05f, y * 0.05f) * 0.5f + vnoise(x * 0.31f, y * 0.29f) * 0.3f + hash2(x, y) * 0.2f;
            float fib = vnoise(x * 0.9f, y * 0.04f) * 0.04f;
            float edge = smooth01(0, 40, (float)x) * smooth01(0, 40, (float)(659 - x)) * smooth01(0, 30, (float)y) * smooth01(0, 30, (float)(779 - y));
            float v = 0.86f + n * 0.07f - fib - (1 - edge) * 0.06f;
            uint8_t* p = &paper[(y * 660 + x) * 3];
            p[0] = (uint8_t)clampf(v * 238, 0, 255); p[1] = (uint8_t)clampf(v * 232, 0, 255); p[2] = (uint8_t)clampf(v * 212, 0, 255);
        }
    }
    void clear() { memset(px, 0, (size_t)w * h * 4); }
    inline void blend(int x, int y, Col c, float cov) {
        if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h) return;
        float a = c.a * cov; if (a <= 0.002f) return;
        uint8_t* d = px + ((size_t)y * w + x) * 4;
        if (a >= 0.999f) { d[2] = (uint8_t)clampf(c.r * 255, 0, 255); d[1] = (uint8_t)clampf(c.g * 255, 0, 255); d[0] = (uint8_t)clampf(c.b * 255, 0, 255); d[3] = 255; return; }
        float da = d[3] / 255.0f, oa = a + da * (1 - a);
        float k = oa > 0 ? 1.0f / oa : 0;
        d[2] = (uint8_t)clampf((c.r * a + d[2] / 255.0f * da * (1 - a)) * k * 255, 0, 255);
        d[1] = (uint8_t)clampf((c.g * a + d[1] / 255.0f * da * (1 - a)) * k * 255, 0, 255);
        d[0] = (uint8_t)clampf((c.b * a + d[0] / 255.0f * da * (1 - a)) * k * 255, 0, 255);
        d[3] = (uint8_t)clampf(oa * 255, 0, 255);
    }
    void rect(int x, int y, int rw, int rh, Col c) {
        for (int j = y; j < y + rh; j++) for (int i = x; i < x + rw; i++) blend(i, j, c, 1);
    }
    void page(int x0, int y0, float ink) { // paper page with faint ruling
        for (int y = 0; y < 780; y++) for (int x = 0; x < 660; x++) {
            const uint8_t* p = &paper[(y * 660 + x) * 3];
            Col c = col(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, 1);
            if (y > 90 && (y - 90) % 34 == 0) { c.r *= 0.86f; c.g *= 0.9f; c.b *= 0.97f; }
            if (x == 70 || x == 71) { c.g *= 0.8f; c.b *= 0.8f; }
            c.r *= ink; c.g *= ink; c.b *= ink;
            blend(x0 + x, y0 + y, c, 1);
        }
    }
    // text; returns height drawn. align 0 left 1 center 2 right. wrap>0 wraps at that width.
    int text(FontId f, int x, int y, const std::string& s, Col c, int align = 0, int wrap = 0, float slant = 0) {
        if (s.empty()) return 0;
        wchar_t ws[2048]; int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, ws, 2048); if (n <= 0) return 0;
        SelectObject(mdc, fonts[f]);
        RECT r = { 0, 0, wrap > 0 ? wrap : 4000, 0 };
        UINT fl = DT_NOPREFIX | DT_EXPANDTABS | (wrap > 0 ? DT_WORDBREAK : 0);
        DrawTextW(mdc, ws, -1, &r, fl | DT_CALCRECT);
        int tw = r.right - r.left, th = r.bottom - r.top;
        int ox = align == 1 ? x - tw / 2 : align == 2 ? x - tw : x;
        int pad = 6 + (int)(fabsf(slant) * th);
        RECT rr = { ox, y, ox + tw, y + th };
        int x0 = rr.left - pad, x1 = rr.right + pad, y0 = rr.top, y1 = rr.bottom;
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > w) x1 = w; if (y1 > h) y1 = h;
        for (int j = y0; j < y1; j++) memset(mask + ((size_t)j * w + x0) * 4, 0, (size_t)(x1 - x0) * 4);
        DrawTextW(mdc, ws, -1, &rr, fl | (align == 1 ? DT_CENTER : align == 2 ? DT_RIGHT : DT_LEFT));
        GdiFlush();
        for (int j = y0; j < y1; j++) {
            int sh = (int)(slant * (y1 - j));
            for (int i = x0; i < x1; i++) {
                uint8_t* m = mask + ((size_t)j * w + i) * 4;
                int cov = (m[0] + m[1] + m[2]) / 3; if (!cov) continue;
                blend(i + sh, j, c, cov / 255.0f);
            }
        }
        return th;
    }
    int textWidth(FontId f, const std::string& s) {
        wchar_t ws[1024]; MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, ws, 1024);
        SelectObject(mdc, fonts[f]); RECT r = { 0, 0, 4000, 0 }; DrawTextW(mdc, ws, -1, &r, DT_NOPREFIX | DT_CALCRECT); return r.right - r.left;
    }
    void line(float x0, float y0, float x1, float y1, float wid, Col c) {
        int bx0 = (int)floorf(fminf(x0, x1) - wid - 1), bx1 = (int)ceilf(fmaxf(x0, x1) + wid + 1);
        int by0 = (int)floorf(fminf(y0, y1) - wid - 1), by1 = (int)ceilf(fmaxf(y0, y1) + wid + 1);
        float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
        for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
            float px_ = x + 0.5f - x0, py_ = y + 0.5f - y0;
            float t = l2 > 0 ? clampf((px_ * dx + py_ * dy) / l2, 0, 1) : 0;
            float ex = px_ - dx * t, ey = py_ - dy * t, d = sqrtf(ex * ex + ey * ey);
            float cov = clampf(wid * 0.5f + 0.5f - d, 0, 1);
            if (cov > 0) blend(x, y, c, cov);
        }
    }
    void circle(float cx, float cy, float r, float wid, Col c, bool fill = false) {
        int bx0 = (int)(cx - r - wid - 2), bx1 = (int)(cx + r + wid + 2), by0 = (int)(cy - r - wid - 2), by1 = (int)(cy + r + wid + 2);
        for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
            float d = len2(x + 0.5f - cx, y + 0.5f - cy);
            float cov = fill ? clampf(r + 0.5f - d, 0, 1) : clampf(wid * 0.5f + 0.5f - fabsf(d - r), 0, 1);
            if (cov > 0) blend(x, y, c, cov);
        }
    }
};
