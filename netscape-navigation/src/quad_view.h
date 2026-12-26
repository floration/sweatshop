// quad_view.h - paints a QuadWorld the way it was done in 1995: in software, a row at a time, with a depth for every dot.
// Hoover! (hoover_draw.h) and Room (room.h) add what only they have.
#pragma once
#include "quad_world.h"

struct HvSpr { int n = 0; std::vector<u32> c; };             // a small square picture; the top byte says whether a dot is there
struct HvEye { V3 at; float yaw; bool mirror; };             // mirror: looks back, and left is right
// the picture is cut into pieces and several threads paint them at the same time
template <class F> static void hvSplit(int n, F f) { if (n < 2) { f(0); return; } std::vector<std::thread> t; for (int i = 1; i < n; i++) t.emplace_back([&f, i] { f(i); }); f(0); for (auto& q : t) q.join(); }

struct QuadView {
    int w = 0, h = 0; float f = 1, cx = 0, cy = 0; std::vector<u32> px; std::vector<float> z;   // z holds 1 / distance, 0 is far away
    V3 eye = {}, fwd = {}, right = {};
    struct Line3 { float o, x, y; float at(float a, float b) const { return o + x * a + y * b; } };   // something that changes evenly across the picture
    struct Poly { int n; float x[8], y[8]; Line3 iz, a, b; const HvQuad* q; float lod, near_; }; std::vector<Poly> poly;
    // Darkness in the distance: how much light is left (256 is all of it) after each half meter. Empty: none is lost
    std::vector<int> fade;

    void size(int W, int H, float wide, float horizon) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); z.assign((size_t)W * H, 0); } f = W / 2.f / tanf(wide / 2); cx = W / 2.f; cy = horizon; }
    static u32 shade(u32 c, u32 l) { const u32 r = (c >> 16 & 255) * l >> 7, g = (c >> 8 & 255) * l >> 7, b = (c & 255) * l >> 7; return std::min(r, 255u) << 16 | std::min(g, 255u) << 8 | std::min(b, 255u); }
    static int level(float texels, int most) { int l = 0; while (texels > 1.45f && l < most) { texels *= .5f; l++; } return l; }
    u32 dimmed(u32 l, float dist) const { if (fade.empty()) return l; const u32 q = l * (u32)fade[std::min((size_t)(dist * 2), fade.size() - 1)] >> 8; return (q & ~5u) + 2; }   // in steps, as if there were not enough shades

    void look(const std::vector<HvQuad>& quads, const std::vector<HvTex>& tex, const HvEye& e) {
        eye = e.at; fwd = { cosf(e.yaw), sinf(e.yaw), 0 }; right = V3{ sinf(e.yaw), -cosf(e.yaw), 0 } * (e.mirror ? -1.f : 1.f); poly.clear();
        for (const HvQuad& q : quads) {
            const float den = dot(q.n, q.o - eye); if (den > -1e-4f) continue;
            // the corners, cut off at a plane close to the eye
            const V3 c[4] = { q.o, q.o + q.u, q.o + q.u + q.v, q.o + q.v }; V3 r[4]; for (int i = 0; i < 4; i++) { const V3 d = c[i] - eye; r[i] = { dot(d, right), d.z, dot(d, fwd) }; }
            Poly p; p.n = 0; p.near_ = 1e9f; const float N = .035f; float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
            auto put = [&](V3 v) { p.x[p.n] = cx + f * v.x / v.z; p.y[p.n] = cy - f * v.y / v.z; x0 = std::min(x0, p.x[p.n]); x1 = std::max(x1, p.x[p.n]); y0 = std::min(y0, p.y[p.n]); y1 = std::max(y1, p.y[p.n]); p.n++; p.near_ = std::min(p.near_, v.z); };
            for (int i = 0; i < 4; i++) { const V3 &a = r[i], &b = r[(i + 1) & 3]; if (a.z > N) put(a); if ((a.z > N) != (b.z > N)) put(a + (b - a) * ((N - a.z) / (b.z - a.z))); }
            if (p.n < 3 || x1 < 0 || x0 > w || y1 < 0 || y0 > h) continue;
            // 1 / distance, and the place on the wall times it, change evenly across the picture
            const V3 up = { 0, 0, 1 }, n = hvCross(q.u, q.v), A = hvCross(q.v, n) * (1 / dot(n, n)), B = hvCross(n, q.u) * (1 / dot(n, n));
            auto across = [&](V3 v, float k) { Line3 l; l.x = dot(v, right) / f * k; l.y = -dot(v, up) / f * k; l.o = dot(v, fwd) * k - l.x * cx - l.y * cy; return l; };
            p.iz = across(n, 1 / dot(n, q.o - eye)); const float ea = dot(eye - q.o, A), eb = dot(eye - q.o, B); p.a = across(A, 1); p.b = across(B, 1);
            p.a = { p.a.o + ea * p.iz.o, p.a.x + ea * p.iz.x, p.a.y + ea * p.iz.y }; p.b = { p.b.o + eb * p.iz.o, p.b.x + eb * p.iz.x, p.b.y + eb * p.iz.y };
            p.q = &q; p.lod = std::max(q.su / len(q.u), q.sv / len(q.v)) * (float)(1 << tex[q.tex].bits) / f; poly.push_back(p);
        }
        std::sort(poly.begin(), poly.end(), [](const Poly& a, const Poly& b) { return a.near_ < b.near_; });
    }
    void surfaces(const std::vector<HvTex>& tex, int r0, int r1) {   // the rows r0 to r1
        std::fill(z.begin() + (size_t)r0 * w, z.begin() + (size_t)r1 * w, 0.f);
        const bool dark = !fade.empty();
        for (const Poly& p : poly) {
            float ya = 1e9f, yb = -1e9f; for (int i = 0; i < p.n; i++) { ya = std::min(ya, p.y[i]); yb = std::max(yb, p.y[i]); }
            const HvQuad& q = *p.q; const HvTex& T = tex[q.tex]; const int y1 = std::min(r1, (int)ceilf(std::min(yb, 1e6f) - .5f));
            for (int y = std::max(r0, (int)ceilf(std::max(ya, -1e6f) - .5f)); y < y1; y++) {
                const float Y = y + .5f; float a = 1e9f, b = -1e9f; for (int i = 0; i < p.n; i++) { const int j = i + 1 == p.n ? 0 : i + 1; if ((p.y[i] <= Y) == (p.y[j] <= Y)) continue; const float x = p.x[i] + (p.x[j] - p.x[i]) * (Y - p.y[i]) / (p.y[j] - p.y[i]); a = std::min(a, x); b = std::max(b, x); }
                const int x0 = std::max(0, (int)ceilf(std::max(a, -1e6f) - .5f)), x1 = std::min(w, (int)ceilf(std::min(b, 1e6f) - .5f)); if (x0 >= x1) continue;
                float iz = p.iz.at(x0 + .5f, Y), az = p.a.at(x0 + .5f, Y), bz = p.b.at(x0 + .5f, Y); u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w];
                for (int x = x0; x < x1; x++, iz += p.iz.x, az += p.a.x, bz += p.b.x) {
                    if (iz <= Z[x]) continue; Z[x] = iz; const float t = 1 / iz, u = sat(az * t), v = sat(bz * t); const int l = level(t * p.lod, std::min(6, T.bits)), n = (1 << T.bits) >> l;
                    const u32 c = T.m[l][(size_t)((int)(v * q.sv * n) & (n - 1)) * n + ((int)(u * q.su * n) & (n - 1))]; if (q.glow) { o[x] = c & 0xFFFFFF; continue; }
                    const float s = u * (q.lw - 1), r = v * (q.lh - 1); const int i = std::min((int)s, q.lw - 2), j = std::min((int)r, q.lh - 2), fx = (int)((s - i) * 16), fy = (int)((r - j) * 16); const u8* L = &q.light[(size_t)j * q.lw + i];
                    u32 bright = (u32)(((L[0] * (16 - fx) + L[1] * fx) * (16 - fy) + (L[q.lw] * (16 - fx) + L[q.lw + 1] * fx) * fy) >> 8); if (dark) bright = dimmed(bright, t);
                    o[x] = shade(c, bright);
                }
            }
        }
    }
    bool spot(V3 p, float& X, float& Y, float& d) const { const V3 q = p - eye; d = dot(q, fwd); if (d < .06f) return false; X = cx + f * dot(q, right) / d; Y = cy - f * q.z / d; return true; }
    // foot: the middle of the lower edge. light: 128 is as bright as the picture itself. flip: left is right
    void sprite(const HvSpr& s, V3 foot, float size, int r0, int r1, int light, bool flip = false) {
        float X, Y, d; if (!s.n || !spot(foot, X, Y, d)) return; const float R = size * f / d, iz = 1 / d;
        for (int y = std::max(r0, (int)(Y - R)); y < std::min(r1, (int)Y); y++) for (int x = std::max(0, (int)(X - R / 2)); x < std::min(w, (int)(X + R / 2)); x++) {
            int u = (int)((x + .5f - X + R / 2) / R * s.n); const int v = (int)((y + .5f - Y + R) / R * s.n); if (u < 0 || v < 0 || u >= s.n || v >= s.n) continue; if (flip) u = s.n - 1 - u;
            const u32 c = s.c[(size_t)v * s.n + u]; if (!(c >> 24) || z[(size_t)y * w + x] >= iz) continue;
            z[(size_t)y * w + x] = iz; px[(size_t)y * w + x] = shade(c, light);
        }
    }
};
