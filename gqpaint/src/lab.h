#pragma once
#include "iconkit.h"
// ---------------------------------------------------------------- the Lab ----------------------------------------------------------------
// GQPaint's extra tools (100 in sets A-E, art-style tools from F on) each have a button in the Lab panel next to
// the toolbox (drawn in app.h). Each one is a small LabTool: a name, a hint, a 16 x 16 icon written in iconkit's drawing language and up to three callbacks. The framework does the
// rest: undo (one step per use), the selection mask, the size / strength / variant options, the brush outline,
// line / box previews, and "linger" time for tools that keep moving after you let go.
//
// How a tool gets called (LabCtx carries where, how big, which colour...):
//   LK_BRUSH  step() for every dab along the stroke (spaced about r / 3 apart), and once on the press
//   LK_HOLD   step() every frame while the button is held (ctx.dt is the frame time), wherever the cursor is
//   LK_CLICK  step() once on the press
//   LK_LINE   drag out a line (previewed); step() once on release with (sx, sy) -> (x, y)
//   LK_BOX    drag out a box (previewed); step() once on release with the box corners (sx, sy) and (x, y)
// begin() runs on the press before anything else, end() when the use is over (after any linger).
// linger > 0: after release step() keeps being called every frame with held = false for that many seconds
// (set ctx.done = true to stop sooner). Starting anything else finishes a lingering tool at once.
//
// Pixel helpers work on the active layer. lsrc* read the layer as it was when the press started (a snapshot),
// lget reads it as it is now. Writes respect the selection and are recorded for undo automatically.

enum LabKind { LK_BRUSH, LK_HOLD, LK_CLICK, LK_LINE, LK_BOX };
struct LabCtx {
    int W = 0, H = 0;          // canvas size
    float x = 0, y = 0;        // where the tool is now (canvas px; the dab for brushes)
    float px = 0, py = 0;      // the previous dab / frame position
    float sx = 0, sy = 0;      // where the press started
    float r = 8, size = 16;    // radius (size / 2) and size, from the size option
    float str = 0.5f;          // strength 0..1, from the strength bar
    int variant = 0;           // 0..3, from the variant option (when the tool has variants)
    int btn = 0;               // 0 left, 1 right
    u32 c1 = 0, c2 = 0;        // colour to paint with (fg on left-click, bg on right-click) and the other one
    float dt = 0;              // seconds since the previous step (HOLD and linger frames; brush dabs get the frame time)
    float t = 0;               // seconds since the press
    float time = 0;            // the animation clock (shader paints loop every 4 s)
    bool held = true;          // the button is still down
    int step = 0;              // how many times step() has run in this use
    u32 seed = 1;              // random per use
    float dist = 0;            // distance travelled along the stroke
    bool done = false;         // set it to end a lingering tool early
};
struct LabTool {
    const char* name;
    const char* hint;
    const char* icon;          // iconkit drawing commands (see iconkit.h)
    int kind;
    float linger;
    void (*begin)(LabCtx&);
    void (*step)(LabCtx&);
    void (*end)(LabCtx&);
    const char* variants;      // up to 4 names separated by '|', or nullptr
    int defSize;               // the size it starts at (px)
};

// ---- state (g_lab, g_labSizeTmp and g_labStrength are in state.h) ----
static std::vector<int> g_labSizes;         // each tool remembers its own size (g_labSizeTmp is the current one's)
static std::vector<u8> g_labVar;            // and its own variant
static LabCtx LC;
static bool g_labOn = false, g_labHeld = false, g_labLinger = false; static float g_labLingerLeft = 0;
static IRect g_labStepDirty;
static double g_labLastT = 0;

// ---- small helpers for tools ----
static inline float lclampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int lclampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float lhash(int x, int y, u32 s) { u32 k = (u32)x * 73856093u ^ (u32)y * 19349663u ^ s * 83492791u; k ^= k >> 13; k *= 0x5bd1e995u; k ^= k >> 15; return (k & 0xFFFF) / 65535.f; }
static inline float lnoise(float x, float y, u32 s) {   // smooth value noise 0..1
    int ix = (int)floorf(x), iy = (int)floorf(y); float u = x - ix, v = y - iy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    float a = lhash(ix, iy, s), b = lhash(ix + 1, iy, s), c = lhash(ix, iy + 1, s), d = lhash(ix + 1, iy + 1, s);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
static inline float lfbm(float x, float y, u32 s) { return lnoise(x, y, s) * 0.5f + lnoise(x * 2.03f, y * 2.03f, s + 1) * 0.3f + lnoise(x * 4.1f, y * 4.1f, s + 2) * 0.2f; }
static u32 g_labRng = 12345;
static inline float lrand() { g_labRng = g_labRng * 1664525u + 1013904223u; return (g_labRng >> 8) / 16777216.f; }   // 0..1
static inline float lrands() { return lrand() * 2.f - 1.f; }                                                         // -1..1
static inline int lrandi(int n) { return n <= 0 ? 0 : (int)(lrand() * n) % n; }
static inline u32 lrgb(int r, int g, int b, int a = 255) { return RGBA(lclampi(r, 0, 255), lclampi(g, 0, 255), lclampi(b, 0, 255), lclampi(a, 0, 255)); }
static inline u32 lmix(u32 a, u32 b, float t) {
    t = lclampf(t, 0.f, 1.f);
    return RGBA((int)(CR(a) + (CR(b) - (int)CR(a)) * t), (int)(CG(a) + (CG(b) - (int)CG(a)) * t), (int)(CB(a) + (CB(b) - (int)CB(a)) * t), (int)(CA(a) + (CA(b) - (int)CA(a)) * t));
}
static inline int lluma(u32 c) { return (CR(c) * 77 + CG(c) * 150 + CB(c) * 29) >> 8; }
static inline void lhsv(u32 c, float& h, float& s, float& v) { rgb2hsv(CR(c), CG(c), CB(c), h, s, v); h *= 360.f; }   // h 0..360 (like lfromhsv), s, v 0..1
static inline u32 lfromhsv(float h, float s, float v, int a = 255) {
    h = fmodf(h, 360.f); if (h < 0) h += 360.f; s = lclampf(s, 0, 1); v = lclampf(v, 0, 1);
    float c = v * s, x = c * (1 - fabsf(fmodf(h / 60.f, 2.f) - 1)), m = v - c, r = 0, g = 0, b = 0;
    if (h < 60) { r = c; g = x; } else if (h < 120) { r = x; g = c; } else if (h < 180) { g = c; b = x; } else if (h < 240) { g = x; b = c; } else if (h < 300) { r = x; b = c; } else { r = c; b = x; }
    return lrgb((int)lroundf((r + m) * 255), (int)lroundf((g + m) * 255), (int)lroundf((b + m) * 255), a);
}
static inline u32 lwitha(u32 c, int a) { return withA(c, lclampi(a, 0, 255)); }
static inline bool lin(int x, int y) { return x >= 0 && y >= 0 && x < g_doc.w && y < g_doc.h; }

// read: the snapshot (as it was at the press) or the layer now; out-of-canvas reads clamp to the edge
static inline u32 lsrc(int x, int y) { x = lclampi(x, 0, g_doc.w - 1); y = lclampi(y, 0, g_doc.h - 1); return g_act.sc[(size_t)y * g_doc.w + x]; }
static inline u32 lsrcfx(int x, int y) { x = lclampi(x, 0, g_doc.w - 1); y = lclampi(y, 0, g_doc.h - 1); return g_act.sf[(size_t)y * g_doc.w + x]; }
static inline u32 lget(int x, int y) { x = lclampi(x, 0, g_doc.w - 1); y = lclampi(y, 0, g_doc.h - 1); return g_act.L->col[(size_t)y * g_doc.w + x]; }
static inline u32 lgetfx(int x, int y) { x = lclampi(x, 0, g_doc.w - 1); y = lclampi(y, 0, g_doc.h - 1); return g_act.L->fx[(size_t)y * g_doc.w + x]; }
static u32 lbilin(const std::vector<u32>& b, float fx, float fy) {   // bilinear, premultiplied so clear pixels don't bleed dark
    fx -= .5f; fy -= .5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float u = fx - x0, v = fy - y0;
    int W = g_doc.w, H = g_doc.h; float acc[4] = { 0, 0, 0, 0 };
    for (int k = 0; k < 4; k++) {
        int xx = lclampi(x0 + (k & 1), 0, W - 1), yy = lclampi(y0 + (k >> 1), 0, H - 1); float w = ((k & 1) ? u : 1 - u) * ((k >> 1) ? v : 1 - v);
        u32 c = b[(size_t)yy * W + xx]; float a = CA(c) / 255.f * w; acc[0] += CR(c) * a; acc[1] += CG(c) * a; acc[2] += CB(c) * a; acc[3] += a;
    }
    if (acc[3] <= 1e-5f) return 0;
    return lrgb((int)lroundf(acc[0] / acc[3]), (int)lroundf(acc[1] / acc[3]), (int)lroundf(acc[2] / acc[3]), (int)lroundf(acc[3] * 255));
}
static inline u32 lsample(float x, float y) { return lbilin(g_act.sc, x, y); }        // snapshot, bilinear
static inline u32 lsampleNow(float x, float y) { return lbilin(g_act.L->col, x, y); } // layer now, bilinear

// write
static inline void ltouch(int x, int y) { g_labStepDirty.add(x, y); }
static inline void lsetfx(int x, int y, u32 c, u32 f) {   // colour + shader word, through the selection mask
    if (!lin(x, y)) return; int s = selAt(x, y); if (s <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L;
    if (s >= 255) { L.col[i] = c; L.fx[i] = f; } else { L.col[i] = lmix(L.col[i], c, s / 255.f); if (s >= 128) L.fx[i] = f; }
    ltouch(x, y);
}
static inline void lset(int x, int y, u32 c) { lsetfx(x, y, c, 0); }                    // plain colour
static inline void lcopy(int x, int y, int fromX, int fromY) { lsetfx(x, y, lsrc(fromX, fromY), lsrcfx(fromX, fromY)); }   // keeps shader paint
static inline void lblend(int x, int y, u32 c, float a) {   // paint c over what's there with coverage a (0..1); c's own alpha counts too
    if (!lin(x, y) || a <= 0) return; int s = selAt(x, y); if (s <= 0) return;
    if (!CA(c) && CA(LC.c1) && CA(LC.c2)) return;   // an empty pixel being moved around adds nothing; only the transparent colour, when picked, clears
    size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L; u32 dc = L.col[i], df = L.fx[i];
    blendInto(dc, df, c, 0, lclampi((int)lroundf(a * s), 0, 255)); L.col[i] = dc; L.fx[i] = df; ltouch(x, y);
}
static inline void lpaint(int x, int y, float a, bool second = false) {   // the user's paint (colour / pattern / shader) with coverage a
    if (!lin(x, y) || a <= 0) return; int s = selAt(x, y); if (s <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L; u32 pc, pf;
    paintAt(second ? g_act.pb : g_act.pa, x, y, (u8)((int)LC.dist & 255), pc, pf);
    u32 dc = L.col[i], df = L.fx[i]; blendInto(dc, df, pc, pf, lclampi((int)lroundf(a * s), 0, 255)); L.col[i] = dc; L.fx[i] = df; ltouch(x, y);
}
static inline void lerase(int x, int y, float a) {
    if (!lin(x, y) || a <= 0) return; int s = selAt(x, y); if (s <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L; int na = (int)(CA(L.col[i]) * (1.f - lclampf(a * s / 255.f, 0, 1)));
    L.col[i] = na ? withA(L.col[i], na) : 0; if (!na) L.fx[i] = 0; ltouch(x, y);
}
// iterate the pixels of a disc / box / line (inside the canvas); d = distance from the centre over r (0..1)
template<class F> static void ldisc(float cx, float cy, float r, F f) {
    int x0 = tmax(0, (int)floorf(cx - r)), x1 = tmin(g_doc.w - 1, (int)ceilf(cx + r)), y0 = tmax(0, (int)floorf(cy - r)), y1 = tmin(g_doc.h - 1, (int)ceilf(cy + r));
    float rr = tmax(r, 0.5f);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float dx = x + .5f - cx, dy = y + .5f - cy, d = sqrtf(dx * dx + dy * dy) / rr; if (d <= 1.f) f(x, y, d); }
}
template<class F> static void lbox(int x0, int y0, int x1, int y1, F f) {   // corners in any order, inclusive
    if (x0 > x1) std::swap(x0, x1); if (y0 > y1) std::swap(y0, y1);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(g_doc.w - 1, x1); y1 = tmin(g_doc.h - 1, y1);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) f(x, y);
}
template<class F> static void lline(float x0, float y0, float x1, float y1, F f) {   // f(x, y, t) at about 1 px steps, t 0..1
    float dx = x1 - x0, dy = y1 - y0; int n = tmax(1, (int)ceilf(sqrtf(dx * dx + dy * dy)));
    for (int i = 0; i <= n; i++) { float t = (float)i / n; f(x0 + dx * t, y0 + dy * t, t); }
}
static void lpaintDot(float cx, float cy, float r, float a, bool second = false) {   // a soft-edged round dab of the user's paint
    ldisc(cx, cy, r + 0.5f, [&](int x, int y, float d) { float e = tmin(1.f, (1.f - d) * (r + .5f)); lpaint(x, y, a * e, second); });
}
static void lblendDot(float cx, float cy, float r, u32 c, float a) {
    ldisc(cx, cy, r + 0.5f, [&](int x, int y, float d) { float e = tmin(1.f, (1.f - d) * (r + .5f)); lblend(x, y, c, a * e); });
}
static void lpaintLine(float x0, float y0, float x1, float y1, float r, float a, bool second = false) {   // round-capped line of paint
    float minx = tmin(x0, x1) - r - 1, maxx = tmax(x0, x1) + r + 1, miny = tmin(y0, y1) - r - 1, maxy = tmax(y0, y1) + r + 1;
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
    lbox((int)floorf(minx), (int)floorf(miny), (int)ceilf(maxx), (int)ceilf(maxy), [&](int x, int y) {
        float qx = x + .5f - x0, qy = y + .5f - y0, t = L2 > 0 ? lclampf((qx * dx + qy * dy) / L2, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t;
        float d = sqrtf(ex * ex + ey * ey); if (d > r + .5f) return; lpaint(x, y, a * tmin(1.f, r + .5f - d), second);
    });
}
static void lblendLine(float x0, float y0, float x1, float y1, float r, u32 c, float a) {
    float minx = tmin(x0, x1) - r - 1, maxx = tmax(x0, x1) + r + 1, miny = tmin(y0, y1) - r - 1, maxy = tmax(y0, y1) + r + 1;
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
    lbox((int)floorf(minx), (int)floorf(miny), (int)ceilf(maxx), (int)ceilf(maxy), [&](int x, int y) {
        float qx = x + .5f - x0, qy = y + .5f - y0, t = L2 > 0 ? lclampf((qx * dx + qy * dy) / L2, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t;
        float d = sqrtf(ex * ex + ey * ey); if (d > r + .5f) return; lblend(x, y, c, a * tmin(1.f, r + .5f - d));
    });
}
// a tiny 3 x 5 font for tools that stamp text (digits, capitals and a few signs); returns the advance
static const char* LFONT = "0:7,5,5,5,7|1:2,6,2,2,7|2:7,1,7,4,7|3:7,1,3,1,7|4:5,5,7,1,1|5:7,4,7,1,7|6:7,4,7,5,7|7:7,1,2,2,2|8:7,5,7,5,7|9:7,5,7,1,7|"
    "A:2,5,7,5,5|B:6,5,6,5,6|C:3,4,4,4,3|D:6,5,5,5,6|E:7,4,6,4,7|F:7,4,6,4,4|G:3,4,5,5,3|H:5,5,7,5,5|I:7,2,2,2,7|J:1,1,1,5,2|K:5,5,6,5,5|L:4,4,4,4,7|M:5,7,7,5,5|"
    "N:6,5,5,5,5|O:2,5,5,5,2|P:6,5,6,4,4|Q:2,5,5,6,3|R:6,5,6,5,5|S:3,4,2,1,6|T:7,2,2,2,2|U:5,5,5,5,7|V:5,5,5,5,2|W:5,5,7,7,5|X:5,5,2,5,5|Y:5,5,2,2,2|Z:7,1,2,4,7|"
    "!:2,2,2,0,2|?:6,1,2,0,2|.:0,0,0,0,2|-:0,0,7,0,0|+:0,2,7,2,0|::0,2,0,2,0|/:1,1,2,4,4|#:5,7,5,7,5|%:5,1,2,4,5|$:3,6,2,3,6|*:5,2,7,2,5|=:0,7,0,7,0|':2,2,0,0,0";
static bool lglyph(char ch, int rows[5]) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    for (const char* p = LFONT; *p; ) {
        if (p[0] == ch && p[1] == ':') { const char* q = p + 2; for (int k = 0; k < 5; k++) { rows[k] = *q - '0'; q += 2; } return true; }
        while (*p && *p != '|') p++; if (*p) p++;
    }
    return false;
}
template<class F> static float ltext(float x, float y, float scale, const char* s, F plot) {   // plot(x, y) for each lit cell (scale x scale px)
    float cx = x;
    for (; *s; s++) {
        int rows[5]; if (*s == ' ' || !lglyph(*s, rows)) { cx += 4 * scale; continue; }
        for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) if (rows[r] >> (2 - c) & 1)
            for (int yy = 0; yy < (int)ceilf(scale); yy++) for (int xx = 0; xx < (int)ceilf(scale); xx++) plot((int)floorf(cx + c * scale) + xx, (int)floorf(y + r * scale) + yy);
        cx += 4 * scale;
    }
    return cx - x;
}

// overlay drawing (UI pixels over the canvas) for a tool's own preview: call only from the overlay hook
static inline void lovPset(float cx, float cy, u32 c) { pset((int)floorf((originX() + cx * g_zoom) / g_scale), (int)floorf((originY() + cy * g_zoom) / g_scale), c); }

#include "lab_tools_a.h"
#include "lab_tools_b.h"
#include "lab_tools_c.h"
#include "lab_tools_d.h"
#include "lab_tools_e.h"
#include "lab_tools_f.h"
#include "lab_tools_g.h"
#include "lab_tools_h.h"
#include "lab_tools_i.h"
// sets still to come are picked up as soon as their file exists
#if __has_include("lab_tools_j.h")
#include "lab_tools_j.h"
#define LAB_HAVE_J 1
#endif
#if __has_include("lab_tools_k.h")
#include "lab_tools_k.h"
#define LAB_HAVE_K 1
#endif
#if __has_include("lab_tools_l.h")
#include "lab_tools_l.h"
#define LAB_HAVE_L 1
#endif
#if __has_include("lab_tools_m.h")
#include "lab_tools_m.h"
#define LAB_HAVE_M 1
#endif
#if __has_include("lab_tools_n.h")
#include "lab_tools_n.h"
#define LAB_HAVE_N 1
#endif
#if __has_include("lab_tools_o.h")
#include "lab_tools_o.h"
#define LAB_HAVE_O 1
#endif
#if __has_include("lab_tools_p.h")
#include "lab_tools_p.h"
#define LAB_HAVE_P 1
#endif

static std::vector<const LabTool*> g_labTools;
// the sets, in order. In the Lab panel next to the toolbox each run of sets with the same name is one group
// (a header, then a button per tool)
struct LabSet { char letter; const char* name; int first, count; };
static std::vector<LabSet> g_labSets;
static void labRegister() {
    if (!g_labTools.empty()) return;
    auto add = [](char letter, const char* name, const LabTool* t, size_t n) {
        g_labSets.push_back({ letter, name, (int)g_labTools.size(), (int)n });
        for (size_t i = 0; i < n; i++) g_labTools.push_back(&t[i]);
    };
#define LAB_ADD(L, name) add(#L[0], name, LAB_TOOLS_##L, sizeof LAB_TOOLS_##L / sizeof LAB_TOOLS_##L[0])
    LAB_ADD(A, "Pixel societies");
    LAB_ADD(B, "Optics and glass");
    LAB_ADD(C, "Living things");
    LAB_ADD(D, "Mark-making");
    LAB_ADD(E, "Media eras");
    LAB_ADD(F, "Art styles");
    LAB_ADD(G, "Art styles");
    LAB_ADD(H, "Art styles");
    LAB_ADD(I, "Art styles");
#ifdef LAB_HAVE_J
    LAB_ADD(J, "Art styles");
#endif
#ifdef LAB_HAVE_K
    LAB_ADD(K, "More tools");
#endif
#ifdef LAB_HAVE_L
    LAB_ADD(L, "GIF tools");
#endif
#ifdef LAB_HAVE_M
    LAB_ADD(M, "GIF tools");
#endif
#ifdef LAB_HAVE_N
    LAB_ADD(N, "GIF tools");
#endif
#ifdef LAB_HAVE_O
    LAB_ADD(O, "GIF tools");
#endif
#ifdef LAB_HAVE_P
    LAB_ADD(P, "GIF tools");
#endif
#undef LAB_ADD
    g_labSizes.resize(g_labTools.size()); g_labVar.assign(g_labTools.size(), 0);
    for (size_t i = 0; i < g_labTools.size(); i++) g_labSizes[i] = g_labTools[i]->defSize > 0 ? g_labTools[i]->defSize : 24;
    g_labSizeTmp = g_labSizes[0];
}
static int labCount() { labRegister(); return (int)g_labTools.size(); }
static const LabTool& labCur() { labRegister(); return *g_labTools[tclamp(g_lab, 0, (int)g_labTools.size() - 1)]; }
static int labVariantCount(const LabTool& t) { if (!t.variants) return 0; int n = 1; for (const char* p = t.variants; *p; p++) if (*p == '|') n++; return tmin(n, 4); }
static std::string labVariantName(const LabTool& t, int k) {
    if (!t.variants) return ""; const char* p = t.variants;
    for (int i = 0; i < k && *p; i++) { while (*p && *p != '|') p++; if (*p) p++; }
    std::string s; while (*p && *p != '|') s += *p++; return s;
}
static void labSelect(int i) {
    labRegister(); i = (i % labCount() + labCount()) % labCount();
    g_labSizes[g_lab] = g_labSizeTmp; g_lab = i; g_labSizeTmp = g_labSizes[i];
}
// icons: rendered once from the drawing commands
static std::vector<std::vector<u32>> g_labIconCache;
static const u32* labIconPx(int i) {
    labRegister(); if (g_labIconCache.size() != g_labTools.size()) g_labIconCache.assign(g_labTools.size(), {});
    auto& v = g_labIconCache[i]; if (v.empty()) { v.resize(256); renderIcon(g_labTools[i]->icon ? g_labTools[i]->icon : "O8,8,6,m", v.data()); }
    return v.data();
}
static void drawLabIcon(int x, int y, int i, int scale = 1) {
    const u32* px = labIconPx(i);
    for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++) if (px[r * 16 + c]) { if (scale == 1) pset(x + c, y + r, px[r * 16 + c]); else fillRect(x + c * scale, y + r * scale, scale, scale, px[r * 16 + c]); }
}

// ---- running a tool ----
static void labFlush() {
    if (g_labStepDirty.empty() || !g_act.on) return;
    IRect r = g_labStepDirty.clipped(g_doc.w, g_doc.h); g_labStepDirty = IRect();
    if (r.empty()) return; g_act.dirty.add(r); layerTouch(*g_act.L, r);
}
static void labCallStep() {
    const LabTool& T = labCur(); if (!T.step) return;
    g_labRng ^= LC.seed * 2654435761u + (u32)LC.step;
    T.step(LC); LC.step++; labFlush();
}
static void labFinish() {   // the use is over: end(), one undo step
    if (!g_labOn) return;
    const LabTool& T = labCur(); LC.held = false;
    if (T.end) { T.end(LC); labFlush(); }
    g_labOn = g_labHeld = g_labLinger = false;
    if (g_act.on) actEnd();
}
static void labFillCtx(int btn, float cx, float cy) {
    LC = LabCtx(); LC.W = g_doc.w; LC.H = g_doc.h; LC.x = LC.px = LC.sx = cx; LC.y = LC.py = LC.sy = cy;
    LC.size = (float)tmax(1, g_labSizeTmp); LC.r = LC.size / 2.f; LC.str = g_labStrength / 100.f; LC.variant = g_labVar.empty() ? 0 : g_labVar[g_lab];
    LC.btn = btn; LC.c1 = btn == 1 ? g_bg : g_fg; LC.c2 = btn == 1 ? g_fg : g_bg; LC.time = (float)g_fxTime;
    LC.seed = (u32)(rndf() * 16777215.f) + 1; LC.held = true;
}
static void labDown(int btn, float cx, float cy) {
    labFinish();
    labRegister(); const LabTool& T = labCur();
    selCommit(); actBegin(T.name); setupPaint(btn);
    labFillCtx(btn, cx, cy); g_labOn = true; g_labHeld = true; g_labLinger = false; g_labLastT = g_now; g_labStepDirty = IRect();
    if (T.begin) { T.begin(LC); labFlush(); }
    if (T.kind == LK_BRUSH || T.kind == LK_CLICK || T.kind == LK_HOLD) { LC.dt = 1.f / 60; labCallStep(); }
}
static void labMove(float cx, float cy) {
    if (!g_labOn || !g_labHeld) return;
    const LabTool& T = labCur();
    if (T.kind == LK_BRUSH) {
        float dx = cx - LC.x, dy = cy - LC.y, d = sqrtf(dx * dx + dy * dy), sp = tmax(1.f, LC.r / 3.f);
        if (d < sp) return;
        int n = (int)(d / sp); float ox = LC.x, oy = LC.y;
        for (int i = 1; i <= n; i++) {
            float t = (float)i * sp / d; LC.px = LC.x; LC.py = LC.y; LC.x = ox + dx * t; LC.y = oy + dy * t; LC.dist += sp;
            labCallStep();
        }
    } else { LC.px = LC.x; LC.py = LC.y; LC.dist += sqrtf((cx - LC.x) * (cx - LC.x) + (cy - LC.y) * (cy - LC.y)); LC.x = cx; LC.y = cy; }
}
static void labUp(float cx, float cy) {
    if (!g_labOn || !g_labHeld) return;
    const LabTool& T = labCur(); g_labHeld = false; LC.held = false;
    if (T.kind == LK_LINE || T.kind == LK_BOX) {
        LC.px = LC.x; LC.py = LC.y; LC.x = cx; LC.y = cy;
        if (T.kind == LK_BOX || fabsf(cx - LC.sx) + fabsf(cy - LC.sy) >= 1) labCallStep();
    }
    if (T.linger > 0) { g_labLinger = true; g_labLingerLeft = T.linger; return; }
    labFinish();
}
static void labFrame(double dt) {   // every frame: HOLD tools while held, and lingering tools
    if (!g_labOn) return;
    const LabTool& T = labCur();
    LC.t += (float)dt; LC.time = (float)g_fxTime; LC.dt = (float)dt;
    if (g_labHeld) { if (T.kind == LK_HOLD) labCallStep(); return; }
    if (g_labLinger) {
        LC.held = false; labCallStep();
        g_labLingerLeft -= (float)dt;
        if (LC.done || g_labLingerLeft <= 0) labFinish();
    }
}
// run a tool on its own (self-test / contact sheet): press at (x0, y0), drag to (x1, y1), let go, run out the linger
static void labRunScripted(int idx, float x0, float y0, float x1, float y1, int btn = 0) {
    labSelect(idx); const LabTool& T = labCur();
    labDown(btn, x0, y0);
    int steps = 24;
    for (int i = 1; i <= steps; i++) {
        float t = (float)i / steps, x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t;
        if (T.kind == LK_BRUSH) { x += sinf(t * 6.2831853f) * 20.f; }
        labMove(x, y); labFrame(1.0 / 30);
    }
    if (T.kind == LK_HOLD) for (int i = 0; i < 30; i++) labFrame(1.0 / 30);
    labUp(x1, y1);
    for (int i = 0; i < 600 && g_labOn; i++) labFrame(1.0 / 30);
    labFinish();
}
// the preview while dragging a line / box, and the brush outline
static void labDrawOverlay(int phase) {
    if (g_tool != T_LAB) return;
    const LabTool& T = labCur();
    if (g_labOn && g_labHeld && (T.kind == LK_LINE || T.kind == LK_BOX)) {
        int ax = cxToUI(LC.sx), ay = cyToUI(LC.sy), bx = cxToUI(LC.x), by = cyToUI(LC.y);
        if (T.kind == LK_LINE) antsLine(ax, ay, bx, by, phase);
        else { antsLine(ax, ay, bx, ay, phase); antsLine(bx, ay, bx, by, phase); antsLine(bx, by, ax, by, phase); antsLine(ax, by, ax, ay, phase); }
    }
}
// the strength bar in the left options box
static IRect labStrengthBar() { return mkRect(LY.optA.x0 + 3, LY.optA.y0 + 44, 41, 19); }
static void labStrengthAt(int mx) { IRect b = labStrengthBar(); g_labStrength = tclamp((int)lroundf((mx - (b.x0 + 1)) * 100.f / (b.w() - 3)), 0, 100); }
static void labDrawStrength(const IRect& b) {
    fillRect(b.x0, b.y0, b.w(), b.h(), C_WHITE); rectOutline(b.x0, b.y0, b.w(), b.h(), C_DARK);
    int fw = (int)lroundf((b.w() - 2) * g_labStrength / 100.f);
    for (int x = 0; x < fw; x++) { int h = 1 + x * (b.h() - 4) / tmax(1, b.w() - 3); fillRect(b.x0 + 1 + x, b.y1 - 2 - h, 1, h, HEX(0xC000C0)); }
}
// the picker: all the lab tools in a grid
struct LabPicker : Dialog {
    int cols = 16, cell = 26, hover = -1;   // wide enough to fit the smallest interface (800 x 460)
    LabPicker() { title = fmt("Lab: %d more tools", labCount()); int n = labCount(), rows = (n + cols - 1) / cols; w = cols * cell + 20; h = 24 + rows * cell + 56; }
    IRect cellR(int i) const { return mkRect(bx() + 10 + (i % cols) * cell, by() + 8 + (i / cols) * cell, cell, cell); }
    void drawBody() override {
        int n = labCount();
        for (int i = 0; i < n; i++) {
            IRect c = cellR(i); bool on = i == g_lab;
            if (on) { for (int y = c.y0 + 1; y < c.y1 - 1; y++) for (int x = c.x0 + 1; x < c.x1 - 1; x++) pset(x, y, ((x + y) & 1) ? C_WHITE : C_FACE); bevelToolDown(c.x0, c.y0, c.w(), c.h()); }
            else bevelTool(c.x0, c.y0, c.w(), c.h());
            drawLabIcon(c.x0 + 5 + (on ? 1 : 0), c.y0 + 5 + (on ? 1 : 0), i);
        }
        int show = hover >= 0 ? hover : g_lab; const LabTool& T = *g_labTools[show];
        IRect f = frame(); int ty = f.y1 - 44;
        drawText(f.x0 + 10, ty, fmt("%d. %s", show + 1, T.name), C_TEXT);
        auto lines = wrapText(T.hint, f.w() - 20); for (int k = 0; k < (int)lines.size() && k < 2; k++) drawText(f.x0 + 10, ty + 14 + k * 13, lines[k], C_DARK);
    }
    int hit(int x, int y) const { for (int i = 0; i < labCount(); i++) if (cellR(i).has(x, y)) return i; return -1; }
    void mouseMove(int x, int y) override { hover = hit(x, y); }
    void mouseUp(int x, int y, int b) override { int i = hit(x, y); if (i >= 0 && b == 0) { labSelect(i); setTool(T_LAB); closed = true; } }
    void key(int k, int) override {
        if (k == K_ESC) { closed = true; return; }
        if (k == K_ENTER) { setTool(T_LAB); closed = true; return; }
        if (k == K_LEFT) labSelect(g_lab - 1); if (k == K_RIGHT) labSelect(g_lab + 1);
        if (k == K_UP) labSelect(g_lab - cols); if (k == K_DOWN) labSelect(g_lab + cols);
    }
};
static void labOpenPicker() { finishPending(); pushDialog(new LabPicker()); }
