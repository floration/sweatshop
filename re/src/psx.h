// psx.h - the PlayStation half of the renderer, done the way the hardware did it rather than as a filter:
//   Gpu        1024x512 16-bit VRAM holding the two framebuffers, texture pages and CLUTs; a fixed-function triangle
//              rasteriser with integer vertices, affine (or optional perspective) UVs, 4/8/15-bit CLUT textures,
//              texture windows, gouraud, the 4x4 dither matrix, the four semi-transparency equations and the mask bit.
//   OT         the ordering table: no Z-buffer, primitives are bucketed by average depth and drawn far to near.
//   Gte        the geometry transformation engine: 4.12 fixed-point rotation, millimetre translation, integer perspective
//              divide (this is where vertex jitter comes from), near rejection, 3-light colour matrix and depth cueing.
//   TexMgr     VRAM allocation for texture pages and CLUTs.
#pragma once
#include "base.h"

namespace psx {

static const int SW = 320, SH = 240, VW = 1024, VH = 512;

// Everything that can be switched between "how the PS1 did it" and "how a modern renderer would".
struct Settings {
    bool affine = true;        // affine UVs (false: perspective-correct)
    bool snap = true;          // GTE integer pipeline: 4.12 matrices, whole-pixel screen coordinates
    bool dither = true;        // 4x4 ordered dither before the 5-bit truncation
    bool rgb555 = true;        // 15-bit framebuffer (false: 24-bit)
    bool otSort = true;        // ordering table (false: per-pixel Z-buffer)
    int maskMode = 1;          // background depth mask: 0 off, 1 per polygon (OT depth), 2 per pixel
    bool gouraud = true;       // gouraud (false: flat, one light value per face)
    bool fog = true;           // GTE depth cueing
    bool video = true;         // the final composite-video pass over the whole frame, HUD included (blur, colour bleed, 15-bit dither)
    bool textures = true;
    bool coarseVerts = false;  // vertex quantisation: 1mm, or 16mm when coarse
    bool limits = true;        // drop polygons wider than 1023 or taller than 511 pixels, reject at the near plane
    bool stepAnim = false;     // play animations at 15 keys a second without blending
};
static Settings S;

// PF_ALLSEMI: blend every texel (not only STP ones). PF_MASKPX: per-pixel test against the background depth with a
// small bias, so a polygon can lie exactly on the surface the background shows (the flashlight pass) and still be hidden behind other things.
// With PF_MASKPX, maskZ adds to that bias (mm): a decal over a bumpy surface (mud, slab relief) sets it so it never sinks in.
enum { PF_TEX = 1, PF_GOUR = 2, PF_SEMI = 4, PF_RAW = 8, PF_3D = 16, PF_ALLSEMI = 32, PF_MASKPX = 64 };
enum { T4 = 0, T8 = 1, T15 = 2 };

static inline u16 rgb555(int r, int g, int b) { u16 c = (u16)(tclamp(r, 0, 255) >> 3 | (tclamp(g, 0, 255) >> 3) << 5 | (tclamp(b, 0, 255) >> 3) << 10); return c ? c : 0x0421; }   // 0 is "transparent", keep black opaque
static inline u32 from555(u16 c) { int r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31; return RGBc(r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2); }

struct Vert { float x, y, z; u8 r, g, b, u, v; };   // screen x/y, view depth in mm
struct Prim {
    u8 n = 3, flags = 0, semi = 0, tdepth = T4;
    u16 tpx = 0, tpy = 0, clutx = 0, cluty = 0;     // texture page base (VRAM halfwords), CLUT position
    u8 twmx = 0, twmy = 0, twox = 0, twoy = 0;      // texture window (8-texel units), as GP0(E2)
    u16 maskZ = 0xffff;                              // depth used against the background mask (mm); 0xffff = never masked
    Vert v[4]; i32 next = -1;
};
// a texture as the GPU sees it
struct Tex { u16 tpx = 0, tpy = 0, clutx = 0, cluty = 0; u8 depth = T4, u0 = 0, v0 = 0, w = 0, h = 0, twmx = 0, twmy = 0, twox = 0, twoy = 0; bool ok = false; };

static const int DITHER[4][4] = { {-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2} };

struct Gpu {
    std::vector<u16> vram; std::vector<u32> hi; std::vector<float> zb;
    const u16* bgMask = 0;        // SWxSH occluder depth in mm from the baked background (0xffff = no occluder)
    int drawY = 0;                // draw buffer row in VRAM (double buffering: 0 / 240)
    bool hiMode = false, checkMask = false, setMask = false;
    int stats = 0;

    void init() { vram.assign(VW * VH, 0); hi.assign(SW * SH, 0); zb.assign(SW * SH, 1e30f); }
    void beginFrame() { hiMode = !S.rgb555; std::fill(zb.begin(), zb.end(), 1e30f); stats = 0; }
    void fill(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) vram[(j & 511) * VW + (i & 1023)] = c; }
    void clearDraw(u32 rgb) { u16 c = rgb555(rgb & 255, rgb >> 8 & 255, rgb >> 16 & 255); fill(0, drawY, SW, SH, c); std::fill(hi.begin(), hi.end(), rgb | 0xff000000u); }
    void loadImage(int x, int y, int w, int h, const u16* d) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) vram[((y + j) & 511) * VW + ((x + i) & 1023)] = d[j * w + i]; }
    // the background goes straight into the draw buffer, like the MDEC output did
    void loadBackground(const u16* c555, const u32* c888) { if (c555) loadImage(0, drawY, SW, SH, c555); if (c888) memcpy(hi.data(), c888, SW * SH * 4); }

    inline u16 texel(const Prim& p, int u, int v) const {
        u &= 255; v &= 255; u = (u & ~(p.twmx * 8)) | ((p.twox & p.twmx) * 8); v = (v & ~(p.twmy * 8)) | ((p.twoy & p.twmy) * 8);
        int row = ((p.tpy + v) & 511) * VW;
        if (p.tdepth == T4) { u16 w = vram[row + ((p.tpx + (u >> 2)) & 1023)]; int i = w >> ((u & 3) * 4) & 15; return vram[(p.cluty & 511) * VW + ((p.clutx + i) & 1023)]; }
        if (p.tdepth == T8) { u16 w = vram[row + ((p.tpx + (u >> 1)) & 1023)]; int i = w >> ((u & 1) * 8) & 255; return vram[(p.cluty & 511) * VW + ((p.clutx + i) & 1023)]; }
        return vram[row + ((p.tpx + u) & 1023)];
    }

    void draw(const Prim& p) {
        if (p.n == 4) { tri(p, p.v[0], p.v[1], p.v[2]); tri(p, p.v[1], p.v[2], p.v[3]); }   // PS1 quads are two triangles: 0-1-2 and 1-2-3
        else tri(p, p.v[0], p.v[1], p.v[2]);
    }

    void tri(const Prim& p, const Vert& A, const Vert& B, const Vert& C) {
        const Vert* v[3] = { &A, &B, &C };
        if (S.limits) for (int i = 0; i < 3; i++) { const Vert& a = *v[i]; const Vert& b = *v[(i + 1) % 3]; if (fabsf(a.x - b.x) > 1023 || fabsf(a.y - b.y) > 511) return; }
        float area = (v[1]->x - v[0]->x) * (v[2]->y - v[0]->y) - (v[2]->x - v[0]->x) * (v[1]->y - v[0]->y);
        if (fabsf(area) < 1e-6f) return; if (area < 0) { std::swap(v[1], v[2]); area = -area; }
        float minx = tmin(v[0]->x, tmin(v[1]->x, v[2]->x)), maxx = tmax(v[0]->x, tmax(v[1]->x, v[2]->x)), miny = tmin(v[0]->y, tmin(v[1]->y, v[2]->y)), maxy = tmax(v[0]->y, tmax(v[1]->y, v[2]->y));
        int x0 = tmax(0, (int)floorf(minx)), x1 = tmin(SW - 1, (int)ceilf(maxx)), y0 = tmax(0, (int)floorf(miny)), y1 = tmin(SH - 1, (int)ceilf(maxy)); if (x0 > x1 || y0 > y1) return;
        stats++;
        // edge setup; ties go to top/left edges only
        float ex[3], ey[3], ec[3]; bool tl[3];
        for (int i = 0; i < 3; i++) { const Vert& a = *v[(i + 1) % 3]; const Vert& b = *v[(i + 2) % 3]; float dx = b.x - a.x, dy = b.y - a.y; ex[i] = -dy; ey[i] = dx; ec[i] = dy * a.x - dx * a.y; tl[i] = dy < 0 || (dy == 0 && dx > 0); }
        float inv = 1.0f / area; bool tex = (p.flags & PF_TEX) && S.textures, gour = (p.flags & PF_GOUR) != 0, raw = (p.flags & PF_RAW) != 0, semi = (p.flags & PF_SEMI) != 0, is3d = (p.flags & PF_3D) != 0;
        bool maskPx = (p.flags & PF_MASKPX) && bgMask, allSemi = (p.flags & PF_ALLSEMI) != 0;
        bool persp = tex && !S.affine && is3d; bool needZ = is3d && (!S.otSort || (S.maskMode == 2 && bgMask && p.maskZ != 0xffff) || persp || maskPx);
        bool mask = bgMask && (S.maskMode || maskPx) && p.maskZ != 0xffff; bool dith = S.dither && !raw;
        float iz[3]; for (int i = 0; i < 3; i++) iz[i] = 1.0f / tmax(v[i]->z, 1.0f);
        for (int py = y0; py <= y1; py++) {
            float sy = py + .5f;
            for (int px = x0; px <= x1; px++) {
                float sx = px + .5f, w[3]; bool in = true;
                for (int i = 0; i < 3 && in; i++) { w[i] = ex[i] * sx + ey[i] * sy + ec[i]; if (w[i] < 0 || (w[i] == 0 && !tl[i])) in = false; }
                if (!in) continue;
                float b0 = w[0] * inv, b1 = w[1] * inv, b2 = w[2] * inv; int idx = py * SW + px;
                float z = 0, pz = 0; if (needZ || persp) { pz = b0 * iz[0] + b1 * iz[1] + b2 * iz[2]; z = 1.0f / pz; }
                if (mask) { float zt = maskPx ? z - (50 + z * .04f + p.maskZ) : S.maskMode == 2 && is3d ? z : (float)p.maskZ; u16 bm = bgMask[idx]; if (bm < 65534 && (float)bm <= zt) continue; }   /* 65534: geometry beyond 65 m (the depth saturates), too far to trust: never hides anything */
                if (!S.otSort && is3d && !allSemi && z >= zb[idx]) continue;
                int r, g, b;
                if (gour) { r = (int)(b0 * v[0]->r + b1 * v[1]->r + b2 * v[2]->r); g = (int)(b0 * v[0]->g + b1 * v[1]->g + b2 * v[2]->g); b = (int)(b0 * v[0]->b + b1 * v[1]->b + b2 * v[2]->b); }
                else { r = v[0]->r; g = v[0]->g; b = v[0]->b; }
                bool stp = false;
                if (tex) {
                    float uf, vf;
                    if (persp) { float k0 = b0 * iz[0] / pz, k1 = b1 * iz[1] / pz, k2 = b2 * iz[2] / pz; uf = k0 * v[0]->u + k1 * v[1]->u + k2 * v[2]->u; vf = k0 * v[0]->v + k1 * v[1]->v + k2 * v[2]->v; }
                    else { uf = b0 * v[0]->u + b1 * v[1]->u + b2 * v[2]->u; vf = b0 * v[0]->v + b1 * v[1]->v + b2 * v[2]->v; }
                    u16 t = texel(p, (int)uf, (int)vf); if (!t) continue;   // texel 0000 is transparent: the PS1's only alpha test
                    stp = (t & 0x8000) != 0; int tr = (t & 31) << 3, tg = (t >> 5 & 31) << 3, tb = (t >> 10 & 31) << 3;
                    if (raw) { r = tr; g = tg; b = tb; } else { r = tr * r >> 7; g = tg * g >> 7; b = tb * b >> 7; }   // 128 is 1.0, so the colour can brighten up to 2x
                } else stp = true;
                if (dith && !allSemi) { int d = DITHER[py & 3][px & 3]; r += d; g += d; b += d; }
                r = tclamp(r, 0, 255); g = tclamp(g, 0, 255); b = tclamp(b, 0, 255);
                bool blend = semi && (stp || allSemi);
                if (!hiMode) {
                    u16& dst = vram[((drawY + py) & 511) * VW + px]; if (checkMask && (dst & 0x8000)) continue;
                    int R = r >> 3, G = g >> 3, Bc = b >> 3;
                    if (blend) { int dr = dst & 31, dg = dst >> 5 & 31, db = dst >> 10 & 31;
                        switch (p.semi) { case 0: R = (dr + R) >> 1; G = (dg + G) >> 1; Bc = (db + Bc) >> 1; break; case 1: R += dr; G += dg; Bc += db; break;
                            case 2: R = dr - R; G = dg - G; Bc = db - Bc; break; default: R = dr + (R >> 2); G = dg + (G >> 2); Bc = db + (Bc >> 2); break; }
                        R = tclamp(R, 0, 31); G = tclamp(G, 0, 31); Bc = tclamp(Bc, 0, 31); }
                    dst = (u16)(R | G << 5 | Bc << 10 | ((setMask || (tex && stp)) ? 0x8000 : 0));
                } else {
                    u32& dst = hi[idx];
                    if (blend) { int dr = dst & 255, dg = dst >> 8 & 255, db = dst >> 16 & 255;
                        switch (p.semi) { case 0: r = (dr + r) >> 1; g = (dg + g) >> 1; b = (db + b) >> 1; break; case 1: r += dr; g += dg; b += db; break;
                            case 2: r = dr - r; g = dg - g; b = db - b; break; default: r = dr + (r >> 2); g = dg + (g >> 2); b = db + (b >> 2); break; } }
                    dst = RGBc(r, g, b);
                }
                if (!S.otSort && is3d && !blend) zb[idx] = z;
            }
        }
    }
    // display area -> RGBA
    void display(u32* out) const {
        if (hiMode) { memcpy(out, hi.data(), SW * SH * 4); return; }
        for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) out[y * SW + x] = from555(vram[((drawY + y) & 511) * VW + x]);
    }
    // the whole of VRAM as a picture, 4-bit pages shown raw (debug view)
    void vramView(u32* out, int w, int h) const { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u16 c = vram[(y * VH / h) * VW + x * VW / w]; out[y * w + x] = from555(c); } }
};

// Ordering table. add() prepends to a bucket (so the last primitive added to a bucket draws first, as on hardware) and
// draw() walks from the far end to the near end. Index = depth >> 4 (16mm buckets, 4096 entries = 65m).
struct OT {
    std::vector<i32> head; std::vector<Prim> pool; int len = 4096;
    void clear() { head.assign(len, -1); pool.clear(); }
    void add(int z, const Prim& p) { z = tclamp(z >> 4, 0, len - 1); pool.push_back(p); pool.back().next = head[z]; head[z] = (i32)pool.size() - 1; }
    void addFront(const Prim& p) { add(0, p); }
    void draw(Gpu& g) const { for (int i = len - 1; i >= 0; i--) for (i32 k = head[i]; k >= 0; k = pool[k].next) g.draw(pool[k]); }
};

// GTE: camera and object matrices composed on the CPU (like CompMatrix), then quantised to what the chip would hold.
struct Gte {
    mat3 camR; vec3 camPos; float H = 200; int ofx = SW / 2, ofy = SH / 2; float nearMM = 120;
    i32 R[3][3]; i64 T[3]; mat3 Rf; vec3 Tf;
    void setCamera(vec3 pos, vec3 tgt, float fovYdeg) {
        vec3 f = norm(tgt - pos), r = norm(cross(f, V(0, 1, 0))); if (len(cross(f, V(0, 1, 0))) < 1e-4f) r = V(1, 0, 0); vec3 u = cross(r, f);
        camR.m[0][0] = r.x; camR.m[0][1] = r.y; camR.m[0][2] = r.z; camR.m[1][0] = -u.x; camR.m[1][1] = -u.y; camR.m[1][2] = -u.z; camR.m[2][0] = f.x; camR.m[2][1] = f.y; camR.m[2][2] = f.z;
        camPos = pos; H = (SH * .5f) / tanf(fovYdeg * PI / 360.0f);
    }
    // object (model -> world) rotation and position
    void setObject(const mat3& rot, vec3 pos) {
        Rf = mmul(camR, rot); Tf = mvec(camR, pos - camPos) * 1000.0f;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) R[i][j] = (i32)lroundf(Rf.m[i][j] * 4096.0f);
        T[0] = llroundf(Tf.x); T[1] = llroundf(Tf.y); T[2] = llroundf(Tf.z);
    }
    // RTPS: model vertex (metres) -> screen. Returns false when behind the near plane.
    bool rtp(vec3 vm, Vert& o) const {
        if (S.snap) {
            float q = S.coarseVerts ? 16.0f : 1.0f; i64 v[3] = { (i64)lroundf(vm.x * 1000 / q) * (i64)q, (i64)lroundf(vm.y * 1000 / q) * (i64)q, (i64)lroundf(vm.z * 1000 / q) * (i64)q };
            i64 m[3]; for (int i = 0; i < 3; i++) m[i] = ((R[i][0] * v[0] + R[i][1] * v[1] + R[i][2] * v[2]) >> 12) + T[i];
            o.z = (float)m[2]; if (m[2] < (i64)nearMM) return false;
            i64 h = (i64)lroundf(H); i64 sx = ofx + h * m[0] / m[2], sy = ofy + h * m[1] / m[2];
            o.x = (float)tclamp(sx, (i64)-1024, (i64)1023); o.y = (float)tclamp(sy, (i64)-1024, (i64)1023); return true;
        }
        vec3 c = mvec(Rf, vm * 1000.0f) + Tf; o.z = c.z; if (c.z < nearMM) return false;
        o.x = clampf(ofx + H * c.x / c.z, -1024, 1023); o.y = clampf(ofy + H * c.y / c.z, -1024, 1023); return true;
    }
    // camera-space depth of a world point (mm)
    float depthOf(vec3 w) const { return dot(V(camR.m[2][0], camR.m[2][1], camR.m[2][2]), w - camPos) * 1000.0f; }
    bool project(vec3 w, float& sx, float& sy, float& z) const { vec3 c = mvec(camR, w - camPos); z = c.z * 1000; if (c.z < .05f) return false; sx = ofx + H * c.x / c.z; sy = ofy + H * c.y / c.z; return true; }
};

// The GTE's lighting model: at most three directional lights (a colour matrix), a background colour, and depth cueing
// towards a far colour. Point lights in the scene are boiled down to these per object, as games did.
// beam: the flashlight pushes the fog back inside its cone (bClear = how much of the fog it clears at the centre)
struct LightRig { vec3 dir[3], col[3]; int n = 0; vec3 amb = { .2f, .2f, .2f }; vec3 fogCol = { 0, 0, 0 }; float fogNear = 6000, fogFar = 16000;
    bool beam = false; vec3 bPos = { 0, 0, 0 }, bDir = { 0, 0, 1 }; float bCos0 = .7f, bCos1 = .95f, bReach = 12, bClear = 0; float fogScale = 1; };
static inline float beamClear(const LightRig& L, vec3 p) {
    if (!L.beam || L.bClear <= 0) return 0; vec3 v = p - L.bPos; float d = len(v); if (d < 1e-3f) return L.bClear;
    float c = dot(v, L.bDir) / d, cone = smooth(L.bCos0, L.bCos1, c), reach = 1 - smooth(L.bReach * .45f, L.bReach, d); return L.bClear * cone * reach;
}
static inline vec3 lightNormal(const LightRig& L, vec3 nWorld) {
    vec3 c = L.amb; for (int i = 0; i < L.n; i++) { float d = dot(nWorld, L.dir[i]); if (d > 0) c += L.col[i] * d; }
    c.x = floorf(clampf(c.x, 0, 2) * 4096) / 4096; c.y = floorf(clampf(c.y, 0, 2) * 4096) / 4096; c.z = floorf(clampf(c.z, 0, 2) * 4096) / 4096; return c;
}
static inline void fogVert(const LightRig& L, Vert& v, const vec3* world = 0) {
    if (!S.fog) return; float f = clampf((v.z - L.fogNear) / tmax(1.0f, L.fogFar - L.fogNear), 0, 1) * (world ? 1 - beamClear(L, *world) : L.fogScale); f = floorf(f * 4096) / 4096;
    v.r = (u8)lerpf(v.r, L.fogCol.x * 255, f); v.g = (u8)lerpf(v.g, L.fogCol.y * 255, f); v.b = (u8)lerpf(v.b, L.fogCol.z * 255, f);
}

// VRAM layout: framebuffers at (0,0) and (0,240), 320 wide. Texture pages from x=320 on, CLUTs packed in rows 480..511 from x=320.
struct TexMgr {
    Gpu* g = 0; int clutX = 320, clutY = 480;
    void reset(Gpu* gpu) { g = gpu; clutX = 320; clutY = 480; }
    void clut(const u16* c, int n, u16& cx, u16& cy) {
        if (clutX + n > VW) { clutX = 320; clutY++; } cx = (u16)clutX; cy = (u16)clutY; for (int i = 0; i < n; i++) g->vram[clutY * VW + clutX + i] = c[i]; clutX += (n + 15) & ~15;
    }
    // 4-bit texture: indices w*h (0..15, 0 = transparent if the CLUT says 0000), placed at texel (u0,v0) of the page at halfword column tpx, row tpy.
    Tex upload4(int tpx, int tpy, int u0, int v0, int w, int h, const u8* idx, const u16* pal) {
        Tex t; t.tpx = (u16)tpx; t.tpy = (u16)tpy; t.depth = T4; t.u0 = (u8)u0; t.v0 = (u8)v0; t.w = (u8)tmin(w, 255); t.h = (u8)tmin(h, 255); t.ok = true;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int u = u0 + x; u16& word = g->vram[((tpy + v0 + y) & 511) * VW + ((tpx + (u >> 2)) & 1023)]; int sh = (u & 3) * 4; word = (u16)((word & ~(15 << sh)) | (idx[y * w + x] & 15) << sh); }
        clut(pal, 16, t.clutx, t.cluty);
        // texture window so UVs wrap inside this w x h tile (power of two, at least 8)
        auto twm = [](int s) { return (u8)((~(s - 1) >> 3) & 31); }; t.twmx = twm(w); t.twmy = twm(h); t.twox = (u8)((u0 >> 3) & 31); t.twoy = (u8)((v0 >> 3) & 31);
        return t;
    }
    // 8-bit texture (256-colour CLUT) w x h at the top-left of the page at (tpx, tpy); UVs wrap inside it
    Tex upload8(int tpx, int tpy, int w, int h, const u8* idx, const u16* pal) {
        Tex t; t.tpx = (u16)tpx; t.tpy = (u16)tpy; t.depth = T8; t.w = (u8)tmin(w, 255); t.h = (u8)tmin(h, 255); t.ok = true;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u16& word = g->vram[((tpy + y) & 511) * VW + ((tpx + (x >> 1)) & 1023)]; int sh = (x & 1) * 8; word = (u16)((word & ~(255 << sh)) | idx[y * w + x] << sh); }
        clut(pal, 256, t.clutx, t.cluty);
        auto twm = [](int s) { return (u8)((~(s - 1) >> 3) & 31); }; t.twmx = twm(w); t.twmy = twm(h); return t;
    }
    Tex withClut(Tex t, const u16* pal) { clut(pal, 16, t.clutx, t.cluty); return t; }
};
// a polygon worth drawing: no vertex grazing the near plane (where projection blows up into long spikes) and no larger
// than the PS1 GPU would take (1023 x 511) - the hardware simply dropped such primitives too
static int g_insaneDropped = 0;   // how many were dropped (the self test reports it)
static inline bool sane(const Prim& p) {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (int i = 0; i < p.n; i++) { if (!(p.v[i].z >= 250) || !(fabsf(p.v[i].x) < 1e6f) || !(fabsf(p.v[i].y) < 1e6f)) { g_insaneDropped++; return false; } x0 = tmin(x0, p.v[i].x); x1 = tmax(x1, p.v[i].x); y0 = tmin(y0, p.v[i].y); y1 = tmax(y1, p.v[i].y); }
    if (x1 - x0 > 1023 || y1 - y0 > 511) { g_insaneDropped++; return false; } return true;
}
static inline void applyTex(Prim& p, const Tex& t, bool window) {
    p.flags |= PF_TEX; p.tpx = t.tpx; p.tpy = t.tpy; p.tdepth = t.depth; p.clutx = t.clutx; p.cluty = t.cluty;
    if (window) { p.twmx = t.twmx; p.twmy = t.twmy; p.twox = t.twox; p.twoy = t.twoy; }
}

}   // namespace psx
