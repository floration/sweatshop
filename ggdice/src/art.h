// art.h - what is engraved on the faces. Letters come from any installed font as outlines, symbols are drawn here,
// and every face becomes a distance picture (inside bright, outside dark, the edge at the middle) in the atlas.
#pragma once
#include "model.h"
#include "vk.h"

struct Outline { std::vector<POINT> p; std::vector<int> n; float x0 = 0, y0 = 0, x1 = 0, y1 = 0; };   // closed polygons, y down
static HDC g_dc = 0; static HBITMAP g_bm = 0; static u32* g_bits = nullptr; static const int RS = 512;
static void artInit() { g_dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = RS; bi.bmiHeader.biHeight = -RS; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; g_bm = CreateDIBSection(g_dc, &bi, DIB_RGB_COLORS, (void**)&g_bits, 0, 0); SelectObject(g_dc, g_bm); SelectObject(g_dc, GetStockObject(NULL_PEN)); }
static Outline textOutline(const std::string& font, bool bold, const std::string& t) {
    Outline o; HFONT f = CreateFontW(-1000, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, widen(font).c_str()); HGDIOBJ old = SelectObject(g_dc, f); SetBkMode(g_dc, TRANSPARENT); std::wstring w = widen(t);
    BeginPath(g_dc); TextOutW(g_dc, 0, 0, w.c_str(), (int)w.size()); EndPath(g_dc); FlattenPath(g_dc); int n = GetPath(g_dc, 0, 0, 0); if (n > 0) { std::vector<POINT> p(n); std::vector<BYTE> ty(n); GetPath(g_dc, p.data(), ty.data(), n); int c = 0; for (int i = 0; i < n; i++) { if ((ty[i] & ~PT_CLOSEFIGURE) == PT_MOVETO) { if (c) o.n.push_back(c); c = 0; } o.p.push_back(p[i]); c++; } if (c) o.n.push_back(c); }
    AbortPath(g_dc); SelectObject(g_dc, old); DeleteObject(f); o.x0 = o.y0 = 1e9f; o.x1 = o.y1 = -1e9f; for (auto& q : o.p) { o.x0 = std::min(o.x0, (float)q.x); o.x1 = std::max(o.x1, (float)q.x); o.y0 = std::min(o.y0, (float)q.y); o.y1 = std::max(o.y1, (float)q.y); } if (o.p.empty()) o.x0 = o.x1 = o.y0 = o.y1 = 0; return o;
}
static void fillPoly(std::vector<POINT>& p, std::vector<int>& n, bool on) { if (p.empty()) return; std::vector<POINT> q; std::vector<int> m; size_t a = 0; for (int c : n) { if (c >= 3) { q.insert(q.end(), p.begin() + a, p.begin() + a + c); m.push_back(c); } a += c; } if (m.empty()) return; SetPolyFillMode(g_dc, WINDING); SelectObject(g_dc, GetStockObject(on ? WHITE_BRUSH : BLACK_BRUSH)); PolyPolygon(g_dc, q.data(), m.data(), (int)m.size()); }

// ---- symbols: P polygon, E ellipse (cx cy rx ry), B closed bezier (start, then triplets); - in front cuts away. 100 units across ----
#define SYMS 24
extern const char* SYM_NAME[]; const char* SYM_NAME[SYMS] = { "Sword", "Shield", "Heart", "Skull", "Star", "Moon", "Sun", "Bolt", "Flame", "Drop", "Leaf", "Coin", "Gem", "Crown", "Key", "Potion", "Eye", "Arrow", "Wheat", "Bricks", "Tree", "Sheep", "Paw", "Bomb" };
static const char* SYM_ART[SYMS] = {
    "P 50 2 57 12 57 64 43 64 43 12 P 26 64 74 64 74 72 26 72 P 46 72 54 72 54 90 46 90 E 50 93 7 6",
    "B 50 4 62 12 76 16 90 16 C 90 52 80 80 50 97 C 20 80 10 52 10 16 C 24 16 38 12 50 4 -B 50 16 58 22 68 25 79 26 C 78 52 70 72 50 85 C 30 72 22 52 21 26 C 32 25 42 22 50 16 P 46 30 54 30 54 70 46 70 P 32 42 68 42 68 50 32 50",
    "B 50 92 C 20 66 4 50 4 30 C 4 2 42 -2 50 26 C 58 -2 96 2 96 30 C 96 50 80 66 50 92",
    "E 50 40 38 35 P 30 60 70 60 68 92 32 92 -E 34 44 10 11 -E 66 44 10 11 -P 50 56 56 68 44 68 -P 40 78 43 78 43 93 40 93 -P 48 78 52 78 52 93 48 93 -P 57 78 60 78 60 93 57 93",
    "P 50 3 61 37 97 37 68 58 79 93 50 72 21 93 32 58 3 37 39 37",
    "E 46 50 42 42 -E 64 42 34 34",
    "E 50 50 21 21 P 50 2 56 22 44 22 P 50 98 56 78 44 78 P 2 50 22 44 22 56 P 98 50 78 44 78 56 P 16 16 34 27 27 34 P 84 16 73 34 66 27 P 16 84 27 66 34 73 P 84 84 66 73 73 66",
    "P 62 2 18 54 46 54 36 98 84 40 54 40",
    "B 52 2 C 60 24 86 38 84 66 C 82 86 66 97 50 97 C 32 97 16 86 16 66 C 16 50 28 42 30 26 C 38 32 42 38 42 46 C 52 36 56 20 52 2 -B 50 90 C 40 90 34 82 36 72 C 38 64 48 60 50 48 C 60 58 66 66 64 76 C 62 86 56 90 50 90",
    "B 50 3 C 60 28 82 44 82 66 C 82 86 66 97 50 97 C 34 97 18 86 18 66 C 18 44 40 28 50 3 -B 32 62 C 30 76 38 86 48 88 C 40 80 36 72 38 60 C 36 58 33 58 32 62",
    "B 92 6 C 96 50 80 82 40 80 C 30 80 24 76 22 72 C 10 34 50 10 92 6 P 4 94 40 52 45 56 11 98 -P 36 62 74 24 77 27 40 65",
    "E 50 50 46 46 -E 50 50 38 38 E 50 50 33 33 -P 50 26 66 50 50 74 34 50",
    "P 24 14 76 14 97 38 50 95 3 38 -P 27 20 40 34 14 34 -P 50 20 60 34 40 34 -P 73 20 86 34 60 34 -P 14 40 34 40 45 80 -P 40 40 60 40 50 82 -P 66 40 86 40 55 80",
    "P 6 24 28 50 50 12 72 50 94 24 86 78 14 78 P 14 82 86 82 86 92 14 92 E 6 22 6 6 E 50 10 6 6 E 94 22 6 6",
    "E 50 24 22 22 -E 50 24 11 11 P 45 44 55 44 55 97 45 97 P 55 78 74 78 74 87 55 87 P 55 62 68 62 68 71 55 71",
    "P 38 4 62 4 62 12 58 12 58 34 42 34 42 12 38 12 B 42 32 C 42 42 14 52 14 74 C 14 90 28 97 50 97 C 72 97 86 90 86 74 C 86 52 58 42 58 32 C 52 32 48 32 42 32 -B 26 66 C 40 58 58 74 74 64 C 72 58 66 52 58 47 C 50 50 44 50 42 47 C 34 52 28 58 26 66 E 44 80 5 5 -E 44 80 5 5 -E 60 84 4 4",
    "B 2 50 C 24 14 76 14 98 50 C 76 86 24 86 2 50 -B 12 50 C 30 26 70 26 88 50 C 70 74 30 74 12 50 E 50 50 19 19 -E 50 50 8 8",
    "P 50 3 88 46 64 46 64 97 36 97 36 46 12 46",
    "P 47 30 53 30 53 98 47 98 E 50 14 8 13 B 47 44 C 30 42 24 32 24 20 C 38 22 47 30 47 44 B 53 44 C 70 42 76 32 76 20 C 62 22 53 30 53 44 B 47 64 C 30 62 24 52 24 40 C 38 42 47 50 47 64 B 53 64 C 70 62 76 52 76 40 C 62 42 53 50 53 64 B 47 84 C 30 82 24 72 24 60 C 38 62 47 70 47 84 B 53 84 C 70 82 76 72 76 60 C 62 62 53 70 53 84",
    "P 4 18 46 18 46 38 4 38 P 52 18 96 18 96 38 52 38 P 4 44 24 44 24 64 4 64 P 30 44 70 44 70 64 30 64 P 76 44 96 44 96 64 76 64 P 4 70 46 70 46 90 4 90 P 52 70 96 70 96 90 52 90",
    "P 50 2 76 36 62 36 86 66 58 66 58 97 42 97 42 66 14 66 38 36 24 36",
    "E 30 46 17 17 E 48 38 18 18 E 66 46 17 17 E 36 60 18 15 E 60 60 18 15 E 85 42 11 14 P 30 70 38 70 38 92 30 92 P 58 70 66 70 66 92 58 92 -E 88 40 3 3",
    "B 50 46 C 66 46 82 66 80 80 C 78 94 62 90 50 88 C 38 90 22 94 20 80 C 18 66 34 46 50 46 E 14 46 10 14 E 36 22 10 15 E 64 22 10 15 E 86 46 10 14",
    "E 44 62 34 34 P 60 24 76 38 68 48 52 34 B 68 30 C 72 14 84 12 92 20 C 88 22 78 20 74 34 C 72 34 70 32 68 30 P 92 4 95 13 100 18 93 21 90 30 86 21 80 18 88 13 -E 34 52 8 8",
};
static void drawSymbol(int k, float cx, float cy, float s, float a) {   // s: pixels for 100 units
    const char* p = SYM_ART[k]; float ca = cosf(a), sa = sinf(a); auto P = [&](float x, float y) { x = (x - 50) * s / 100; y = (y - 50) * s / 100; return POINT{ (LONG)lroundf(cx + x * ca - y * sa), (LONG)lroundf(cy + x * sa + y * ca) }; };
    while (*p) {
        while (*p == ' ') p++; bool on = true; if (*p == '-') { on = false; p++; } char c = *p; if (!c) break; p++; std::vector<float> v; for (;;) { while (*p == ' ' || *p == 'C') p++; if (!(isdigit((u8)*p) || (*p == '-' && isdigit((u8)p[1])))) break; char* e; v.push_back(strtof(p, &e)); p = e; }
        std::vector<POINT> q; if (c == 'P') for (size_t i = 0; i + 1 < v.size(); i += 2) q.push_back(P(v[i], v[i + 1]));
        if (c == 'E' && v.size() == 4) for (int i = 0; i < 64; i++) q.push_back(P(v[0] + v[2] * cosf(i * PI / 32), v[1] + v[3] * sinf(i * PI / 32)));
        if (c == 'B') for (size_t i = 0; i + 7 < v.size(); i += 6) for (int k2 = 0; k2 < 20; k2++) { float t = k2 / 20.f, u = 1 - t, b0 = u * u * u, b1 = 3 * u * u * t, b2 = 3 * u * t * t, b3 = t * t * t; q.push_back(P(v[i] * b0 + v[i + 2] * b1 + v[i + 4] * b2 + v[i + 6] * b3, v[i + 1] * b0 + v[i + 3] * b1 + v[i + 5] * b2 + v[i + 7] * b3)); }
        std::vector<int> n = { (int)q.size() }; fillPoly(q, n, on);
    }
}
// ---- runes: the 24 of the elder futhark in their old order, so the first one counts as 1. Straight cuts only, / starts a new one ----
static const char* RUNE[24] = { "30 97 30 3/30 32 72 8/30 58 72 34", "28 97 28 3 72 30 72 97", "35 97 35 3/35 25 68 48 35 72", "30 97 30 3 70 28/30 30 70 55", "30 97 30 3 68 26 30 50 70 97", "65 12 34 50 65 88", "20 8 80 92/80 8 20 92", "35 97 35 3 70 26 35 50", "27 97 27 3/73 97 73 3/27 38 73 62", "50 97 50 3/30 36 70 62", "50 97 50 3", "48 14 26 38 48 62/52 38 74 62 52 86",
    "74 24 50 3 50 97 26 76", "30 97 30 3 52 26 74 5/30 97 52 74 74 95", "50 97 50 3/50 54 20 20/50 54 80 20", "66 5 34 35 66 62 34 95", "50 97 50 3/20 34 50 3 80 34", "32 3 32 97/32 3 70 26 32 50 70 74 32 97", "25 97 25 3 50 34 75 3 75 97", "24 97 24 3 76 46/76 97 76 3 24 46", "35 97 35 3 70 34", "50 16 80 50 50 84 20 50 50 16", "24 97 24 3 76 97 76 3 24 97", "24 97 74 42 50 12 26 42 76 97" };
static void drawRune(int k, float cx, float cy, float s, float a) {
    std::vector<float> v; const char* p = RUNE[k]; float ca = cosf(a), sa = sinf(a), w = 6.5f; auto P = [&](float x, float y) { x = (x - 50) * s / 100; y = (y - 50) * s / 100; return POINT{ (LONG)lroundf(cx + x * ca - y * sa), (LONG)lroundf(cy + x * sa + y * ca) }; };
    auto line = [&]() { for (size_t i = 0; i + 3 < v.size(); i += 2) { float dx = v[i + 2] - v[i], dy = v[i + 3] - v[i + 1], l = sqrtf(dx * dx + dy * dy); dx *= w / l; dy *= w / l; std::vector<POINT> q; std::vector<int> n = { 18 }; for (int e = 0; e < 18; e++) { bool far_ = e < 9; float g = (e % 9) * PI / 8 - PI / 2 + (far_ ? 0 : PI), c = cosf(g), z = sinf(g); q.push_back(P(v[i + (far_ ? 2 : 0)] + dx * c - dy * z, v[i + (far_ ? 3 : 1)] + dy * c + dx * z)); } fillPoly(q, n, true); } v.clear(); };
    while (*p) { if (*p == '/') { line(); p++; continue; } if (*p == ' ') { p++; continue; } char* e; v.push_back(strtof(p, &e)); p = e; } line();
}
static void runeNumber(int shape, int v, float cx, float cy, float hh, float a) {   // there is no zero. Past 24: one rune for the tens, one for the rest. The bar under a D% rune says tens
    if (zeroBased(shape) && !v) v = 10; float s = hh * 2.1f, ca = cosf(a), sa = sinf(a); bool bar = shape == D100; int tens = v > 24 ? v / 10 : 0, ones = v > 24 ? v % 10 : v; if (tens && !ones) { ones = tens; tens = 0; bar = true; } if (tens > 24) tens = 24;
    if (tens) { s *= .74f; float g = s * .36f; drawRune(tens - 1, cx - g * ca, cy - g * sa, s, a); drawRune(ones - 1, cx + g * ca, cy + g * sa, s, a); return; }
    float up = bar ? s * .08f : 0; if (bar) s *= .86f; drawRune(ones - 1, cx + sa * up, cy - ca * up, s, a); if (bar) { float d = s * .62f, x = cx - sa * d, y = cy + ca * d, l = s * .28f, w = s * .045f; std::vector<POINT> q; for (int k = 0; k < 4; k++) { float u = (k == 0 || k == 3 ? -l : l), t = k < 2 ? -w : w; q.push_back({ (LONG)lroundf(x + u * ca - t * sa), (LONG)lroundf(y + u * sa + t * ca) }); } std::vector<int> n = { 4 }; fillPoly(q, n, true); }
}
// text in a box of half height hh, never leaving the circle of radius lim (pixels)
static void drawLetters(const DieDef& d, const std::string& t, float cx, float cy, float hh, float lim, float a, bool mark) {
    if (t.empty()) return; Outline o = textOutline(d.font, d.bold, t), ref = textOutline(d.font, d.bold, "0123456789"); bool digits = t.find_first_not_of("0123456789") == std::string::npos; float H = std::max(1.f, digits ? ref.y1 - ref.y0 : std::max(o.y1 - o.y0, (ref.y1 - ref.y0) * .8f)); if (o.p.empty()) return;
    float s = 2 * hh / H, w = (o.x1 - o.x0) * s / 2, h = (o.y1 - o.y0) * s / 2 + (mark ? hh * .3f : 0), l = sqrtf(w * w + h * h); if (l > lim) s *= lim / l; float mx = (o.x0 + o.x1) / 2, my = (o.y0 + o.y1) / 2, bar = (o.y1 - o.y0) * .09f, ca = cosf(a) * s, sa = sinf(a) * s; if (mark) my += bar * 1.2f;
    auto P = [&](float x, float y) { x -= mx; y -= my; return POINT{ (LONG)lroundf(cx + x * ca - y * sa), (LONG)lroundf(cy + x * sa + y * ca) }; };
    std::vector<POINT> q; for (auto& p : o.p) q.push_back(P((float)p.x, (float)p.y)); fillPoly(q, o.n, true); if (mark) { float x0 = o.x0 + (o.x1 - o.x0) * .1f, x1 = o.x1 - (o.x1 - o.x0) * .1f, y = o.y1 + bar * 1.3f; std::vector<POINT> r = { P(x0, y), P(x1, y), P(x1, y + bar), P(x0, y + bar) }; std::vector<int> n = { 4 }; fillPoly(r, n, true); }
}
static void drawPips(int v, float r, float cy = RS / 2.f) {
    static const char* G[10] = { "", "4", "08", "048", "0268", "02468", "035268", "0352684", "03526817", "012345678" }; if (v < 1 || v > 9) return; float s = r * .56f, pr = r * .155f; for (const char* c = G[v]; *c; c++) { int k = *c - '0'; float x = RS / 2.f + (k % 3 - 1) * s, y = cy + (k / 3 - 1) * s; std::vector<POINT> q; for (int i = 0; i < 48; i++) q.push_back({ (LONG)lroundf(x + pr * cosf(i * PI / 24)), (LONG)lroundf(y + pr * sinf(i * PI / 24)) }); std::vector<int> n = { 48 }; fillPoly(q, n, true); }
}
static std::string numberText(int shape, int v) { return shape == D100 ? (v ? std::to_string(v * 10) : "00") : std::to_string(v); }
static bool needsMark(int shape, int v) {   // 6 or 9, 61 or 19: only where both exist
    if (shape == D100) return false; int n = countOf(shape) - (zeroBased(shape) ? 1 : 0); std::string s = std::to_string(v), t; for (size_t i = s.size(); i-- > 0;) { char c = s[i]; if (c != '0' && c != '1' && c != '6' && c != '8' && c != '9') return false; t += c == '6' ? '9' : c == '9' ? '6' : c; } return t != s && t[0] != '0' && atoi(t.c_str()) <= n;
}

// distance transform, squared, one row or column at a time
static void edt1d(const float* f, int n, float* d, int* v, float* z) {
    int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f; for (int q = 1; q < n; q++) { float s; do { int r = v[k]; s = ((f[q] + q * q) - (f[r] + r * r)) / (2.f * q - 2.f * r); } while (s <= z[k] && --k > -1); k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f; } k = 0; for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; d[q] = (float)(q - v[k]) * (q - v[k]) + f[v[k]]; }
}
static void edt(std::vector<float>& g) { std::vector<float> f(RS), d(RS), z(RS + 1); std::vector<int> v(RS); for (int x = 0; x < RS; x++) { for (int y = 0; y < RS; y++) f[y] = g[(size_t)y * RS + x]; edt1d(f.data(), RS, d.data(), v.data(), z.data()); for (int y = 0; y < RS; y++) g[(size_t)y * RS + x] = d[y]; } for (int y = 0; y < RS; y++) { edt1d(&g[(size_t)y * RS], RS, d.data(), v.data(), z.data()); memcpy(&g[(size_t)y * RS], d.data(), RS * 4); } }
static const float SPREAD = 14;   // atlas pixels from the edge to full bright

static void rasterFace(const DieDef& d, int f, std::vector<u8>& bw) {   // RS x RS of 0 / 1
    memset(g_bits, 0, RS * RS * 4); const FaceArt& a = d.face[f < g_shape[d.shape].edges ? g_shape[d.shape].printed(f, 0) : f]; const Shape& s = g_shape[d.shape]; float C = RS / 2.f, z = d.look.f[F_NUMSZ], lim = C * .9f; int v = numOf(d, f); const bool fudge = schemed(d) && d.scheme == NS_FUDGE;
    auto drawn = [&](const FaceArt& a, float cy, float sc) { GdiFlush(); if (!a.px.empty()) for (int y = 0; y < RS; y++) for (int x = 0; x < RS; x++) { auto at = [&](int i, int j) { return i >= 0 && j >= 0 && i < DRAW && j < DRAW ? (float)a.px[j * DRAW + i] : 0.f; }; float s9 = 0, w9 = 0, px = ((x + .5f - C) / sc + C) * DRAW / RS - .5f, py = ((y + .5f - cy) / sc + C) * DRAW / RS - .5f; if (px < -2 || py < -2 || px > DRAW + 1 || py > DRAW + 1) continue; int ix = (int)floorf(px), iy = (int)floorf(py); for (int j = -1; j <= 2; j++) for (int i = -1; i <= 2; i++) { float dx = px - ix - i, dy = py - iy - j, w = std::max(0.f, 1 - (dx * dx + dy * dy) / 3.2f); s9 += w * w * at(ix + i, iy + j); w9 += w * w; } if (s9 > w9 * .5f) g_bits[y * RS + x] = 0xFFFFFF; } };   // sc < 0: upside down
    auto one = [&](const FaceArt& a, float cx, float cy, float hh, float lm, float ang, int val) { if (a.kind == FK_RUNE) runeNumber(d.shape, val, cx, cy, hh, ang); else if (a.kind == FK_SYMBOL) drawSymbol(a.sym, cx, cy, hh * 2.15f, ang); else if (a.kind == FK_TEXT) drawLetters(d, a.text, cx, cy, hh, lm, ang, false); else if (fudge) { if (val) drawLetters(d, val > 0 ? "+" : "-", cx, cy, hh * 1.25f, lm, ang, false); } else drawLetters(d, numberText(d.shape, val), cx, cy, hh, lm, ang, !schemed(d) && needsMark(d.shape, val)); };
    if (f < s.edges) for (int e = 0; e < 2; e++) {   // a long side of a prism: two results, each upright toward its own edge
        const int h = s.printed(f, e), val = numOf(d, h); const FaceArt& b = d.face[h]; const float cy = C + (e ? .46f : -.46f) * C;
        if (b.kind == FK_BLANK) continue; if (b.kind == FK_DRAWN) drawn(b, cy, e ? -.42f : .42f); else if (b.kind == FK_PIPS && val >= 1 && val <= 9) drawPips(val, C * .46f * std::min(1.f, z / .8f), cy); else one(b, C, cy, C * z * .4f, C * .42f, e ? PI : 0, val);
    } else if (a.kind == FK_DRAWN) drawn(a, C, 1);
    else if (a.kind == FK_BLANK) {}
    else if (d.shape == D4) {   // every corner of the triangle carries the value of the tip it points to
        for (int c : s.fv[f]) { vec3 dir = s.verts[c] - s.c[f], u = cross(s.up[f], s.n[f]); float x = dot(dir, u), y = dot(dir, s.up[f]), l = sqrtf(x * x + y * y), ang = atan2f(x, y); int val = 0; for (int g = 0; g < 4; g++) if (std::find(s.fv[g].begin(), s.fv[g].end(), c) == s.fv[g].end()) val = numOf(d, g); float r = C * .47f; one(a, C + x / l * r, C - y / l * r, C * .2f * z, C * .3f, ang, val); }
    } else if (a.kind == FK_PIPS && v >= (schemed(d) ? 0 : 1) && v <= 9 && !fudge) drawPips(v, C * std::min(1.f, z / .8f)); else one(a, C, C, C * z * (d.shape == D6 ? .62f : d.shape == D12 ? .52f : s.bar && d.shape != DC6 && d.shape != DC8 ? .85f : d.shape >= ST0 ? .7f : .6f), lim, 0, v);
    GdiFlush(); bw.resize(RS * RS); for (int i = 0; i < RS * RS; i++) bw[i] = (g_bits[i] & 0xFF) > 127;
}
static void cellFrom(const std::vector<u8>& bw, int cell) {
    std::vector<float> in(RS * RS), ou(RS * RS); for (int i = 0; i < RS * RS; i++) { in[i] = bw[i] ? 1e12f : 0; ou[i] = bw[i] ? 0 : 1e12f; } edt(in); edt(ou); u8* o = (u8*)V.atl.map + (size_t)(cell / 16) * CELL * ATL + cell % 16 * CELL;
    for (int y = 0; y < CELL; y++) for (int x = 0; x < CELL; x++) { float s = 0; for (int k = 0; k < 4; k++) { size_t i = (size_t)(y * 2 + (k >> 1)) * RS + x * 2 + (k & 1); s += sqrtf(std::min(in[i], 1e9f)) - sqrtf(std::min(ou[i], 1e9f)); } o[y * ATL + x] = (u8)(sat(.5f + s / 4 / 2 / SPREAD * .5f) * 255 + .5f); }
}
static float cellAt(int cell, float u, float v) { const u8* o = (const u8*)V.atl.map + (size_t)(cell / 16) * CELL * ATL + cell % 16 * CELL; float x = clampf(u * CELL - .5f, 0, CELL - 1.01f), y = clampf(v * CELL - .5f, 0, CELL - 1.01f); int ix = (int)x, iy = (int)y; x -= ix; y -= iy; return lerpf(lerpf(o[iy * ATL + ix], o[iy * ATL + ix + 1], x), lerpf(o[(iy + 1) * ATL + ix], o[(iy + 1) * ATL + ix + 1], x), y) / 255.f; }
static bool sameArt(const DieDef& a, const DieDef& b, int f) { const FaceArt &x = a.face[f], &y = b.face[f]; return x.kind == y.kind && x.sym == y.sym && x.text == y.text && x.px == y.px; }
// redraws only the faces that changed since the last call
static SetDef g_drawn;
static void updateAtlas(const SetDef& s) {
    struct Work { std::vector<u8> bw; int cell; }; std::vector<Work> w; int cell = 0, oc = 0;
    for (size_t i = 0; i < s.d.size(); i++) { const DieDef& d = s.d[i]; const DieDef* o = i < g_drawn.d.size() ? &g_drawn.d[i] : nullptr; bool same = o && cell == oc && o->shape == d.shape && o->font == d.font && o->bold == d.bold && o->spin == d.spin && o->scheme == d.scheme && o->look.f[F_NUMSZ] == d.look.f[F_NUMSZ]; if (same && g_shape[d.shape].edges) for (int f = 0; f < (int)d.face.size(); f++) same &= sameArt(d, *o, f); /* every result is on two planes */ for (int f = 0; f < (int)d.face.size(); f++, cell++) if (!same || !sameArt(d, *o, f)) { w.push_back({ {}, cell }); rasterFace(d, f, w.back().bw); } if (o) oc += (int)o->face.size(); else oc = -1; }
    parallelFor((int)w.size(), 1, [&](int a, int b) { for (int i = a; i < b; i++) cellFrom(w[i].bw, w[i].cell); }); for (auto& x : w) V.dirtyCells.push_back(x.cell); if (!w.empty()) { std::sort(V.dirtyCells.begin(), V.dirtyCells.end()); V.dirtyCells.erase(std::unique(V.dirtyCells.begin(), V.dirtyCells.end()), V.dirtyCells.end()); g_drawn = s; } else if (g_drawn.d.size() != s.d.size()) g_drawn = s;
}
