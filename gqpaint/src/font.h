#pragma once
// Determination (goochie's font), rasterised from its own TrueType outlines at the 12 px base size with no
// hinting or smoothing, so it comes out the same on every platform. Used for the UI and by the Text tool.
#include "base.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};

struct Glyph { int adv = 0; int w = 0; std::vector<u8> px; };   // px: w x FONT_H, 1 = ink
static const int FONT_PX = 12;
static int FONT_H = 16, FONT_ASC = 12, FONT_CAPTOP = 3, FONT_LINE = 13;
static Glyph g_glyphs[256];
static bool g_fontOk = false;

static bool ttfLoad(const u8* d, size_t N, int px) {
    auto u16_ = [&](size_t o) -> u32 { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
    auto s16_ = [&](size_t o) -> int { return (int)(int16_t)u16_(o); };
    auto u32_ = [&](size_t o) -> u32 { return u16_(o) << 16 | u16_(o + 2); };
    if (N < 64) return false;
    size_t head = 0, maxp = 0, hhea = 0, hmtx = 0, loca = 0, glyf = 0, cmap = 0;
    u32 nt = u16_(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N) break; size_t o = u32_(r + 8);
        if (!memcmp(d + r, "head", 4)) head = o; else if (!memcmp(d + r, "maxp", 4)) maxp = o; else if (!memcmp(d + r, "hhea", 4)) hhea = o;
        else if (!memcmp(d + r, "hmtx", 4)) hmtx = o; else if (!memcmp(d + r, "loca", 4)) loca = o; else if (!memcmp(d + r, "glyf", 4)) glyf = o; else if (!memcmp(d + r, "cmap", 4)) cmap = o;
    }
    if (!head || !maxp || !hhea || !hmtx || !loca || !glyf || !cmap) return false;
    int upem = (int)u16_(head + 18), longLoca = s16_(head + 50), ng = (int)u16_(maxp + 4), nhm = (int)u16_(hhea + 34), asc = s16_(hhea + 4), desc = s16_(hhea + 6);
    size_t sub = 0; u32 ncm = u16_(cmap + 2);
    for (u32 i = 0; i < ncm; i++) { u32 pl = u16_(cmap + 4 + 8 * i), en = u16_(cmap + 6 + 8 * i); size_t o = cmap + u32_(cmap + 8 + 8 * i); if (u16_(o) == 4 && (pl == 0 || (pl == 3 && en == 1))) sub = o; }
    if (!sub || upem <= 0) return false;
    auto gidOf = [&](u32 ch) -> int {
        u32 sc = u16_(sub + 6) / 2; size_t ends = sub + 14, starts = ends + 2 * sc + 2, deltas = starts + 2 * sc, ros = deltas + 2 * sc;
        for (u32 s = 0; s < sc; s++) {
            if (ch > u16_(ends + 2 * s)) continue; u32 st = u16_(starts + 2 * s); if (ch < st) return 0;
            u32 ro = u16_(ros + 2 * s); if (!ro) return (int)((ch + u16_(deltas + 2 * s)) & 0xffff);
            u32 g = u16_(ros + 2 * s + ro + 2 * (ch - st)); return g ? (int)((g + u16_(deltas + 2 * s)) & 0xffff) : 0;
        }
        return 0;
    };
    auto glyphAt = [&](int g, size_t& len) -> size_t {
        if (g < 0 || g >= ng) { len = 0; return 0; }
        size_t a = longLoca ? u32_(loca + 4 * g) : u16_(loca + 2 * g) * 2u, b = longLoca ? u32_(loca + 4 * g + 4) : u16_(loca + 2 * g + 2) * 2u;
        len = b > a ? b - a : 0; return glyf + a;
    };
    struct Ed { float x0, y0, x1, y1; };
    std::function<void(int, int, int, std::vector<Ed>&, int)> outline = [&](int g, int dx, int dy, std::vector<Ed>& E, int depth) {
        size_t len; size_t o = glyphAt(g, len); if (!len || depth > 4 || o + 10 > N) return;
        int nc = s16_(o);
        if (nc < 0) {
            size_t p = o + 10; u32 fl;
            do {
                fl = u16_(p); int cg = (int)u16_(p + 2); p += 4; int ax, ay;
                if (fl & 1) { ax = s16_(p); ay = s16_(p + 2); p += 4; } else { ax = (int8_t)d[p]; ay = (int8_t)d[p + 1]; p += 2; }
                if (fl & 8) p += 2; else if (fl & 0x40) p += 4; else if (fl & 0x80) p += 8;
                outline(cg, dx + ((fl & 2) ? ax : 0), dy + ((fl & 2) ? ay : 0), E, depth + 1);
            } while ((fl & 0x20) && p < N);
            return;
        }
        std::vector<int> endPt(nc); for (int i = 0; i < nc; i++) endPt[i] = (int)u16_(o + 10 + 2 * i);
        int np = nc ? endPt[nc - 1] + 1 : 0; size_t p = o + 10 + 2 * nc; p += 2 + u16_(p);
        std::vector<u8> fl(np); for (int i = 0; i < np && p < N;) { u8 f = d[p++]; fl[i++] = f; if (f & 8) { int rep = d[p++]; while (rep-- && i < np) fl[i++] = f; } }
        std::vector<int> X(np), Y(np); int v = 0;
        for (int i = 0; i < np; i++) { if (fl[i] & 2) { int b = d[p++]; v += (fl[i] & 16) ? b : -b; } else if (!(fl[i] & 16)) { v += s16_(p); p += 2; } X[i] = v + dx; }
        v = 0;
        for (int i = 0; i < np; i++) { if (fl[i] & 4) { int b = d[p++]; v += (fl[i] & 32) ? b : -b; } else if (!(fl[i] & 32)) { v += s16_(p); p += 2; } Y[i] = v + dy; }
        int s = 0;
        for (int c = 0; c < nc; c++) {
            int e = endPt[c], n = e - s + 1; if (n < 2) { s = e + 1; continue; }
            std::vector<float> px_, py_; std::vector<bool> on;
            for (int k = 0; k < n; k++) {
                int i = s + k, j = s + (k + 1) % n; px_.push_back((float)X[i]); py_.push_back((float)Y[i]); on.push_back(fl[i] & 1);
                if (!(fl[i] & 1) && !(fl[j] & 1)) { px_.push_back((X[i] + X[j]) * .5f); py_.push_back((Y[i] + Y[j]) * .5f); on.push_back(true); }
            }
            int m = (int)px_.size(), st0 = 0; while (st0 < m && !on[st0]) st0++; if (st0 == m) { s = e + 1; continue; }
            float cx = px_[st0], cy = py_[st0];
            for (int k = 1; k <= m; k++) {
                int i = (st0 + k) % m;
                if (on[i]) { E.push_back({ cx, cy, px_[i], py_[i] }); cx = px_[i]; cy = py_[i]; continue; }
                int j = (i + 1) % m; float qx = px_[i], qy = py_[i], ex = px_[j], ey = py_[j];
                for (int t = 1; t <= 6; t++) { float u = t / 6.f, a = (1 - u) * (1 - u), b = 2 * u * (1 - u), cc = u * u; float nx = a * cx + b * qx + cc * ex, ny = a * cy + b * qy + cc * ey; E.push_back({ cx, cy, nx, ny }); cx = nx; cy = ny; }
                k++;
            }
            s = e + 1;
        }
    };
    float sc = (float)px / upem;
    FONT_ASC = (int)ceilf(asc * sc - 0.01f);
    FONT_H = FONT_ASC + (int)ceilf(-desc * sc - 0.01f); FONT_H = tclamp(FONT_H, px, px * 2);
    for (int ch = 32; ch < 256; ch++) {
        int g = gidOf((u32)ch); if (!g && ch != 32) continue;
        std::vector<Ed> E; outline(g, 0, 0, E, 0);
        int adv = (int)lroundf(u16_(hmtx + 4 * (g < nhm ? g : nhm - 1)) * sc);
        Glyph& G = g_glyphs[ch]; G.w = tmax(adv, 1) + 2; G.px.assign((size_t)G.w * FONT_H, 0); int right = 0;
        for (int r = 0; r < FONT_H; r++) {
            float sy = (FONT_ASC - r - .5f) / sc;
            for (int i = 0; i < G.w; i++) {
                float sx = (i + .5f) / sc; int wnd = 0;
                for (auto& e : E) {
                    if ((e.y0 <= sy) == (e.y1 <= sy)) continue;
                    float t = (sy - e.y0) / (e.y1 - e.y0), xx = e.x0 + t * (e.x1 - e.x0);
                    if (xx > sx) wnd += e.y1 > e.y0 ? 1 : -1;
                }
                if (wnd) { G.px[(size_t)r * G.w + i] = 1; right = tmax(right, i + 1); }
            }
        }
        G.adv = tmax(adv, right + (ch == 32 ? 0 : 1));
        if (ch == 32) G.adv = tmax(adv, px / 3);
    }
    // cap top: first row with ink in 'H'
    FONT_CAPTOP = 0;
    for (int r = 0; r < FONT_H; r++) { bool any = false; for (int i = 0; i < g_glyphs['H'].w; i++) if (g_glyphs['H'].px[(size_t)r * g_glyphs['H'].w + i]) any = true; if (any) { FONT_CAPTOP = r; break; } }
    FONT_LINE = px + 1;
    LOG("font: upem %d asc %d desc %d -> ascent %d px, height %d, cap top %d, adv H %d i %d", upem, asc, desc, FONT_ASC, FONT_H, FONT_CAPTOP, g_glyphs['H'].adv, g_glyphs['i'].adv);
    return g_glyphs['H'].adv > 0;
}

// a tiny built-in fallback (only used if the TTF somehow fails): 3x5 boxes
static void fontFallback() {
    FONT_H = 12; FONT_ASC = 10; FONT_CAPTOP = 3; FONT_LINE = 13;
    for (int ch = 32; ch < 127; ch++) { Glyph& G = g_glyphs[ch]; G.w = 6; G.adv = ch == 32 ? 4 : 6; G.px.assign(6 * 12, 0); if (ch != 32) for (int r = 3; r < 10; r++) for (int i = 0; i < 4; i++) if (r == 3 || r == 9 || i == 0 || i == 3) G.px[r * 6 + i] = 1; }
}
static void fontInit() {
    g_fontOk = ttfLoad(FONT_TTF, sizeof FONT_TTF, FONT_PX);
    if (!g_fontOk) fontFallback();
}
static inline const Glyph& glyphOf(u32 c) { if (c > 255 || g_glyphs[c].adv == 0) c = '?'; return g_glyphs[c]; }
// UTF-8 decode one code point
static u32 utf8Next(const std::string& s, size_t& i) {
    u8 c = (u8)s[i++]; if (c < 0x80) return c;
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; u32 cp = c & (0x3F >> n);
    while (n-- && i < s.size()) cp = cp << 6 | ((u8)s[i++] & 63);
    return cp;
}
static void utf8Append(std::string& s, u32 cp) {
    if (cp < 0x80) s += (char)cp;
    else if (cp < 0x800) { s += (char)(0xC0 | cp >> 6); s += (char)(0x80 | (cp & 63)); }
    else if (cp < 0x10000) { s += (char)(0xE0 | cp >> 12); s += (char)(0x80 | (cp >> 6 & 63)); s += (char)(0x80 | (cp & 63)); }
    else { s += (char)(0xF0 | cp >> 18); s += (char)(0x80 | (cp >> 12 & 63)); s += (char)(0x80 | (cp >> 6 & 63)); s += (char)(0x80 | (cp & 63)); }
}
static int textWidth(const std::string& s, int scale = 1) {
    int w = 0, best = 0; size_t i = 0;
    while (i < s.size()) { u32 c = utf8Next(s, i); if (c == '\n') { best = tmax(best, w); w = 0; continue; } w += glyphOf(c).adv * scale; }
    return tmax(best, w);
}
