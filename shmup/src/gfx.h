// gfx.h - the texture atlas (the Wanted font + every sprite) and the immediate-mode drawing helpers.
#pragma once
#include "render.h"
#include "font_wanted.h"
#include "sprites.h"

struct AtlasRect { float u0, v0, u1, v1; int w, h; };
static u8 g_atlasPx[ATLAS * ATLAS * 4];
static AtlasRect g_spr[SP_COUNT];
static AtlasRect g_glyph[128]; static int g_adv[128];
static const int GLYPH_H = 9;

struct Packer {
    int x = 1, y = 1, row = 0;
    AtlasRect add(const u32* px, int w, int h) {
        if (x + w + 1 > ATLAS) { x = 1; y += row + 1; row = 0; }
        if (y + h + 1 > ATLAS) fatal("atlas full");
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) memcpy(&g_atlasPx[((size_t)(y + j) * ATLAS + x + i) * 4], &px[j * w + i], 4);
        AtlasRect r = { x / (float)ATLAS, y / (float)ATLAS, (x + w) / (float)ATLAS, (y + h) / (float)ATLAS, w, h };
        x += w + 1; row = tmax(row, h); return r;
    }
};
static void buildAtlas() {
    memset(g_atlasPx, 0, sizeof g_atlasPx); Packer pk;
    memset(g_adv, 0, sizeof g_adv);
    for (int gi = 0; gi < WANTED_N; gi++) {
        const WGlyph& g = WANTED[gi]; int W = (int)strlen(g.r[0]), lo = W, hi = -1;
        for (int r = 0; r < 9; r++) for (int c = 0; c < W && g.r[r][c]; c++) if (g.r[r][c] == '#') { lo = tmin(lo, c); hi = tmax(hi, c); }
        if (hi < lo) { lo = 0; hi = 0; }
        int w = hi - lo + 1; std::vector<u32> px((size_t)w * 9, 0);
        for (int r = 0; r < 9; r++) for (int c = lo; c <= hi && c < (int)strlen(g.r[r]); c++) if (g.r[r][c] == '#') px[r * w + (c - lo)] = 0xffffffff;
        g_glyph[(u8)g.c] = pk.add(px.data(), w, 9); g_adv[(u8)g.c] = w + 1;
    }
    g_adv[' '] = 4;
    for (int s = 0; s < SP_COUNT; s++) {
        const char** rows = SPR_SRC[s]; int h = 0, w = 0; while (rows[h]) { w = tmax(w, (int)strlen(rows[h])); h++; }
        std::vector<u32> px((size_t)w * h, 0);
        for (int j = 0; j < h; j++) for (int i = 0; i < (int)strlen(rows[j]); i++) px[j * w + i] = palCol(rows[j][i]);
        g_spr[s] = pk.add(px.data(), w, h);
    }
    { u32 white[4] = { 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff }; (void)white; }
}

// modes, matching sprite.frag
enum { M_FLAT = 0, M_TEX = 1, M_ORB = 2, M_GLOW = 3, M_STAR = 4, M_SHELL = 5, M_RING = 6, M_GROUND = 7, M_WOOD = 8, M_BURST = 9, M_SUNSET = 10 };

struct Draw {
    std::vector<Vtx>* v; float ox = 0, oy = 0;
    static u8 cb(float x) { return (u8)(clampf(x, 0, 1) * 255.0f + .5f); }
    void vert(float x, float y, float u, float w, Col c, float m, float p) { Vtx t = { x + ox, y + oy, u, w, cb(c.r), cb(c.g), cb(c.b), cb(c.a), m, p }; v->push_back(t); }
    // a quad given its four corners (clockwise from top-left) and uv corners
    void quad4(const vec2* p, float u0, float v0, float u1, float v1, Col c, float m, float prm = 0) {
        vert(p[0].x, p[0].y, u0, v0, c, m, prm); vert(p[1].x, p[1].y, u1, v0, c, m, prm); vert(p[2].x, p[2].y, u1, v1, c, m, prm);
        vert(p[0].x, p[0].y, u0, v0, c, m, prm); vert(p[2].x, p[2].y, u1, v1, c, m, prm); vert(p[3].x, p[3].y, u0, v1, c, m, prm);
    }
    void rectUV(float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col c, float m, float prm = 0) {
        vec2 p[4] = { V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h) }; quad4(p, u0, v0, u1, v1, c, m, prm);
    }
    void rect(float x, float y, float w, float h, Col c) { rectUV(x, y, w, h, 0, 0, 1, 1, c, M_FLAT); }
    void frame(float x, float y, float w, float h, float t, Col c) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y + t, t, h - 2 * t, c); rect(x + w - t, y + t, t, h - 2 * t, c); }
    // a shape centred at (x, y), half sizes rx (along the angle) and ry, uv -1..1
    void shape(int mode, float x, float y, float rx, float ry, float ang, Col c, float prm = 0) {
        float ca = cosf(ang), sa = sinf(ang); vec2 ax = V2(ca * rx, sa * rx), ay = V2(-sa * ry, ca * ry), o = V2(x, y);
        vec2 p[4] = { o - ax - ay, o + ax - ay, o + ax + ay, o - ax + ay }; quad4(p, -1, -1, 1, 1, c, (float)mode, prm);
    }
    void sprite(int id, float x, float y, float scale = 1, float ang = 0, Col c = C(1, 1, 1), bool flip = false) {
        const AtlasRect& r = g_spr[id]; float hw = r.w * scale * .5f, hh = r.h * scale * .5f;
        float ca = cosf(ang), sa = sinf(ang); vec2 ax = V2(ca * hw, sa * hw), ay = V2(-sa * hh, ca * hh), o = V2(x, y);
        vec2 p[4] = { o - ax - ay, o + ax - ay, o + ax + ay, o - ax + ay };
        if (ang == 0) for (int i = 0; i < 4; i++) { p[i].x = floorf(p[i].x + .5f); p[i].y = floorf(p[i].y + .5f); }   // upright sprites sit on whole pixels
        if (flip) quad4(p, r.u1, r.v0, r.u0, r.v1, c, M_TEX); else quad4(p, r.u0, r.v0, r.u1, r.v1, c, M_TEX);
    }
    static int glyphOf(char ch) { u8 c = (u8)ch; if (c < 128 && g_adv[c]) return c; if (c >= 'a' && c <= 'z' && g_adv[c - 32]) return c - 32; return '?'; }
    static int width(const char* s, int sc = 1) { int w = 0; for (; *s; s++) w += g_adv[glyphOf(*s)] * sc; return w > 0 ? w - sc : 0; }
    // align: 0 left, 1 centre, 2 right. A dark drop shadow keeps it readable over anything.
    void text(float x, float y, const char* s, Col c, int sc = 1, int align = 0, bool shadow = true) {
        float w = (float)width(s, sc); if (align == 1) x -= floorf(w * .5f); else if (align == 2) x -= w;
        x = floorf(x); y = floorf(y);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            float cx = x; Col cc = pass ? c : C(.08f, .03f, .02f, c.a * .85f); float o = pass ? 0.0f : (float)sc;
            for (const char* p = s; *p; p++) { int g = glyphOf(*p); if (*p != ' ') { const AtlasRect& r = g_glyph[g]; rectUV(cx + o, y + o, (float)r.w * sc, (float)r.h * sc, r.u0, r.v0, r.u1, r.v1, cc, M_TEX); } cx += g_adv[g] * sc; }
        }
    }
    void textf(float x, float y, Col c, int sc, int align, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); text(x, y, b, c, sc, align); }
};
