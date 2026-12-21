// fonts.h - turns the strokes in glyphs.h into everything that can be typed or stamped: crisp 1-pixel bitmaps for the
// editor, and distance fields for 24 scalable families, two user-drawn families and every icon. Then draws text.
#pragma once
#include "engine.h"

struct Family { const char* name; float thick, thin, serif; int smooth; float xs, slant; int cap, fx, mono; };
enum { FX_NONE, FX_HOLLOW, FX_DOUBLE, FX_STENCIL, FX_DOTS, FX_SCAN, FX_WAVE, FX_DRIP, FX_GRID, FX_ROUGH, FX_NIB, FX_TOP };
static const Family FAM[] = {   // strokes thick (vertical) / thin (horizontal), serif length, rounding, width, slant, square caps, effect, monospace
    { "Vesper",          .42f, .42f, 0,    0, 1,     0,     0, FX_NONE, 0 }, { "Vesper Round",    .42f, .42f, 0,    1, 1,     0,     0, FX_NONE, 0 }, { "Vesper Light",    .17f, .17f, 0,    1, 1,     0,     0, FX_NONE, 0 }, { "Vesper Black",    .78f, .62f, 0,    0, 1.12f, 0,     1, FX_NONE, 0 },
    { "Vesper Narrow",   .46f, .34f, 0,    0, .68f,  0,     0, FX_NONE, 0 }, { "Vesper Wide",     .40f, .46f, 0,    1, 1.5f,  0,     0, FX_NONE, 0 }, { "Dusk Serif",      .40f, .22f, .75f, 1, 1.08f, 0,     1, FX_NONE, 0 }, { "Dusk Slab",       .46f, .40f, .9f,  0, 1.15f, 0,     1, FX_NONE, 0 },
    { "Midnight",        .60f, .19f, .8f,  1, 1.12f, 0,     1, FX_NONE, 0 }, { "Typewriter",      .26f, .24f, .8f,  1, 1.05f, 0,     0, FX_ROUGH, 1 }, { "Nib Italic",      .20f, .20f, 0,    1, .92f,  .22f,  0, FX_NIB,  0 }, { "Stencil",         .62f, .50f, 0,    0, 1.05f, 0,     1, FX_STENCIL, 0 },
    { "Neon Tube",       .60f, .60f, 0,    1, 1.15f, 0,     0, FX_HOLLOW, 0 }, { "Double Line",    .72f, .72f, 0,    0, 1.15f, 0,     1, FX_DOUBLE, 0 }, { "Marquee",        .40f, .40f, 0,    0, 1.15f, 0,     0, FX_DOTS, 0 }, { "Broadcast",       .62f, .62f, 0,    1, 1.05f, 0,     0, FX_SCAN, 0 },
    { "Haunted",         .38f, .34f, 0,    1, 1.05f, 0,     0, FX_WAVE, 0 }, { "Drip",            .34f, .34f, 0,    1, 1.05f, 0,     0, FX_DRIP, 0 }, { "Bubble",          .95f, .90f, 0,    1, 1.3f,  0,     0, FX_NONE, 0 }, { "Blocks",          .50f, .50f, 0,    0, 1,     0,     1, FX_GRID, 0 },
    { "Rough Print",     .50f, .44f, .5f,  0, 1.05f, 0,     1, FX_ROUGH, 0 }, { "Backslant",      .46f, .30f, 0,    1, 1,    -.2f,   0, FX_NONE, 0 }, { "Top Heavy",      .30f, .30f, 0,    1, 1.05f, 0,     0, FX_TOP,  0 }, { "Vesper Mono",     .38f, .38f, 0,    0, 1,     0,     0, FX_NONE, 1 },
};
static const int FAMS = sizeof(FAM) / sizeof(FAM[0]), F_PIX = 4, F_SDF = 4, F_UVEC = F_SDF + FAMS, FONTS = F_UVEC + 2;
static const Family UFAM = { "User", .42f, .42f, 0, 1, 1, 0, 0, FX_NONE, 0 };
static const float SU = 3.2f, SO = 5.6f, SPREAD = 6;   // pixels per grid unit, cell origin, distance range
static const int SDF_Y = 192, ICO_Y = SDF_Y + ((FAMS + 2) * 96 + 63) / 64 * 40, PIX_X = 1024, PICO_Y = 50;
static const int T_DISC = 96, T_PUFF = 97, T_RING = 98, T_SPARK = 99, T_LEAFLET = 100, T_FLAKE = 101, T_CHIP = 102;   // engine textures in the last atlas row

typedef std::vector<std::vector<vec3>> Strokes;
static u8 g_pix[2][95][12]; static u8 g_pw[4][95]; static float g_vmin[3][95], g_vmax[3][95];

static Strokes parseStrokes(const std::string& s) {
    Strokes r; size_t i = 0; while (i < s.size()) { if (s[i] == ' ') { i++; continue; } std::vector<vec3> l; while (i + 1 < s.size() && s[i] != ' ' && s[i + 1] != ' ') { l.push_back(V((float)(s[i] - '0'), (float)(s[i + 1] - '0'), 0)); i += 2; } if (l.empty()) { i++; continue; } r.push_back(l); } return r;
}
static const u8* pixGlyph(int f, int c) { return f < 2 ? g_pix[f][c] : P.pix[f - 2][c]; }
static void rasterStroke(const Strokes& st, int w, int h, const std::function<void(int, int)>& set) {
    for (const auto& l : st) { if (l.size() == 1) set((int)l[0].x, (int)l[0].y); for (size_t i = 0; i + 1 < l.size(); i++) { int x0 = (int)l[i].x, y0 = (int)l[i].y, x1 = (int)l[i + 1].x, y1 = (int)l[i + 1].y, n = tmax(abs(x1 - x0), abs(y1 - y0)); for (int k = 0; k <= n; k++) { int x = n ? (int)floorf(x0 + (x1 - x0) * k / (float)n + .5f) : x0, y = n ? (int)floorf(y0 + (y1 - y0) * k / (float)n + .5f) : y0; if (x >= 0 && y >= 0 && x < w && y < h) set(x, y); } } }
}
static void put(int x, int y, u8 r, u8 g, u8 b, u8 a) { u8* p = &R.atlasPx[((size_t)y * ATLAS_W + x) * 4]; p[0] = r; p[1] = g; p[2] = b; p[3] = a; }

// round off gentle corners (the 45 degree chamfers), leave sharp ones alone
static void roundOff(std::vector<vec3>& l, int iters) {
    for (int it = 0; it < iters && l.size() > 2; it++) { bool closed = len(l.front() - l.back()) < .01f; std::vector<vec3> o; int n = (int)l.size(); if (!closed) o.push_back(l[0]);
        for (int i = closed ? 0 : 1; i < n - 1; i++) { vec3 a = l[i ? i - 1 : n - 2], b = l[i], c = l[i + 1]; if (len(a - b) < .01f || len(c - b) < .01f) { o.push_back(b); continue; } if (dot(norm(b - a), norm(c - b)) > .6f) { float k = it ? .27f : .3f; o.push_back(mix(b, a, k)); o.push_back(mix(b, c, k)); } else o.push_back(b); }
        if (closed) o.push_back(o[0]); else o.push_back(l[n - 1]); l = o; }
}
struct Seg { vec3 a, b; float t; };
static void rasterField(Strokes st, const Family& f, int cx, int cy, int w, int h, float unit, float org, u32 seed) {
    std::vector<vec3> ends, joins; for (auto& l : st) { if (l.size() > 1 && len(l.front() - l.back()) > .01f) { ends.push_back(l[0]); ends.push_back(l[1]); ends.push_back(l[l.size() - 1]); ends.push_back(l[l.size() - 2]); } for (size_t i = 1; i + 1 < l.size(); i++) joins.push_back(l[i]); if (f.smooth) roundOff(l, 2); }
    std::vector<Seg> sg; std::vector<vec3> dots;
    for (auto& l : st) { if (l.size() == 1) { Seg s = { l[0], l[0], tmax(f.thick, f.thin) * 1.25f }; sg.push_back(s); }
        for (size_t i = 0; i + 1 < l.size(); i++) { vec3 d = l[i + 1] - l[i]; float ln = len(d); if (ln < 1e-4f) continue; float v = fabsf(d.y) / ln; if (fabsf(d.x) > .01f && fabsf(d.y) > .01f) v = d.x * d.y > 0 ? .8f : .45f; Seg s = { l[i], l[i + 1], lerpf(f.thin, f.thick, v) }; sg.push_back(s); }
        if (f.fx == FX_DOTS) { float acc = 0; for (size_t i = 0; i + 1 < l.size(); i++) { float ln = len(l[i + 1] - l[i]); while (acc <= ln + .01f) { dots.push_back(mix(l[i], l[i + 1], ln > 0 ? acc / ln : 0)); acc += 1.0f; } acc -= ln; } if (l.size() == 1) dots.push_back(l[0]); } }
    if (f.serif > 0) for (size_t i = 0; i < ends.size(); i += 2) { vec3 e = ends[i], d = ends[i] - ends[i + 1]; if (fabsf(d.y) > fabsf(d.x) * .9f) { Seg s = { e + V(-f.serif, 0, 0), e + V(f.serif, 0, 0), tmin(f.thin, .3f) }; sg.push_back(s); } else if (f.thin < .3f && fabsf(d.y) < .01f) { Seg s = { e, e + V(0, .7f, 0), f.thin }; sg.push_back(s); } }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        vec3 p = V((x + .5f - org) / unit, (y + .5f - org) / unit, 0);
        if (f.fx == FX_WAVE) { p.x += sinf(p.y * 2.1f + seed) * .28f; p.y += sinf(p.x * 1.9f + seed * 2.f) * .22f; }
        if (f.fx == FX_GRID) { p.x = floorf(p.x + .5f); p.y = floorf(p.y + .5f); }
        float d = 99;
        for (const Seg& s : sg) { vec3 ab = s.b - s.a, ap = p - s.a; float l2 = dot(ab, ab), u = l2 > 0 ? clampf(dot(ap, ab) / l2, 0, 1) : 0, q, t = s.t; if (f.fx == FX_DRIP) t += .5f * smooth(3, 8, p.y); if (f.fx == FX_TOP) t += .5f * smooth(5, 0, p.y);
            if (f.cap && l2 > 0) { float l = sqrtf(l2); vec3 n = ab * (1 / l); float al = dot(ap, n), ac = fabsf(ap.x * n.y - ap.y * n.x); float ex = tmax(tmax(-al, al - l) - t, ac - t); q = ex; }   // square caps
            else { vec3 v = p - (s.a + ab * u); if (f.fx == FX_NIB) { float m = 99; for (int k = -3; k <= 3; k++) m = tmin(m, len(v - V(k * .14f, -k * .10f, 0))); q = m - t; } else q = len(v) - t; }
            d = tmin(d, q); }
        if (f.fx == FX_DRIP) for (size_t i = 0; i < ends.size(); i += 2) { vec3 e = ends[i]; float l = .6f + 1.0f * hashf((int)i, 1, seed); if (e.y > 5 && e.y + l < 9.2f) { float yy = clampf(p.y, e.y, e.y + l); d = tmin(d, len(p - V(e.x, yy, 0)) - .22f - .2f * (yy - e.y) / l); } }
        if (f.fx == FX_DOTS) { d = 99; for (vec3 q : dots) d = tmin(d, len(p - q) - .36f); }
        if (f.fx == FX_HOLLOW) d = fabsf(d + .12f) - .14f;
        if (f.fx == FX_DOUBLE) d = fabsf(d + .16f) - .15f;
        if (f.fx == FX_STENCIL) for (vec3 q : joins) d = tmax(d, .16f - fabsf((p.x - q.x) + (p.y - q.y)) * .7f - tmax(0.f, len(p - q) - .9f) * 2);
        if (f.fx == FX_SCAN) d = tmax(d, .13f - fabsf(p.y - floorf(p.y) - .5f) * 1.0f);
        if (f.fx == FX_ROUGH) d += (tnoise(p.x * 2.5f + seed, p.y * 2.5f, 64, seed) - .5f) * .28f;
        float a = clampf(.5f - d * unit / (2 * SPREAD), 0, 1); put(cx + x, cy + y, 255, 255, 255, (u8)(a * 255 + .5f));
    }
}
static void famCell(int fam, int c, int& x, int& y) { int i = fam * 96 + c; x = i % 64 * 32; y = SDF_Y + i / 64 * 40; }
static void extents(const std::string& s, float& lo, float& hi) { lo = 99; hi = -99; for (auto& l : parseStrokes(s)) for (vec3 p : l) { lo = tmin(lo, p.x); hi = tmax(hi, p.x); } if (lo > hi) { lo = 0; hi = 1.4f; } }
static void bakeVecGlyph(int u, int c) { int x, y; famCell(FAMS + u, c, x, y); rasterField(parseStrokes(P.vec[u][c]), UFAM, x, y, 32, 40, SU, SO, c); extents(P.vec[u][c], g_vmin[1 + u][c], g_vmax[1 + u][c]); R.touchAtlas(y, y + 40); }
static void bakePixGlyph(int f, int c) {
    const u8* g = pixGlyph(f, c); int w = 0; for (int y = 0; y < 12; y++) for (int x = 0; x < 8; x++) { bool on = g[y] >> x & 1; if (on) w = tmax(w, x + 1); put(PIX_X + c * 8 + x, f * 12 + y, 255, 255, 255, on ? 255 : 0); } g_pw[f][c] = (u8)(w ? w : 3); R.touchAtlas(f * 12, f * 12 + 12);
}
static void bakeIcon(int i) {
    Strokes s = parseStrokes(P.icons[i]); int x = PIX_X + i % 100 * 10, y = PICO_Y + i / 100 * 10; for (int k = 0; k < 100; k++) put(x + k % 10, y + k / 10, 255, 255, 255, 0); rasterStroke(s, 9, 9, [&](int a, int b) { put(x + a, y + b, 255, 255, 255, 255); }); R.touchAtlas(y, y + 10);
    Family f = UFAM; f.thick = f.thin = .40f; f.smooth = 1; int cx = i % 64 * 32, cy = ICO_Y + i / 64 * 32; rasterField(s, f, cx, cy, 32, 32, 3, 4, i); R.touchAtlas(cy, cy + 32);
}
static void initFontDefaults() {   // the built-in pixel font comes from the strokes; user fonts start as copies
    memset(g_pix, 0, sizeof g_pix); for (int c = 0; c < 95; c++) { Strokes s = parseStrokes(VESPER[c]); float lo, hi; extents(VESPER[c], lo, hi); if (s.size()) for (auto& l : s) for (vec3& p : l) p.x -= lo; rasterStroke(s, 8, 12, [&](int x, int y) { g_pix[0][c][y] |= 1 << x; }); for (int y = 0; y < 12; y++) g_pix[1][c][y] = g_pix[0][c][y] | (u8)(g_pix[0][c][y] << 1); }
}
static void bakeAll() {
    for (int f = 0; f < 4; f++) for (int c = 0; c < 95; c++) bakePixGlyph(f, c);
    static bool once = false; if (!once) { once = true; for (int f = 0; f < FAMS; f++) for (int c = 0; c < 95; c++) { int x, y; famCell(f, c, x, y); rasterField(parseStrokes(VESPER[c]), FAM[f], x, y, 32, 40, SU, SO, c); } for (int c = 0; c < 95; c++) extents(VESPER[c], g_vmin[0][c], g_vmax[0][c]);
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { float dx = (x - 31.5f) / 32, dy = (y - 31.5f) / 32, r = sqrtf(dx * dx + dy * dy); float n = tnoise(x / 8.f, y / 8.f, 8, 9); int bx, by; slotXY(T_DISC, bx, by); by += y; put(x, by, 255, 255, 255, (u8)(255 * smooth(1, .1f, r))); put(64 + x, by, 255, 255, 255, (u8)(200 * smooth(.95f, .2f, r + n * .45f))); put(128 + x, by, 255, 255, 255, (u8)(255 * smooth(.18f, 0, fabsf(r - .78f)))); put(192 + x, by, 255, 255, 255, (u8)(255 * clampf(.05f / (fabsf(dx * dy) * 6 + .04f) - .12f, 0, 1) * smooth(1, .3f, r)));
            float u = (dx + dy) * .7071f, v = (dy - dx) * .7071f, b = .42f * (1 - u * u), a = atan2f(dy, dx), q = fabsf(sinf(a * 3)) * r; put(256 + x, by, 255, 255, 255, (u8)(255 * smooth(b, b - .08f, fabsf(v)) * (fabsf(v) < .035f ? .55f : 1))); put(320 + x, by, 255, 255, 255, (u8)(255 * smooth(.14f, .05f, q) * smooth(.98f, .9f, r))); put(384 + x, by, 255, 255, 255, fabsf(dx) < .7f && fabsf(dy) < .42f ? 255 : 0); } }
    for (int u = 0; u < 2; u++) for (int c = 0; c < 95; c++) bakeVecGlyph(u, c); for (int i = 0; i < ICON_COUNT; i++) bakeIcon(i); for (int i = 0; i < IMGS; i++) imageToAtlas(i); R.touchAtlas(0, ATLAS_H);
}
static std::string fontName(int f) { static const char* PN[2] = { "Vesper Pixel", "Vesper Pixel Bold" }; if (f < 2) return PN[f]; if (f < F_PIX) return P.pixName[f - 2]; if (f < F_UVEC) return FAM[f - F_SDF].name; return P.vecName[f - F_UVEC]; }

// ------------------------------------------------------------------ 2D drawing, in internal pixels
struct Col { u8 r, g, b, a; };
static Col C(int r, int g, int b, int a = 255) { Col c = { (u8)r, (u8)g, (u8)b, (u8)a }; return c; }
static Col C(const u8* p) { return C(p[0], p[1], p[2], p[3]); }
static Col fade(Col c, float k) { c.a = (u8)(c.a * clampf(k, 0, 1)); return c; }
static Col mixc(Col a, Col b, float t) { return C((int)lerpf(a.r, b.r, t), (int)lerpf(a.g, b.g, t), (int)lerpf(a.b, b.b, t), (int)lerpf(a.a, b.a, t)); }
struct Rect { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };
struct Gfx {
    std::vector<UiV>* o; std::vector<Rect> clips; Rect clip;
    void begin(std::vector<UiV>* v) { o = v; o->clear(); clips.clear(); clip = Rect{ 0, 0, (float)R.W, (float)R.H }; }
    void push(Rect r) { clips.push_back(clip); float x0 = tmax(r.x, clip.x), y0 = tmax(r.y, clip.y), x1 = tmin(r.x + r.w, clip.x + clip.w), y1 = tmin(r.y + r.h, clip.y + clip.h); clip = Rect{ x0, y0, tmax(0.f, x1 - x0), tmax(0.f, y1 - y0) }; }
    void pop() { clip = clips.back(); clips.pop_back(); }
    void vert(float x, float y, float u, float v, Col c, int m, int p1, int p2) { UiV q = { x, y, u, v, c.r, c.g, c.b, c.a, (u8)m, (u8)p1, (u8)p2, 0 }; o->push_back(q); }
    void tri3(vec3 a, vec3 b, vec3 c, Col k) { vert(a.x, a.y, 0, 0, k, 0, 0, 0); vert(b.x, b.y, 0, 0, k, 0, 0, 0); vert(c.x, c.y, 0, 0, k, 0, 0, 0); }
    void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, Col t, Col b, int mode = 0, int p1 = 0, int p2 = 0, float shear = 0) {
        float cx1 = clip.x + clip.w, cy1 = clip.y + clip.h; if (x1 <= clip.x || y1 <= clip.y || x0 >= cx1 || y0 >= cy1 || x1 <= x0 || y1 <= y0) return; float du = (u1 - u0) / (x1 - x0), dv = (v1 - v0) / (y1 - y0), H = y1 - y0, Y0 = y0;
        if (x0 < clip.x) { u0 += (clip.x - x0) * du; x0 = clip.x; } if (y0 < clip.y) { v0 += (clip.y - y0) * dv; y0 = clip.y; } if (x1 > cx1) { u1 -= (x1 - cx1) * du; x1 = cx1; } if (y1 > cy1) { v1 -= (y1 - cy1) * dv; y1 = cy1; }
        Col a = mixc(t, b, (y0 - Y0) / H), c = mixc(t, b, (y1 - Y0) / H); float s0 = shear * (1 - (y0 - Y0) / H * 2) * H * .5f, s1 = shear * (1 - (y1 - Y0) / H * 2) * H * .5f;
        vert(x0 + s0, y0, u0, v0, a, mode, p1, p2); vert(x1 + s0, y0, u1, v0, a, mode, p1, p2); vert(x1 + s1, y1, u1, v1, c, mode, p1, p2); vert(x0 + s0, y0, u0, v0, a, mode, p1, p2); vert(x1 + s1, y1, u1, v1, c, mode, p1, p2); vert(x0 + s1, y1, u0, v1, c, mode, p1, p2);
    }
    void rect(float x, float y, float w, float h, Col c) { quad(x, y, x + w, y + h, 0, 0, 0, 0, c, c); }
    void grad(float x, float y, float w, float h, Col t, Col b) { quad(x, y, x + w, y + h, 0, 0, 0, 0, t, b); }
    void box(float x, float y, float w, float h, Col c, float t = 1) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < .01f) return; if (tmax(x0, x1) < clip.x || tmax(y0, y1) < clip.y || tmin(x0, x1) > clip.x + clip.w || tmin(y0, y1) > clip.y + clip.h) return; dx *= w * .5f / l; dy *= w * .5f / l; vec3 a = V(x0 - dy, y0 + dx, 0), b = V(x0 + dy, y0 - dx, 0), d = V(x1 - dy, y1 + dx, 0), e = V(x1 + dy, y1 - dx, 0); tri3(a, b, e, c); tri3(a, e, d, c); }
    void disc(float x, float y, float r, Col c, int n = 20) { for (int i = 0; i < n; i++) { float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n; tri3(V(x, y, 0), V(x + cosf(a) * r, y + sinf(a) * r, 0), V(x + cosf(b) * r, y + sinf(b) * r, 0), c); } }
    void rrect(float x, float y, float w, float h, float r, Col t, Col b) {   // rows of the rounded ends, then the body
        r = floorf(tmin(r, tmin(w, h) * .5f)); auto at = [&](float yy) { return mixc(t, b, yy / h); };
        for (int i = 0; i < (int)r; i++) { float in = r - sqrtf(tmax(0.f, r * r - (r - i - .5f) * (r - i - .5f))); in = floorf(in + .5f); rect(x + in, y + i, w - 2 * in, 1, at((float)i)); rect(x + in, y + h - 1 - i, w - 2 * in, 1, at(h - 1 - i)); } grad(x, y + r, w, h - 2 * r, at(r), at(h - r));
    }
    void image(float x, float y, float w, float h, int slot, Col c = C(255, 255, 255)) { int sx, sy; slotXY(slot, sx, sy); float u = (float)sx, v = (float)sy; quad(x, y, x + w, y + h, u, v, u + 63.999f, v + 63.999f, c, c, 1); }
    void icon(float x, float y, int i, Col c, int k = 1) { x = floorf(x); y = floorf(y); float u = PIX_X + i % 100 * 10.f, v = PICO_Y + i / 100 * 10.f; quad(x, y, x + 9 * k, y + 9 * k, u, v, u + 9, v + 9, c, c, 1); }
    void bigIcon(float x, float y, float s, int i, Col c, Col c2, float weight = 0, float soft = 0) { float u = i % 64 * 32.f, v = ICO_Y + i / 64 * 32.f, k = s / 24; x -= 4 * k; y -= 4 * k; quad(x, y, x + 32 * k, y + 32 * k, u + .5f, v + .5f, u + 31.5f, v + 31.5f, c, c2, 2, clampi((int)(128 + weight * 127), 0, 255), clampi((int)(soft * 255), 0, 255)); }
    int textW(const std::string& s, int f = 0) { int w = 0; for (char ch : s) { int c = (u8)ch - 32; if (c >= 0 && c < 95) w += g_pw[f][c] + 1; } return w ? w - 1 : 0; }
    void text(float x, float y, const std::string& s, Col c, int f = 0, int k = 1) { x = floorf(x); y = floorf(y); for (char ch : s) { int i = (u8)ch - 32; if (i < 0 || i >= 95) continue; float u = PIX_X + i * 8.f, v = f * 12.f; if (i) quad(x, y, x + 8 * k, y + 12 * k, u, v, u + 8, v + 12, c, c, 1); x += (g_pw[f][i] + 1) * k; } }
    std::string fit(const std::string& s, float w) { if (textW(s) <= w) return s; std::string t = s; while (t.size() && textW(t + "..") > w) t.pop_back(); return t + ".."; }
    void textFit(float x, float y, float w, const std::string& s, Col c) { text(x, y, fit(s, w), c); }

    // ---- styled text with any font. size = cap height in pixels
    float adv(const TextStyle& t, int c, float size) { if (t.font < F_PIX) { int k = tmax(1, (int)(size / 8 + .5f)); return (g_pw[t.font][c] + 1 + floorf(t.spacing)) * k; } int fi = t.font - F_SDF; const Family& f = fi < FAMS ? FAM[fi] : UFAM; int m = fi < FAMS ? 0 : fi - FAMS + 1; float w = f.mono ? 4 : g_vmax[m][c] - g_vmin[m][c]; if (!c) w = f.mono ? 4.f : 1.6f; return ((w + 1.0f + f.thick * 1.1f + (f.serif > 0 ? f.serif * .6f : 0)) * f.xs + t.spacing) * size / 7; }
    float styleW(const std::string& s, const TextStyle& t, float size) { float w = 0; for (char ch : s) { int c = (u8)ch - 32; if (c >= 0 && c < 95) w += adv(t, c, size); } return w; }
    void glyphRun(float x, float y, const std::string& s, const TextStyle& t, float size, Col top, Col bot, float weight, float soft, float time, int base) {
        int n = base; for (char ch : s) { int c = (u8)ch - 32; if (c < 0 || c >= 95) continue; float a = adv(t, c, size), ox = 0, oy = 0; if (t.wave > 0) oy = sinf(time * 5 + n * .6f) * t.wave * size * .1f; if (t.shake > 0) { ox = (hashf(n, (int)(time * 24), 1) - .5f) * t.shake * size * .1f; oy += (hashf(n, (int)(time * 24), 2) - .5f) * t.shake * size * .1f; }
            if (c) { if (t.font < F_PIX) { int k = tmax(1, (int)(size / 8 + .5f)); float u = PIX_X + c * 8.f, v = t.font * 12.f, px = floorf(x + ox), py = floorf(y + oy); quad(px, py, px + 8 * k, py + 12 * k, u, v, u + 8, v + 12, top, bot, 1, 0, 0, t.italic * .35f); }
                else { int fi = t.font - F_SDF; const Family& f = fi < FAMS ? FAM[fi] : UFAM; int m = fi < FAMS ? 0 : fi - FAMS + 1, cx, cy; famCell(fi, c, cx, cy); float k = size / 7 / SU, kx = k * f.xs, lo = g_vmin[m][c]; if (f.mono) lo -= (4 - (g_vmax[m][c] - lo)) * .5f; float px = x + ox + ((f.thick + (f.serif > 0 ? f.serif * .5f : 0)) * SU - SO - lo * SU) * kx, py = y + oy - SO * k; quad(px, py, px + 32 * kx, py + 40 * k, cx + .5f, cy + .5f, cx + 31.5f, cy + 39.5f, top, bot, 2, clampi((int)(128 + weight * 127), 0, 255), clampi((int)(soft * 255), 0, 255), t.italic * .35f + f.slant); } }
            x += a; n++; }
    }
    void styled(float x, float y, std::string s, const TextStyle& t, float scale, float time, float alpha = 1, int reveal = 1 << 30) {   // x is the left, middle or right edge, by alignment
        float size = t.size * scale; if (t.upper) for (char& c : s) c = (char)toupper((u8)c); size_t p = 0; int base = 0;
        while (p <= s.size()) { size_t e = s.find('\n', p); if (e == std::string::npos) e = s.size(); std::string l = s.substr(p, e - p); float w = styleW(l, t, size), lx = x - (t.align == 1 ? w * .5f : t.align == 2 ? w : 0); if (base + (int)l.size() > reveal) l = l.substr(0, tmax(0, reveal - base)); Col top = fade(C(t.col), alpha), bot = t.grad ? fade(C(t.col2), alpha) : top, oc = fade(C(t.outCol), alpha);
            if (t.shadow > 0) glyphRun(lx + t.shadow * scale, y + t.shadow * scale, l, t, size, fade(oc, .8f), fade(oc, .8f), t.weight + t.outline * .1f, 0, time, base);
            if (t.glow > 0 && t.font >= F_SDF) glyphRun(lx, y, l, t, size, fade(top, .55f * tmin(1.f, t.glow)), fade(bot, .55f * tmin(1.f, t.glow)), t.weight + .35f, .55f, time, base);
            if (t.outline > 0) { if (t.font >= F_SDF) glyphRun(lx, y, l, t, size, oc, oc, tmin(.95f, t.weight + t.outline * .22f), 0, time, base); else for (int k = 0; k < 8; k++) { static const int D[8][2] = { {1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1} }; glyphRun(lx + D[k][0], y + D[k][1], l, t, size, oc, oc, 0, 0, time, base); } }
            glyphRun(lx, y, l, t, size, top, bot, t.weight, 0, time, base); if (t.underline && l.size()) rect(lx, y + size * 1.22f, styleW(l, t, size), tmax(1.f, size * .07f), top);
            base += (int)(e - p); if (e == s.size()) break; p = e + 1; y += size * 1.65f; }
    }
};
static Gfx G;
