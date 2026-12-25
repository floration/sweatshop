#pragma once
// Painting. Every tool works the same way: at the start of an action the layer is snapshotted, the tool
// writes coverage (0..255) into covA (outline / stroke paint) and covB (shape fill paint), and recompose()
// rebuilds the touched pixels as snapshot + paint * coverage. Strokes never build up on themselves,
// shapes can be redrawn on every mouse move, and selections clip everything.
#include "doc.h"
#include "font.h"
#include "textfont.h"

// bitmaps cut from the concept image (src/skingen.h writes skin.inc); the 14 patterns come from there too
#include "skin.inc"
// the concept's 14 patterns, then 18 more so the row is as wide as the colours (32 x 32 px = 64 x 16 px)
static const u8 EXTRA_PAT[18][8] = {
    { 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80 },   // diagonal /
    { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 },   // diagonal \ (backslash)
    { 0xFF, 0x88, 0x88, 0x88, 0xFF, 0x88, 0x88, 0x88 },   // grid
    { 0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81 },   // diagonal cross-hatch
    { 0xFF, 0x80, 0x80, 0x80, 0xFF, 0x08, 0x08, 0x08 },   // bricks
    { 0xCC, 0xCC, 0x33, 0x33, 0xCC, 0xCC, 0x33, 0x33 },   // small checker
    { 0xF0, 0xF0, 0xF0, 0xF0, 0x0F, 0x0F, 0x0F, 0x0F },   // big checker
    { 0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00 },   // 1 in 8 dots
    { 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55 },   // 50 % checker dither
    { 0x18, 0x3C, 0x7E, 0xFF, 0x7E, 0x3C, 0x18, 0x00 },   // diamonds
    { 0x3C, 0x42, 0x81, 0x81, 0x81, 0x81, 0x42, 0x3C },   // rings
    { 0x88, 0x55, 0x22, 0x00, 0x88, 0x55, 0x22, 0x00 },   // zigzag
    { 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC },   // thick vertical stripes
    { 0xFF, 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00 },   // thick horizontal stripes
    { 0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xC0, 0x81 },   // thick diagonal
    { 0xF0, 0x10, 0x10, 0x10, 0x0F, 0x01, 0x01, 0x01 },   // weave
    { 0x00, 0x10, 0x10, 0x7C, 0x10, 0x10, 0x00, 0x00 },   // plus signs
    { 0x00, 0x66, 0xFF, 0xFF, 0x7E, 0x3C, 0x18, 0x00 },   // hearts
};
// page 3: hand-made textures
static const u8 PAGE3_PAT[32][8] = {
    { 0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00 },   // thin horizontal lines
    { 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88 },   // thin vertical lines
    { 0xF0, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00 },   // dashes
    { 0x18, 0x24, 0x42, 0x81, 0x18, 0x24, 0x42, 0x81 },   // chevrons
    { 0x10, 0x28, 0x44, 0x82, 0x44, 0x28, 0x10, 0x00 },   // diamond outlines
    { 0x00, 0x3C, 0x7E, 0x7E, 0x7E, 0x7E, 0x3C, 0x00 },   // big dots
    { 0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00 },   // medium dots
    { 0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00 },   // small dots
    { 0x80, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00 },   // sparse dots
    { 0x11, 0x22, 0x44, 0x88, 0x11, 0x22, 0x44, 0x88 },   // fine diagonal /
    { 0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11 },   // fine diagonal \ (backslash)
    { 0xE7, 0xE7, 0x18, 0x18, 0xE7, 0xE7, 0x18, 0x18 },   // tartan
    { 0xFF, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0xFF },   // squares
    { 0x00, 0x7E, 0x42, 0x5A, 0x5A, 0x42, 0x7E, 0x00 },   // nested squares
    { 0x10, 0x54, 0x38, 0xFE, 0x38, 0x54, 0x10, 0x00 },   // stars
    { 0x00, 0x6C, 0xFE, 0xFE, 0x7C, 0x38, 0x10, 0x00 },   // big hearts
    { 0x18, 0x18, 0x18, 0xFF, 0xFF, 0x18, 0x18, 0x18 },   // thick plus
    { 0x81, 0xC3, 0x66, 0x3C, 0x3C, 0x66, 0xC3, 0x81 },   // thick X
    { 0x0F, 0x0F, 0x0F, 0x0F, 0x00, 0x00, 0x00, 0x00 },   // quarter blocks
    { 0xAA, 0x00, 0xAA, 0x00, 0xAA, 0x00, 0xAA, 0x00 },   // 25 % grid dots
    { 0xFF, 0x55, 0xFF, 0x55, 0xFF, 0x55, 0xFF, 0x55 },   // 75 % lines
    { 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA },   // fine vertical stripes
    { 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00 },   // fine horizontal stripes
    { 0x0C, 0x12, 0x21, 0xC0, 0x0C, 0x12, 0x21, 0xC0 },   // waves
    { 0x3C, 0x66, 0xC3, 0x81, 0x81, 0xC3, 0x66, 0x3C },   // thick rings
    { 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF },   // triangles
    { 0x80, 0xC0, 0xA0, 0x90, 0x88, 0x84, 0x82, 0xFF },   // triangle outlines
    { 0xCC, 0x33, 0xCC, 0x33, 0xCC, 0x33, 0xCC, 0x33 },   // tweed
    { 0x44, 0x00, 0x11, 0x00, 0x44, 0x00, 0x11, 0x00 },   // 12.5 % dither
    { 0xEE, 0xFF, 0xBB, 0xFF, 0xEE, 0xFF, 0xBB, 0xFF },   // 87.5 % dither
    { 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x00 },   // tiles with grout
    { 0x55, 0xAA, 0x55, 0xAA, 0x00, 0x00, 0x00, 0x00 },   // dithered bands
};
// three pages of 32: the concept's 14 + EXTRA_PAT, then a ramp of 8 x 8 ordered (Bayer) dithers from 1/64 to 63/64
// lit, then PAGE3_PAT
static const int NPATTERNS = 96;
struct PatTable {
    u8 v[NPATTERNS][8];
    PatTable() {
        memcpy(v, SK_PAT, sizeof SK_PAT); memcpy(v[14], EXTRA_PAT, sizeof EXTRA_PAT); memcpy(v[64], PAGE3_PAT, sizeof PAGE3_PAT);
        for (int n = 0; n < 32; n++) for (int y = 0; y < 8; y++) {
            u8 row = 0;
            for (int x = 0; x < 8; x++) {
                int a = x ^ y, b = 0;   // Bayer index: bits of (x xor y) and y interleaved, reversed
                for (int i = 0; i < 3; i++) b |= ((a >> i & 1) << (5 - 2 * i)) | ((y >> i & 1) << (4 - 2 * i));
                if (b < 2 * n + 1) row |= (u8)(0x80 >> x);
            }
            v[32 + n][y] = row;
        }
    }
};
static const PatTable g_patTab;
#define PATTERNS g_patTab.v

// scale: how big the pattern and shader are drawn (1 = normal). The shader's scale lives in the top byte of fx (0 = 1x).
struct Paint { u32 color = 0xff000000u, color2 = 0xffffffffu; int pattern = 0; int fxId = 0; u8 seed = 0; int scale = 1; };
static inline int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static inline u32 fxScaleBits(int scale) { return (u32)(tclamp(scale, 1, 256) - 1) << 24; }
// two-colour shader paints keep their second colour (RGB565) where the stroke distance and seed would go (see fx.glsl)
static inline bool fxTwoColorId(int id) { return fxs::fxTwoColor(id); }
static inline u32 fxPack2(int id, u32 f, u32 color2) {
    if (!fxTwoColorId(id)) return f;
    u32 c565 = (u32)(CR(color2) >> 3) << 11 | (u32)(CG(color2) >> 2) << 5 | (u32)(CB(color2) >> 3);
    return (f & 0xFF0000FFu) | c565 << 8;
}
static bool patBit(int pat, int x, int y) { if (pat <= 0 || pat >= NPATTERNS) return true; return PATTERNS[pat][y & 7] >> (7 - (x & 7)) & 1; }
static inline void paintAt(const Paint& p, int x, int y, u8 s, u32& c, u32& f) {
    if (fxs::fxScrollId(p.fxId)) {   // scrolling pattern: every pixel of the stroke carries the pattern and both colours
        c = p.color;
        u32 c565 = (u32)(CR(p.color2) >> 3) << 11 | (u32)(CG(p.color2) >> 2) << 5 | (u32)(CB(p.color2) >> 3);
        f = (u32)p.fxId | c565 << 8 | (u32)(p.pattern & 127) << 24;
        return;
    }
    int px = floorDiv(x, p.scale), py = floorDiv(y, p.scale);
    bool bit = p.pattern == 0 || (PATTERNS[p.pattern][py & 7] >> (7 - (px & 7)) & 1);
    c = bit ? p.color : p.color2;
    // with a pattern the shader paints the pattern's dots; the gaps are plain background color
    f = p.fxId && bit ? fxPack2(p.fxId, (u32)p.fxId | (u32)s << 8 | (u32)p.seed << 16 | fxScaleBits(p.scale), p.color2) : 0;
}

// ---- selection: a mask over a box of the canvas ----
struct Selection {
    bool on = false;
    int x = 0, y = 0, w = 0, h = 0;
    std::vector<u8> m;
    std::vector<int> edges;    // boundary unit edges: x, y, dir (0 = horizontal, 1 = vertical), relative to the box
    // floating (being moved / pasted)
    bool floating = false; LayerP L; std::vector<u32> fc, ff;
    std::vector<u32> baseC, baseF;   // the layer without the lifted pixels
    std::vector<u32> undoC, undoF;   // the layer before the lift
    std::vector<u32> baseO, undoO;   // the same for Layer::ov (empty without balloons)
    IRect touched;
    std::string what;
};
static Selection g_sel;
static int g_selGen = 0;   // goes up whenever the floating pixels are replaced other than by rotating (lift, paste, flip, commit)
static inline int selAt(int x, int y) {
    if (!g_sel.on) return 255;
    x -= g_sel.x; y -= g_sel.y;
    if (x < 0 || y < 0 || x >= g_sel.w || y >= g_sel.h) return 0;
    return g_sel.m[(size_t)y * g_sel.w + x];
}
static void selBuildEdges() {
    auto& S = g_sel; S.edges.clear();
    auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < S.w && y < S.h && S.m[(size_t)y * S.w + x] >= 128; };
    // every band of rows collects its own edges, joined up in order afterwards
    const int n = tmax(1, parBands(S.h + 1, S.w)); std::vector<std::vector<int>> H(n), V(n);
    parJobs(n, [&](int k) {
        const int ya = (int)((i64)(S.h + 1) * k / n), yb = (int)((i64)(S.h + 1) * (k + 1) / n);
        for (int y = ya; y < yb; y++) for (int x = 0; x < S.w; x++) if (in(x, y) != in(x, y - 1)) { H[k].push_back(x); H[k].push_back(y); H[k].push_back(0); }
        for (int y = ya; y < tmin(yb, S.h); y++) for (int x = 0; x <= S.w; x++) if (in(x, y) != in(x - 1, y)) { V[k].push_back(x); V[k].push_back(y); V[k].push_back(1); }
    });
    for (auto& e : H) S.edges.insert(S.edges.end(), e.begin(), e.end());
    for (auto& e : V) S.edges.insert(S.edges.end(), e.begin(), e.end());
}
static void selClearMask() { g_sel.on = false; g_sel.m.clear(); g_sel.edges.clear(); g_sel.w = g_sel.h = 0; }
static void selSetBox(int x, int y, int w, int h) { g_sel.on = true; g_sel.x = x; g_sel.y = y; g_sel.w = w; g_sel.h = h; g_sel.m.assign((size_t)w * h, 0); }
// shrink the mask box to what's actually selected; false if nothing is
static bool selTrim() {
    auto& S = g_sel; IRect b;
    for (int y = 0; y < S.h; y++) for (int x = 0; x < S.w; x++) if (S.m[(size_t)y * S.w + x]) b.add(x, y);
    // clip to canvas
    IRect cb = mkRect(S.x + b.x0, S.y + b.y0, b.w(), b.h()).clipped(g_doc.w, g_doc.h);
    if (b.empty() || cb.empty()) { selClearMask(); return false; }
    std::vector<u8> m((size_t)cb.w() * cb.h());
    for (int y = cb.y0; y < cb.y1; y++) for (int x = cb.x0; x < cb.x1; x++) m[(size_t)(y - cb.y0) * cb.w() + (x - cb.x0)] = S.m[(size_t)(y - S.y) * S.w + (x - S.x)];
    S.x = cb.x0; S.y = cb.y0; S.w = cb.w(); S.h = cb.h(); S.m.swap(m);
    selBuildEdges();
    return true;
}

// ---- the action in progress ----
enum PaintMode { PM_PAINT, PM_ERASE, PM_REPLACE, PM_CLONE, PM_GRADIENT };
struct Action {
    bool on = false;
    LayerP L;
    std::vector<u32> sc, sf;            // the layer before this action
    std::vector<u32> so;                // and its Layer::ov (only when there are balloons; empty = nothing to be in front of)
    std::vector<u8> covA, covB, sdist;  // canvas sized, zero outside 'dirty'
    IRect dirty;                        // everything touched so far
    IRect last;                         // what the previous shape preview covered
    Paint pa, pb; float opacity = 1; int mode = PM_PAINT;
    u32 replaceFrom = 0; int replaceTol = 32;
    int cloneDx = 0, cloneDy = 0;
    float gx0 = 0, gy0 = 0, gx1 = 1, gy1 = 1; bool gradRadial = false;
    std::string what;
    // balloons this action's paint landed on (paintballs): coverage in each one's own pixels, its skin before and now
    struct SkinAct { int bal; std::vector<u8> cov; SkinP before, now; };
    std::vector<SkinAct> skins; std::vector<Balloon> balloons0;   // balloons0: all of them before the first hit
};
static Action g_act;

static void actBegin(const std::string& what, int mode = PM_PAINT) {
    Action& A = g_act;
    A.on = true; A.what = what; A.mode = mode; A.L = g_doc.layers[g_doc.active];
    A.sc = A.L->col; A.sf = A.L->fx; if (frontOpen(*A.L)) A.so = A.L->ov; else A.so.clear();
    size_t n = (size_t)g_doc.w * g_doc.h;
    if (A.covA.size() != n) { A.covA.assign(n, 0); A.covB.assign(n, 0); A.sdist.assign(n, 0); }
    A.dirty = IRect(); A.last = IRect(); A.opacity = 1; A.skins.clear(); A.balloons0.clear();
}
static void clearCov(const IRect& r0) {
    IRect r = r0.clipped(g_doc.w, g_doc.h); Action& A = g_act;
    for (int y = r.y0; y < r.y1; y++) { size_t o = (size_t)y * g_doc.w + r.x0; memset(&A.covA[o], 0, r.w()); memset(&A.covB[o], 0, r.w()); memset(&A.sdist[o], 0, r.w()); }
}
static inline void blendInto(u32& dc, u32& df, u32 c, u32 f, int cov) {
    if (!CA(c)) {   // the transparent colour: paints see-through (as much as the brush covers)
        if (cov <= 0) return; int na = CA(dc) * (255 - cov) / 255; dc = na ? withA(dc, na) : 0; if (!na) df = 0; return;
    }
    int sa = CA(c) * cov / 255; if (sa <= 0) return;
    int da = CA(dc);
    if (sa >= 255 || da == 0) { dc = withA(c, sa); df = f; return; }
    int oa = sa + da * (255 - sa) / 255, k = da * (255 - sa) / 255;
    if (sa * 2 >= k) df = f;
    dc = RGBA((CR(c) * sa + CR(dc) * k) / oa, (CG(c) * sa + CG(dc) * k) / oa, (CB(c) * sa + CB(dc) * k) / oa, oa);
}
// ---- keeping track of what's in front of the balloons (Layer::ov, see doc.h) ----
struct FrontPx { float cv = 0, r = 0, g = 0, b = 0; };   // how much new paint is on the pixel (0..1), and its colour
// what's in front there already. Paint older than the topmost balloon there doesn't count: it's behind that one
static FrontPx frontPrev(u32 o, u32 col, int x, int y) {
    FrontPx p; if (!ovGen(o)) return p;
    if (ovGen(o) != g_doc.gen) for (auto& b : g_doc.balloons) if (b.born > ovGen(o) && balloonBox(b).has(x, y)) return p;
    p.cv = ovCov(o) / 63.f; const u32 c = ovCov(o) == 63 ? col : ovRgb(o); p.r = CR(c); p.g = CG(c); p.b = CB(c); return p;
}
static inline void frontAdd(FrontPx& p, u32 c, float a) {   // paint c over it, covering a (0..1)
    if (a <= 0) return;
    const float n = a + (1 - a) * p.cv, k = a / n; p.r += (CR(c) - p.r) * k; p.g += (CG(c) - p.g) * k; p.b += (CB(c) - p.b) * k; p.cv = n;
}
static inline u32 frontPack(const FrontPx& p, u32 gen, bool keep = false) {   // keep: remember the gen even with no cover
    const int cv = p.cv <= 0 ? 0 : tclamp((int)lroundf(p.cv * 63), 1, 63); if (!cv && !keep) return 0;
    auto q = [](float v) { return (u32)tclamp((int)lroundf(v * 31 / 255), 0, 31); };
    return gen | (u32)cv << 11 | q(p.b) << 17 | q(p.g) << 22 | q(p.r) << 27;
}
// one blendInto of colour c with coverage cov, as seen by the paint in front
static inline void frontBlend(FrontPx& p, u32 c, int cov) { if (CA(c)) frontAdd(p, c, CA(c) * cov / 65025.f); else p.cv *= 1 - cov / 255.f; }
// Every tool that changes pixels in its own way ends up here (layerTouch): whatever it changed in r goes in front.
static void frontTouch(Layer& L, const IRect& r0) {
    Action& A = g_act; if (!A.on || A.L.get() != &L || A.so.empty() || A.so.size() != L.col.size() || A.sc.size() != L.col.size() || L.ov.size() != L.col.size()) return;
    const IRect r = r0.clipped(g_doc.w, g_doc.h); if (r.empty()) return;
    const bool burn = A.what == "Torch";   // only cooks what's there: that stays where it is
    const bool glows = A.what == "Laser" || A.what == "God Rays" || A.what == "Neon Sign"; const int W = g_doc.w; const u32 gen = g_doc.gen;
    parRows(r.y0, r.y1, r.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = r.x0; x < r.x1; x++) {
        const size_t i = (size_t)y * W + x; const u32 c = L.col[i], f = L.fx[i], c0 = A.sc[i], f0 = A.sf[i], o = A.so[i];
        if ((c == c0 && f == f0) || (burn && c)) { L.ov[i] = o; continue; }
        FrontPx p = frontPrev(o, c0, x, y);
        if (CA(c) < CA(c0)) {   // rubbed out: the paint that was in front gets thinner, nothing new comes
            p.cv *= CA(c) / (float)CA(c0); L.ov[i] = frontPack(p, ovGen(o), o && c && frontLight(f)); continue;
        }
        const u32 id = f & 255;
        if (f != f0 && (frontLight(f) || id == FX_BALL || id == FX_FLAME)) { L.ov[i] = frontPack(p, gen, true); continue; }   // light, or something that comes and goes: what's under it is as it was
        if (CA(c0) == 0) frontAdd(p, c, CA(c) / 255.f);
        else if (glows && f == f0) {   // light mixed into the colour: how much, and which colour, at the very least
            auto part = [](int n, int b) { return n > b ? (n - b) / (255.f - b) : n < b ? (b - n) / (float)b : 0.f; };
            const float a = tmax(part(CR(c), CR(c0)), tmax(part(CG(c), CG(c0)), part(CB(c), CB(c0))));
            auto un = [&](int n, int b) { return tclamp((int)lroundf(b + (n - b) / tmax(a, 1e-3f)), 0, 255); };
            frontAdd(p, RGBA(un(CR(c), CR(c0)), un(CG(c), CG(c0)), un(CB(c), CB(c0)), 255), a);
        } else frontAdd(p, c, 1.f);
        L.ov[i] = frontPack(p, gen, frontLight(f));
    } });
}
static inline int colorDist(u32 a, u32 b) { return tmax(tmax(abs(CR(a) - CR(b)), abs(CG(a) - CG(b))), tmax(abs(CB(a) - CB(b)), abs(CA(a) - CA(b)))); }

static void recompose(const IRect& r0) {
    Action& A = g_act; if (!A.on) return;
    IRect r = r0.clipped(g_doc.w, g_doc.h); if (r.empty()) return;
    Layer& L = *A.L; int W = g_doc.w;
    float gdx = A.gx1 - A.gx0, gdy = A.gy1 - A.gy0, glen2 = tmax(gdx * gdx + gdy * gdy, 1e-6f);
    const bool front = !A.so.empty() && A.so.size() == L.ov.size();
    // paintballs stick to the balloons they hit, and what misses lands behind them (as goochie wanted): only where there's already
    // something in front does their paint stay in front too
    const bool behind = A.what == "Paintball";
    parRows(r.y0, r.y1, r.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) {
        for (int x = r.x0; x < r.x1; x++) {
            size_t i = (size_t)y * W + x;
            u32 c = A.sc[i], f = A.sf[i];
            if (front) L.ov[i] = A.so[i];
            if (!(A.covA[i] | A.covB[i])) { L.col[i] = c; L.fx[i] = f; continue; }
            FrontPx fp; bool hit = false; const bool trk = front && (!behind || A.so[i]); if (trk) fp = frontPrev(A.so[i], c, x, y);
            auto blend = [&](u32 pc, u32 pf, int cov) { blendInto(c, f, pc, pf, cov); if (trk && cov > 0) { frontBlend(fp, pc, cov); hit = true; } };
            int sel = selAt(x, y);
            int a = A.covA[i] * sel / 255, b = A.covB[i] * sel / 255;
            if (A.opacity < 1) { a = (int)(a * A.opacity); b = (int)(b * A.opacity); }
            if (b) { u32 pc, pf; paintAt(A.pb, x, y, A.sdist[i], pc, pf); blend(pc, pf, b); }
            if (a) {
                switch (A.mode) {
                case PM_ERASE: { int na = CA(c) * (255 - a) / 255; c = na ? withA(c, na) : 0; if (!na) f = 0; if (trk) { frontBlend(fp, 0, a); hit = true; } break; }
                case PM_REPLACE: if (colorDist(c, A.replaceFrom) <= A.replaceTol) { u32 pc, pf; paintAt(A.pa, x, y, A.sdist[i], pc, pf); blend(pc, pf, a); } break;
                case PM_CLONE: {
                    int sx = x + A.cloneDx, sy = y + A.cloneDy;
                    if (sx >= 0 && sy >= 0 && sx < W && sy < g_doc.h) { size_t j = (size_t)sy * W + sx; blend(A.sc[j], A.sf[j], a); }
                    break;
                }
                case PM_GRADIENT: {
                    float t = A.gradRadial ? sqrtf(((x + .5f - A.gx0) * (x + .5f - A.gx0) + (y + .5f - A.gy0) * (y + .5f - A.gy0)) / glen2)
                                           : ((x + .5f - A.gx0) * gdx + (y + .5f - A.gy0) * gdy) / glen2;
                    t = tclamp(t, 0.f, 1.f);
                    u32 c0 = A.pa.color, c1 = A.pa.color2;
                    u32 gc = RGBA((int)lroundf(CR(c0) + (CR(c1) - CR(c0)) * t), (int)lroundf(CG(c0) + (CG(c1) - CG(c0)) * t), (int)lroundf(CB(c0) + (CB(c1) - CB(c0)) * t), (int)lroundf(CA(c0) + (CA(c1) - CA(c0)) * t));
                    u32 gf = A.pa.fxId ? fxPack2(A.pa.fxId, (u32)A.pa.fxId | (u32)((int)(t * 255) & 255) << 8 | (u32)A.pa.seed << 16 | fxScaleBits(A.pa.scale), c1) : 0;
                    blend(gc, gf, a);
                    break;
                }
                default: { u32 pc, pf; paintAt(A.pa, x, y, A.sdist[i], pc, pf); blend(pc, pf, a); }
                }
            }
            L.col[i] = c; L.fx[i] = f;
            // rubbing out brings nothing to the front, it only thins what's there: that keeps its place
            if (hit) L.ov[i] = frontPack(fp, behind || A.mode == PM_ERASE ? ovGen(A.so[i]) : g_doc.gen, A.so[i] && frontLight(f));
        }
    } });
    layerTouch(L, r, false);
}
// Tools that move pixels around (pixel sort, drain, twirl, bomb) must not move a bouncy ball's markers: a ball only
// shows on the pixels marked as its own, so shuffling them punched holes in it. Here the markers go back where they
// were (the picture under the ball moves as usual), and a marker moved onto a pixel that wasn't the ball's is dropped.
static bool actMovesPixels(const Action& A) { return A.what == "Pixel Sort" || A.what == "Pixel Drain" || A.what == "Twirl" || A.what == "Bomb"; }
static void ballsStay(IRect r) {
    Action& A = g_act; if (!A.on || !actMovesPixels(A)) return;
    Layer& L = *A.L; const int W = g_doc.w; r = r.clipped(W, g_doc.h);
    parRows(r.y0, r.y1, r.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = r.x0; x < r.x1; x++) {
        size_t i = (size_t)y * W + x; bool was = (A.sf[i] & 255) == FX_BALL, now = (L.fx[i] & 255) == FX_BALL;
        if (was) L.fx[i] = A.sf[i]; else if (now) L.fx[i] = 0;
    } });
}
// Paint that lands within a blade's reach of grass is newer than that grass, so blades mustn't sway over it: plain
// paint gets fx FX_OVER, shader paint / laser / lava get bit 31 (see shaders/fx.glsl).
static void markOverGrass(IRect r) {
    Action& A = g_act; Layer& L = *A.L; if (!L.grass) return;
    const int W = g_doc.w; r = r.clipped(W, g_doc.h); if (r.empty()) return;
    std::vector<int> pre; bool any = false;
    for (int y = r.y0; y < r.y1; y++) {
        int a = tmax(0, r.x0 - GRASS_REACH), b = tmin(W, r.x1 + GRASS_REACH);
        pre.assign((size_t)(b - a + 1), 0);
        for (int x = a; x < b; x++) pre[x - a + 1] = pre[x - a] + (isGrassSrc(L.fx[(size_t)y * W + x]) ? 1 : 0);
        if (!pre[b - a]) continue;
        for (int x = r.x0; x < r.x1; x++) {
            size_t i = (size_t)y * W + x; u32 f = L.fx[i]; int id = (int)(f & 255);
            if (L.col[i] == A.sc[i] && f == A.sf[i]) continue;
            if (isGrassSrc(f) || id == FX_BALL || id == FX_FLAME) continue;
            int lo = tmax(a, x - GRASS_REACH), hi = tmin(b, x + GRASS_REACH + 1);
            if (pre[hi - a] == pre[lo - a]) continue;
            if (id == 0) L.fx[i] = FX_OVER;
            else if ((id >= 1 && id <= FX_COUNT) || id == FX_LASER || id == FX_MOLTEN) L.fx[i] = f | 1u << 31;
            else continue;
            any = true;
        }
    }
    if (any) layerTouch(L, r, false);
}
// end the action: record undo for everything it touched
static void actEnd() {
    Action& A = g_act; if (!A.on) return;
    ballsStay(A.dirty);
    markOverGrass(A.dirty);
    IRect r = A.dirty.clipped(g_doc.w, g_doc.h); bool pushed = false;
    if (!r.empty()) {
        // shrink to pixels that really changed
        IRect ch;
        std::mutex m; const bool front = !A.so.empty() && A.so.size() == A.L->ov.size();   // (white painted on white still hides a balloon)
        parRows(r.y0, r.y1, r.w(), [&](int ya, int yb) {
            IRect o; for (int y = ya; y < yb; y++) for (int x = r.x0; x < r.x1; x++) { size_t i = (size_t)y * g_doc.w + x; if (A.L->col[i] != A.sc[i] || A.L->fx[i] != A.sf[i] || (front && A.L->ov[i] != A.so[i])) o.add(x, y); }
            if (!o.empty()) { std::lock_guard<std::mutex> l(m); ch.add(o); }
        });
        if (!ch.empty()) { pushPixelUndo(A.what, A.L, ch, A.sc, A.sf, A.so); pushed = true; }
        clearCov(r);
    }
    if (!A.skins.empty()) { pushSkinUndo(A.what, A.L, A.balloons0, pushed); A.skins.clear(); A.balloons0.clear(); }
    A.on = false; A.L.reset(); A.sc.clear(); A.sf.clear(); A.sc.shrink_to_fit(); A.sf.shrink_to_fit(); std::vector<u32>().swap(A.so);
}
// throw the action away (restore the snapshot)
static void actCancel() {
    Action& A = g_act; if (!A.on) return;
    IRect r = A.dirty.clipped(g_doc.w, g_doc.h);
    for (int y = r.y0; y < r.y1; y++) { size_t o = (size_t)y * g_doc.w + r.x0; memcpy(&A.L->col[o], &A.sc[o], r.w() * 4); memcpy(&A.L->fx[o], &A.sf[o], r.w() * 4); }
    if (!r.empty()) { layerTouch(*A.L, r); clearCov(r); }
    if (!A.skins.empty()) { g_doc.balloons = A.balloons0; A.skins.clear(); A.balloons0.clear(); }
    A.on = false; A.L.reset(); A.so.clear();
}
// the action's paint on balloon number bal, lx, ly pixels from its middle (coverage v 0..255), like covMax + recompose
static void skinPaint(int bal, int lx, int ly, int v, u8 s) {
    Action& A = g_act; if (!A.on || v <= 0 || bal < 0 || bal >= (int)g_doc.balloons.size()) return;
    Action::SkinAct* K = nullptr; for (auto& k : A.skins) if (k.bal == bal) K = &k;
    if (!K) {
        if (A.skins.empty()) A.balloons0 = g_doc.balloons;
        Balloon& b = g_doc.balloons[bal]; Action::SkinAct k; k.bal = bal; k.before = std::make_shared<BalloonSkin>(); k.before->init(b.r);
        BalloonSkin& B = *k.before; size_t i;   // what was on it already, at the balloon's size now
        if (b.skin) for (int y = -B.hh; y < B.hh; y++) for (int x = -B.hw; x < B.hw; x++) if (skinSpot(b, x, y, i)) { B.col[B.at(x, y)] = b.skin->col[i]; B.fx[B.at(x, y)] = b.skin->fx[i]; }
        k.now = std::make_shared<BalloonSkin>(B); k.cov.assign(B.col.size(), 0); b.skin = k.now;
        A.skins.push_back(std::move(k)); K = &A.skins.back();
    }
    BalloonSkin& N = *K->now; if (!N.in(lx, ly)) return;
    size_t i = N.at(lx, ly); if (v > 255) v = 255; if (v <= K->cov[i]) return;
    K->cov[i] = (u8)v; u32 c = K->before->col[i], f = K->before->fx[i], pc, pf;
    paintAt(A.pa, lx, ly, s, pc, pf); blendInto(c, f, pc, pf, (int)(v * A.opacity));
    N.col[i] = c; N.fx[i] = f; N.ver++;
}

// ---- coverage writers ----
static inline void covMax(std::vector<u8>& cv, int x, int y, int v, u8 s) {
    if (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h || v <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; if (v > 255) v = 255;
    if (v > cv[i]) { if (&cv == &g_act.covA) g_act.sdist[i] = s; cv[i] = (u8)v; }
}
// Hatching (the brush's hatch option): the dab only paints where hand-drawn ink lines run, fixed to the canvas so
// strokes that overlap join up into one even hatch. 1 = parallel lines (/), 2 = cross-hatched (/ and \).
// The lines wobble a little along their length like a pen's; spacing is 4 px times the pattern scale.
static int g_dabHatch = 0; static float g_dabHatchSp = 4.f;
static float hatchLine(float p, float along, float sp) {
    float k = floorf(p / sp), w = 0.55f * sinf(along * 0.21f + k * 1.7f) + 0.3f * sinf(along * 0.57f + k * 4.1f);
    float d = fabsf(p + w - (k + 0.5f) * sp); d = tmin(d, fabsf(p + w - (k - 0.5f) * sp)); d = tmin(d, fabsf(p + w - (k + 1.5f) * sp));
    return tclamp(0.65f + 0.5f - d, 0.f, 1.f);   /* about 1.3 px wide */
}
static float hatchMask(int x, int y) {
    float fx = x + .5f, fy = y + .5f, m = hatchLine((fx + fy) * 0.7071068f, (fx - fy) * 0.7071068f, g_dabHatchSp);
    if (g_dabHatch == 2) m = tmax(m, hatchLine((fx - fy) * 0.7071068f + 1.3f, (fx + fy) * 0.7071068f, g_dabHatchSp));
    return m;
}
// round dab; radius in pixels, centre in canvas coords
static void dabCircle(float cx, float cy, float r, bool aa, u8 s, IRect& out) {
    int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1), y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
    if (g_dabHatch) {   // the wobbly lines cost a lot of sines a pixel, so a big dab goes on several cores
        x0 = tmax(x0, 0); y0 = tmax(y0, 0); x1 = tmin(x1, g_doc.w - 1); y1 = tmin(y1, g_doc.h - 1); std::mutex m;
        if (x1 >= x0) parRows(y0, y1 + 1, (i64)(x1 - x0 + 1) * 8, [&](int ya, int yb) {
            IRect o;
            for (int y = ya; y < yb; y++) for (int x = x0; x <= x1; x++) {
                float dx = x + .5f - cx, dy = y + .5f - cy, d = sqrtf(dx * dx + dy * dy);
                int v = aa ? (int)(tclamp(r + .5f - d, 0.f, 1.f) * 255) : (d <= r + 0.001f ? 255 : 0);
                if (v <= g_act.covA[(size_t)y * g_doc.w + x]) continue;   // it can only get lighter: nothing to add here
                v = (int)(v * hatchMask(x, y)); if (v) { covMax(g_act.covA, x, y, v, s); o.add(x, y); }
            }
            if (!o.empty()) { std::lock_guard<std::mutex> l(m); out.add(o); }
        });
        return;
    }
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = x + .5f - cx, dy = y + .5f - cy, d = sqrtf(dx * dx + dy * dy);
        int v = aa ? (int)(tclamp(r + .5f - d, 0.f, 1.f) * 255) : (d <= r + 0.001f ? 255 : 0);
        if (v) { covMax(g_act.covA, x, y, v, s); out.add(x, y); }
    }
}
static void dabSquare(float cx, float cy, float r, u8 s, IRect& out) {
    int x0 = (int)floorf(cx - r + .5f), y0 = (int)floorf(cy - r + .5f), n = tmax(1, (int)lroundf(r * 2));
    for (int y = y0; y < y0 + n; y++) for (int x = x0; x < x0 + n; x++) { covMax(g_act.covA, x, y, 255, s); out.add(x, y); }
}
static void dabNib(float cx, float cy, float r, u8 s, IRect& out) {   // calligraphy: a 45 degree flat nib
    int n = tmax(1, (int)lroundf(r * 2));
    for (int k = 0; k < n; k++) {
        int x = (int)floorf(cx - n / 2.f + k + .5f), y = (int)floorf(cy + n / 2.f - k - .5f);
        covMax(g_act.covA, x, y, 255, s); covMax(g_act.covA, x + 1, y, 255, s); out.add(x, y); out.add(x + 1, y);
    }
}
enum DabKind { DAB_ROUND, DAB_SQUARE, DAB_NIB };
// line of dabs; dist is the running stroke length (for the stroke-distance shader input)
// Pixel perfect (the pencil's option, like Aseprite's): the freehand stroke's pixels are kept in order, and whenever
// the last three make an L (the middle one touching both others side-on while the outer two touch corner to corner)
// the middle one is taken back out, so a wobbly hand-drawn line stays a clean one-pixel staircase with no doubled
// corners. The stroke list starts again on every mouse press (ppReset).
static bool g_dabPP = false;
static std::vector<int> g_ppPts;   // x, y pairs, in drawing order
static void ppReset() { g_ppPts.clear(); }
static void ppAdd(int x, int y, u8 s, IRect& out) {
    auto& P = g_ppPts; size_t n = P.size();
    if (n >= 2 && P[n - 2] == x && P[n - 1] == y) return;
    covMax(g_act.covA, x, y, 255, s); out.add(x, y);
    P.push_back(x); P.push_back(y); n += 2;
    if (n < 6) return;
    int ax = P[n - 6], ay = P[n - 5], bx = P[n - 4], by = P[n - 3], cx = P[n - 2], cy = P[n - 1];
    bool diag = abs(ax - cx) == 1 && abs(ay - cy) == 1;
    bool side = abs(ax - bx) + abs(ay - by) == 1 && abs(cx - bx) + abs(cy - by) == 1;
    if (!diag || !side) return;
    P.erase(P.end() - 4, P.end() - 2);
    for (size_t k = 0; k + 1 < P.size(); k += 2) if (P[k] == bx && P[k + 1] == by) return;   /* the stroke crossed itself here earlier: keep it */
    if (bx >= 0 && by >= 0 && bx < g_doc.w && by < g_doc.h) { size_t i = (size_t)by * g_doc.w + bx; g_act.covA[i] = 0; out.add(bx, by); }
}
static void dabLine(float x0, float y0, float x1, float y1, float r, bool aa, int kind, float& dist, IRect& out) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (!aa && kind == DAB_ROUND && r <= 0.75f) {   // 1 px pencil: Bresenham so diagonals stay one pixel thin
        int ax = (int)floorf(x0), ay = (int)floorf(y0), bx = (int)floorf(x1), by = (int)floorf(y1);
        int sx = ax < bx ? 1 : -1, sy = ay < by ? 1 : -1, ex = abs(bx - ax), ey = -abs(by - ay), err = ex + ey;
        for (;;) {
            if (g_dabPP) ppAdd(ax, ay, (u8)((int)(dist / 4) & 255), out);
            else { covMax(g_act.covA, ax, ay, 255, (u8)((int)(dist / 4) & 255)); out.add(ax, ay); }
            if (ax == bx && ay == by) break;
            int e2 = 2 * err; if (e2 >= ey) { err += ey; ax += sx; } if (e2 <= ex) { err += ex; ay += sy; }
        }
        dist += len; return;
    }
    float step = tmax(0.5f, r * (aa ? 0.25f : 0.4f));
    int n = tmax(1, (int)ceilf(len / step));
    for (int i = (len > 0 ? 1 : 0); i <= n; i++) {
        float t = (float)i / n, x = x0 + dx * t, y = y0 + dy * t; u8 s = (u8)((int)((dist + len * t) / 4) & 255);
        if (!aa && kind == DAB_ROUND) { x = floorf(x) + .5f; y = floorf(y) + .5f; }
        if (kind == DAB_SQUARE) dabSquare(x, y, r, s, out); else if (kind == DAB_NIB) dabNib(x, y, r, s, out); else dabCircle(x, y, r, aa, s, out);
    }
    dist += len;
}

// ---- shapes: signed distance (negative inside), coverage from distance ----
static inline float inCov(float d, bool aa) { return aa ? tclamp(0.5f - d, 0.f, 1.f) : (d < 0 ? 1.f : 0.f); }
static float sdBox(float px, float py, float cx, float cy, float hx, float hy) {
    float qx = fabsf(px - cx) - hx, qy = fabsf(py - cy) - hy;
    float ox = tmax(qx, 0.f), oy = tmax(qy, 0.f);
    return sqrtf(ox * ox + oy * oy) + tmin(tmax(qx, qy), 0.f);
}
static float sdRoundBox(float px, float py, float cx, float cy, float hx, float hy, float r) { return sdBox(px, py, cx, cy, hx - r, hy - r) - r; }
static float sdEllipse(float px, float py, float cx, float cy, float rx, float ry) {
    float x = px - cx, y = py - cy; rx = tmax(rx, 0.5f); ry = tmax(ry, 0.5f);
    float k0 = sqrtf((x / rx) * (x / rx) + (y / ry) * (y / ry)), k1 = sqrtf((x / (rx * rx)) * (x / (rx * rx)) + (y / (ry * ry)) * (y / (ry * ry)));
    if (k1 < 1e-6f) return -tmin(rx, ry);
    return k0 * (k0 - 1) / k1;
}
static float sdPoly(float px, float py, const std::vector<float>& P) {   // P = x0,y0,x1,y1,... closed
    int n = (int)P.size() / 2; float d = 1e30f; bool inside = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        float ax = P[j * 2], ay = P[j * 2 + 1], bx = P[i * 2], by = P[i * 2 + 1];
        float ex = bx - ax, ey = by - ay, wx = px - ax, wy = py - ay;
        float t = tclamp((wx * ex + wy * ey) / tmax(ex * ex + ey * ey, 1e-6f), 0.f, 1.f);
        float qx = wx - ex * t, qy = wy - ey * t; d = tmin(d, qx * qx + qy * qy);
        if (((ay > py) != (by > py)) && (px < (bx - ax) * (py - ay) / (by - ay) + ax)) inside = !inside;
    }
    return inside ? -sqrtf(d) : sqrtf(d);
}
enum ShapeKind { SH_RECT, SH_ELLIPSE, SH_RRECT, SH_BUBBLE, SH_THOUGHT, SH_SHOUT };
static int g_bubbleStyle = 0;    // speech bubble tool: 0 speech, 1 thought (cloud), 2 zigzag (shout)
static u32 g_bubbleSeed = 1;     // a new one per bubble, so each cloud / zigzag comes out a bit different
static float bubbleRand(u32 seed, int i) { u32 h = seed * 2654435761u ^ (u32)(i + 1) * 2246822519u; h ^= h >> 15; h *= 2654435761u; h ^= h >> 13; return (h & 0xFFFFFF) / 16777216.f; }
// x0..x1, y0..y1 are pixel edges; lw = outline width; fill: 0 outline, 1 outline + fill, 2 fill only
static IRect shapeCov(int kind, float x0, float y0, float x1, float y1, float lw, int fill, bool aa) {
    if (x1 < x0) std::swap(x0, x1); if (y1 < y0) std::swap(y0, y1);
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hx = (x1 - x0) / 2, hy = (y1 - y0) / 2;
    float bodyB = y0 + (y1 - y0) * 0.78f;
    std::vector<float> tail;
    if (kind == SH_BUBBLE) { float w = x1 - x0; tail = { x0 + w * 0.18f, bodyB - lw - 1, x0 + w * 0.36f, bodyB - lw - 1, x0 + w * 0.08f, y1 }; }
    // thought bubble: a cloud of bumps round an ellipse, and a trail of shrinking puffs to the bottom-left corner
    struct Circ { float x, y, r; }; std::vector<Circ> puffs; float coreRx = 0, coreRy = 0, bcy = (y0 + bodyB) / 2, bhx = hx, bhy = (bodyB - y0) / 2;
    if (kind == SH_THOUGHT) {
        u32 sd = g_bubbleSeed; float rb = tmax(2.f, tmin(bhx, bhy) * (0.24f + 0.08f * bubbleRand(sd, 0)));
        float ex = tmax(1.f, bhx - rb * 1.12f - 0.5f), ey = tmax(1.f, bhy - rb * 1.12f - 0.5f);   // the biggest bump (1.1 rb) stays in the box
        coreRx = ex; coreRy = ey;   // the bumps sit on its edge, overlapping enough that the core's edge stays well inside them
        float per = 3.14159f * (3 * (ex + ey) - sqrtf((3 * ex + ey) * (ex + 3 * ey)));
        int n = tclamp((int)(per / (rb * 1.1f)), 6, 48); float a0 = bubbleRand(sd, 1) * 6.2832f;
        for (int i = 0; i < n; i++) {
            float a = a0 + (i + (bubbleRand(sd, 10 + i) - 0.5f) * 0.35f) * 6.2832f / n, r = rb * (0.88f + 0.22f * bubbleRand(sd, 100 + i));
            puffs.push_back({ cx + cosf(a) * ex, bcy + sinf(a) * ey, r });
        }
        // the trail: from the cloud's lower left edge to the corner, three puffs getting smaller
        float tx = x0 + (x1 - x0) * 0.08f, ty = y1, ax = cx - ex * 0.55f, ay = bcy + ey * 0.85f;
        float tr = tmax(1.5f, tmin(rb * 0.55f, (y1 - bodyB) * 0.42f));
        for (int k = 0; k < 3; k++) {
            float t = 0.38f + k * 0.29f + (bubbleRand(sd, 200 + k) - 0.5f) * 0.08f, r = tr * (1.f - k * 0.3f);
            float px = ax + (tx - ax) * t + (bubbleRand(sd, 210 + k) - 0.5f) * r * 0.6f, py = ay + (ty - ay) * t;
            px = tclamp(px, x0 + r, x1 - r); py = tclamp(py, y0 + r, y1 - r);
            puffs.push_back({ px, py, r });
        }
    }
    // zigzag (shout) bubble: a jagged star round an ellipse, one spike stretched out to the corner as the tail
    std::vector<float> star;
    if (kind == SH_SHOUT) {
        u32 sd = g_bubbleSeed; float per = 3.14159f * (bhx + bhy);
        int n = tclamp((int)(per / tmax(10.f, (lw + 8) * 2.2f)), 7, 28); float a0 = bubbleRand(sd, 1) * 6.2832f;
        float tx = x0 + (x1 - x0) * 0.08f, ty = y1, ta = atan2f(ty - bcy, tx - cx); int tailI = 0; float best = 1e9f;
        for (int i = 0; i < n; i++) { float a = a0 + i * 6.2832f / n, dd = fabsf(atan2f(sinf(a - ta), cosf(a - ta))); if (dd < best) { best = dd; tailI = i; } }
        for (int i = 0; i < n; i++) {
            float a = a0 + (i + (bubbleRand(sd, 10 + i) - 0.5f) * 0.3f) * 6.2832f / n, ro = 0.88f + 0.12f * bubbleRand(sd, 100 + i);
            float px = cx + cosf(a) * bhx * ro, py = bcy + sinf(a) * bhy * ro;
            if (i == tailI) { px = tx; py = ty; }
            star.push_back(tclamp(px, x0 + 0.5f, x1 - 0.5f)); star.push_back(tclamp(py, y0 + 0.5f, y1 - 0.5f));
            float ai = a0 + (i + 0.5f + (bubbleRand(sd, 300 + i) - 0.5f) * 0.3f) * 6.2832f / n, ri = 0.66f + 0.1f * bubbleRand(sd, 400 + i);
            star.push_back(cx + cosf(ai) * bhx * ri); star.push_back(bcy + sinf(ai) * bhy * ri);
        }
    }
    IRect out = mkRect((int)floorf(x0) - 1, (int)floorf(y0) - 1, (int)ceilf(x1 - x0) + 3, (int)ceilf(y1 - y0) + 3).clipped(g_doc.w, g_doc.h);
    float rr = tmin(16.f, tmin(hx, hy) * 0.5f);
    parRows(out.y0, out.y1, (i64)out.w() * (kind >= SH_BUBBLE ? 8 : 2), [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = out.x0; x < out.x1; x++) {
        float px = x + .5f, py = y + .5f, d;
        switch (kind) {
        case SH_ELLIPSE: d = sdEllipse(px, py, cx, cy, hx, hy); break;
        case SH_RRECT: d = sdRoundBox(px, py, cx, cy, hx, hy, rr); break;
        case SH_BUBBLE: {
            float bhy = (bodyB - y0) / 2; float br = tmin(16.f, tmin(hx, bhy) * 0.6f);
            d = tmin(sdRoundBox(px, py, cx, (y0 + bodyB) / 2, hx, bhy, br), sdPoly(px, py, tail));
            break;
        }
        case SH_THOUGHT: {
            d = sdEllipse(px, py, cx, bcy, coreRx, coreRy);
            for (auto& c : puffs) { float dx = px - c.x, dy = py - c.y; d = tmin(d, sqrtf(dx * dx + dy * dy) - c.r); }
            break;
        }
        case SH_SHOUT: d = sdPoly(px, py, star); break;
        default: d = sdBox(px, py, cx, cy, hx, hy);
        }
        float in = inCov(d, aa);
        if (in <= 0) continue;
        float inner = inCov(d + lw, aa);
        size_t i = (size_t)y * g_doc.w + x;
        if (fill == 2) { g_act.covB[i] = (u8)(in * 255); continue; }
        float ol = tclamp(in - inner, 0.f, 1.f);
        if (ol > 0) g_act.covA[i] = (u8)tmax((int)g_act.covA[i], (int)(ol * 255));
        if (fill == 1 && inner > 0) g_act.covB[i] = (u8)(inner * 255);
    } });
    return out;
}
// thick polyline into covA (lines, curves, polygon outlines)
static IRect segCov(float ax, float ay, float bx, float by, float lw, bool aa) {
    IRect out;
    if (!aa && lw <= 1.01f) { float d = 0; dabLine(ax, ay, bx, by, 0.5f, false, DAB_ROUND, d, out); return out; }
    float r = lw / 2;
    IRect bb = mkRect((int)floorf(tmin(ax, bx) - r - 1), (int)floorf(tmin(ay, by) - r - 1), (int)ceilf(fabsf(bx - ax) + 2 * r + 3), (int)ceilf(fabsf(by - ay) + 2 * r + 3)).clipped(g_doc.w, g_doc.h);
    float ex = bx - ax, ey = by - ay, l2 = tmax(ex * ex + ey * ey, 1e-6f);
    for (int y = bb.y0; y < bb.y1; y++) for (int x = bb.x0; x < bb.x1; x++) {
        float wx = x + .5f - ax, wy = y + .5f - ay, t = tclamp((wx * ex + wy * ey) / l2, 0.f, 1.f);
        float qx = wx - ex * t, qy = wy - ey * t, d = sqrtf(qx * qx + qy * qy) - r;
        float c = inCov(d, aa); if (c > 0) { covMax(g_act.covA, x, y, (int)(c * 255), 0); out.add(x, y); }
    }
    return out;
}
// polygon fill into a coverage buffer (scanlines, 4 sub-rows when smooth). P = x,y pairs (canvas coords)
static IRect polyFill(std::vector<u8>& cv, int W, int H, int offX, int offY, const std::vector<float>& P, bool aa) {
    int n = (int)P.size() / 2; IRect out; if (n < 3) return out;
    float minY = 1e30f, maxY = -1e30f; for (int i = 0; i < n; i++) { minY = tmin(minY, P[i * 2 + 1]); maxY = tmax(maxY, P[i * 2 + 1]); }
    int ya = tmax(0, (int)floorf(minY) - offY), yb = tmin(H - 1, (int)ceilf(maxY) - offY);
    int sub = aa ? 4 : 1; std::vector<float> acc(W), xs;
    for (int y = ya; y <= yb; y++) {
        std::fill(acc.begin(), acc.end(), 0.f); bool any = false;
        for (int s = 0; s < sub; s++) {
            float sy = y + offY + (s + .5f) / sub; xs.clear();
            for (int i = 0, j = n - 1; i < n; j = i++) {
                float ay = P[j * 2 + 1], by = P[i * 2 + 1];
                if ((ay > sy) != (by > sy)) xs.push_back(P[j * 2] + (sy - ay) / (by - ay) * (P[i * 2] - P[j * 2]) - offX);
            }
            std::sort(xs.begin(), xs.end());
            for (size_t k = 0; k + 1 < xs.size(); k += 2) {
                float xa = xs[k], xb = xs[k + 1];
                if (!aa) { for (int x = tmax(0, (int)ceilf(xa - .5f)); x < W && x + .5f < xb; x++) { acc[x] += 1; any = true; } continue; }
                int ia = tmax(0, (int)floorf(xa)), ib = tmin(W - 1, (int)floorf(xb));
                for (int x = ia; x <= ib; x++) { float ov = tmin((float)x + 1, xb) - tmax((float)x, xa); if (ov > 0) { acc[x] += ov / sub; any = true; } }
            }
        }
        if (!any) continue;
        for (int x = 0; x < W; x++) if (acc[x] > 0) { int v = (int)(tmin(acc[x], 1.f) * 255 + .5f); u8& c = cv[(size_t)y * W + x]; if (v > c) c = (u8)v; out.add(x, y); }
    }
    return out;
}
// flood fill from (x,y) on the snapshot; tol 0..255
static IRect floodCov(int sx, int sy, int tol) {
    IRect out; int W = g_doc.w, H = g_doc.h;
    if (sx < 0 || sy < 0 || sx >= W || sy >= H || !selAt(sx, sy)) return out;
    const auto& C = g_act.sc; const auto& F = g_act.sf;
    auto kind = [](u32 f) { u32 k = f & 255; return k == FX_OVER ? 0u : k; };   // "painted after the grass" is still plain paint
    u32 seed = C[(size_t)sy * W + sx], seedF = kind(F[(size_t)sy * W + sx]);
    std::vector<u8> ok((size_t)W * H);   // which pixels could be filled, worked out up front on several cores; 0 again once filled
    parRows(0, H, W, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < W; x++) {
        size_t i = (size_t)y * W + x; u32 c = C[i];
        ok[i] = kind(F[i]) == seedF && ((CA(seed) == 0 && CA(c) == 0) || (colorDist(c, seed) <= tol && selAt(x, y) > 0));
    } });
    auto match = [&](int x, int y) { return ok[(size_t)y * W + x] != 0; };
    std::vector<int> st; st.push_back(sx); st.push_back(sy);
    while (!st.empty()) {
        int y = st.back(); st.pop_back(); int x = st.back(); st.pop_back();
        if (!match(x, y)) continue;
        int l = x, r = x;
        while (l > 0 && match(l - 1, y)) l--;
        while (r < W - 1 && match(r + 1, y)) r++;
        bool upOpen = false, dnOpen = false;
        for (int i = l; i <= r; i++) {
            size_t k = (size_t)y * W + i; ok[k] = 0; g_act.covA[k] = 255;
            if (y > 0) { bool m = match(i, y - 1); if (m && !upOpen) { st.push_back(i); st.push_back(y - 1); } upOpen = m; }
            if (y < H - 1) { bool m = match(i, y + 1); if (m && !dnOpen) { st.push_back(i); st.push_back(y + 1); } dnOpen = m; }
        }
        out.add(mkRect(l, y, r - l + 1, 1));
    }
    return out;
}
// text into covA, top-left at (x,y), integer scale of the 12 px font
// the Text tool's text in its font and size; (x, y) is the top of the first line's capitals
static int textCapH() { const TGlyph& H = textGlyph('H', g_textAA); return H.h ? -H.y0 : textAscent() * 7 / 10; }
static IRect textCov(int x, int y, const std::string& s) {
    IRect out; float cx = (float)x; int base = y + textCapH(), lh = textLineH(); size_t i = 0;
    auto put = [&](const TGlyph& G, int gx, int gy) {
        for (int r = 0; r < G.h; r++) for (int k = 0; k < G.w; k++) { u8 a = G.cov[(size_t)r * G.w + k]; if (!a) continue; covMax(g_act.covA, gx + k, gy + r, a, 0); out.add(gx + k, gy + r); }
    };
    if (g_textVert) {   // columns of upright letters, each centred in its column
        int col = 0, row = 0, cw = textColW(), st = textVStep();
        while (i < s.size()) {
            u32 c = utf8Next(s, i);
            if (c == '\n') { col++; row = 0; continue; }
            const TGlyph& G = textGlyph(c, g_textAA); int mid = x + col * cw + cw / 2;
            put(G, mid - (int)lroundf(G.adv / 2) + G.x0, base + row * st + G.y0); row++;
        }
        return out;
    }
    while (i < s.size()) {
        u32 c = utf8Next(s, i);
        if (c == '\n') { cx = (float)x; base += lh; continue; }
        const TGlyph& G = textGlyph(c, g_textAA); int gx = (int)lroundf(cx) + G.x0, gy = base + G.y0;
        for (int r = 0; r < G.h; r++) for (int k = 0; k < G.w; k++) { u8 a = G.cov[(size_t)r * G.w + k]; if (!a) continue; covMax(g_act.covA, gx + k, gy + r, a, 0); out.add(gx + k, gy + r); }
        cx += G.adv;
    }
    return out;
}

// ---- floating selections ----
// lift the selected pixels of the active layer so they can be moved (transparent: pixels equal to 'key' stay behind)
static void selLift(bool transparent, u32 key) {
    auto& S = g_sel; if (!S.on || S.floating) return;
    S.L = g_doc.layers[g_doc.active]; Layer& L = *S.L;
    S.undoC = L.col; S.undoF = L.fx; S.baseC = L.col; S.baseF = L.fx;
    if (frontOpen(L)) { S.undoO = L.ov; S.baseO = L.ov; } else { S.undoO.clear(); S.baseO.clear(); }
    S.fc.assign((size_t)S.w * S.h, 0); S.ff.assign((size_t)S.w * S.h, 0);
    for (int y = 0; y < S.h; y++) for (int x = 0; x < S.w; x++) {
        size_t k = (size_t)y * S.w + x, i = (size_t)(S.y + y) * g_doc.w + (S.x + x); int m = S.m[k]; if (!m) continue;
        u32 c = L.col[i];
        if (transparent && colorDist(c, key) <= 2) { S.m[k] = 0; continue; }
        S.fc[k] = withA(c, CA(c) * m / 255); S.ff[k] = L.fx[i];
        int na = CA(c) * (255 - m) / 255; S.baseC[i] = na ? withA(c, na) : 0; if (!na) S.baseF[i] = 0;
        if (!S.baseO.empty() && S.baseO[i]) { FrontPx p = frontPrev(S.baseO[i], c, S.x + x, S.y + y); p.cv *= 1 - m / 255.f; S.baseO[i] = frontPack(p, ovGen(S.baseO[i]), na && frontLight(L.fx[i])); }
    }
    S.floating = true; S.touched = mkRect(S.x, S.y, S.w, S.h); S.what = "Move"; g_selGen++;
}
// put the floating pixels down at the selection's current position (layer = base + float)
static void selStamp(const IRect& clearOld) {
    auto& S = g_sel; if (!S.floating) return; Layer& L = *S.L; int W = g_doc.w;
    IRect o = clearOld.clipped(g_doc.w, g_doc.h);
    const bool front = !S.baseO.empty() && S.baseO.size() == L.ov.size();
    if (!o.empty()) parRows(o.y0, o.y1, o.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) { size_t i = (size_t)y * W + o.x0; memcpy(&L.col[i], &S.baseC[i], o.w() * 4); memcpy(&L.fx[i], &S.baseF[i], o.w() * 4); if (front) memcpy(&L.ov[i], &S.baseO[i], o.w() * 4); } });
    IRect n = mkRect(S.x, S.y, S.w, S.h).clipped(g_doc.w, g_doc.h);
    if (!n.empty()) parRows(n.y0, n.y1, n.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) {
        for (int x = n.x0; x < n.x1; x++) {
            size_t k = (size_t)(y - S.y) * S.w + (x - S.x), i = (size_t)y * W + x;
            u32 c = S.baseC[i], f = S.baseF[i]; blendInto(c, f, S.fc[k], S.ff[k], 255);
            L.col[i] = c; L.fx[i] = f;
            if (front) {
                L.ov[i] = S.baseO[i];
                if (CA(S.fc[k])) { FrontPx p = frontPrev(S.baseO[i], S.baseC[i], x, y); frontAdd(p, S.fc[k], CA(S.fc[k]) / 255.f); L.ov[i] = frontPack(p, g_doc.gen, frontLight(f)); }
            }
        }
    } });
    IRect u = o; u.add(n); S.touched.add(u); layerTouch(L, u, false);
}
static void selMoveTo(int nx, int ny) {
    auto& S = g_sel; if (!S.floating) return;
    IRect old = mkRect(S.x, S.y, S.w, S.h); S.x = nx; S.y = ny; selStamp(old);
}
static void selCommit() {
    auto& S = g_sel; if (!S.floating) return;
    IRect r = S.touched.clipped(g_doc.w, g_doc.h);
    bool sameSize = S.L->col.size() == S.undoC.size();
    if (!r.empty() && sameSize) pushPixelUndo(S.what, S.L, r, S.undoC, S.undoF, S.undoO);
    g_selGen++; S.floating = false; S.L.reset(); S.fc.clear(); S.ff.clear(); S.baseC.clear(); S.baseF.clear(); S.undoC.clear(); S.undoF.clear();
    S.baseC.shrink_to_fit(); S.baseF.shrink_to_fit(); S.undoC.shrink_to_fit(); S.undoF.shrink_to_fit(); std::vector<u32>().swap(S.baseO); std::vector<u32>().swap(S.undoO);
}
// float some pixels (paste) at (x,y) on the active layer
static void selPasteFloat(const std::vector<u32>& c, const std::vector<u32>& f, int w, int h, int x, int y) {
    selCommit();
    auto& S = g_sel; S.on = true; S.x = x; S.y = y; S.w = w; S.h = h; S.m.assign((size_t)w * h, 255);
    for (size_t i = 0; i < c.size(); i++) if (!CA(c[i])) S.m[i] = 0;
    S.L = g_doc.layers[g_doc.active]; S.undoC = S.L->col; S.undoF = S.L->fx; S.baseC = S.L->col; S.baseF = S.L->fx;
    if (frontOpen(*S.L)) { S.undoO = S.L->ov; S.baseO = S.L->ov; } else { S.undoO.clear(); S.baseO.clear(); }
    S.fc = c; S.ff = f; S.floating = true; S.touched = IRect(); S.what = "Paste"; g_selGen++;
    selStamp(IRect()); selBuildEdges();
}
// flip / rotate the floating pixels in place
static void selTransform(int op) {   // 0 flip h, 1 flip v, 2 rotate left, 3 rotate right
    auto& S = g_sel; if (!S.floating) return;
    int w = S.w, h = S.h, nw = op >= 2 ? h : w, nh = op >= 2 ? w : h;
    std::vector<u32> c((size_t)nw * nh), f((size_t)nw * nh); std::vector<u8> m((size_t)nw * nh);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int nx = x, ny = y;
        if (op == 0) nx = w - 1 - x; else if (op == 1) ny = h - 1 - y; else if (op == 2) { nx = y; ny = w - 1 - x; } else { nx = h - 1 - y; ny = x; }
        size_t s = (size_t)y * w + x, d = (size_t)ny * nw + nx; c[d] = S.fc[s]; f[d] = S.ff[s]; m[d] = S.m[s];
    }
    IRect old = mkRect(S.x, S.y, S.w, S.h);
    S.x += (w - nw) / 2; S.y += (h - nh) / 2; S.w = nw; S.h = nh; S.fc.swap(c); S.ff.swap(f); S.m.swap(m);
    S.what = "Transform selection"; g_selGen++;
    selStamp(old); selBuildEdges();
}
// goochie: rotate a selection by grabbing just outside it and dragging up / down. The pixels are always rotated from
// the ones first lifted (by the total angle), so turning it back and forth many times never smears it. Nearest
// pixel, so pixel art and shader paint stay crisp.
static struct SelRot { std::vector<u32> c, f, tc, tf; std::vector<u8> m, tm; int w = 0, h = 0, gen = -1; float ang = 0, startAng = 0, cx = 0, cy = 0; } g_selRot;
static void selRotateBegin() {
    auto& S = g_sel; if (!S.floating) return;
    auto& R = g_selRot;
    if (R.gen != g_selGen || R.c.empty()) {   // a new (or since flipped / pasted) selection: start from it
        R.c = S.fc; R.f = S.ff; R.m = S.m; R.w = S.w; R.h = S.h; R.ang = 0; R.gen = g_selGen;
    }
    R.startAng = R.ang; R.cx = S.x + S.w * .5f; R.cy = S.y + S.h * .5f;   // turns round the middle (wherever it's been moved)
}
static void selRotateTo(float ang) {
    auto& S = g_sel; auto& R = g_selRot; if (!S.floating || R.c.empty()) return;
    R.ang = ang;
    float cs = cosf(ang), sn = sinf(ang);
    float hw = R.w * .5f, hh = R.h * .5f;
    float ex = fabsf(hw * cs) + fabsf(hh * sn), ey = fabsf(hw * sn) + fabsf(hh * cs);
    int nw = tmax(1, (int)ceilf(ex * 2 - 1e-3f)), nh = tmax(1, (int)ceilf(ey * 2 - 1e-3f));
    float ccx = R.cx, ccy = R.cy;
    std::vector<u32>&c = R.tc, &f = R.tf; std::vector<u8>& m = R.tm;   // last turn's buffers, used again
    c.resize((size_t)nw * nh); f.resize(c.size()); m.resize(c.size());
    parRows(0, nh, (i64)nw * 2, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < nw; x++) {
        float dx = x + .5f - nw * .5f, dy = y + .5f - nh * .5f;
        int sx = (int)floorf(dx * cs + dy * sn + hw), sy = (int)floorf(-dx * sn + dy * cs + hh);   // back into the source
        size_t d = (size_t)y * nw + x;
        if (sx < 0 || sy < 0 || sx >= R.w || sy >= R.h) { c[d] = f[d] = 0; m[d] = 0; continue; }
        size_t s = (size_t)sy * R.w + sx; c[d] = R.c[s]; f[d] = R.f[s]; m[d] = R.m[s];
    } });
    IRect old = mkRect(S.x, S.y, S.w, S.h);
    S.x = (int)lroundf(ccx - nw * .5f); S.y = (int)lroundf(ccy - nh * .5f); S.w = nw; S.h = nh;
    S.fc.swap(c); S.ff.swap(f); S.m.swap(m); S.what = "Rotate selection";
    selStamp(old); selBuildEdges();
}
