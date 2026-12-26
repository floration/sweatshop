// quarter_view.h - paints the building of Quarter-Life the way a graphics card did it in 1998: the texture is softened between its dots (bilinear),
// there are four sizes of it, slanted walls get a size that is up to two times sharper (2x anisotropic), the colored picture of the light is
// multiplied on top, and so is some grain close up. quad_view.h knows where the surfaces are.
#pragma once
#include "quarter_level.h"

struct QlView : QuadView {
    // four neighbors, mixed. U, V: the place in 256ths of a dot
    static u32 mix4(u32 a, u32 b, u32 c, u32 d, u32 fx, u32 fy) {
        const u32 w3 = fx * fy >> 8, w1 = fx - w3, w2 = fy - w3, w0 = 256 - fx - fy + w3; const u32 M = 0xFF00FF;
        return (((a & M) * w0 + (b & M) * w1 + (c & M) * w2 + (d & M) * w3) >> 8 & M) | (((a >> 8 & M) * w0 + (b >> 8 & M) * w1 + (c >> 8 & M) * w2 + (d >> 8 & M) * w3) & 0xFF00FF00u);
    }
    static u32 texel(const u32* m, int bits, int U, int V) { const int k = (1 << bits) - 1, x = U >> 8, y = V >> 8, x0 = x & k, x1 = (x + 1) & k; const u32 *r0 = m + ((size_t)(y & k) << bits), *r1 = m + ((size_t)((y + 1) & k) << bits); return mix4(r0[x0], r0[x1], r1[x0], r1[x1], U & 255, V & 255); }
    static int grain(const u8* m, int U, int V) { const int B = QlDetail::BITS, k = QlDetail::N - 1, x = U >> 8, y = V >> 8, x0 = x & k, x1 = (x + 1) & k, fx = U & 255, fy = V & 255; const u8 *a = m + ((size_t)(y & k) << B), *b = m + ((size_t)((y + 1) & k) << B); return ((a[x0] * (256 - fx) + a[x1] * fx) * (256 - fy) + (b[x0] * (256 - fx) + b[x1] * fx) * fy) >> 16; }

    static constexpr float CLOSE = 2.6f, GONE = 5.5f;        // the grain is there up to CLOSE meters, and fades until GONE
    void paint(const QlLevel& L, int r0, int r1) {           // the rows r0 to r1
        std::fill(z.begin() + (size_t)r0 * w, z.begin() + (size_t)r1 * w, 0.f); std::fill(px.begin() + (size_t)r0 * w, px.begin() + (size_t)r1 * w, 0u);
        for (const Poly& p : poly) {
            float ya = 1e9f, yb = -1e9f; for (int i = 0; i < p.n; i++) { ya = std::min(ya, p.y[i]); yb = std::max(yb, p.y[i]); } const int y0 = std::max(r0, (int)ceilf(std::max(ya, -1e6f) - .5f)), y1 = std::min(r1, (int)ceilf(std::min(yb, 1e6f) - .5f)); if (y0 >= y1 || p.q->tex == QX_CLEAR) continue;
            const HvQuad& q = *p.q; const size_t id = (size_t)(p.q - L.quads.data()); const HvTex& T = L.tex[q.tex]; const V2 of = L.off[id]; const u32* M = q.glow ? nullptr : L.map[id].data(); const bool holes = q.tex == QX_GRATE || q.tex == QX_BURNT; const int kind = QlDetail::of(q.tex); const u8* D = kind == QlDetail::NONE ? nullptr : L.detail.px[kind].data();
            const float slant = .55f / std::max(.02f, dot(q.n, eye - q.o)), du = len(q.u) * 1.3f * QlDetail::N * 256, dv = len(q.v) * 1.3f * QlDetail::N * 256;
            for (int y = y0; y < y1; y++) {
                const float Y = y + .5f; float a = 1e9f, b = -1e9f; for (int i = 0; i < p.n; i++) { const int j = i + 1 == p.n ? 0 : i + 1; if ((p.y[i] <= Y) == (p.y[j] <= Y)) continue; const float x = p.x[i] + (p.x[j] - p.x[i]) * (Y - p.y[i]) / (p.y[j] - p.y[i]); a = std::min(a, x); b = std::max(b, x); }
                const int x0 = std::max(0, (int)ceilf(std::max(a, -1e6f) - .5f)), x1 = std::min(w, (int)ceilf(std::min(b, 1e6f) - .5f)); if (x0 >= x1) continue;
                float iz = p.iz.at(x0 + .5f, Y), az = p.a.at(x0 + .5f, Y), bz = p.b.at(x0 + .5f, Y); u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w];
                for (int x = x0; x < x1; x++, iz += p.iz.x, az += p.a.x, bz += p.b.x) {
                    if (iz <= Z[x]) continue; const float t = 1 / iz, u = sat(az * t), v = sat(bz * t), e = t * p.lod * std::max(1.f, t * slant); const int l = std::min(e < 1.45f ? 0 : e < 2.9f ? 1 : e < 5.8f ? 2 : 3, T.bits), bits = T.bits - l, m = 256 << bits;
                    const u32 c = texel(T.m[l].data(), bits, (int)((u * q.su + of.x) * m) + m - 128, (int)((v * q.sv + of.y) * m) + m - 128); if (holes && c >> 24 < (l < 2 ? 128u : 70u)) continue; Z[x] = iz; if (!M) { o[x] = c & 0xFFFFFF; continue; }
                    const int s = (int)(u * (q.lw - 1) * 256), r = (int)(v * (q.lh - 1) * 256), i = std::min(s >> 8, q.lw - 2), j = std::min(r >> 8, q.lh - 2); const u32* K = M + (size_t)j * q.lw + i; const u32 k = mix4(K[0], K[1], K[q.lw], K[q.lw + 1], s - (i << 8), r - (j << 8));
                    u32 g = 128; if (D && t < GONE) { g = (u32)grain(D, (int)(u * du), (int)(v * dv)); if (t > CLOSE) g = (u32)(128 + ((float)g - 128) * (GONE - t) * (1 / (GONE - CLOSE))); }
                    const u32 R = ((c >> 16 & 255) * (k >> 16 & 255) >> 7) * g >> 7, G = ((c >> 8 & 255) * (k >> 8 & 255) >> 7) * g >> 7, B = ((c & 255) * (k & 255) >> 7) * g >> 7; o[x] = std::min(R, 255u) << 16 | std::min(G, 255u) << 8 | std::min(B, 255u);
                }
            }
        }
    }
    // a ball of smoke in the room, thin at its edge. hard: a small solid ball instead
    void puff(V3 at, float r, u32 c, float thick, int H, bool hard = false) {
        float X, Y, d; if (!spot(at, X, Y, d)) return; const float R = r * f / d, iz = 1 / d; if (d < .25f || R < .5f) return;
        for (int y = std::max(0, (int)(Y - R)); y < std::min(H, (int)(Y + R + 1)); y++) for (int x = std::max(0, (int)(X - R)); x < std::min(w, (int)(X + R + 1)); x++) { const float a = (x + .5f - X) / R, b = (y + .5f - Y) / R, q = 1 - a * a - b * b; const size_t i = (size_t)y * w + x; if (q <= 0 || z[i] >= iz) continue; px[i] = hard ? c : mixu(px[i], c, thick * q * (2 - q)); }
    }
    static u32 lit(u32 c, u32 k) { return std::min((c >> 16 & 255) * (k >> 16 & 255) >> 7, 255u) << 16 | std::min((c >> 8 & 255) * (k >> 8 & 255) >> 7, 255u) << 8 | std::min((c & 255) * (k & 255) >> 7, 255u); }
    // somebody, softened like the walls, and so is the outline. foot: the middle of the lower edge. light: in color, 128 is as bright as the picture itself
    void person(const HvSpr& s, V3 foot, float size, int r0, int r1, u32 light, bool flip) {
        float X, Y, d; if (!s.n || !spot(foot, X, Y, d)) return; const float R = size * f / d, iz = 1 / d, k = s.n / R; auto at = [&](int i, int j) { return s.c[(size_t)clampv(j, 0, s.n - 1) * s.n + clampv(i, 0, s.n - 1)]; };
        for (int y = std::max(r0, (int)(Y - R)); y < std::min(r1, (int)Y); y++) for (int x = std::max(0, (int)(X - R / 2)); x < std::min(w, (int)(X + R / 2)); x++) {
            float u = (x + .5f - X + R / 2) * k; const float v = (y + .5f - Y + R) * k; if (u < 0 || v < 0 || u >= s.n || v >= s.n || z[(size_t)y * w + x] >= iz) continue; if (flip) u = s.n - .001f - u;
            const float a = std::max(0.f, u - .5f), b = std::max(0.f, v - .5f), p = a - (int)a, e = b - (int)b; const int i = (int)a, j = (int)b; u32 c[4] = { at(i, j), at(i + 1, j), at(i, j + 1), at(i + 1, j + 1) }; const float share[4] = { (1 - p) * (1 - e), p * (1 - e), (1 - p) * e, p * e };
            float there = 0, most = -1; u32 own = 0; for (int q = 0; q < 4; q++) if (c[q] >> 24) { there += share[q]; if (share[q] > most) { most = share[q]; own = c[q]; } } if (there < .5f) continue; for (u32& q : c) if (!(q >> 24)) q = own;
 z[(size_t)y * w + x] = iz; px[(size_t)y * w + x] = lit(mix4(c[0], c[1], c[2], c[3], (u32)((a - i) * 256), (u32)((b - j) * 256)), light);
        }
    }
};
