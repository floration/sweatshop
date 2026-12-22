// draw.h - turns shapes and text into one list of quads. Coordinates are logical pixels, scaled up by a whole number on
// big screens. Text is Chopin Light: every letter is drawn 8 times too big once at the start, averaged down into an atlas for
// each screen scale (at a few positions between two pixels, so the spacing stays even), and copied from there.
#pragma once
#include "render.h"

static const u8 FONT_TTF[] = {
#include "font_chopin.inc"
};

struct Rc { float x, y, w, h; };
struct GBox { short x, y, w, h, ox, oy; };                 // where a letter is in the atlas, and where it goes from the pen on the baseline
struct Baked { int phases; GBox b[4][95]; };

struct Draw {
    enum { SIZES = 2, SCALES = 4, AW = 2048 };
    std::vector<QV> v; float s; int capH; bool fontOk;
    std::vector<u8> atlas; int atlasH; Baked bake[SIZES][SCALES]; float em[SIZES], cap[SIZES], adv[95], kern[95][95];

    void quad(const float px[4], const float py[4], float u, float w, Col c, Col d, float t, float p1, float p2, float p3) {
        static const int I[6] = { 0, 1, 2, 0, 2, 3 }; static const float U[4] = { -1, 1, 1, -1 }, V[4] = { -1, -1, 1, 1 };
        for (int k = 0; k < 6; k++) { int i = I[k]; QV q = { px[i] * s, py[i] * s, U[i] * u, V[i] * w, c.r, c.g, c.b, c.a, d.r, d.g, d.b, d.a, t, p1, p2, p3 }; v.push_back(q); }
    }
    void box4(float x0, float y0, float x1, float y1, float u, float w, Col c, Col d, float t, float p1 = 0, float p2 = 0, float p3 = 0) { float px[4] = { x0, x1, x1, x0 }, py[4] = { y0, y0, y1, y1 }; quad(px, py, u, w, c, d, t, p1, p2, p3); }
    void rect(float x, float y, float w, float h, Col c) { box4(x, y, x + w, y + h, 1, 1, c, c, 0); }
    void disc(float x, float y, float r, Col c) { if (r < 0.2f) return; float e = r + 1; box4(x - e, y - e, x + e, y + e, e / r, e / r, c, c, 2); }
    void glow(float x, float y, float r, Col c) { box4(x - r, y - r, x + r, y + r, 1, 1, c, c, 4); }
    void discShadow(float x, float y, float r, float blur, Col c) { const float e = r + blur; box4(x - e, y - e, x + e, y + e, 1, 1, c, c, 5, tmax(0.0f, r - blur * 0.5f) / e); }
    // a ring, or a slice of one. Angles are clock angles in radians
    void arc(float x, float y, float r0, float r1, float a, float sweep, Col c, bool fade = false) { if (r1 < 0.5f) return; float e = r1 + 1; box4(x - e, y - e, x + e, y + e, e / r1, e / r1, c, c, fade ? 6.0f : 3.0f, clampf(r0 / r1, 0, 1), a, sweep); }
    void ring(float x, float y, float r, float w, Col c) { arc(x, y, r - w * 0.5f, r + w * 0.5f, 0, TAU, c); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) {
        float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy); if (L < 0.01f) return; dx /= L; dy /= L; float hx = L * 0.5f + w * 0.5f, hy = w * 0.5f, ex = hx + 1, ey = hy + 1, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        float px[4], py[4]; static const float U[4] = { -1, 1, 1, -1 }, V[4] = { -1, -1, 1, 1 }; for (int i = 0; i < 4; i++) { px[i] = cx + dx * ex * U[i] - dy * ey * V[i]; py[i] = cy + dy * ex * U[i] + dx * ey * V[i]; }
        quad(px, py, ex / hx, ey / hy, c, c, 8, hy * s, hx * s, hy * s);
    }
    void panel(float x, float y, float w, float h, float r, Col c, Col edge) { float hx = w / 2, hy = h / 2, ex = hx + 1, ey = hy + 1; box4(x - 1, y - 1, x + w + 1, y + h + 1, ex / hx, ey / hy, c, edge, 10, r * s, hx * s, hy * s); }
    // a soft shadow for something floating: a stack of faint, growing boxes
    void shadow(float x, float y, float w, float h, float r) { for (int i = 1; i <= 6; i++) { Col c = C(0.23f, 0.19f, 0.12f, 0.022f); panel(x - i, y - i + 3, w + 2 * i, h + 2 * i, r + i, c, alpha(c, 0)); } }
    void dots(float x, float y, float w, float h, float step, float ox, float oy, Col dot, Col bg) { box4(x, y, x + w, y + h, 1, 1, dot, bg, 13, step * s, ox * s, oy * s); }

    // Names are stored in capitals all over (they are also what song files refer to). On screen "SNARE ACCENT" reads Snare Accent;
    // abbreviations stay as they are, and so does any text that starts with \1 (names somebody typed)
    static const char* cased(const char* t) {
        static char buf[8][256]; static int at; if (*t == 1) return t + 1; char* o = buf[at = (at + 1) & 7]; int n = 0; static const char* KEEP[] = { "LP", "HP", "BPM", "FX", "WAV", "FM", "AM" };
        auto letter = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '\''; };
        while (*t && n < 255) {
            if (!letter(*t)) { o[n++] = *t++; continue; } int len = 0, caps = 0; while (letter(t[len])) { caps += t[len] >= 'a'; len++; }
            bool keep = caps || len < 2; for (const char* k : KEEP) keep |= (int)strlen(k) == len && !strncmp(k, t, len); if (len == 1 && *t == 'S' && n >= 3 && !strncmp(o + n - 3, "808", 3)) { o[n++] = 's'; t++; continue; }
            const bool tail = n && o[n - 1] >= '0' && o[n - 1] <= '9'; for (int i = 0; i < len && n < 255; i++) o[n++] = !keep && (i || tail) && t[i] >= 'A' && t[i] <= 'Z' ? (char)(t[i] + 32) : t[i]; t += len;
        }
        o[n] = 0; return o;
    }
    float run(const char* t, int z) const { float w = 0; int was = -1; for (; *t; t++) { int c = (u8)*t - 32; if (c < 0 || c >= 95) continue; w += (adv[c] + (was >= 0 ? kern[was][c] : 0)) * em[z] + (was >= 0 ? space(z) : 0); was = c; } return w; }
    static float space(int z) { return z ? 0.4f : 0.2f; }
    int textW(const char* t, int z = 0) const { return (int)ceilf(run(cased(t), z)); }
    // y is the top of a capital letter; al: 0 left, 1 center, 2 right; z: 0 the normal size, 1 the big one
    void text(float x, float y, const char* t, Col c, int al = 0, int z = 0) {
        t = cased(t); if (al) x -= run(t, z) * (al == 1 ? 0.5f : 1.0f); const int k = clampi((int)s, 1, SCALES) - 1; const Baked& B = bake[z][k]; const float m = s / (k + 1), base = floorf((y + cap[z]) * s + 0.5f); int was = -1;
        for (; *t; t++) {
            const int g = (u8)*t - 32; if (g < 0 || g >= 95) continue; if (was >= 0) x += kern[was][g] * em[z] + space(z); was = g; const float at = floorf(x * s * B.phases + 0.5f) / B.phases, px = floorf(at); const GBox& b = B.b[clampi((int)((at - px) * B.phases + 0.5f), 0, B.phases - 1)][g]; x += adv[g] * em[z]; if (!b.w) continue;
            const float x0 = px + b.ox * m, y0 = base + b.oy * m, X[4] = { x0, x0 + b.w * m, x0 + b.w * m, x0 }, Y[4] = { y0, y0, y0 + b.h * m, y0 + b.h * m }, U[4] = { (float)b.x, (float)b.x + b.w, (float)b.x + b.w, (float)b.x }, V[4] = { (float)b.y, (float)b.y, (float)b.y + b.h, (float)b.y + b.h };
            static const int I[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : I) { QV q = { X[i], Y[i], U[i], V[i], c.r, c.g, c.b, c.a, 0, 0, 0, 0, 20, 0, 0, 0 }; v.push_back(q); }
        }
    }
    std::string fit(const char* t, float w) const { std::string q = t; while (!q.empty() && textW(q.c_str()) > w) q.pop_back(); while (!q.empty() && q.back() == ' ') q.pop_back(); return q; }

    void initFont() {
        s = 1; capH = 9; fontOk = false; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF; if (N < 12) fatal("The font is missing from this build.");
        auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); };
        wchar_t face[64] = {}; for (u32 i = 0; i < b16(4); i++) {
            size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4); int best = 0;
            for (u32 k = 0; k < cnt; k++) {
                size_t e = t + 6 + 12 * k; u32 plat = b16(e), ln = b16(e + 8); if (b16(e + 6) != 1) continue; size_t a = t + so + b16(e + 10); if (a + ln > N) continue; int m = 0;
                if (plat == 3 || plat == 0) { for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)b16(a + q); face[m] = 0; best = 2; }
                else if (plat == 1 && best < 1) { for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[a + q]; face[m] = 0; best = 1; }
            }
        }
        DWORD nf = 0; AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf); HDC dc = CreateCompatibleDC(0); const MAT2 same = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } };
        auto make = [&](int h) { return CreateFontW(-h, 0, 0, 0, FW_DONTCARE, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); };
        const float BIG = 2000; HFONT f = make((int)BIG); if (!f || !dc) fatal("Could not draw the font."); HGDIOBJ of = SelectObject(dc, f); wchar_t got[64] = {}; GetTextFaceW(dc, 64, got); fontOk = face[0] && !_wcsicmp(got, face); GLYPHMETRICS gm;
        float tall = 0.7f; if (GetGlyphOutlineW(dc, 'H', GGO_METRICS, &gm, 0, 0, &same) != GDI_ERROR) tall = gm.gmBlackBoxY / BIG; for (int c = 0; c < 95; c++) { adv[c] = 0.3f; if (GetGlyphOutlineW(dc, c + 32, GGO_METRICS, &gm, 0, 0, &same) != GDI_ERROR) adv[c] = gm.gmCellIncX / BIG; }
        memset(kern, 0, sizeof kern); { DWORD n = GetKerningPairsW(dc, 0, 0); std::vector<KERNINGPAIR> kp(n + 1); n = GetKerningPairsW(dc, n, kp.data()); for (DWORD i = 0; i < n; i++) { int a = kp[i].wFirst - 32, b = kp[i].wSecond - 32; if (a >= 0 && a < 95 && b >= 0 && b < 95) kern[a][b] = kp[i].iKernAmount / BIG; } }
        SelectObject(dc, of); DeleteObject(f); cap[0] = (float)capH; cap[1] = 17; for (int z = 0; z < SIZES; z++) em[z] = cap[z] / tall;
        const int SS = 8; int penX = 1, penY = 1, row = 0; atlas.clear(); std::vector<u8> bits; std::vector<int> cov;
        for (int z = 0; z < SIZES; z++) for (int k = 0; k < SCALES; k++) {
            // thin strokes wash out when they're less than a pixel wide, so the small sizes get a hair more weight
            Baked& B = bake[z][k]; B.phases = z ? 1 : k ? 2 : 4; const int fat = z ? 0 : 3 - k; const float dark = z ? 0.9f : 0.72f + 0.05f * k; f = make((int)lroundf(em[z] * (k + 1) * SS)); of = SelectObject(dc, f);
            for (int c = 0; c < 95; c++) {
                for (int p = 0; p < 4; p++) B.b[p][c] = GBox{}; DWORD sz = GetGlyphOutlineW(dc, c + 32, GGO_BITMAP, &gm, 0, 0, &same); if (sz == GDI_ERROR || !sz) continue; bits.assign(sz, 0); if (GetGlyphOutlineW(dc, c + 32, GGO_BITMAP, &gm, sz, bits.data(), &same) == GDI_ERROR) continue;
                const int bw = gm.gmBlackBoxX, bh = gm.gmBlackBoxY, pitch = (bw + 31) / 32 * 4; if ((size_t)pitch * bh > bits.size()) continue;
                for (int p = 0; p < B.phases; p++) {
                    const int X0 = gm.gmptGlyphOrigin.x + p * SS / B.phases, Y0 = -gm.gmptGlyphOrigin.y, x0 = (int)floorf((float)X0 / SS), y0 = (int)floorf((float)Y0 / SS), x1 = (int)ceilf((float)(X0 + bw + fat) / SS), y1 = (int)ceilf((float)(Y0 + bh) / SS), w = x1 - x0, h = y1 - y0; cov.assign((size_t)w * h, 0);
                    for (int y = 0; y < bh; y++) { int left = 0; for (int x = 0; x < bw + fat; x++) { if (x < bw && (bits[y * pitch + x / 8] >> (7 - x % 8) & 1)) left = fat + 1; if (left > 0) { left--; cov[((Y0 + y) - y0 * SS) / SS * w + ((X0 + x) - x0 * SS) / SS]++; } } }
                    if (penX + w + 1 > AW) { penX = 1; penY += row + 1; row = 0; } if (atlas.size() < (size_t)(penY + h + 1) * AW) atlas.resize((size_t)(penY + h + 1) * AW); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) atlas[(size_t)(penY + y) * AW + penX + x] = (u8)lroundf(255 * powf(cov[y * w + x] / (float)(SS * SS), dark));
                    B.b[p][c] = GBox{ (short)penX, (short)penY, (short)w, (short)h, (short)x0, (short)y0 }; penX += w + 1; row = tmax(row, h);
                }
            }
            SelectObject(dc, of); DeleteObject(f);
        }
        atlasH = (int)(atlas.size() / AW); DeleteDC(dc);
    }
};
