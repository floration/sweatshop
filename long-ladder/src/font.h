// font.h - OPERAND's letters: Warroom (titles, capitals only) and Tactician, bold and regular, from ../fonts. The three files sit inside the exe.
// Every letter is drawn once at one size and kept as distances to its outline, so it can be shown sharp at any size.
#pragma once
#include <windows.h>
#include "base.h"

struct Font {
    static const int AW = 2048, AH = 2048, RNG = 7; struct G { short x, y, w, h; float ox, oy, adv; }; G g[3][96]; float cap[3] = { 1, 1, 1 }; std::vector<u8> px; std::string wrong;
    static int faceOf(float sz) { return sz >= 30 ? 0 : sz >= 17 ? 1 : 2; }
    static int up(int face, char c) { int q = (u8)c; if (face == 0 && q >= 'a' && q <= 'z') q -= 32; return q < 32 || q > 126 ? '?' - 32 : q - 32; }
    static bool nameOf(const u8* d, u32 n, char* out) {   // the font's full name, out of its name table
        auto s = [&](u32 o) { return o + 1 < n ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; u32 k = s(4), at = 0; for (u32 i = 0; i < k; i++) if (!memcmp(d + 12 + i * 16, "name", 4)) at = s(12 + i * 16 + 8) << 16 | s(12 + i * 16 + 10); if (!at) return false;
        u32 m = s(at + 2), str = at + s(at + 4); for (u32 want : { 4u, 1u }) for (u32 i = 0; i < m; i++) { u32 r = at + 6 + i * 12; if (s(r) != 3 || s(r + 6) != want) continue; u32 l = tmin(s(r + 8) / 2, 31u), o = str + s(r + 10); if (o + l * 2 > n) continue; for (u32 c = 0; c < l; c++) out[c] = (char)d[o + c * 2 + 1]; out[l] = 0; return true; } return false;
    }
    // squared distance to the nearest zero, one line at a time
    static void edt(float* f, int off, int st, int n, std::vector<float>& a, std::vector<int>& v, std::vector<float>& z) {
        for (int i = 0; i < n; i++) a[i] = f[off + i * st]; int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
        for (int q = 1; q < n; q++) { float s; for (;;) { int r = v[k]; s = ((a[q] + (float)q * q) - (a[r] + (float)r * r)) / (2.0f * (q - r)); if (s <= z[k] && k > 0) k--; else break; } k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f; }
        k = 0; for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; int r = v[k]; f[off + q * st] = a[r] + (float)(q - r) * (q - r); }
    }
    void bake() {
        px.assign((size_t)AW * AH, 0); memset(g, 0, sizeof g); int x = 0, y = 0, row = 0; static const int EM[3] = { 132, 76, 76 }; HDC dc = CreateCompatibleDC(0);
        for (int s = 0; s < 3; s++) {
            HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(101 + s), MAKEINTRESOURCEA(10)); char face[64] = "Arial"; if (!r) { wrong = "a font is missing from the exe"; continue; } DWORD n = SizeofResource(0, r), got = 0; void* p = LockResource(LoadResource(0, r)); AddFontMemResourceEx(p, n, 0, &got); if (!got || !nameOf((const u8*)p, n, face)) wrong = "a font in the exe could not be read";
            HFONT f = CreateFontA(-EM[s], 0, 0, 0, FW_DONTCARE, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, face); HGDIOBJ old = SelectObject(dc, f); char real[64] = ""; GetTextFaceA(dc, 64, real); LOG("font: %s (%s)", face, real);
            for (int c = 32; c < 127; c++) {
                GLYPHMETRICS m; MAT2 id = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } }; DWORD k = GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &m, 0, 0, &id); if (k == GDI_ERROR) continue; G& q = g[s][c - 32]; q.adv = (float)m.gmCellIncX; if (!k) continue; std::vector<u8> b(k); GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &m, k, b.data(), &id);
                int w = m.gmBlackBoxX, h = m.gmBlackBoxY, st = (w + 3) & ~3, W = w + 2 * RNG, H = h + 2 * RNG; if (x + W > AW) { x = 0; y += row; row = 0; } if (y + H > AH) { wrong = "the sheet of letters is full"; break; } if (c == 'H') cap[s] = (float)m.gmptGlyphOrigin.y;
                std::vector<float> o((size_t)W * H, 1e10f), in((size_t)W * H, 0.0f); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { float a = tmin(1.0f, b[(size_t)j * st + i] / 64.0f); size_t t = (size_t)(j + RNG) * W + i + RNG; o[t] = a >= 1 ? 0 : a <= 0 ? 1e10f : tmax(0.0f, .5f - a) * tmax(0.0f, .5f - a); in[t] = a >= 1 ? 1e10f : tmax(0.0f, a - .5f) * tmax(0.0f, a - .5f); }
                int N = tmax(W, H) + 2; std::vector<float> A(N), Z(N + 1); std::vector<int> v(N); for (auto* f2 : { &o, &in }) { for (int i = 0; i < W; i++) edt(f2->data(), i, W, H, A, v, Z); for (int j = 0; j < H; j++) edt(f2->data(), j * W, 1, W, A, v, Z); }
                for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { size_t t = (size_t)j * W + i; float d = sqrtf(o[t]) - sqrtf(in[t]); px[(size_t)(y + j) * AW + x + i] = (u8)(clampf(.5f - d / (2 * RNG), 0, 1) * 255 + .5f); }
                q.x = (short)x; q.y = (short)y; q.w = (short)W; q.h = (short)H; q.ox = (float)m.gmptGlyphOrigin.x - RNG; q.oy = (float)m.gmptGlyphOrigin.y + RNG; x += W; row = tmax(row, H);
            }
            SelectObject(dc, old); DeleteObject(f);
        }
        DeleteDC(dc);
    }
    float unit(float size, int face) const { return size * .7f / cap[face]; }   // size: capitals are .7 of it
    float width(const char* s, float size, int face = -1) const { if (face < 0) face = faceOf(size); float w = 0; for (; *s; s++) w += g[face][up(face, *s)].adv; return w * unit(size, face); }
};
