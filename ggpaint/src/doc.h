#pragma once
// The document: a stack of layers. Each pixel has a colour (RGBA8) and an fx word: byte 0 = shader paint id
// (0 = plain colour), byte 1 = distance along the stroke, byte 2 = stroke seed. The colour of a shader
// pixel is the "base" colour the shader works from.
#include "fxcpu.h"

struct Layer {
    std::string name;
    bool visible = true;
    float opacity = 1.f;
    std::vector<u32> col, fx;
    std::vector<u32> ov;         // which paint is in front of which balloons (see "in front of the balloons" below); empty until needed
    mutable IRect gpuDirty;     // what still has to be sent to the GPU
    mutable int gpuSlot = -1;    // which texture array slot holds it
    int version = 0;             // bumps on every change (thumbnails)
    mutable bool grass = false;  // has swaying grass pixels (found while uploading to the GPU, or set by the Grass tool)
    int thumbVer = -1; double thumbAt = 0; std::vector<u32> thumb;
};
typedef std::shared_ptr<Layer> LayerP;

// a bouncy ball's settings, exactly as the screen shader gets them (see ballEval in shaders/screen.frag)
struct BallRow { float v[5][4]; };
static const int MAX_BALLS = 512;
// goochie: floating balloons. They float over the whole picture (on top of every layer), each bobbing up and down
// (and swaying a little) at its own phase, on the shader loop so GIFs loop seamlessly. Kept in the .ggp, drawn into
// every export. Laser, fire, the bomb and the drift car pop them.
// paint: shader id | pattern << 8 | pattern / shader scale - 1 << 16 (0 = plain colour, as in files from before balloons had paints)
struct BalloonBase { float x, y, r, phase; u32 col; u32 seed; u32 col2; u32 paint; };   // x, y: middle of the balloon at rest; col2: the pattern's background (these 32 bytes are what's in the .ggp)
// goochie: paintballs splatter on the balloons. What stuck to one: colour + fx per pixel, counted from the balloon's
// middle (-hw .. hw - 1, -hh .. hh - 1), so it bobs along. Once an action is over its skin is never changed again
// (the next hit makes a new one), so undo steps and copies can share them. r: the balloon's size when it was painted.
struct BalloonSkin {
    float r = 0; int hw = 0, hh = 0; std::vector<u32> col, fx; u32 ver = 0;   // ver goes up whenever paint lands (so the GPU's copy is refreshed)
    void init(float rr) { r = rr; hw = (int)ceilf(rr) + 1; hh = (int)ceilf(rr * 1.18f) + 1; col.assign((size_t)4 * hw * hh, 0); fx.assign(col.size(), 0); }
    bool in(int lx, int ly) const { return lx >= -hw && ly >= -hh && lx < hw && ly < hh; }
    size_t at(int lx, int ly) const { return (size_t)(ly + hh) * (2 * hw) + (lx + hw); }
};
typedef std::shared_ptr<BalloonSkin> SkinP;
struct Balloon : BalloonBase { SkinP skin; u32 born = 1, spare = 0; };   // born: Doc::gen when it was placed; paint from then on is in front of it
static const int MAX_BALLOONS = 256;
static const u32 MAX_GEN = 2047;
struct Doc {
    int w = 0, h = 0;
    std::vector<Balloon> balloons;
    u32 gen = 0; bool genUsed = true;   // goes up with each balloon that's placed after something was painted
    std::vector<BallRow> balls;   // pixels with fx FX_BALL | number << 8 show ball number over what's under them
    std::vector<LayerP> layers;  // bottom first
    int active = 0;
    std::string path;
    bool modified = false;
};
static Doc g_doc;

static void frontTouch(Layer& L, const IRect& r);   // paint.h
// every tool calls this after changing pixels. front: the tool in progress painted here, so it goes in front of the balloons
// (false = the caller has seen to that itself)
static void layerTouch(Layer& L, const IRect& r, bool front = true) { if (front) frontTouch(L, r); L.gpuDirty.add(r); L.version++; }
// ---- in front of the balloons ----
// goochie: "make sure that every new tool use is drawn in front of what's already on the canvas". Balloons float over the
// layers, so each pixel painted while there are balloons remembers (Layer::ov, 0 = nothing):
// bits 0-10 the doc's gen then (it's in front of balloons born up to that), 11-16 how much of the pixel the new paint covers
// (0..63), 17-31 the new paint's own colour (RGB555, for its soft edges: the layer only has it mixed with what was there).
// Where the pixel is light over what's under it (frontLight: lightning, rays..), the cover is that of the paint under the light.
static inline u32 ovGen(u32 o) { return o & 2047; }
static inline int ovCov(u32 o) { return (int)(o >> 11 & 63); }
static inline bool ovNewer(u32 o, u32 born) { return ovGen(o) && ovGen(o) >= born; }
static inline u32 ovRgb(u32 o) { return RGBA((int)((o >> 27) * 255 / 31), (int)((o >> 22 & 31) * 255 / 31), (int)((o >> 17 & 31) * 255 / 31), 255); }
static inline bool frontLight(u32 f) { u32 id = f & 255; return id == FX_RAYS || id == FX_BOLT || id == FX_EYE || ((id == FX_NEON || id == FX_NEON2) && (f >> 8 & 63) > 15); }
// something is about to be painted on L: with balloons about, make room for remembering it. False = no balloons, nothing to do
static bool frontOpen(Layer& L) {
    if (g_doc.balloons.empty()) return false;
    g_doc.genUsed = true; if (!g_doc.gen) g_doc.gen = 1;
    if (L.ov.size() != L.col.size()) { L.ov.assign(L.col.size(), 0); L.gpuDirty = mkRect(0, 0, g_doc.w, g_doc.h); }
    return true;
}
static u32 balloonBorn() { if (g_doc.genUsed) { g_doc.gen = tmin(g_doc.gen + 1, MAX_GEN); g_doc.genUsed = false; } return g_doc.gen; }
static LayerP newLayer(int w, int h, const std::string& name, u32 fill = 0) {
    LayerP L = std::make_shared<Layer>(); L->name = name; L->col.assign((size_t)w * h, fill); L->fx.assign((size_t)w * h, 0);
    L->gpuDirty = mkRect(0, 0, w, h); return L;
}
static LayerP copyLayer(const Layer& s) {
    LayerP L = std::make_shared<Layer>(); L->name = s.name; L->visible = s.visible; L->opacity = s.opacity; L->col = s.col; L->fx = s.fx; L->ov = s.ov;
    L->gpuDirty = mkRect(0, 0, 1 << 30, 1 << 30); return L;
}
static Layer& activeLayer() { return *g_doc.layers[g_doc.active]; }

// ---- compositing on the CPU (exports, colour picker, thumbnails) ----
static inline void overPx(u32& dst, u32 src, int a) {   // non-premultiplied "over", a = effective source alpha 0..255
    if (a <= 0) return;
    int da = CA(dst);
    if (a >= 255 || da == 0) { dst = withA(src, a); return; }
    int oa = a + da * (255 - a) / 255; if (oa <= 0) { dst = 0; return; }
    int k = da * (255 - a) / 255;
    dst = RGBA((CR(src) * a + CR(dst) * k) / oa, (CG(src) * a + CG(dst) * k) / oa, (CB(src) * a + CB(dst) * k) / oa, oa);
}
// Grass comes in two kinds (see shaders/fx.glsl): FX_GRASS keeps a full RGB565 under colour; FX_GRASSFX (painted with a
// shader) squeezes the under colour to RGB444 to make room for the shader id.
// FX_GRASSFX2 is grass with a shader from the 2nd / 3rd page (id > 31): RGB333 under colour, 7-bit shader id.
static inline bool isGrassFx(u32 f) { return (f & 255) == FX_GRASS || (f & 255) == FX_GRASSFX || (f & 255) == FX_GRASSFX2; }
// ball markers (see shaders/fx.glsl): which ball, and what was under it
static inline int ballIdx(u32 f) { return (int)(f >> 8 & 511); }
static inline int ballUnderCode(u32 f) { return (int)(f >> 17 & 127); }
// a pixel grass grows from: real grass, or a grass blade under a bouncy ball's box
static inline bool isGrassSrc(u32 f) { return isGrassFx(f) || ((f & 255) == FX_BALL && ballUnderCode(f) == BALL_U_GRASS); }
// paint put down after the grass next to it: no blade sways over it
static inline bool grassBlocked(u32 f) {
    int id = (int)(f & 255);
    return id == FX_OVER || id == FX_EYE || id == FX_WIRE || id == FX_BOLT || id == FX_NEON || id == FX_NEON2 || (f >> 31 && ((id >= 1 && id <= FX_COUNT) || id == FX_LASER || id == FX_MOLTEN));
}
static bool layerHasGrass(const Layer& L) { for (u32 f : L.fx) if (isGrassSrc(f)) return true; return false; }
static inline int grassH(u32 f) { return (f & 255) == FX_GRASSFX ? (int)((f >> 25) & 63) * 2 : (int)((f >> 24) & 63) * 2; }
static inline int grassShader(u32 f) { return (f & 255) == FX_GRASSFX ? (int)((f >> 20) & 31) : (f & 255) == FX_GRASSFX2 ? (int)((f >> 17) & 127) : 0; }
static inline u32 grassUnder(u32 f) {
    if ((f & 255) == FX_GRASSFX2) {
        if (f >> 30 & 1) return 0;
        u32 v = (f >> 8) & 511;
        return RGBA((int)((v >> 6) * 255 / 7), (int)((v >> 3 & 7) * 255 / 7), (int)((v & 7) * 255 / 7), 255);
    }
    if ((f & 255) == FX_GRASSFX) {
        if (f >> 31) return 0;
        u32 v = (f >> 8) & 0xFFF;
        return RGBA((int)((v >> 8) * 17), (int)((v >> 4 & 15) * 17), (int)((v & 15) * 17), 255);
    }
    u32 v = (f >> 8) & 0xFFFF; if (f >> 30 & 1) return 0;
    return RGBA((int)((v >> 11) * 255 / 31), (int)((v >> 5 & 63) * 255 / 63), (int)((v & 31) * 255 / 31), 255);
}
static inline u32 grassPack(u32 under, int h, int shader = 0) {   // a grass pixel's fx word (see shaders/fx.glsl)
    if (shader > 31 && shader <= FX_COUNT) {
        u32 v = (u32)((CR(under) * 7 + 127) / 255) << 6 | (u32)((CG(under) * 7 + 127) / 255) << 3 | (u32)((CB(under) * 7 + 127) / 255);
        return FX_GRASSFX2 | v << 8 | (u32)shader << 17 | (u32)tclamp(h / 2, 0, 63) << 24 | (CA(under) < 128 ? 1u << 30 : 0u);
    }
    if (shader > 0 && shader <= 31) {
        u32 v = (u32)((CR(under) + 8) / 17) << 8 | (u32)((CG(under) + 8) / 17) << 4 | (u32)((CB(under) + 8) / 17);
        return FX_GRASSFX | v << 8 | (u32)shader << 20 | (u32)tclamp(h / 2, 0, 63) << 25 | (CA(under) < 128 ? 1u << 31 : 0u);
    }
    u32 v = (u32)((CR(under) * 31 + 127) / 255) << 11 | (u32)((CG(under) * 63 + 127) / 255) << 5 | (u32)((CB(under) * 31 + 127) / 255);
    return FX_GRASS | v << 8 | (u32)tclamp(h / 2, 0, 63) << 24 | (CA(under) < 128 ? 1u << 30 : 0u);
}
// god rays (see shaders/fx.glsl): light colour RGB444, strength 0..63, the ray's random number 0..63
static inline u32 raysPack(u32 tint, int k, int seed) {
    u32 v = (u32)((CR(tint) + 8) / 17) << 8 | (u32)((CG(tint) + 8) / 17) << 4 | (u32)((CB(tint) + 8) / 17);
    return FX_RAYS | v << 8 | (u32)tclamp(k, 0, 63) << 20 | (u32)(seed & 63) << 26;
}
static inline fxs::vec3 raysTint(u32 f) { u32 v = f >> 8 & 0xFFF; return fxs::vec3((v >> 8) / 15.f, (v >> 4 & 15) / 15.f, (v & 15) / 15.f); }
static inline int raysK(u32 f) { return (int)(f >> 20 & 63); }
static inline int raysSeed(u32 f) { return (int)(f >> 26 & 63); }
// a ray pixel's colour at time t; under a see-through spot the light itself shows, as see-through as it is faint
static u32 raysPx(u32 c, u32 f, int x, int y, float t) {
    float a = fxs::raysAmount((float)x, (float)y, t, raysK(f) / 63.f, (float)raysSeed(f));
    fxs::vec3 tint = raysTint(f);
    auto q = [](float v) { return (int)lroundf(tclamp(v, 0.f, 1.f) * 255); };
    if (CA(c) == 0) return RGBA(q(tint.x), q(tint.y), q(tint.z), q(a));
    fxs::vec3 o = fxs::raysOver(fxs::vec3(CR(c) / 255.f, CG(c) / 255.f, CB(c) / 255.f), tint, a);
    return RGBA(q(o.x), q(o.y), q(o.z), CA(c));
}
// the light baked in, still (for when something has to take the pixel's fx over: another ray, a bouncy ball)
static u32 raysBake(u32 c, u32 f) {
    float a = tclamp(raysK(f) / 63.f * 0.85f, 0.f, 1.f); fxs::vec3 tint = raysTint(f);
    auto q = [](float v) { return (int)lroundf(tclamp(v, 0.f, 1.f) * 255); };
    if (CA(c) == 0) return RGBA(q(tint.x), q(tint.y), q(tint.z), q(a));
    fxs::vec3 o = fxs::raysOver(fxs::vec3(CR(c) / 255.f, CG(c) / 255.f, CB(c) / 255.f), tint, a);
    return RGBA(q(o.x), q(o.y), q(o.z), CA(c));
}
// googly eyes (see shaders/fx.glsl)
static inline u32 eyePack(int R, int dx, int dy, int mode, int phase) {
    return FX_EYE | (u32)(tclamp(R, 1, 64) - 1) << 8 | (u32)(dx + 64 & 127) << 14 | (u32)(dy + 64 & 127) << 21 | (u32)(mode & 1) << 28 | (u32)(phase & 7) << 29;
}
static u32 eyePx(u32 c, u32 f, float t) {
    float R = (float)((f >> 8 & 63) + 1), px = (float)((int)(f >> 14 & 127) - 64), py = (float)((int)(f >> 21 & 127) - 64);
    float cov = fxs::eyeCover(px, py, R);
    fxs::vec3 e = fxs::eyeColor(px, py, R, (float)(f >> 28 & 1), (float)(f >> 29 & 7), t);
    auto q = [](float v) { return (int)lroundf(tclamp(v, 0.f, 1.f) * 255); };
    if (CA(c) == 0) return RGBA(q(e.x), q(e.y), q(e.z), q(cov));
    return RGBA(q(CR(c) / 255.f + (e.x - CR(c) / 255.f) * cov), q(CG(c) / 255.f + (e.y - CG(c) / 255.f) * cov), q(CB(c) / 255.f + (e.z - CB(c) / 255.f) * cov), CA(c) + (int)((255 - CA(c)) * cov));
}
// lightning (see shaders/fx.glsl)
static u32 boltPx(u32 c, u32 f, float t) {
    float a = fxs::boltAmount((float)(f >> 8 & 15), (float)(f >> 12 & 15), (float)(f >> 16 & 3), (float)(f >> 18 & 3), (float)(f >> 20 & 7), t);
    if (a <= 0) return c;
    u32 v = f >> 23; float br = (v >> 6) / 7.f, bg = (v >> 3 & 7) / 7.f, bb = (v & 7) / 7.f, core = tclamp((a - 0.6f) * 2.5f, 0.f, 1.f);
    br += (1 - br) * core; bg += (1 - bg) * core; bb += (1 - bb) * core;
    auto q = [](float x) { return (int)lroundf(tclamp(x, 0.f, 1.f) * 255); };
    if (CA(c) == 0) return RGBA(q(br), q(bg), q(bb), q(a));
    return RGBA(q(CR(c) / 255.f + (br - CR(c) / 255.f) * a), q(CG(c) / 255.f + (bg - CG(c) / 255.f) * a), q(CB(c) / 255.f + (bb - CB(c) / 255.f) * a), CA(c) + (int)((255 - CA(c)) * a));
}
// neon signs (see shaders/fx.glsl)
// The paints neon tubes are drawn with, exactly as the screen shader gets them (u.neon in screen.frag): colour, background
// (both 0xRRGGBB), shader id | scale - 1 << 8, second colour RGB565 | pattern << 16; flicker speed, faulty, how white-hot
// the middle is, stroke seed. Shared by every picture and only ever added to, so copies, undo and pasting just work; a
// .ggp stores the ones it uses.
struct NeonRec { float v[2][4]; };
static const int MAX_NEON = 256;
static std::vector<NeonRec> g_neonRecs;
static int neonRecAdd(const NeonRec& r) {   // its number (the same paint is only kept once; with the table full, the closest one there is)
    for (size_t i = 0; i < g_neonRecs.size(); i++) if (!memcmp(&g_neonRecs[i], &r, sizeof r)) return (int)i;
    if ((int)g_neonRecs.size() < MAX_NEON) { g_neonRecs.push_back(r); return (int)g_neonRecs.size() - 1; }
    auto diff = [](float a, float b) { int x = (int)a, y = (int)b; return abs((x >> 16) - (y >> 16)) + abs((x >> 8 & 255) - (y >> 8 & 255)) + abs((x & 255) - (y & 255)); };
    int best = 0, bd = 1 << 30;
    for (int i = 0; i < MAX_NEON; i++) {
        const NeonRec& o = g_neonRecs[i];
        int d = diff(o.v[0][0], r.v[0][0]) + diff(o.v[0][1], r.v[0][1]) + (o.v[0][2] != r.v[0][2] ? 5000 : 0) + (o.v[0][3] != r.v[0][3] ? 300 : 0) + (int)(fabsf(o.v[1][0] - r.v[1][0]) * 60) + (o.v[1][1] != r.v[1][1] ? 800 : 0) + (o.v[1][2] != r.v[1][2] ? 400 : 0);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static inline bool isNeon(u32 f) { return (f & 255) == FX_NEON || (f & 255) == FX_NEON2; }
static inline int neonQ(u32 f) { return (int)(f >> 8 & 63); }
static inline int neonIdx(u32 f) { return (int)(f >> 14 & 255); }
static inline u32 neonPack(int q, int rec, int phase, bool back, int along) {
    return FX_NEON2 | (u32)tclamp(q, 0, 63) << 8 | (u32)(rec & 255) << 14 | (u32)(phase & 3) << 22 | (back ? 1u << 24 : 0u) | (u32)(along / 2 & 127) << 25;
}
static u32 neonShade(const NeonRec& r, u32 f, int x, int y, float t) {   // the paint's own colour at the pixel
    auto un = [](float v) { u32 k = (u32)v; return RGBA((int)(k >> 16 & 255), (int)(k >> 8 & 255), (int)(k & 255), 255); };
    if (f >> 24 & 1) return un(r.v[0][1]);
    u32 a = un(r.v[0][0]), w = (u32)r.v[0][2], w2 = (u32)r.v[0][3], id = w & 255; if (!id) return a;
    u32 fw = id | (f >> 25 & 127) * 2 << 8 | (u32)r.v[1][3] << 16 | (w >> 8) << 24;
    if (fxs::fxScrollId((int)id)) fw = id | (w2 & 0xFFFF) << 8 | (w2 >> 16) << 24;
    else if (fxs::fxTwoColor((int)id)) fw = id | (w2 & 0xFFFF) << 8 | (w >> 8) << 24;
    return fxEval(a, fw, x, y, fxs::fxStep(t, 60.f) / 60.f);
}
static u32 neonPx(u32 c, u32 f, int x, int y, float t, bool still = false) {   // still: its light without the flicker
    fxs::vec3 tint; float q = (float)neonQ(f), v, hot = 0.82f;
    auto b = [](float k) { return (int)lroundf(tclamp(k, 0.f, 1.f) * 255); };
    if ((f & 255) == FX_NEON) {
        tint = fxs::vec3((f >> 14 & 31) / 31.f, (f >> 19 & 31) / 31.f, (f >> 24 & 31) / 31.f);
        v = still ? 0.93f : fxs::neonLight((float)(f >> 29 & 3), (float)(f >> 31), (float)x, (float)y, t);
    } else {
        if (neonIdx(f) >= (int)g_neonRecs.size()) return c;
        const NeonRec& r = g_neonRecs[neonIdx(f)]; u32 k = neonShade(r, f, x, y, t);
        tint = fxs::vec3(CR(k) / 255.f, CG(k) / 255.f, CB(k) / 255.f);
        float m = tmax(tint.x, tmax(tint.y, tint.z)); if (m > 0.02f) tint = tint * (1.f / m);   /* dark paint gives little light */
        hot = r.v[1][2]; v = m * (still ? 0.93f : fxs::neonLight2((float)(f >> 22 & 3), r.v[1][1], r.v[1][0], (float)x, (float)y, t));
    }
    if (q < 15.5f) { fxs::vec3 o = fxs::neonTube(tint, q, v, hot); return RGBA(b(o.x), b(o.y), b(o.z), CA(c)); }
    float a = fxs::neonGlow(q, v);
    if (CA(c) == 0) return RGBA(b(tint.x), b(tint.y), b(tint.z), b(a));
    fxs::vec3 o = fxs::raysOver(fxs::vec3(CR(c) / 255.f, CG(c) / 255.f, CB(c) / 255.f), tint, a);
    return RGBA(b(o.x), b(o.y), b(o.z), CA(c) + (int)((255 - CA(c)) * a));
}
static u32 neonBake(u32 c, u32 f, int x, int y) { return neonPx(c, f, x, y, 0.f, true); }   // its light, still (where something else keeps the pixel's fx)
// flames (see shaders/fx.glsl): under colour RGB444, height above the base / 2, full height / 4, empty flag
static inline int flameH(u32 f) { return (int)((f >> 20) & 63) * 2; }
static inline int flameFull(u32 f) { return (int)((f >> 26) & 31) * 4; }
static inline u32 flameUnder(u32 f) {
    if (f >> 31) return 0;
    u32 v = (f >> 8) & 0xFFF; return RGBA((int)((v >> 8) * 17), (int)((v >> 4 & 15) * 17), (int)((v & 15) * 17), 255);
}
static inline u32 flamePack(u32 under, int h, int H) {
    u32 v = (u32)((CR(under) + 8) / 17) << 8 | (u32)((CG(under) + 8) / 17) << 4 | (u32)((CB(under) + 8) / 17);
    return FX_FLAME | v << 8 | (u32)tclamp(h / 2, 0, 63) << 20 | (u32)tclamp(H / 4, 1, 31) << 26 | (CA(under) < 128 ? 1u << 31 : 0u);
}
// A shaded blade pixel keeps how much its blade was lightened or darkened (root shadow, per-blade variation) in the
// lowest 2 bits of each colour channel: 6 bits, k = 0.3 .. 1.4. The shader runs on the blade's own colour (col / k)
// and its result is shaded by k again, so even a shader that ignores the colour (rainbow...) keeps every blade distinct.
static inline float grassK(int q) { return 0.3f + q / 63.f * 1.1f; }
static inline u32 grassKPack(u32 c, float k) {
    int q = tclamp((int)lroundf((k - 0.3f) / 1.1f * 63.f), 0, 63);
    return RGBA((CR(c) & ~3) | (q >> 4 & 3), (CG(c) & ~3) | (q >> 2 & 3), (CB(c) & ~3) | (q & 3), CA(c));
}
// a shaded blade pixel's colour: the shader runs where the blade grows (qx, y), so its pattern sways with it; the
// second colour of a two-colour paint is the blade's own colour, darkened
static inline u32 grassShade(u32 c, int id, int qx, int y, float t) {
    int q = (CR(c) & 3) << 4 | (CG(c) & 3) << 2 | (CB(c) & 3); float k = grassK(q);
    u32 base = RGBA(tmin(255, (int)lroundf(CR(c) / k)), tmin(255, (int)lroundf(CG(c) / k)), tmin(255, (int)lroundf(CB(c) / k)), 255);
    u32 s = (u32)(qx * 3 + y) & 255, sd = 77;
    if (fxs::fxTwoColor(id)) { u32 c565 = (u32)(CR(base) >> 4) << 11 | (u32)(CG(base) >> 3) << 5 | (u32)(CB(base) >> 4); s = c565 & 255; sd = c565 >> 8; }
    u32 o = fxEval(base, (u32)id | s << 8 | sd << 16, qx, y, t);
    return RGBA(tmin(255, (int)(CR(o) * k + 0.5f)), tmin(255, (int)(CG(o) * k + 0.5f)), tmin(255, (int)(CB(o) * k + 0.5f)), 255);
}
// the same as the screen shader's ballEval
static bool ballEvalAt(const Doc& d, int bi, int x, int y, float t, u32& out) {
    if (bi < 0 || bi >= (int)d.balls.size()) return false;
    const float (*r)[4] = d.balls[bi].v;
    float R = r[0][2], uu = fxs::fxStep(t, 60.f) / 60.f * r[1][0] / (float)FX_LOOP + r[1][2]; uu -= floorf(uu);   /* time in 60ths, wrapped: loops exactly */
    float sy = fxs::ballSy(uu, r[1][1]), sx = 1.f / sy;
    float cy = r[0][1] + R - fxs::ballLift(uu) * r[0][3] - R * sy;
    float dx = (x + 0.5f - r[0][0]) / (R * sx), dy = (y + 0.5f - cy) / (R * sy);
    if (dx * dx + dy * dy > 1.f) return false;
    int lx = (int)floorf((dx * R + R) / r[1][3]), ly = (int)floorf((dy * R + R) / r[1][3]), row = ly & 7;
    int rv = ((int)r[3][row / 2] >> (row & 1 ? 8 : 0)) & 255, bit = rv >> (7 - (lx & 7)) & 1;
    auto unpack = [](float v) { u32 k = (u32)v; return RGBA((int)(k >> 16 & 255), (int)(k >> 8 & 255), (int)(k & 255), 255); };
    if (!bit) { out = unpack(r[2][1]); return true; }
    u32 A = unpack(r[2][0]), fw = (u32)r[2][2]; int id = fw & 255;
    if (!id) { out = A; return true; }
    u32 s = fw >> 8 & 255, sd = fw >> 16 & 255;
    if (!fxs::fxTwoColor(id)) s = (u32)(lx * 3 + ly) & 255;
    out = fxEval(A, (u32)id | s << 8 | sd << 16, lx, ly, fxs::fxStep(t, 60.f) / 60.f); return true;   /* the ball's paint on wrapped 60ths too */
}
// the same as the screen shader's layerPx: the colour of layer L at (x, y) once the grass has swayed and the balls bounced
// sub: light over this colour instead of the layer's; from: the column the colour came from (a blade of grass can sway over);
// solid: a bouncy ball or a flame, which cover the pixel whatever is under them
static u32 layerPxAt(const Doc& d, const Layer& L, int x, int y, float t, const u32* sub = nullptr, int* from = nullptr, bool* solid = nullptr) {
    size_t i = (size_t)y * d.w + x; u32 c = sub ? *sub : L.col[i], f = L.fx[i];
    auto rgb = [](fxs::vec3 k, int a) { return RGBA((int)lroundf(tclamp(k.x, 0.f, 1.f) * 255), (int)lroundf(tclamp(k.y, 0.f, 1.f) * 255), (int)lroundf(tclamp(k.z, 0.f, 1.f) * 255), a); };
    if ((f & 255) == FX_BALL) {   // the newest ball here, then up to 3 older ones it overlaps (on top of any grass)
        int bi = ballIdx(f); u32 o;
        if (solid) *solid = true;
        if (ballEvalAt(d, bi, x, y, t, o)) return o;
        if (bi < (int)d.balls.size()) for (int k = 0; k < 3; k++) if (ballEvalAt(d, (int)d.balls[bi].v[4][k], x, y, t, o)) return o;
        if (solid) *solid = false;
    }
    if (L.grass && !grassBlocked(f)) {
        float bestH = -1; u32 bc = 0;
        for (int dx = -GRASS_REACH; dx <= GRASS_REACH; dx++) {
            int qx = x + dx; if (qx < 0 || qx >= d.w) continue;
            u32 qf = L.fx[(size_t)y * d.w + qx]; if (!isGrassSrc(qf)) continue;
            float h = (float)grassH(qf);
            if (fxs::grassSway((float)qx, (float)y, h, t) != (float)-dx || h <= bestH) continue;
            bestH = h; bc = L.col[(size_t)y * d.w + qx]; if (from) *from = qx;
            int sid = grassShader(qf); if (sid) bc = grassShade(bc, sid, qx, y, t);
        }
        if (bestH >= 0) return bc;
        if (isGrassSrc(f)) return 0;   // a gap the wind opened: see-through (as the screen shader)
    }
    if (isGrassFx(f)) return c;
    if ((f & 255) == FX_BALL) {   // what's under the ball's box keeps doing what it did
        int u = ballUnderCode(f), e = (int)(f >> 24);
        if (u >= 1 && u <= FX_COUNT) {   /* (a two-colour paint's second colour isn't kept: white) */
            u32 fw = (u32)u | (u32)e << 8 | 77u << 16;
            if (fxs::fxTwoColor(u)) fw = (fw & 0xFF0000FFu) | 0xFFFFu << 8;
            return fxEval(c, fw, x, y, fxs::fxStep(t, 60.f) / 60.f);
        }
        if (u == BALL_U_MOLTEN) return rgb(fxs::moltenColor((float)x, (float)y, t), 255);
        if (u == BALL_U_FLAME) {
            float heat = fxs::flameHeat((float)x, (float)y, (float)((e & 31) * 4), (float)((e >> 5 & 7) * 16 + 16), t);
            return heat > FLAME_EDGE ? rgb(fxs::flameColor(heat), 255) : c;
        }
        if (u == BALL_U_LASER) return rgb(fxs::laserColor(fxs::vec3(CR(c) / 255.f, CG(c) / 255.f, CB(c) / 255.f), (float)(x + y), (float)(e & 15), t), CA(c));
        return c;
    }
    if ((f & 255) == FX_FLAME) {   // as the screen shader
        float heat = fxs::flameHeat((float)x, (float)y, (float)flameH(f), (float)flameFull(f), t);
        if (heat > FLAME_EDGE) { if (solid) *solid = true; return rgb(fxs::flameColor(heat), 255); }
        return c;   // the layer keeps the colour under the flame
    }
    if ((f & 255) == FX_LASER) return rgb(fxs::laserColor(fxs::vec3(CR(c) / 255.f, CG(c) / 255.f, CB(c) / 255.f), (float)((f >> 8) & 0xFFFF), (float)(f >> 24 & 15), t), CA(c));
    if ((f & 255) == FX_MOLTEN) return rgb(fxs::moltenColor((float)x, (float)y, t), 255);
    if ((f & 255) == FX_RAYS) return raysPx(c, f, x, y, t);
    if ((f & 255) == FX_EYE) return eyePx(c, f, t);
    if ((f & 255) == FX_BOLT) return boltPx(c, f, t);
    if (isNeon(f)) return neonPx(c, f, x, y, t);
    if ((f & 255) == FX_WIRE) return rgb(fxs::wireColor(fxs::vec3(CR(c) / 255.f, CG(c) / 255.f, CB(c) / 255.f), (float)(f >> 8 & 0xFFFF), (float)(f >> 24) * 8.f, t), CA(c));
    if (!CA(c) || !(f & 255)) return c;
    return fxEval(c, f, x, y, t);
}
static u32 compositeAt(const Doc& d, int x, int y, float t, bool shade) {
    u32 out = 0; size_t i = (size_t)y * d.w + x;
    for (auto& lp : d.layers) {
        const Layer& L = *lp; if (!L.visible || L.opacity <= 0) continue;
        u32 c = shade ? layerPxAt(d, L, x, y, t) : L.col[i]; if (!CA(c)) continue;
        overPx(out, c, (int)lroundf(CA(c) * L.opacity));
    }
    return out;
}
// ---- balloons ----
static const float BALLOON_TAU = 6.2831853f;
// where its middle is at time t: one bob per shader loop (so a GIF loops), each balloon at its own phase
static void balloonCenter(const Balloon& b, float t, float& cx, float& cy) {
    float w = BALLOON_TAU * (fxs::fxStep(t, 60.f) / 60.f) / (float)FX_LOOP;   /* wrapped 60ths, so a loop later is exactly the same */
    cx = b.x + sinf(w + b.phase * 1.7f + 1.3f) * b.r * 0.07f;
    cy = b.y + sinf(w + b.phase) * b.r * 0.22f;
}
// goochie: the rubber's colour lx, ly pixels from the balloon's middle, in the pattern and shader it was made with (they
// bob along with it); 0 = a see-through gap of the pattern
static u32 balloonPaint(const Balloon& b, int lx, int ly, float t) {
    int id = (int)(b.paint & 255), pat = (int)(b.paint >> 8 & 255), sc = (int)(b.paint >> 16 & 127) + 1;
    if (!b.paint) return b.col;
    const u32 c565 = (u32)(CR(b.col2) >> 3) << 11 | (u32)(CG(b.col2) >> 2) << 5 | (u32)(CB(b.col2) >> 3);
    const float tq = fxs::fxStep(t, 60.f) / 60.f;   /* wrapped 60ths: loops exactly */
    if (fxs::fxScrollId(id)) return fxEval(b.col, (u32)id | c565 << 8 | (u32)(pat & 127) << 24, lx, ly, tq);
    if (!patBit(pat, (int)floorf((float)lx / sc), (int)floorf((float)ly / sc))) return CA(b.col2) ? withA(b.col2, 255) : 0;   /* the shader paints the pattern's dots, the gaps are background, like the brush */
    if (!id) return b.col;
    u32 f = fxs::fxTwoColor(id) ? c565 << 8 : (u32)((lx * 3 + ly) & 255) << 8 | (b.seed & 255) << 16;
    return fxEval(b.col, (u32)id | f | (u32)(sc - 1) << 24, lx, ly, tq);
}
// the splattered paint on it at lx, ly (its number in the skin; false = none), whatever size the balloon was scaled to since
static bool skinSpot(const Balloon& b, int lx, int ly, size_t& i) {
    if (!b.skin) return false;
    const BalloonSkin& S = *b.skin;
    if (S.r != b.r) { float k = S.r / b.r; lx = (int)floorf((lx + .5f) * k); ly = (int)floorf((ly + .5f) * k); }
    if (!S.in(lx, ly)) return false;
    i = S.at(lx, ly); return CA(S.col[i]) > 0;
}
// the rubber with the paint that landed on it
static u32 balloonRubber(const Balloon& b, int lx, int ly, float t) {
    u32 c = b.paint ? balloonPaint(b, lx, ly, t) : b.col; size_t i;
    if (!skinSpot(b, lx, ly, i)) return c;
    u32 p = b.skin->col[i], f = b.skin->fx[i]; int a = CA(p);
    if (f & 255) p = fxEval(p, f, lx, ly, fxs::fxStep(t, 60.f) / 60.f);
    if (!c) return a >= 128 ? withA(p, 255) : 0;   /* over a see-through gap of the pattern */
    overPx(c, p, a); return c;
}
// the balloon's colour at canvas pixel (px, py) (pass the pixel's middle), or 0 where it isn't; cx, cy = balloonCenter.
// On screen the GPU does this (balloonTop in shaders/screen.frag): change both together.
static u32 balloonPxC(const Balloon& b, float t, float cx, float cy, float px, float py) {
    const float rx = b.r, ry = b.r * 1.18f;
    float u = (px - cx) / rx, v = (py - cy) / ry, d = u * u + v * v;
    u32 c = b.col; bool gap = false;
    if ((b.paint || b.skin) && fabsf(u) <= 1.f && fabsf(v) <= 1.4f) { u32 k = balloonRubber(b, (int)floorf(px) - (int)lroundf(cx), (int)floorf(py) - (int)lroundf(cy), t); if (k) c = k; else gap = true; }   /* the outline, the shine and the knot stay whole over gaps */
    auto shade = [](u32 k, float m) { return RGBA(tclamp((int)(CR(k) * m), 0, 255), tclamp((int)(CG(k) * m), 0, 255), tclamp((int)(CB(k) * m), 0, 255), 255); };
    auto mixW = [](u32 k, float a) { return RGBA((int)(CR(k) + (255 - CR(k)) * a), (int)(CG(k) + (255 - CG(k)) * a), (int)(CB(k) + (255 - CB(k)) * a), 255); };
    if (d <= 1.f) {
        float rim = (1.f - sqrtf(d)) * tmin(rx, ry);   // px in from the edge
        if (rim < 1.2f) return shade(c, 0.45f);        // a dark outline
        float hx = u + 0.38f, hy = v + 0.42f;          // the shine, up and left
        if (hx * hx / 0.03f + hy * hy / 0.07f < 1.f) return mixW(c, 0.8f);
        if (gap) return 0;
        float lit = 1.05f - 0.35f * tmax(0.f, u * 0.55f + v * 0.85f) - 0.15f * d * d;   // darker toward the bottom right
        return shade(c, lit);
    }
    // the knot under it: a little triangle
    float ky = py - (cy + ry), kh = b.r * 0.16f + 1.f;
    if (ky >= -1.f && ky <= kh && fabsf(px - cx) <= 1.f + ky * 0.7f) return shade(c, 0.6f);
    // the string, waving as it hangs
    float sy = py - (cy + ry + kh), len = b.r * 2.6f;
    if (sy >= 0 && sy <= len) {
        float w = BALLOON_TAU * (fxs::fxStep(t, 60.f) / 60.f) / (float)FX_LOOP * 2.f;
        float sx = cx + sinf(sy / tmax(4.f, b.r * 0.45f) - w + b.phase) * (b.r * 0.10f) * (sy / len + 0.2f);
        if (fabsf(px - sx) <= 0.6f) return HEX(0x505050);
    }
    return 0;
}
// the box (canvas px) a balloon can cover anywhere in its bob
static IRect balloonBox(const Balloon& b) {
    float rx = b.r * 1.1f + 2, top = b.r * 1.18f + b.r * 0.22f + 2, bottom = b.r * 1.18f + b.r * 0.22f + b.r * 0.16f + 1 + b.r * 2.6f + 2;
    return mkRect((int)floorf(b.x - rx), (int)floorf(b.y - top), (int)ceilf(2 * rx) + 1, (int)ceilf(top + bottom) + 1);
}
static u32 balloonPx(const Balloon& b, float t, float px, float py) { float cx, cy; balloonCenter(b, t, cx, cy); return balloonPxC(b, t, cx, cy, px, py); }
// goochie: lots of balloons were slow. The picture is cut into tiles, each with a list of the balloons that touch it right
// now, topmost first, so every pixel only looks at the few balloons near it and stops at the first one it hits (a balloon
// hidden behind another costs nothing). The screen shader and the exports both use these.
// list: tx * ty + 1 places (where each tile's balloons start in this same list; the next tile's start is the end), then the numbers
struct BalloonTiles { int ts = 16, tx = 0, ty = 0; std::vector<u32> list; std::vector<float> cx, cy; };
static void balloonTiles(const Doc& d, float t, BalloonTiles& T) {
    int n = (int)d.balloons.size(); T.ts = tmax(16, (tmax(d.w, d.h) + 127) / 128); T.tx = (d.w + T.ts - 1) / T.ts; T.ty = (d.h + T.ts - 1) / T.ts;
    T.cx.resize(n); T.cy.resize(n); for (int i = 0; i < n; i++) balloonCenter(d.balloons[i], t, T.cx[i], T.cy[i]);
    auto touch = [&](int i, const std::function<void(int)>& fn) {   // every tile balloon i reaches: its body (an ellipse), or the knot and string under it
        const Balloon& b = d.balloons[i]; float cx = T.cx[i], cy = T.cy[i], rx = b.r, ry = b.r * 1.18f, kh = b.r * 0.16f + 1.f;
        float sw = tmax(b.r * 0.12f + 1.f, 2.f + kh * 0.7f), sy0 = cy + ry - 1.f, sy1 = cy + ry + kh + b.r * 2.6f, bw = tmax(rx, sw);
        int x0 = tmax(0, (int)floorf((cx - bw) / T.ts)), x1 = tmin(T.tx - 1, (int)floorf((cx + bw) / T.ts)), y0 = tmax(0, (int)floorf((cy - ry) / T.ts)), y1 = tmin(T.ty - 1, (int)floorf(sy1 / T.ts));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float ax = (float)x * T.ts, ay = (float)y * T.ts, bx = ax + T.ts, by = ay + T.ts;
            float u = (tclamp(cx, ax, bx) - cx) / rx, v = (tclamp(cy, ay, by) - cy) / ry;
            if (u * u + v * v <= 1.f || (bx >= cx - sw && ax <= cx + sw && by >= sy0 && ay <= sy1)) fn(y * T.tx + x);
        }
    };
    const size_t cells = (size_t)T.tx * T.ty; std::vector<u32> cnt(cells, 0);
    for (int i = 0; i < n; i++) touch(i, [&](int k) { cnt[k]++; });
    T.list.assign(cells + 1, 0); u32 at = (u32)cells + 1; for (size_t k = 0; k < cells; k++) { T.list[k] = at; at += cnt[k]; cnt[k] = T.list[k]; } T.list[cells] = at; T.list.resize(at);
    for (int i = n - 1; i >= 0; i--) touch(i, [&](int k) { T.list[cnt[k]++] = (u32)i; });
}
// a balloon's pixel with the paint that's newer than it back on top. An older bit of a layer above such paint still hides it
// (there the balloon shows). The screen shader's main() does the same.
static u32 frontOver(const Doc& d, int x, int y, float t, u32 bal, u32 born) {
    bool any = false; for (auto& l : d.layers) if (l->visible && !l->ov.empty()) any = true;
    if (!any) return bal;
    u32 out = bal; const size_t row = (size_t)y * d.w, i = row + x;
    for (auto& lp : d.layers) {
        const Layer& L = *lp; if (!L.visible || L.opacity <= 0) continue;
        auto over = [&](u32 c, float a) { overPx(out, c, (int)lroundf(a * L.opacity * 255)); };
        u32 o = L.ov.empty() ? 0 : L.ov[i], sub = 0; const bool mine = ovNewer(o, born), light = mine && frontLight(L.fx[i]);
        if (light) { sub = out; overPx(sub, ovCov(o) == 63 ? L.col[i] : ovRgb(o), ovCov(o) * 255 / 63); }
        int from = x; bool solid = false; u32 c = layerPxAt(d, L, x, y, t, light ? &sub : nullptr, &from, &solid); if (!CA(c)) continue;
        if (from != x) { bool n = !L.ov.empty() && ovNewer(L.ov[row + from], born); over(n ? c : bal, CA(c) / 255.f); continue; }   // grass blown over from next to it
        if (!mine) { over(bal, CA(c) / 255.f); continue; }
        float cv = ovCov(o) / 63.f; const u32 id = L.fx[i] & 255;
        if (light || solid) cv = 1; else if (cv < 1 && (id == 0 || id == FX_OVER)) c = ovRgb(o);
        over(c, cv);
    }
    return out;
}
static void balloonsOver(const Doc& d, std::vector<u32>& out, float t) {   // on top of the flattened picture (exports)
    if (d.balloons.empty()) return;
    BalloonTiles T; balloonTiles(d, t, T);
    parRows(0, d.h, d.w, [&](int ya, int yb) {
        for (int y = ya; y < yb; y++) for (int k = 0; k < T.tx; k++) {
            size_t c = (size_t)(y / T.ts) * T.tx + k; u32 a = T.list[c], b = T.list[c + 1]; if (a == b) continue;
            for (int x = k * T.ts, x1 = tmin(d.w, x + T.ts); x < x1; x++) for (u32 j = a; j < b; j++) {
                u32 i = T.list[j], p = balloonPxC(d.balloons[i], t, T.cx[i], T.cy[i], x + .5f, y + .5f); if (p) { out[(size_t)y * d.w + x] = frontOver(d, x, y, t, p, d.balloons[i].born); break; }
            }
        }
    });
}
static void flatten(const Doc& d, std::vector<u32>& out, float t) {
    out.resize((size_t)d.w * d.h);
    parRows(0, d.h, (i64)d.w * 8, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < d.w; x++) out[(size_t)y * d.w + x] = compositeAt(d, x, y, t, true); });
    balloonsOver(d, out, t);
}

// ---------------------------------------------------------------- undo ----------------------------------------------------------------
// Two kinds of step: pixels (a rectangle of one layer, before and after) and structure (the layer list and
// canvas size; operations that rewrite pixels of many layers make new Layer objects so the old ones live on here).
struct LayerRef { LayerP p; std::string name; bool visible; float opacity; };
struct DocShape { std::vector<LayerRef> refs; int w = 0, h = 0, active = 0; std::vector<BallRow> balls; std::vector<Balloon> balloons; };   // balls: where they were (resizing from the left / top moves them)
struct UndoStep {
    std::string what; bool structural = false;
    LayerP layer; IRect r; std::vector<u32> bc, bf, ac, af, bo, ao;   // colours, fx and (bo, ao: only with balloons about) what's in front
    DocShape before, after;
    bool skins = false; std::vector<Balloon> bb, ab;   // a pixel step that also painted balloons: all of them before and after
    size_t bytes = 0;
};
static std::vector<UndoStep> g_undo, g_redo;
static size_t g_undoBytes = 0;
static const size_t UNDO_BUDGET = (size_t)1200 << 20;

static DocShape captureShape() {
    DocShape s; s.w = g_doc.w; s.h = g_doc.h; s.active = g_doc.active; s.balls = g_doc.balls; s.balloons = g_doc.balloons;
    for (auto& l : g_doc.layers) s.refs.push_back({ l, l->name, l->visible, l->opacity });
    return s;
}
static void applyShape(const DocShape& s) {
    // ball positions as they were (balls added since keep theirs: their own undo steps look after them)
    for (size_t i = 0; i < s.balls.size() && i < g_doc.balls.size(); i++) g_doc.balls[i] = s.balls[i];
    g_doc.balloons = s.balloons;   // balloons placed / popped are shape steps, so this is always the right set
    g_doc.w = s.w; g_doc.h = s.h; g_doc.layers.clear();
    for (auto& r : s.refs) { r.p->name = r.name; r.p->visible = r.visible; r.p->opacity = r.opacity; r.p->gpuSlot = -1; r.p->version++; g_doc.layers.push_back(r.p); }
    g_doc.active = tclamp(s.active, 0, (int)g_doc.layers.size() - 1);
}
static void undoTrim() {
    while (g_undo.size() > 1 && (g_undoBytes > UNDO_BUDGET || g_undo.size() > 400)) { g_undoBytes -= g_undo.front().bytes; g_undo.erase(g_undo.begin()); }
}
static void clearRedo() { for (auto& s : g_redo) g_undoBytes -= s.bytes; g_redo.clear(); }

// record a pixel change: before = the layer's pixels in r before the change (taken from a snapshot of the whole layer)
static void pushPixelUndo(const std::string& what, const LayerP& L, IRect r, const std::vector<u32>& snapC, const std::vector<u32>& snapF, const std::vector<u32>& snapO) {
    r = r.clipped(g_doc.w, g_doc.h); if (r.empty()) return;
    UndoStep s; s.what = what; s.layer = L; s.r = r;
    size_t n = (size_t)r.w() * r.h(); s.bc.resize(n); s.bf.resize(n); s.ac.resize(n); s.af.resize(n);
    const bool ov = !snapO.empty() && snapO.size() == L->ov.size(); if (ov) { s.bo.resize(n); s.ao.resize(n); }
    for (int y = r.y0; y < r.y1; y++) {
        size_t o = (size_t)y * g_doc.w + r.x0, k = (size_t)(y - r.y0) * r.w();
        memcpy(&s.bc[k], &snapC[o], r.w() * 4); memcpy(&s.bf[k], &snapF[o], r.w() * 4);
        memcpy(&s.ac[k], &L->col[o], r.w() * 4); memcpy(&s.af[k], &L->fx[o], r.w() * 4);
        if (ov) { memcpy(&s.bo[k], &snapO[o], r.w() * 4); memcpy(&s.ao[k], &L->ov[o], r.w() * 4); }
    }
    s.bytes = n * (ov ? 24 : 16); g_undoBytes += s.bytes;
    clearRedo(); g_undo.push_back(std::move(s)); undoTrim();
    g_doc.modified = true;
}
static void pushShapeUndo(const std::string& what, const DocShape& before) {
    UndoStep s; s.what = what; s.structural = true; s.before = before; s.after = captureShape();
    for (auto& r : s.after.refs) { bool old = false; for (auto& b : before.refs) if (b.p == r.p) old = true; if (!old) s.bytes += r.p->col.size() * 8; }
    s.bytes += 256; g_undoBytes += s.bytes;
    clearRedo(); g_undo.push_back(std::move(s)); undoTrim();
    g_doc.modified = true;
}
// paint that landed on balloons: joins the pixel step the same action just made (joined), or is a step of its own
static void pushSkinUndo(const std::string& what, const LayerP& L, const std::vector<Balloon>& before, bool joined) {
    if (!joined) { UndoStep s; s.what = what; s.layer = L; clearRedo(); g_undo.push_back(std::move(s)); }
    UndoStep& s = g_undo.back(); s.skins = true; s.bb = before; s.ab = g_doc.balloons;
    size_t n = 0; for (size_t i = 0; i < s.ab.size(); i++) if (s.ab[i].skin && (i >= before.size() || s.ab[i].skin != before[i].skin)) n += s.ab[i].skin->col.size() * 8;
    s.bytes += n; g_undoBytes += n; undoTrim(); g_doc.modified = true;
}
static void applyPixels(UndoStep& s, bool after) {
    if (s.skins) g_doc.balloons = after ? s.ab : s.bb;
    if (s.r.empty()) return;
    Layer& L = *s.layer; const IRect& r = s.r;
    if (r.x1 > g_doc.w || r.y1 > g_doc.h || L.col.size() != (size_t)g_doc.w * g_doc.h) return;
    auto& C = after ? s.ac : s.bc; auto& F = after ? s.af : s.bf; auto& O = after ? s.ao : s.bo;
    if (!O.empty() && L.ov.size() != L.col.size()) { L.ov.assign(L.col.size(), 0); L.gpuDirty = mkRect(0, 0, g_doc.w, g_doc.h); }
    // only the pixels this step really changed are written back: the rest of its box may since have been painted
    // by something that finished in between (two planes' contrails, a stroke made while a plane was flying...)
    for (int y = r.y0; y < r.y1; y++) {
        size_t o = (size_t)y * g_doc.w + r.x0, k = (size_t)(y - r.y0) * r.w();
        for (int x = 0; x < r.w(); x++) if (s.bc[k + x] != s.ac[k + x] || s.bf[k + x] != s.af[k + x]) { L.col[o + x] = C[k + x]; L.fx[o + x] = F[k + x]; }
        if (!O.empty()) for (int x = 0; x < r.w(); x++) if (s.bo[k + x] != s.ao[k + x]) L.ov[o + x] = O[k + x];
    }
    layerTouch(L, r, false);
    for (size_t i = 0; i < g_doc.layers.size(); i++) if (g_doc.layers[i] == s.layer) g_doc.active = (int)i;
}
static bool doUndo() {
    if (g_undo.empty()) return false;
    UndoStep s = std::move(g_undo.back()); g_undo.pop_back();
    if (s.structural) applyShape(s.before); else applyPixels(s, false);
    g_redo.push_back(std::move(s)); g_doc.modified = true;
    return true;
}
static bool doRedo() {
    if (g_redo.empty()) return false;
    UndoStep s = std::move(g_redo.back()); g_redo.pop_back();
    if (s.structural) applyShape(s.after); else applyPixels(s, true);
    g_undo.push_back(std::move(s)); g_doc.modified = true;
    return true;
}
static void resetUndo() { g_undo.clear(); g_redo.clear(); g_undoBytes = 0; }

// ---------------------------------------------------------------- whole-document operations ----------------------------------------------------------------
static void docNew(int w, int h, u32 bg) {
    g_doc = Doc(); g_doc.w = w; g_doc.h = h;
    g_doc.layers.push_back(newLayer(w, h, "Background", bg));
    g_doc.active = 0; resetUndo();
}
static int g_layerSerial = 1;
static void docAddLayer() {
    if (g_doc.layers.size() >= 64) return;
    DocShape b = captureShape();
    g_doc.layers.insert(g_doc.layers.begin() + g_doc.active + 1, newLayer(g_doc.w, g_doc.h, fmt("Layer %d", ++g_layerSerial)));
    g_doc.active++;
    pushShapeUndo("New layer", b);
}
static void docDupLayer() {
    if (g_doc.layers.size() >= 64) return;
    DocShape b = captureShape();
    LayerP c = copyLayer(activeLayer()); c->name = activeLayer().name + " copy";
    g_doc.layers.insert(g_doc.layers.begin() + g_doc.active + 1, c); g_doc.active++;
    pushShapeUndo("Duplicate layer", b);
}
static void docDeleteLayer() {
    if (g_doc.layers.size() <= 1) return;
    DocShape b = captureShape();
    g_doc.layers.erase(g_doc.layers.begin() + g_doc.active);
    g_doc.active = tmin(g_doc.active, (int)g_doc.layers.size() - 1);
    pushShapeUndo("Delete layer", b);
}
static void docMoveLayer(int dir) {
    int j = g_doc.active + dir; if (j < 0 || j >= (int)g_doc.layers.size()) return;
    DocShape b = captureShape();
    std::swap(g_doc.layers[g_doc.active], g_doc.layers[j]); g_doc.active = j;
    pushShapeUndo("Move layer", b);
}
static void docMergeDown() {
    int a = g_doc.active; if (a <= 0) return;
    DocShape b = captureShape();
    const Layer& T = *g_doc.layers[a]; LayerP M = copyLayer(*g_doc.layers[a - 1]);
    // goochie: a hidden top layer is merged too (it used to be dropped, losing its paint); the merged layer is
    // visible if either of the two was
    if (!T.ov.empty() && M->ov.empty()) M->ov.assign(M->col.size(), 0);
    for (size_t i = 0; i < M->col.size(); i++) {
        u32 c = T.col[i]; int sa = (int)lroundf(CA(c) * T.opacity); if (!sa) continue;
        if (!M->ov.empty()) {   // what's in front of the balloons stays there
            u32& mo = M->ov[i]; const u32 to = T.ov.empty() ? 0 : T.ov[i];
            if (to) mo = ovCov(mo) == 63 && ovCov(to) < 63 ? (mo & ~2047u) | ovGen(to) : to; else if (sa >= 128) mo = 0;
        }
        int da = CA(M->col[i]);
        if (T.fx[i] & 255) { if (sa * 2 >= da * (255 - sa) / 255) M->fx[i] = T.fx[i]; }
        else if (sa >= 128) M->fx[i] = 0;
        overPx(M->col[i], c, sa);
    }
    M->visible = M->visible || T.visible;
    M->gpuDirty = mkRect(0, 0, g_doc.w, g_doc.h);
    g_doc.layers[a - 1] = M; g_doc.layers.erase(g_doc.layers.begin() + a); g_doc.active = a - 1;
    pushShapeUndo("Merge down", b);
}
// rebuild every layer through f(src layer) -> new layer (flip / rotate / resize), as one undo step
static void docTransform(const std::string& what, int nw, int nh, const std::function<void(const Layer&, Layer&)>& f, const std::function<void(Balloon&)>& balloon = nullptr) {
    DocShape b = captureShape();
    if (balloon) for (auto& k : g_doc.balloons) balloon(k);   // balloons go where the picture under them goes (still upright)
    for (auto& lp : g_doc.layers) {
        LayerP n = std::make_shared<Layer>(); n->name = lp->name; n->visible = lp->visible; n->opacity = lp->opacity;
        n->col.assign((size_t)nw * nh, 0); n->fx.assign((size_t)nw * nh, 0);
        if (!lp->ov.empty()) n->ov.assign((size_t)nw * nh, 0);
        f(*lp, *n); n->gpuDirty = mkRect(0, 0, nw, nh); lp = n;
    }
    g_doc.w = nw; g_doc.h = nh;
    pushShapeUndo(what, b);
}
static void docFlip(bool horiz) {
    int W = g_doc.w, H = g_doc.h;
    docTransform(horiz ? "Flip horizontal" : "Flip vertical", W, H, [&](const Layer& s, Layer& d) {
        parRows(0, H, W, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < W; x++) {
            size_t si = horiz ? (size_t)y * W + (W - 1 - x) : (size_t)(H - 1 - y) * W + x;
            d.col[(size_t)y * W + x] = s.col[si]; d.fx[(size_t)y * W + x] = s.fx[si]; if (!s.ov.empty()) d.ov[(size_t)y * W + x] = s.ov[si];
        } });
    }, [&](Balloon& b) {
        if (!horiz) { b.y = H - b.y; return; }
        b.x = W - b.x; if (!b.skin) return;
        const BalloonSkin& s = *b.skin; SkinP n = std::make_shared<BalloonSkin>(s);   // the paint on it is mirrored too
        for (int y = -s.hh; y < s.hh; y++) for (int x = -s.hw; x < s.hw; x++) { n->col[n->at(x, y)] = s.col[s.at(-1 - x, y)]; n->fx[n->at(x, y)] = s.fx[s.at(-1 - x, y)]; }
        b.skin = n;
    });
}
static void docRotate(bool right) {
    int W = g_doc.w, H = g_doc.h;
    docTransform(right ? "Rotate right" : "Rotate left", H, W, [&](const Layer& s, Layer& d) {
        // by rows of the new picture, in small blocks of columns, so memory is read in order
        parRows(0, W, H, [&](int na, int nb) { for (int x0 = 0; x0 < H; x0 += 64) for (int ny = na; ny < nb; ny++) for (int nx = x0; nx < tmin(H, x0 + 64); nx++) {
            int y = right ? H - 1 - nx : nx, x = right ? ny : W - 1 - ny;
            d.col[(size_t)ny * H + nx] = s.col[(size_t)y * W + x]; d.fx[(size_t)ny * H + nx] = s.fx[(size_t)y * W + x]; if (!s.ov.empty()) d.ov[(size_t)ny * H + nx] = s.ov[(size_t)y * W + x];
        } });
    }, [&](Balloon& b) { float x = b.x, y = b.y; b.x = right ? H - y : y; b.y = right ? x : W - x; });
}
// canvas size: anchor top-left. The bottom layer gets the background colour in new space.
// new size nw x nh; the old picture's top-left lands at (ox, oy) (negative crops from the left / top)
static void docResizeCanvas(int nw, int nh, u32 bg, int ox = 0, int oy = 0) {
    int W = g_doc.w, H = g_doc.h; bool first = true;
    if (ox || oy) for (auto& b : g_doc.balls) { b.v[0][0] += ox; b.v[0][1] += oy; }   // before the undo snapshot's "after"
    if (ox || oy) for (auto& b : g_doc.balloons) { b.x += ox; b.y += oy; }
    DocShape keep; bool moved = ox || oy; if (moved) { keep = captureShape(); for (auto& b : keep.balls) { b.v[0][0] -= ox; b.v[0][1] -= oy; } for (auto& b : keep.balloons) { b.x -= ox; b.y -= oy; } }
    docTransform("Canvas size", nw, nh, [&](const Layer& s, Layer& d) {
        if (first) { std::fill(d.col.begin(), d.col.end(), bg); first = false; }
        for (int y = tmax(0, -oy); y < H; y++) { int ny = y + oy; if (ny >= nh) break; if (ny < 0) continue;
            for (int x = tmax(0, -ox); x < W; x++) { int nx = x + ox; if (nx >= nw) break; if (nx < 0) continue; d.col[(size_t)ny * nw + nx] = s.col[(size_t)y * W + x]; d.fx[(size_t)ny * nw + nx] = s.fx[(size_t)y * W + x]; if (!s.ov.empty()) d.ov[(size_t)ny * nw + nx] = s.ov[(size_t)y * W + x]; } }
    });
    if (moved && !g_undo.empty()) { g_undo.back().before.balls = keep.balls; g_undo.back().after.balls = g_doc.balls; g_undo.back().before.balloons = keep.balloons; g_undo.back().after.balloons = g_doc.balloons; }
}
static void docScale(int nw, int nh) {
    int W = g_doc.w, H = g_doc.h;
    docTransform("Scale image", nw, nh, [&](const Layer& s, Layer& d) {
        parRows(0, nh, (i64)nw * 2, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < nw; x++) {
            if (nw <= W && nh <= H) {   // shrinking: box filter
                int x0 = x * W / nw, x1 = tmax(x0 + 1, (x + 1) * W / nw), y0 = y * H / nh, y1 = tmax(y0 + 1, (y + 1) * H / nh);
                int r = 0, g = 0, b = 0, a = 0, n = 0;
                for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { u32 c = s.col[(size_t)yy * W + xx]; int ca = CA(c); r += CR(c) * ca; g += CG(c) * ca; b += CB(c) * ca; a += ca; n++; }
                d.col[(size_t)y * nw + x] = a ? RGBA(r / a, g / a, b / a, a / n) : 0;
                const size_t mid = (size_t)((y0 + y1) / 2) * W + (x0 + x1) / 2;
                d.fx[(size_t)y * nw + x] = s.fx[mid]; if (!s.ov.empty()) d.ov[(size_t)y * nw + x] = s.ov[mid];
            } else {                      // growing: nearest neighbour keeps pixel art crisp
                size_t si = (size_t)(y * H / nh) * W + x * W / nw;
                d.col[(size_t)y * nw + x] = s.col[si]; d.fx[(size_t)y * nw + x] = s.fx[si]; if (!s.ov.empty()) d.ov[(size_t)y * nw + x] = s.ov[si];
            }
        } });
    },[&](Balloon& b) { float kx = (float)nw / W, ky = (float)nh / H; b.x *= kx; b.y *= ky; b.r = tmax(2.f, b.r * sqrtf(kx * ky)); });
}
