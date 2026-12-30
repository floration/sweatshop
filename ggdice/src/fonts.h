// fonts.h - the typefaces inside the exe. Alkhemikal is goochie's pick for the old themes; the sci-fi ones are our own, from
// the fonts project. Once loaded, dice can use them by name like any font installed on the PC.
#pragma once
#include "base.h"

static const u8 TTF_ALKHEMIKAL[] = {
#include "font_alkhemikal.inc"
};
static const u8 TTF_MEGACORP[] = {
#include "font_Megacorp.inc"
};
static const u8 TTF_QUASAR[] = {
#include "font_QuasarGrid.inc"
};
static const u8 TTF_NEBULA[] = {
#include "font_NebulaSoft.inc"
};
static const u8 TTF_VOID[] = {
#include "font_Voidrunner.inc"
};
static const u8 TTF_SYNTH[] = {
#include "font_Synthskin.inc"
};
static const u8 TTF_ICE[] = {
#include "font_BlackICE.inc"
};
static const u8 TTF_TELEMETRY[] = {
#include "font_Telemetry.inc"
};

static std::string ttfFace(const u8* d, size_t N) {   // family name out of a font file
    auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; std::wstring face; u32 nt = b16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * (size_t)i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4); for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * (size_t)k; u32 plat = b16(e), nid = b16(e + 6), ln = b16(e + 8); size_t s = t + so + b16(e + 10); if (nid != 1 || s + ln > N || (plat != 3 && !face.empty())) continue; face.clear(); if (plat == 1) for (u32 q = 0; q < ln; q++) face.push_back(d[s + q]); else for (u32 q = 0; q + 1 < ln; q += 2) face.push_back((wchar_t)b16(s + q)); } }
    return narrow(face);
}
static std::string addFace(const u8* d, size_t n) { std::string f = ttfFace(d, n); DWORD c = 0; if (f.empty() || !AddFontMemResourceEx((void*)d, (DWORD)n, 0, &c)) { LOG("a built-in font did not load: %s", f.c_str()); return ""; } return f; }
static std::vector<std::string> g_scifi;   // names of the lettering for dice

// letters for the interface. Pixel fonts are on or off (rows); smooth ones carry coverage, with a second typeface for big text
struct PixFont { bool ok = false, smooth = false; int top = 3, cap = 9, adv[95] = {}; u32 rows[95][28] = {}; int adv2[95] = {}, top2 = 0; std::vector<u8> a1, a2; };
static PixFont g_faces[2]; static PixFont* g_face = &g_faces[0];
#define g_pf (*g_face)
struct Raster {   // draws single letters into a small picture
    HDC dc = 0; HBITMAP bm = 0; HGDIOBJ ob = 0; const u32* p = nullptr; void* bits = nullptr; static const int N = 64;
    Raster() { dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = N; bi.bmiHeader.biHeight = -N; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); ob = SelectObject(dc, bm); p = (const u32*)bits; SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); }
    ~Raster() { SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc); }
    int letter(int c, int x = 0) { memset(bits, 0, N * N * 4); wchar_t wc = (wchar_t)c; TextOutW(dc, x, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); return sz.cx; }
    int at(int x, int y) const { return p[y * N + x] >> 8 & 255; }
};
static bool loadPixel(PixFont& f, const std::string& face) {   // Alkhemikal, 16 pixels, no smoothing
    Raster r; if (!r.bits || face.empty()) return false; HFONT h = CreateFontW(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); HGDIOBJ of = SelectObject(r.dc, h); int top = 99, low = 0;
    for (int c = 0; c < 95; c++) { int w = r.letter(c + 32), right = 0; for (int y = 0; y < 28; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (r.at(x, y)) { m |= 1u << x; right = std::max(right, x + 1); } f.rows[c][y] = m; if (c == 'E' - 32 && m) { top = std::min(top, y); low = y; } } f.adv[c] = std::max(w, right ? right + 1 : 0); }
    f.top = top < 28 ? top : 3; f.cap = std::max(5, low - f.top + 1); f.ok = top < 28; SelectObject(r.dc, of); DeleteObject(h);
    // three signs that are easy to misread this small (T as C, 7 as T, 8 as S), drawn again in the same hand
    static const struct { char c; const char* r[10]; } FIX[3] = { { 'T', { "########", "#..##..#", "...##", "...##", "...##", "...##", "...##", "...##", "...##", "..####" } }, { '7', { "######", "#...##", "....##", "...##", "...##", "..##", "..##", ".##", ".##", ".##" } }, { '8', { "..###", ".#..##", "##..##", ".##.#", "..###", ".#.###", "##..##", "##..##", "##..#", ".###" } } };
    for (auto& f1 : FIX) { int c = f1.c - 32, wide = 0; memset(f.rows[c], 0, sizeof f.rows[c]); for (int y = 0; y < 10; y++) for (int x = 0; f1.r[y][x]; x++) if (f1.r[y][x] == '#') { f.rows[c][std::min(27, f.top + y)] |= 1u << x; wide = std::max(wide, x + 1); } f.adv[c] = wide + 1; }
    return f.ok;
}
static bool loadSmooth(PixFont& f, const std::string& small_, const std::string& big) {
    Raster r; if (!r.bits || small_.empty() || big.empty()) return false; f.smooth = true;
    auto draw = [&](const std::string& face, int weight, int cap, int squeeze, int* adv, std::vector<u8>& out, int& top, int& got) {   // the size that gives capitals this high
        HGDIOBJ old = nullptr; HFONT h = nullptr; for (int px = cap; px < 56; px++) { HFONT n = CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); if (squeeze < 100) { HGDIOBJ o = SelectObject(r.dc, n); TEXTMETRICW tm; GetTextMetricsW(r.dc, &tm); SelectObject(r.dc, o); DeleteObject(n); n = CreateFontW(-px, std::max(1, (int)(tm.tmAveCharWidth * squeeze / 100.f + .5f)), 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); }
            HGDIOBJ o = SelectObject(r.dc, n); if (!old) old = o; if (h) DeleteObject(h); h = n; r.letter('H', 4); int a = 99, b = -1; for (int y = 0; y < Raster::N; y++) for (int x = 0; x < Raster::N; x++) if (r.at(x, y) > 110) { a = std::min(a, y); b = std::max(b, y); } top = a; got = b - a + 1; if (got >= cap) break; }
        out.assign(95 * Raster::N * Raster::N, 0); for (int c = 0; c < 95; c++) { adv[c] = r.letter(c + 32, 4); int l = 99, e = -1; for (int y = 0; y < Raster::N; y++) for (int x = 0; x < Raster::N; x++) if (r.at(x, y) > 70) { l = std::min(l, x); e = std::max(e, x); } if (e < 0) { l = 4; if (cap < 12) adv[c] = 4; } else adv[c] = e - l + 1 + (cap > 12 ? 2 : 1);   // every letter keeps the same clear gap to the next
            for (int y = 0; y < Raster::N; y++) for (int x = 0; x < Raster::N; x++) { int q = x + l - 4; out[((size_t)c * Raster::N + y) * Raster::N + x] = q >= 0 && q < Raster::N ? (u8)r.at(q, y) : 0; } } SelectObject(r.dc, old); DeleteObject(h);
    };
    int g1 = 0, g2 = 0; draw(small_, FW_NORMAL, 9, 80, f.adv, f.a1, f.top, g1); draw(big, FW_BOLD, 15, 84, f.adv2, f.a2, f.top2, g2); f.cap = g1; f.top2 -= (2 * g1 - g2) / 2; f.ok = g1 >= 7 && g1 < 13; LOG("smooth letters: capitals %d and %d high", g1, g2); return f.ok;
}
static bool loadFonts() {
#define ADDF(t) addFace(t, sizeof t)
    std::string alk = ADDF(TTF_ALKHEMIKAL), tel = ADDF(TTF_TELEMETRY); g_scifi = { ADDF(TTF_MEGACORP), ADDF(TTF_NEBULA), ADDF(TTF_QUASAR), ADDF(TTF_VOID), ADDF(TTF_SYNTH), ADDF(TTF_ICE) }; for (auto& s : g_scifi) LOG("lettering: %s", s.c_str());
    bool a = loadPixel(g_faces[0], alk), b = loadSmooth(g_faces[1], tel, g_scifi[1]); if (!b) g_faces[1] = g_faces[0]; return a && b;
}
