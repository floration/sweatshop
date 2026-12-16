#pragma once
// The Text tool's fonts: any TrueType font installed on the computer (or the built-in Determination), at any pixel
// size, anti-aliased or crisp. Outlines are read straight from the .ttf (glyf / loca / cmap format 4), flattened into
// line segments and filled scanline by scanline with the non-zero rule; anti-aliased glyphs take 4 sub-rows per pixel
// with exact horizontal coverage. Rendered glyphs are cached per font + size + smoothing.
#include "font.h"
#include <map>

struct TEdge { float x0, y0, x1, y1; };
struct TtfFace {
    std::vector<u8> d; bool ok = false;
    size_t head = 0, maxp = 0, hhea = 0, hmtx = 0, loca = 0, glyf = 0, sub = 0;
    int upem = 1000, longLoca = 0, ng = 0, nhm = 0, asc = 800, desc = -200, gap = 0;
    u32 u16_(size_t o) const { return o + 2 <= d.size() ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }
    int s16_(size_t o) const { return (int)(int16_t)u16_(o); }
    u32 u32_(size_t o) const { return u16_(o) << 16 | u16_(o + 2); }
    bool load(const u8* p, size_t n) {
        d.assign(p, p + n); ok = false; size_t N = d.size(); if (N < 64) return false;
        size_t base = !memcmp(&d[0], "ttcf", 4) ? u32_(12) : 0;   // a collection: its first font
        head = maxp = hhea = hmtx = loca = glyf = sub = 0;
        size_t cmap = 0; u32 nt = u16_(base + 4);
        for (u32 i = 0; i < nt; i++) {
            size_t r = base + 12 + 16 * i; if (r + 16 > N) break; size_t o = u32_(r + 8);
            const char* t = (const char*)&d[r];
            if (!memcmp(t, "head", 4)) head = o; else if (!memcmp(t, "maxp", 4)) maxp = o; else if (!memcmp(t, "hhea", 4)) hhea = o;
            else if (!memcmp(t, "hmtx", 4)) hmtx = o; else if (!memcmp(t, "loca", 4)) loca = o; else if (!memcmp(t, "glyf", 4)) glyf = o; else if (!memcmp(t, "cmap", 4)) cmap = o;
        }
        if (!head || !maxp || !hhea || !hmtx || !loca || !glyf || !cmap) return false;
        upem = (int)u16_(head + 18); longLoca = s16_(head + 50); ng = (int)u16_(maxp + 4); nhm = (int)u16_(hhea + 34);
        asc = s16_(hhea + 4); desc = s16_(hhea + 6); gap = s16_(hhea + 8);
        u32 ncm = u16_(cmap + 2);
        for (u32 i = 0; i < ncm; i++) { u32 pl = u16_(cmap + 4 + 8 * i), en = u16_(cmap + 6 + 8 * i); size_t o = cmap + u32_(cmap + 8 + 8 * i); if (u16_(o) == 4 && (pl == 0 || (pl == 3 && (en == 1 || en == 0)))) { sub = o; if (pl == 3 && en == 1) break; } }
        if (!sub || upem <= 0 || nhm <= 0) return false;
        ok = true; return true;
    }
    int gid(u32 ch) const {
        if (ch > 0xFFFF) return 0;
        u32 sc = u16_(sub + 6) / 2; size_t ends = sub + 14, starts = ends + 2 * sc + 2, deltas = starts + 2 * sc, ros = deltas + 2 * sc;
        for (u32 s = 0; s < sc; s++) {
            if (ch > u16_(ends + 2 * s)) continue; u32 st = u16_(starts + 2 * s); if (ch < st) return 0;
            u32 ro = u16_(ros + 2 * s); if (!ro) return (int)((ch + u16_(deltas + 2 * s)) & 0xffff);
            u32 g = u16_(ros + 2 * s + ro + 2 * (ch - st)); return g ? (int)((g + u16_(deltas + 2 * s)) & 0xffff) : 0;
        }
        return 0;
    }
    int advance(int g) const { return (int)u16_(hmtx + 4 * (g < nhm ? g : nhm - 1)); }
    size_t glyphAt(int g, size_t& len) const {
        if (g < 0 || g >= ng) { len = 0; return 0; }
        size_t a = longLoca ? u32_(loca + 4 * g) : u16_(loca + 2 * g) * 2u, b = longLoca ? u32_(loca + 4 * g + 4) : u16_(loca + 2 * g + 2) * 2u;
        len = b > a ? b - a : 0; return glyf + a;
    }
    // the outline in font units (y up), curves cut into 'seg' pieces
    void outline(int g, float dx, float dy, std::vector<TEdge>& E, int depth, int seg) const {
        size_t N = d.size(), len; size_t o = glyphAt(g, len); if (!len || depth > 6 || o + 10 > N) return;
        int nc = s16_(o);
        if (nc < 0) {   // a composite: pieces of other glyphs, moved (scaled pieces are drawn unscaled: rare)
            size_t p = o + 10; u32 fl;
            do {
                fl = u16_(p); int cg = (int)u16_(p + 2); p += 4; int ax, ay;
                if (fl & 1) { ax = s16_(p); ay = s16_(p + 2); p += 4; } else { ax = (int8_t)d[p]; ay = (int8_t)d[p + 1]; p += 2; }
                if (fl & 8) p += 2; else if (fl & 0x40) p += 4; else if (fl & 0x80) p += 8;
                outline(cg, dx + ((fl & 2) ? ax : 0), dy + ((fl & 2) ? ay : 0), E, depth + 1, seg);
            } while ((fl & 0x20) && p + 4 <= N);
            return;
        }
        std::vector<int> endPt(nc); for (int i = 0; i < nc; i++) endPt[i] = (int)u16_(o + 10 + 2 * i);
        int np = nc ? endPt[nc - 1] + 1 : 0; if (np <= 0 || np > 20000) return;
        size_t p = o + 10 + 2 * nc; p += 2 + u16_(p);
        std::vector<u8> fl(np); for (int i = 0; i < np && p < N;) { u8 f = d[p++]; fl[i++] = f; if ((f & 8) && p < N) { int rep = d[p++]; while (rep-- && i < np) fl[i++] = f; } }
        std::vector<int> X(np), Y(np); int v = 0;
        for (int i = 0; i < np && p < N; i++) { if (fl[i] & 2) { int b = d[p++]; v += (fl[i] & 16) ? b : -b; } else if (!(fl[i] & 16)) { v += s16_(p); p += 2; } X[i] = v; }
        v = 0;
        for (int i = 0; i < np && p <= N; i++) { if (fl[i] & 4) { int b = p < N ? d[p++] : 0; v += (fl[i] & 32) ? b : -b; } else if (!(fl[i] & 32)) { v += s16_(p); p += 2; } Y[i] = v; }
        int s = 0;
        for (int c = 0; c < nc; c++) {
            int e = endPt[c], n = e - s + 1; if (n < 2 || e >= np) { s = e + 1; continue; }
            std::vector<float> px_, py_; std::vector<bool> on;
            for (int k = 0; k < n; k++) {
                int i = s + k, j = s + (k + 1) % n; px_.push_back(X[i] + dx); py_.push_back(Y[i] + dy); on.push_back(fl[i] & 1);
                if (!(fl[i] & 1) && !(fl[j] & 1)) { px_.push_back((X[i] + X[j]) * .5f + dx); py_.push_back((Y[i] + Y[j]) * .5f + dy); on.push_back(true); }
            }
            int m = (int)px_.size(), st0 = 0; while (st0 < m && !on[st0]) st0++; if (st0 == m) { s = e + 1; continue; }
            float cx = px_[st0], cy = py_[st0];
            for (int k = 1; k <= m; k++) {
                int i = (st0 + k) % m;
                if (on[i]) { E.push_back({ cx, cy, px_[i], py_[i] }); cx = px_[i]; cy = py_[i]; continue; }
                int j = (i + 1) % m; float qx = px_[i], qy = py_[i], ex = px_[j], ey = py_[j];
                for (int t = 1; t <= seg; t++) { float u = t / (float)seg, a = (1 - u) * (1 - u), b = 2 * u * (1 - u), cc = u * u; float nx = a * cx + b * qx + cc * ex, ny = a * cy + b * qy + cc * ey; E.push_back({ cx, cy, nx, ny }); cx = nx; cy = ny; }
                k++;
            }
            s = e + 1;
        }
    }
};

// a glyph drawn at a size: coverage 0..255 in a w x h box whose top-left is (x0, y0) from the pen on the baseline
struct TGlyph { int x0 = 0, y0 = 0, w = 0, h = 0; float adv = 0; std::vector<u8> cov; };
static void ttfRaster(const TtfFace& F, u32 ch, float px, bool aa, TGlyph& G) {
    G = TGlyph(); if (!F.ok) return;
    int g = F.gid(ch); float sc = px / F.upem;
    G.adv = F.advance(g) * sc;
    std::vector<TEdge> E; F.outline(g, 0, 0, E, 0, tclamp((int)(px / 10), 4, 24)); if (E.empty()) return;
    float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f;
    for (auto& e : E) {   // to pixels, y down from the baseline
        e.x0 *= sc; e.x1 *= sc; e.y0 *= -sc; e.y1 *= -sc;
        mnx = tmin(mnx, tmin(e.x0, e.x1)); mxx = tmax(mxx, tmax(e.x0, e.x1)); mny = tmin(mny, tmin(e.y0, e.y1)); mxy = tmax(mxy, tmax(e.y0, e.y1));
    }
    G.x0 = (int)floorf(mnx); G.y0 = (int)floorf(mny); G.w = (int)ceilf(mxx) - G.x0 + 1; G.h = (int)ceilf(mxy) - G.y0 + 1;
    if (G.w <= 0 || G.h <= 0 || G.w > 4096 || G.h > 4096) { G.w = G.h = 0; return; }
    std::vector<float> acc((size_t)G.w * G.h, 0.f);
    const int sub = aa ? 4 : 1; std::vector<std::pair<float, int>> xs;
    for (int r = 0; r < G.h; r++) for (int s = 0; s < sub; s++) {
        float yc = G.y0 + r + (s + 0.5f) / sub; xs.clear();
        for (auto& e : E) {
            if ((e.y0 <= yc) == (e.y1 <= yc)) continue;
            float t = (yc - e.y0) / (e.y1 - e.y0); xs.push_back({ e.x0 + t * (e.x1 - e.x0) - G.x0, e.y1 > e.y0 ? 1 : -1 });
        }
        if (xs.size() < 2) continue;
        std::sort(xs.begin(), xs.end());
        float* row = &acc[(size_t)r * G.w]; int wind = 0;
        for (size_t k = 0; k + 1 < xs.size(); k++) {
            wind += xs[k].second; if (!wind) continue;
            float a = tclamp(xs[k].first, 0.f, (float)G.w), b = tclamp(xs[k + 1].first, 0.f, (float)G.w); if (b <= a) continue;
            if (!aa) { for (int x = (int)ceilf(a - 0.5f); x < G.w && x + 0.5f < b; x++) if (x >= 0) row[x] = 1.f; continue; }
            int ia = (int)floorf(a), ib = (int)floorf(b);
            if (ia == ib) { if (ia < G.w) row[ia] += (b - a) / sub; continue; }
            row[ia] += (ia + 1 - a) / sub;
            for (int x = ia + 1; x < ib && x < G.w; x++) row[x] += 1.f / sub;
            if (ib < G.w) row[ib] += (b - ib) / sub;
        }
    }
    G.cov.resize(acc.size()); for (size_t i = 0; i < acc.size(); i++) G.cov[i] = (u8)lroundf(tclamp(acc[i], 0.f, 1.f) * 255);
}

// ---- the Text tool's font and size ----
static std::string g_textFont;        // a .ttf file; "" = the built-in Determination
static int g_textSize = 24;           // pixels (the font's em)
static bool g_textAA = false;          // smooth (anti-aliased) or crisp edges
static bool g_textVert = false;       // vertical: letters stacked top to bottom, Enter starts the next column to the right
static TtfFace g_tface; static std::string g_tfaceKey = "?";
static std::map<u32, TGlyph> g_tglyphs; static std::string g_tglyphKey;
static bool loadFontFile(const std::string& path, TtfFace& F) {
    if (path.empty()) return F.load(FONT_TTF, sizeof FONT_TTF);
    FILE* f = platFopen(path, "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    bool ok = false;
    if (n > 64 && n < (64 << 20)) { std::vector<u8> b((size_t)n); ok = fread(b.data(), 1, b.size(), f) == b.size() && F.load(b.data(), b.size()); }
    fclose(f); return ok;
}
static TtfFace& textFace() {
    if (g_tfaceKey != g_textFont) {
        g_tfaceKey = g_textFont;
        if (!loadFontFile(g_textFont, g_tface)) { g_textFont.clear(); g_tfaceKey.clear(); loadFontFile("", g_tface); }
    }
    return g_tface;
}
static const TGlyph& textGlyph(u32 ch, bool aa) {
    TtfFace& F = textFace();
    std::string key = g_textFont + "|" + std::to_string(g_textSize) + (aa ? "a" : "c");
    if (key != g_tglyphKey) { g_tglyphs.clear(); g_tglyphKey = key; }
    auto it = g_tglyphs.find(ch); if (it != g_tglyphs.end()) return it->second;
    TGlyph& G = g_tglyphs[ch]; ttfRaster(F, ch, (float)g_textSize, aa, G);
    if (ch == ' ' && G.adv <= 0) G.adv = g_textSize / 3.f;
    return G;
}
static float textScaleF() { return (float)g_textSize / textFace().upem; }
static int textAscent() { return (int)ceilf(textFace().asc * textScaleF()); }
static int textLineH() { TtfFace& F = textFace(); return tmax(1, (int)lroundf((F.asc - F.desc + F.gap) * textScaleF())); }
// ---- the installed fonts: name (from the file's own name table) + path; only TrueType-outline fonts are listed ----
struct FontEntry { std::string name, path; };
static std::string ttfNameOf(const std::string& path) {
    FILE* f = platFopen(path, "rb"); if (!f) return "";
    auto rd = [&](long off, size_t n, std::vector<u8>& b) { b.assign(n, 0); return fseek(f, off, SEEK_SET) == 0 && fread(b.data(), 1, n, f) == n; };
    auto be16 = [](const u8* p) { return (u32)(p[0] << 8 | p[1]); };
    auto be32 = [](const u8* p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; };
    std::vector<u8> h; std::string out;
    if (rd(0, 16, h)) {
        long base = !memcmp(h.data(), "ttcf", 4) ? (long)be32(&h[12]) : 0;
        std::vector<u8> dir;
        if (rd(base, 12, h) && be16(&h[4]) < 200 && rd(base + 12, 16u * be16(&h[4]), dir)) {
            u32 nt = be16(&h[4]); long nOff = 0; u32 nLen = 0; bool glyf = false;
            for (u32 i = 0; i < nt; i++) { const u8* r = &dir[16 * i]; if (!memcmp(r, "name", 4)) { nOff = (long)be32(r + 8); nLen = be32(r + 12); } if (!memcmp(r, "glyf", 4)) glyf = true; }
            std::vector<u8> nm;
            if (glyf && nOff && nLen >= 6 && nLen < (4u << 20) && rd(nOff, nLen, nm)) {
                u32 cnt = be16(&nm[2]), so = be16(&nm[4]); int best = -1; std::string bestS;
                for (u32 i = 0; i < cnt && 6 + 12 * i + 12 <= nLen; i++) {
                    const u8* r = &nm[6 + 12 * i]; u32 pl = be16(r), en = be16(r + 2), la = be16(r + 4), id = be16(r + 6), ln = be16(r + 8), of = be16(r + 10);
                    if ((id != 4 && id != 1) || so + of + ln > nLen) continue;
                    int score = (id == 4 ? 4 : 0) + (pl == 3 && la == 0x409 ? 2 : 0) + (pl == 3 ? 1 : 0);
                    if (pl == 1 && en != 0) continue; if (pl != 1 && pl != 3 && pl != 0) continue;
                    if (score <= best) continue;
                    std::string s; const u8* p = &nm[so + of];
                    if (pl == 1) { for (u32 k = 0; k < ln; k++) if (p[k] >= 32 && p[k] < 127) s += (char)p[k]; }
                    else for (u32 k = 0; k + 1 < ln; k += 2) { u32 c = be16(p + k); if (c >= 32 && (c < 0xD800 || c > 0xDFFF)) utf8Append(s, c); }
                    if (!s.empty()) { best = score; bestS = s; }
                }
                out = bestS;
            }
        }
    }
    fclose(f); return out;
}
static std::vector<FontEntry> g_fontList; static bool g_fontListDone = false;
static const std::vector<FontEntry>& installedFonts() {
    if (g_fontListDone) return g_fontList;
    g_fontListDone = true; g_fontList.clear();
    std::vector<FontEntry> all;
    std::function<void(const std::string&, int)> scan = [&](const std::string& dir, int depth) {
        std::vector<DirEntry> es; if (!platListDir(dir, es)) return;
        for (auto& e : es) {
            std::string full = dir + platPathSep() + e.name;
            if (e.dir) { if (depth < 3 && e.name != "." && e.name != "..") scan(full, depth + 1); continue; }
            std::string x = lowerStr(e.name); size_t dot = x.rfind('.'); if (dot == std::string::npos) continue; x = x.substr(dot + 1);
            if (x != "ttf" && x != "ttc") continue;
            std::string n = ttfNameOf(full); if (!n.empty()) all.push_back({ n, full });
        }
    };
    for (auto& d : platFontDirs()) scan(d, 0);
    std::sort(all.begin(), all.end(), [](const FontEntry& a, const FontEntry& b) { std::string la = lowerStr(a.name), lb = lowerStr(b.name); return la != lb ? la < lb : a.path < b.path; });
    g_fontList.push_back({ "Determination (built in)", "" });
    for (auto& e : all) if (lowerStr(e.name) != lowerStr(g_fontList.back().name)) g_fontList.push_back(e);
    LOG("fonts: %d installed TrueType fonts found", (int)g_fontList.size() - 1);
    return g_fontList;
}
static std::string fontDisplayName(const std::string& path) {
    if (path.empty()) return "Determination";
    for (auto& e : installedFonts()) if (e.path == path) return e.name;
    std::string s = path; size_t k = s.find_last_of("/\\"); return k == std::string::npos ? s : s.substr(k + 1);
}

static int textVStep() { TtfFace& F = textFace(); return tmax(1, (int)lroundf((F.asc - F.desc) * textScaleF() * 0.82f)); }   // one stacked letter to the next
static int textColW() { return tmax(1, (int)lroundf(g_textSize * 1.1f)); }                                                // one vertical column to the next
static int textLineW(const std::string& line, bool aa) {
    float x = 0; size_t i = 0; while (i < line.size()) { u32 c = utf8Next(line, i); if (c == '\n') break; x += textGlyph(c, aa).adv; }
    return (int)ceilf(x);
}
