// draw.h - immediate-mode 2D: every shape and every letter becomes triangles in one vertex list per frame.
// Coordinates are virtual pixels: the screen is always 720 tall, as wide as the window's aspect says.
#pragma once
#include "font.h"

struct Col { float r, g, b, a; };
static inline Col C4(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col hexc(u32 h, float a = 1) { return C4(((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f, a); }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return C4(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static inline Col shade(Col c, float m) { return C4(sat(c.r * m), sat(c.g * m), sat(c.b * m), c.a); }
static const Col WHITE = { 1, 1, 1, 1 }, BLACK = { 0, 0, 0, 1 };

struct Batch {
    std::vector<Vx> v; const Font* font = 0; float VW = 1280, VH = 720;

    void vt(v2 p, Col c, float u = -1, float w = 0) { Vx x = { p.x, p.y, u, w, c.r, c.g, c.b, c.a }; v.push_back(x); }
    void tri(v2 a, v2 b, v2 c, Col k) { vt(a, k); vt(b, k); vt(c, k); }
    void tri3(v2 a, v2 b, v2 c, Col ka, Col kb, Col kc) { vt(a, ka); vt(b, kb); vt(c, kc); }
    void quad(v2 a, v2 b, v2 c, v2 d, Col k) { tri(a, b, c, k); tri(a, c, d, k); }
    void quad4(v2 a, v2 b, v2 c, v2 d, Col ka, Col kb, Col kc, Col kd) { tri3(a, b, c, ka, kb, kc); tri3(a, c, d, ka, kc, kd); }
    void rect(float x, float y, float w, float h, Col k) { quad(V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h), k); }
    void rectV(float x, float y, float w, float h, Col t, Col bt) { quad4(V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h), t, t, bt, bt); }
    void rectH(float x, float y, float w, float h, Col l, Col r) { quad4(V2(x, y), V2(x + w, y), V2(x + w, y + h), V2(x, y + h), l, r, r, l); }
    bool off(v2 c, float r) const { return c.x + r < 0 || c.x - r > VW || c.y + r < 0 || c.y - r > VH; }
    static int segs(float r) { return (int)clampf(r * .5f, 10, 72); }

    void ellipse(v2 c, float rx, float ry, Col k, float rot = 0) {
        if (off(c, tmax(rx, ry))) return;
        int n = segs(tmax(rx, ry)); float cs = cosf(rot), sn = sinf(rot); v2 last = V2(c.x + rx * cs, c.y + rx * sn);
        for (int i = 1; i <= n; i++) { float a = i * 2 * PI / n, ex = cosf(a) * rx, ey = sinf(a) * ry; v2 p = V2(c.x + ex * cs - ey * sn, c.y + ex * sn + ey * cs); tri(c, last, p, k); last = p; }
    }
    void circle(v2 c, float r, Col k) { ellipse(c, r, r, k); }
    void glow(v2 c, float r, Col k) {
        if (off(c, r)) return;
        int n = segs(r); Col e = fade(k, 0);
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri3(c, c + dir(a0) * r, c + dir(a1) * r, k, e, e); }
    }
    void ringE(v2 c, float rx, float ry, float t, Col k) {
        if (off(c, tmax(rx, ry))) return;
        int n = segs(tmax(rx, ry));
        for (int i = 0; i < n; i++) {
            float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n, c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
            quad(V2(c.x + c0 * rx, c.y + s0 * ry), V2(c.x + c1 * rx, c.y + s1 * ry), V2(c.x + c1 * (rx - t), c.y + s1 * (ry - t)), V2(c.x + c0 * (rx - t), c.y + s0 * (ry - t)), k);
        }
    }
    void ring(v2 c, float r, float t, Col k) { ringE(c, r, r, t, k); }
    void line(v2 a, v2 b, float w, Col k) { v2 d = b - a; float l = len(d); if (l < 1e-4f) return; v2 n = perp(d * (1 / l)) * (w * .5f); quad(a + n, b + n, b - n, a - n, k); }
    void frame(float x, float y, float w, float h, float t, Col k) { rect(x, y, w, t, k); rect(x, y + h - t, w, t, k); rect(x, y + t, t, h - 2 * t, k); rect(x + w - t, y + t, t, h - 2 * t, k); }
    void panel(float x, float y, float w, float h, Col fill, Col edge, float t = 2) { rect(x, y, w, h, fill); frame(x, y, w, h, t, edge); }
    void fan(const v2* p, int n, Col k) { for (int i = 1; i + 1 < n; i++) tri(p[0], p[i], p[i + 1], k); }

    // Text: y is the top of the capital letters, caps are about 0.72 * size tall.
    float textW(const char* s, float size) const {
        if (!font) return 0; float sc = size / Font::EM, w = 0;
        for (const u8* p = (const u8*)s; *p; p++) { u32 c = *p; if (c < 32 || c > 127) c = '?'; w += font->g[c - 32].adv * sc; }
        return w;
    }
    void text(float x, float y, float size, const char* s, Col k, int align = 0) {
        if (!font || k.a <= 0) return;
        float sc = size / Font::EM, w = textW(s, size);
        if (align == 1) x -= w * .5f; else if (align == 2) x -= w;
        float top = y - (font->asc - 0.716f * Font::EM) * sc - Font::PAD * sc;
        for (const u8* p = (const u8*)s; *p; p++) {
            u32 c = *p; if (c < 32 || c > 127) c = '?'; const Glyph& g = font->g[c - 32];
            if (c != ' ') {
                float x0 = x - Font::PAD * sc, x1 = x0 + g.w * sc, y1 = top + g.h * sc;
                vt(V2(x0, top), k, g.u0, g.v0); vt(V2(x1, top), k, g.u1, g.v0); vt(V2(x1, y1), k, g.u1, g.v1);
                vt(V2(x0, top), k, g.u0, g.v0); vt(V2(x1, y1), k, g.u1, g.v1); vt(V2(x0, y1), k, g.u0, g.v1);
            }
            x += g.adv * sc;
        }
    }
    void textO(float x, float y, float size, const char* s, Col k, int align = 0, Col o = C4(0, 0, 0, 1)) {
        float d = tmax(1.2f, size * .075f); o.a *= k.a;
        for (int i = 0; i < 8; i++) { v2 q = dir(i * PI / 4) * d; text(x + q.x, y + q.y, size, s, o, align); }
        text(x, y, size, s, k, align);
    }
    void text(float x, float y, float size, const std::string& s, Col k, int align = 0) { text(x, y, size, s.c_str(), k, align); }
    void textO(float x, float y, float size, const std::string& s, Col k, int align = 0) { textO(x, y, size, s.c_str(), k, align); }
};
