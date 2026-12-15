#pragma once
// The UI font is W95font (goochie's pick, see otfLoad below). Determination (the earlier UI font) is still here:
// it's the Text tool's built-in font, and the UI's fallback, rasterised from its TrueType outlines at 12 px.
#include "base.h"
#include <map>
#include <numeric>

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
    (void)desc;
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

// ---- goochie: the UI font is W95font (regular, and bold for title bars), OpenType with CFF outlines ----
static const u8 FONT_W95[] = {
#include "font_w95.inc"
};
static const u8 FONT_W95B[] = {
#include "font_w95bold.inc"
};
static Glyph g_glyphsBold[256];
static bool g_bold = false;        // draw / measure text with the bold set (title bars)
static int CAP_H = 9;              // height of a capital, from the font
// Read an OpenType font with CFF (Type 2 charstring) outlines. It's a pixel font: the size is the one where each of
// its design pixels is one screen pixel (found from its outlines' grid), sampled at pixel centres, so no AA.
// Each glyph is trimmed to its ink with exactly 1 px after it.
static bool otfLoad(const u8* d, size_t N, Glyph* out, bool setMetrics) {
    auto u8_ = [&](size_t o) -> u32 { return o < N ? d[o] : 0u; };
    auto u16_ = [&](size_t o) -> u32 { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
    auto s16_ = [&](size_t o) -> int { return (int)(int16_t)u16_(o); };
    auto u32_ = [&](size_t o) -> u32 { return u16_(o) << 16 | u16_(o + 2); };
    if (N < 64 || memcmp(d, "OTTO", 4)) return false;
    size_t head = 0, hhea = 0, hmtx = 0, cmap = 0, cff = 0;
    for (u32 i = 0, nt = u16_(4); i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N) break; size_t o = u32_(r + 8);
        if (!memcmp(d + r, "head", 4)) head = o; else if (!memcmp(d + r, "hhea", 4)) hhea = o; else if (!memcmp(d + r, "hmtx", 4)) hmtx = o;
        else if (!memcmp(d + r, "cmap", 4)) cmap = o; else if (!memcmp(d + r, "CFF ", 4)) cff = o;
    }
    if (!head || !hhea || !hmtx || !cmap || !cff) return false;
    int upem = (int)u16_(head + 18), nhm = (int)u16_(hhea + 34), asc = s16_(hhea + 4), desc = s16_(hhea + 6);
    size_t sub = 0;
    for (u32 i = 0, ncm = u16_(cmap + 2); i < ncm; i++) { u32 pl = u16_(cmap + 4 + 8 * i), en = u16_(cmap + 6 + 8 * i); size_t o = cmap + u32_(cmap + 8 + 8 * i); if (u16_(o) == 4 && (pl == 0 || (pl == 3 && en == 1))) sub = o; }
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
    // CFF INDEX: count, offSize, offsets (1-based), data
    struct Idx { int count = 0; size_t offs = 0, data = 0, end = 0; int osz = 1; };
    auto offAt = [&](size_t p, int sz) -> size_t { size_t v = 0; for (int k = 0; k < sz; k++) v = v << 8 | u8_(p + k); return v; };
    auto readIdx = [&](size_t o) -> Idx {
        Idx x; x.count = (int)u16_(o); if (!x.count) { x.end = o + 2; return x; }
        x.osz = (int)u8_(o + 2); x.offs = o + 3; x.data = o + 3 + (size_t)(x.count + 1) * x.osz - 1; x.end = x.data + offAt(x.offs + (size_t)x.count * x.osz, x.osz); return x;
    };
    auto item = [&](const Idx& x, int i, size_t& len) -> size_t {
        if (i < 0 || i >= x.count) { len = 0; return 0; }
        size_t a = offAt(x.offs + (size_t)i * x.osz, x.osz), b = offAt(x.offs + (size_t)(i + 1) * x.osz, x.osz); len = b > a ? b - a : 0; return x.data + a;
    };
    // a DICT: operator -> its operands
    auto readDict = [&](size_t p, size_t e, std::map<int, std::vector<double>>& D) {
        std::vector<double> st;
        while (p < e && p < N) {
            u32 b = d[p++];
            if (b <= 21) { int op = (int)b; if (b == 12) op = 1200 + (int)u8_(p++); D[op] = st; st.clear(); }
            else if (b == 28) { st.push_back((int16_t)u16_(p)); p += 2; }
            else if (b == 29) { st.push_back((int32_t)u32_(p)); p += 4; }
            else if (b == 30) { bool done = false; while (!done && p < e) { u32 v = d[p++]; if ((v & 15) == 15 || (v >> 4) == 15) done = true; } st.push_back(0); }   // reals: not needed here
            else if (b >= 32 && b <= 246) st.push_back((int)b - 139);
            else if (b >= 247 && b <= 250) { st.push_back(((int)b - 247) * 256 + (int)u8_(p) + 108); p++; }
            else if (b >= 251 && b <= 254) { st.push_back(-((int)b - 251) * 256 - (int)u8_(p) - 108); p++; }
            else p++;
        }
    };
    size_t hdr = u8_(cff + 2);
    Idx names = readIdx(cff + hdr), tops = readIdx(names.end), strs = readIdx(tops.end), gsubrs = readIdx(strs.end);
    size_t tl; size_t tp = item(tops, 0, tl); if (!tl) return false;
    std::map<int, std::vector<double>> top; readDict(tp, tp + tl, top);
    if (!top.count(17) || top[17].empty()) return false;
    Idx chars = readIdx(cff + (size_t)top[17][0]);
    Idx lsubrs; bool haveL = false;
    if (top.count(18) && top[18].size() >= 2) {
        size_t psz = (size_t)top[18][0], po = cff + (size_t)top[18][1];
        std::map<int, std::vector<double>> pd; readDict(po, po + psz, pd);
        if (pd.count(19) && !pd[19].empty()) { lsubrs = readIdx(po + (size_t)pd[19][0]); haveL = true; }
    }
    auto bias = [](int n) { return n < 1240 ? 107 : n < 33900 ? 1131 : 32768; };
    struct Ed { float x0, y0, x1, y1; };
    // run one glyph's charstring into edges (font units, y up)
    auto outlineOf = [&](int g, std::vector<Ed>& E) {
        float st[64]; int sp = 0, stems = 0; float x = 0, y = 0, sx0 = 0, sy0 = 0; bool open = false, ended = false;
        auto close = [&]() { if (open && (x != sx0 || y != sy0)) E.push_back({ x, y, sx0, sy0 }); open = false; };
        auto moveTo = [&](float nx, float ny) { close(); x = nx; y = ny; sx0 = x; sy0 = y; open = true; };
        auto lineTo = [&](float nx, float ny) { E.push_back({ x, y, nx, ny }); x = nx; y = ny; };
        auto curve = [&](float a, float b, float c, float e, float f, float h) {
            float x1 = x + a, y1 = y + b, x2 = x1 + c, y2 = y1 + e, x3 = x2 + f, y3 = y2 + h, px = x, py = y;
            for (int t = 1; t <= 8; t++) { float u = t / 8.f, v = 1 - u; float nx = v * v * v * x + 3 * v * v * u * x1 + 3 * v * u * u * x2 + u * u * u * x3, ny = v * v * v * y + 3 * v * v * u * y1 + 3 * v * u * u * y2 + u * u * u * y3; E.push_back({ px, py, nx, ny }); px = nx; py = ny; }
            x = x3; y = y3;
        };
        std::function<void(size_t, size_t, int)> run = [&](size_t p, size_t e, int depth) {
            if (depth > 10) return;
            while (p < e && p < N && !ended) {
                u32 b = d[p++];
                if (b == 28) { if (sp < 64) st[sp++] = (float)(int16_t)u16_(p); p += 2; continue; }
                if (b >= 32 && b <= 246) { if (sp < 64) st[sp++] = (float)((int)b - 139); continue; }
                if (b >= 247 && b <= 250) { if (sp < 64) st[sp++] = (float)(((int)b - 247) * 256 + (int)u8_(p) + 108); p++; continue; }
                if (b >= 251 && b <= 254) { if (sp < 64) st[sp++] = (float)(-((int)b - 251) * 256 - (int)u8_(p) - 108); p++; continue; }
                if (b == 255) { if (sp < 64) st[sp++] = (float)(int32_t)u32_(p) / 65536.f; p += 4; continue; }
                int i = 0;
                switch (b) {
                case 1: case 3: case 18: case 23: stems += sp / 2; sp = 0; break;
                case 19: case 20: stems += sp / 2; sp = 0; p += (size_t)(stems + 7) / 8; break;
                case 21: if (sp >= 2) moveTo(x + st[sp - 2], y + st[sp - 1]); sp = 0; break;
                case 22: if (sp >= 1) moveTo(x + st[sp - 1], y); sp = 0; break;
                case 4: if (sp >= 1) moveTo(x, y + st[sp - 1]); sp = 0; break;
                case 5: for (; i + 2 <= sp; i += 2) lineTo(x + st[i], y + st[i + 1]); sp = 0; break;
                case 6: case 7: { bool h = b == 6; for (; i < sp; i++, h = !h) { if (h) lineTo(x + st[i], y); else lineTo(x, y + st[i]); } sp = 0; break; }
                case 8: for (; i + 6 <= sp; i += 6) curve(st[i], st[i + 1], st[i + 2], st[i + 3], st[i + 4], st[i + 5]); sp = 0; break;
                case 24: for (; i + 8 <= sp; i += 6) curve(st[i], st[i + 1], st[i + 2], st[i + 3], st[i + 4], st[i + 5]); if (i + 2 <= sp) lineTo(x + st[i], y + st[i + 1]); sp = 0; break;
                case 25: for (; i + 8 <= sp; i += 2) lineTo(x + st[i], y + st[i + 1]); if (i + 6 <= sp) curve(st[i], st[i + 1], st[i + 2], st[i + 3], st[i + 4], st[i + 5]); sp = 0; break;
                case 26: { float dx1 = (sp & 1) ? st[i++] : 0; for (; i + 4 <= sp; i += 4) { curve(dx1, st[i], st[i + 1], st[i + 2], 0, st[i + 3]); dx1 = 0; } sp = 0; break; }
                case 27: { float dy1 = (sp & 1) ? st[i++] : 0; for (; i + 4 <= sp; i += 4) { curve(st[i], dy1, st[i + 1], st[i + 2], st[i + 3], 0); dy1 = 0; } sp = 0; break; }
                case 30: case 31: {
                    bool vert = b == 30;
                    while (sp - i >= 4) {
                        bool last = sp - i == 5; float ex = last ? st[i + 4] : 0;
                        if (vert) curve(0, st[i], st[i + 1], st[i + 2], st[i + 3], ex); else curve(st[i], 0, st[i + 1], st[i + 2], ex, st[i + 3]);
                        i += last ? 5 : 4; vert = !vert;
                    }
                    sp = 0; break;
                }
                case 10: case 29: {
                    if (sp < 1) break;
                    const Idx& S = b == 10 ? lsubrs : gsubrs; if (b == 10 && !haveL) { sp = 0; break; }
                    int n = (int)st[--sp] + bias(S.count); size_t len; size_t o = item(S, n, len);
                    if (len) run(o, o + len, depth + 1);
                    break;
                }
                case 11: return;
                case 14: close(); ended = true; return;
                case 12: {
                    u32 c = u8_(p++);
                    if (c == 35 && sp >= 12) { curve(st[0], st[1], st[2], st[3], st[4], st[5]); curve(st[6], st[7], st[8], st[9], st[10], st[11]); }
                    else if (c == 34 && sp >= 7) { curve(st[0], 0, st[1], st[2], st[3], 0); curve(st[4], 0, st[5], -st[2], st[6], 0); }
                    else if (c == 36 && sp >= 9) { curve(st[0], st[1], st[2], st[3], st[4], 0); curve(st[5], 0, st[6], st[7], st[8], -(st[1] + st[3] + st[7])); }
                    else if (c == 37 && sp >= 11) {
                        float dx = st[0] + st[2] + st[4] + st[6] + st[8], dy = st[1] + st[3] + st[5] + st[7] + st[9];
                        curve(st[0], st[1], st[2], st[3], st[4], st[5]);
                        if (fabsf(dx) > fabsf(dy)) curve(st[6], st[7], st[8], st[9], st[10], -dy); else curve(st[6], st[7], st[8], st[9], -dx, st[10]);
                    }
                    sp = 0; break;
                }
                default: sp = 0; break;
                }
            }
        };
        size_t len; size_t o = item(chars, g, len); if (len) run(o, o + len, 0);
        close();
    };
    // the design pixel: the grid every straight outline corner sits on, in font units
    // (the shortest straight edge: one pixel; the outlines store it slightly off, e.g. 79.86 or 80.14 for 80)
    float minLen = 1e9f;
    for (const char* s = "HIEnmoxl1T.:i"; *s; s++) {
        std::vector<Ed> E; outlineOf(gidOf((u32)*s), E);
        for (auto& e : E) {
            float L = fabsf(e.x1 - e.x0) < 0.5f ? fabsf(e.y1 - e.y0) : fabsf(e.y1 - e.y0) < 0.5f ? fabsf(e.x1 - e.x0) : 0.f;
            if (L > upem / 200.f) minLen = tmin(minLen, L);
        }
    }
    int step = minLen < 1e8f ? (int)lroundf(minLen) : 0;
    if (step < upem / 64 || step > upem / 4) step = upem / 12;   // not a pixel font after all: 12 px like before
    float sc = 1.f / step;
    int fAsc = (int)ceilf(asc * sc - 0.01f), fH = fAsc + (int)ceilf(-desc * sc - 0.01f); fH = tclamp(fH, 8, 40);
    for (int ch = 32; ch < 256; ch++) {
        int g = gidOf((u32)ch); if (!g && ch != 32) continue;
        std::vector<Ed> E; outlineOf(g, E);
        int adv = (int)lroundf(u16_(hmtx + 4 * (g < nhm ? g : nhm - 1)) * sc);
        int W = tmax(adv, 1) + 4; std::vector<u8> px((size_t)W * fH, 0); int left = W, right = 0;
        for (int r = 0; r < fH; r++) {
            float sy = (fAsc - r - .5f) / sc;
            for (int i = 0; i < W; i++) {
                float sxp = (i - 1 + .5f) / sc; int wnd = 0;   // column i is x = i - 1 (room for a pixel left of the origin)
                for (auto& e : E) { if ((e.y0 <= sy) == (e.y1 <= sy)) continue; float t = (sy - e.y0) / (e.y1 - e.y0), xx = e.x0 + t * (e.x1 - e.x0); if (xx > sxp) wnd += e.y1 > e.y0 ? 1 : -1; }
                if (wnd) { px[(size_t)r * W + i] = 1; left = tmin(left, i); right = tmax(right, i + 1); }
            }
        }
        Glyph& G = out[ch];
        if (ch == 32 || right <= left) { G.w = 1; G.px.assign((size_t)fH, 0); G.adv = tmax(adv, 1); continue; }
        G.w = right - left; G.px.assign((size_t)G.w * fH, 0);
        for (int r = 0; r < fH; r++) for (int i = 0; i < G.w; i++) G.px[(size_t)r * G.w + i] = px[(size_t)r * W + left + i];
        G.adv = G.w + 1;   // goochie: always exactly 1 px between letters
    }
    if (out['H'].adv <= 0) return false;
    // W95font maps no comma or backtick: make them in its style (a 2 px wide tail under the baseline, a 2 px tick)
    auto make = [&](int ch, std::initializer_list<std::pair<int, int>> pts) {
        Glyph& G = out[ch]; G.w = 2; G.px.assign((size_t)2 * fH, 0); G.adv = 3;
        for (auto& p : pts) if (p.first >= 0 && p.first < fH) G.px[(size_t)p.first * 2 + p.second] = 1;
    };
    int base = fAsc - 1, capTop = 0;   // the baseline row (last row of 'H') and the top of the capitals
    for (int r = 0; r < fH; r++) for (int i = 0; i < out['H'].w; i++) if (out['H'].px[(size_t)r * out['H'].w + i]) { if (!capTop) capTop = r; base = r; }
    bool boldish = out['.'].w >= 2;   // the bold set's dot is 2 px wide
    if (!out[','].adv) { if (boldish) make(',', { { base - 1, 0 }, { base - 1, 1 }, { base, 0 }, { base, 1 }, { base + 1, 1 }, { base + 2, 0 } }); else make(',', { { base, 1 }, { base + 1, 1 }, { base + 2, 0 } }); }
    if (!out['`'].adv) make('`', { { capTop, 0 }, { capTop + 1, 1 } });
    if (setMetrics) {
        FONT_ASC = fAsc; FONT_H = fH; FONT_LINE = 13;   // the line height stays what the UI was laid out for
        FONT_CAPTOP = 0;
        for (int r = 0; r < FONT_H; r++) { bool any = false; for (int i = 0; i < out['H'].w; i++) if (out['H'].px[(size_t)r * out['H'].w + i]) any = true; if (any) { FONT_CAPTOP = r; break; } }
        int bot = FONT_CAPTOP; for (int r = 0; r < FONT_H; r++) for (int i = 0; i < out['H'].w; i++) if (out['H'].px[(size_t)r * out['H'].w + i]) bot = r;
        CAP_H = bot - FONT_CAPTOP + 1;
        LOG("font W95: upem %d, design pixel %d units -> %d px em, ascent %d, height %d, cap top %d, cap height %d, adv H %d i %d", upem, step, (int)lroundf(upem * sc), FONT_ASC, FONT_H, FONT_CAPTOP, CAP_H, out['H'].adv, out['i'].adv);
    }
    return true;
}

// a tiny built-in fallback (only used if the fonts somehow fail): 3x5 boxes
static void fontFallback() {
    FONT_H = 12; FONT_ASC = 10; FONT_CAPTOP = 3; FONT_LINE = 13;
    for (int ch = 32; ch < 127; ch++) { Glyph& G = g_glyphs[ch]; G.w = 6; G.adv = ch == 32 ? 4 : 6; G.px.assign(6 * 12, 0); if (ch != 32) for (int r = 3; r < 10; r++) for (int i = 0; i < 4; i++) if (r == 3 || r == 9 || i == 0 || i == 3) G.px[r * 6 + i] = 1; }
}
static void fontInit() {
    g_fontOk = otfLoad(FONT_W95, sizeof FONT_W95, g_glyphs, true);
    if (!g_fontOk) g_fontOk = ttfLoad(FONT_TTF, sizeof FONT_TTF, FONT_PX);   // Determination, as before
    if (!g_fontOk) fontFallback();
    if (!otfLoad(FONT_W95B, sizeof FONT_W95B, g_glyphsBold, false)) for (int i = 0; i < 256; i++) g_glyphsBold[i] = g_glyphs[i];
    for (int i = 0; i < 256; i++) if (g_glyphsBold[i].adv && (int)g_glyphsBold[i].px.size() != g_glyphsBold[i].w * FONT_H) g_glyphsBold[i] = g_glyphs[i];   // must share the row count
    for (int i = 0; i < 256; i++) if (!g_glyphsBold[i].adv && g_glyphs[i].adv) g_glyphsBold[i] = g_glyphs[i];   // the bold cut lacks some (e.g. '_'): use the regular one
}
static inline const Glyph& glyphOf(u32 c) { const Glyph* T = g_bold ? g_glyphsBold : g_glyphs; if (c > 255 || T[c].adv == 0) c = '?'; return T[c]; }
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
