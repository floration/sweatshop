// draw.h - immediate-mode 2D: every shape and every letter becomes triangles. Two vertex lists per frame:
// layer 0 is the world (MSAA, HDR, bloom, post effects), layer 1 is the UI (drawn crisp on top afterwards).
// Coordinates are virtual pixels: the screen is always 720 tall, as wide as the window's aspect says.
// Colours may go above 1.0 in the world layer: anything brighter than 1 glows.
#pragma once
#include "font.h"

struct Col { float r, g, b, a; };
static inline Col C4(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col hexc(u32 h, float a = 1) { return C4(((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f, a); }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return C4(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static inline Col shade(Col c, float m) { return C4(c.r * m, c.g * m, c.b * m, c.a); }
static inline Col hdr(Col c, float k) { return C4(c.r * k, c.g * k, c.b * k, c.a); }
static const Col WHITE = { 1, 1, 1, 1 }, BLACK = { 0, 0, 0, 1 }, CLEAR = { 0, 0, 0, 0 };

struct Batch {
    std::vector<Vx> L[2]; int cur = 0; const Font* font = 0; float VW = 1280, VH = 720;
    void layer(int i) { cur = i; }
    void clear() { L[0].clear(); L[1].clear(); cur = 0; }

    void vt(v2 p, Col c, float u = -1, float w = 0, float m = -1, float s = 0) { Vx x = { p.x, p.y, u, w, c.r, c.g, c.b, c.a, m, s }; L[cur].push_back(x); }
    void tri(v2 a, v2 b, v2 c, Col k) { vt(a, k); vt(b, k); vt(c, k); }
    void tri3(v2 a, v2 b, v2 c, Col ka, Col kb, Col kc) { vt(a, ka); vt(b, kb); vt(c, kc); }
    void quad(v2 a, v2 b, v2 c, v2 d, Col k) { tri(a, b, c, k); tri(a, c, d, k); }
    void quad4(v2 a, v2 b, v2 c, v2 d, Col ka, Col kb, Col kc, Col kd) { tri3(a, b, c, ka, kb, kc); tri3(a, c, d, ka, kc, kd); }
    void rect(float x, float y, float w, float h, Col k) { quad(V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h), k); }
    void rectV(float x, float y, float w, float h, Col t, Col bt) { quad4(V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h), t, t, bt, bt); }
    void rectH(float x, float y, float w, float h, Col l, Col r) { quad4(V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h), l, r, r, l); }
    bool off(v2 c, float r) const { return c.x + r < 0 || c.x - r > VW || c.y + r < 0 || c.y - r > VH; }
    static int segs(float r) { return (int)clampf(r * .45f, 10, 80); }

    void ellipse(v2 c, float rx, float ry, Col k, float rot = 0) {
        if (off(c, tmax(rx, ry)) || rx <= 0 || ry <= 0) return;
        int n = segs(tmax(rx, ry)); float cs = cosf(rot), sn = sinf(rot); v2 last = V2(c.x + rx * cs, c.y + rx * sn);
        for (int i = 1; i <= n; i++) { float a = i * 2 * PI / n, ex = cosf(a) * rx, ey = sinf(a) * ry; v2 p = V2(c.x + ex * cs - ey * sn, c.y + ex * sn + ey * cs); tri(c, last, p, k); last = p; }
    }
    void circle(v2 c, float r, Col k) { ellipse(c, r, r, k); }
    void circleG(v2 c, float r, Col in, Col out) {   // radial gradient disc
        if (off(c, r) || r <= 0) return; int n = segs(r);
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri3(c, c + dir(a0) * r, c + dir(a1) * r, in, out, out); }
    }
    void glow(v2 c, float r, Col k) { circleG(c, r, k, fade(k, 0)); }
    void ringE(v2 c, float rx, float ry, float t, Col k, float rot = 0) {
        if (off(c, tmax(rx, ry)) || rx <= 0) return;
        int n = segs(tmax(rx, ry)); float cs = cosf(rot), sn = sinf(rot);
        auto P = [&](float a, float r1, float r2) { float ex = cosf(a) * r1, ey = sinf(a) * r2; return V2(c.x + ex * cs - ey * sn, c.y + ex * sn + ey * cs); };
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; quad(P(a0, rx, ry), P(a1, rx, ry), P(a1, rx - t, ry - t), P(a0, rx - t, ry - t), k); }
    }
    void ring(v2 c, float r, float t, Col k) { ringE(c, r, r, t, k); }
    void ringSoft(v2 c, float r, float t, Col k) {   // bright centre line fading to both sides
        if (off(c, r + t) || r <= 0) return; int n = segs(r);
        for (int i = 0; i < n; i++) {
            float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; v2 d0 = dir(a0), d1 = dir(a1);
            quad4(c + d0 * (r + t), c + d1 * (r + t), c + d1 * r, c + d0 * r, fade(k, 0), fade(k, 0), k, k);
            quad4(c + d0 * r, c + d1 * r, c + d1 * tmax(0.0f, r - t), c + d0 * tmax(0.0f, r - t), k, k, fade(k, 0), fade(k, 0));
        }
    }
    void arc(v2 c, float r, float th, float a0, float a1, Col k) {
        int n = (int)clampf(fabsf(a1 - a0) * r / 5, 3, 120);
        for (int i = 0; i < n; i++) { float b0 = lerpf(a0, a1, i / (float)n), b1 = lerpf(a0, a1, (i + 1) / (float)n); quad(c + dir(b0) * r, c + dir(b1) * r, c + dir(b1) * (r - th), c + dir(b0) * (r - th), k); }
    }
    void line(v2 a, v2 b, float w, Col k) { v2 d = b - a; float l = len(d); if (l < 1e-4f) return; v2 n = perp(d * (1 / l)) * (w * .5f); quad(a + n, b + n, b - n, a - n, k); }
    void lineG(v2 a, v2 b, float w, Col ka, Col kb) { v2 d = b - a; float l = len(d); if (l < 1e-4f) return; v2 n = perp(d * (1 / l)) * (w * .5f); quad4(a + n, b + n, b - n, a - n, ka, kb, kb, ka); }
    void capsule(v2 a, v2 b, float w, Col k) { line(a, b, w, k); circle(a, w * .5f, k); circle(b, w * .5f, k); }
    void frame(float x, float y, float w, float h, float t, Col k) { rect(x, y, w, t, k); rect(x, y + h - t, w, t, k); rect(x, y + t, t, h - 2 * t, k); rect(x + w - t, y + t, t, h - 2 * t, k); }
    void fan(const v2* p, int n, Col k) { for (int i = 1; i + 1 < n; i++) tri(p[0], p[i], p[i + 1], k); }

    // rounded rectangles
    int rpts(float x, float y, float w, float h, float r, v2* out, v2* nrm) {
        r = tmax(0.0f, tmin(r, tmin(w, h) * .5f)); int n = 0; const int S = 6;
        v2 cs[4] = { V2(x + w - r, y + r), V2(x + w - r, y + h - r), V2(x + r, y + h - r), V2(x + r, y + r) };
        for (int c = 0; c < 4; c++) for (int i = 0; i <= S; i++) { float a = -PI * .5f + c * PI * .5f + i * (PI * .5f) / S; v2 d = dir(a); out[n] = cs[c] + d * r; if (nrm) nrm[n] = d; n++; }
        return n;
    }
    void rrectG(float x, float y, float w, float h, float r, Col t, Col bt) {
        v2 p[28]; int n = rpts(x, y, w, h, r, p, 0); v2 c = V2(x + w * .5f, y + h * .5f);
        auto colAt = [&](float py) { return mixc(t, bt, h > 0 ? sat((py - y) / h) : 0); };
        for (int i = 0; i < n; i++) { int j = (i + 1) % n; tri3(c, p[i], p[j], colAt(c.y), colAt(p[i].y), colAt(p[j].y)); }
    }
    void rrect(float x, float y, float w, float h, float r, Col k) { rrectG(x, y, w, h, r, k, k); }
    void rrectLine(float x, float y, float w, float h, float r, float t, Col k) {
        v2 p[28], q[28]; int n = rpts(x, y, w, h, r, p, 0); rpts(x + t, y + t, w - 2 * t, h - 2 * t, tmax(0.0f, r - t), q, 0);
        for (int i = 0; i < n; i++) { int j = (i + 1) % n; quad(p[i], p[j], q[j], q[i], k); }
    }
    void softRect(float x, float y, float w, float h, float r, float blur, Col k) {   // drop shadows and glows
        v2 p[28], nr[28]; int n = rpts(x, y, w, h, r, p, nr); Col e = fade(k, 0); v2 c = V2(x + w * .5f, y + h * .5f);
        for (int i = 0; i < n; i++) { int j = (i + 1) % n; tri(c, p[i], p[j], k); quad4(p[i], p[j], p[j] + nr[j] * blur, p[i] + nr[i] * blur, k, k, e, e); }
    }

    // ------------------------------------------------------------------ text
    // y is the top of the capital letters; caps are about 0.71 * size tall. face 0 = headline, 1 = body.
    float textW(const char* s, float size, int face = 1) const {
        if (!font) return 0; float sc = size / Font::EM, w = 0;
        for (const u8* p = (const u8*)s; *p; p++) { u32 c = *p; if (c < 32 || c > 127) c = '?'; w += font->g[face][c - 32].adv * sc; }
        return w;
    }
    void glyphs(float x, float y, float size, const char* s, int face, int align, Col top, Col bot, float m, float soft) {
        if (!font || (top.a <= 0 && bot.a <= 0)) return;
        float sc = size / Font::EM, w = textW(s, size, face);
        if (align == 1) x -= w * .5f; else if (align == 2) x -= w;
        float ty = y - (font->asc[face] - 0.71f * Font::EM) * sc - Font::PAD * sc;
        for (const u8* p = (const u8*)s; *p; p++) {
            u32 c = *p; if (c < 32 || c > 127) c = '?'; const Glyph& g = font->g[face][c - 32];
            if (c != ' ' && g.w > 0) {
                float x0 = x - Font::PAD * sc, x1 = x0 + g.w * sc, y1 = ty + g.h * sc;
                vt(V2(x0, ty), top, g.u0, g.v0, m, soft); vt(V2(x1, ty), top, g.u1, g.v0, m, soft); vt(V2(x1, y1), bot, g.u1, g.v1, m, soft);
                vt(V2(x0, ty), top, g.u0, g.v0, m, soft); vt(V2(x1, y1), bot, g.u1, g.v1, m, soft); vt(V2(x0, y1), bot, g.u0, g.v1, m, soft);
            }
            x += g.adv * sc;
        }
    }
    // body text with a soft shadow
    void T(float x, float y, float size, const char* s, Col c, int align = 0) {
        float o = tmax(1.0f, size * .07f);
        glyphs(x + o * .6f, y + o, size, s, 1, align, fade(BLACK, c.a * .55f), fade(BLACK, c.a * .55f), .42f, .1f);
        glyphs(x, y, size, s, 1, align, c, c, .5f, 0);
    }
    // body text, no shadow
    void P(float x, float y, float size, const char* s, Col c, int align = 0) { glyphs(x, y, size, s, 1, align, c, c, .5f, 0); }
    // headline: shadow + outline + fill (optionally a vertical gradient)
    void H(float x, float y, float size, const char* s, Col top, int align = 0, Col bot = C4(-1, 0, 0, 0), Col outline = C4(.04f, .04f, .08f, 1), float ow = .06f) {
        if (bot.r < 0) bot = top;
        float a = tmax(top.a, bot.a); float m = .5f - ow * Font::EM / (2.0f * Font::SPREAD);
        glyphs(x + size * .03f, y + size * .06f, size, s, 0, align, fade(BLACK, a * .5f), fade(BLACK, a * .5f), m, .14f);
        glyphs(x, y, size, s, 0, align, fade(outline, a), fade(outline, a), m, 0);
        glyphs(x, y, size, s, 0, align, top, bot, .5f, 0);
    }
    void glowText(float x, float y, float size, const char* s, Col k, int align = 0, int face = 0) { glyphs(x, y, size, s, face, align, k, k, .2f, .28f); }
    void T(float x, float y, float size, const std::string& s, Col c, int align = 0) { T(x, y, size, s.c_str(), c, align); }
    void P(float x, float y, float size, const std::string& s, Col c, int align = 0) { P(x, y, size, s.c_str(), c, align); }
    void H(float x, float y, float size, const std::string& s, Col c, int align = 0) { H(x, y, size, s.c_str(), c, align); }
};
