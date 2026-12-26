// hoover_draw.h - the 3D engine of Hoover!, in software, as it was done in 1995: flat walls with pictures on them, a floor drawn row by
// row, and small round things for whatever lies on it. No graphics card is involved.
#pragma once
#include "hoover_play.h"

struct HvSpr { int n = 0; std::vector<u32> c; };             // a small square picture; the top byte says whether a dot is there
struct HvEye { V3 at; float yaw; bool mirror; };             // mirror: looks back, and left is right
// the picture is cut into pieces and several threads paint them at the same time
template <class F> static void hvSplit(int n, F f) { if (n < 2) { f(0); return; } std::vector<std::thread> t; for (int i = 1; i < n; i++) t.emplace_back([&f, i] { f(i); }); f(0); for (auto& q : t) q.join(); }

struct HvView {
    int w = 0, h = 0; float f = 1, cx = 0, cy = 0; std::vector<u32> px; std::vector<float> z;   // z holds 1 / distance, 0 is far away
    V3 eye = {}, fwd = {}, right = {};
    struct Line3 { float o, x, y; float at(float a, float b) const { return o + x * a + y * b; } };   // something that changes evenly across the picture
    struct Poly { int n; float x[8], y[8]; Line3 iz, a, b; const HvQuad* q; float lod, near_; }; std::vector<Poly> poly;

    void size(int W, int H, float wide, float horizon) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); z.assign((size_t)W * H, 0); } f = W / 2.f / tanf(wide / 2); cx = W / 2.f; cy = horizon; }
    static u32 shade(u32 c, u32 l) { const u32 r = (c >> 16 & 255) * l >> 7, g = (c >> 8 & 255) * l >> 7, b = (c & 255) * l >> 7; return std::min(r, 255u) << 16 | std::min(g, 255u) << 8 | std::min(b, 255u); }
    static int level(float texels, int most) { int l = 0; while (texels > 1.45f && l < most) { texels *= .5f; l++; } return l; }

    void look(const HvKitchen& K, const HvEye& e) {
        eye = e.at; fwd = { cosf(e.yaw), sinf(e.yaw), 0 }; right = V3{ sinf(e.yaw), -cosf(e.yaw), 0 } * (e.mirror ? -1.f : 1.f); poly.clear();
        for (const HvQuad& q : K.quads) {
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
            p.q = &q; p.lod = std::max(q.su / len(q.u), q.sv / len(q.v)) * (float)(1 << K.tex[q.tex].bits) / f; poly.push_back(p);
        }
        std::sort(poly.begin(), poly.end(), [](const Poly& a, const Poly& b) { return a.near_ < b.near_; });
    }
    void walls(const HvKitchen& K, int r0, int r1) {
        std::fill(z.begin() + (size_t)r0 * w, z.begin() + (size_t)r1 * w, 0.f);
        for (const Poly& p : poly) {
            float ya = 1e9f, yb = -1e9f; for (int i = 0; i < p.n; i++) { ya = std::min(ya, p.y[i]); yb = std::max(yb, p.y[i]); }
            const HvQuad& q = *p.q; const HvTex& T = K.tex[q.tex]; const int y1 = std::min(r1, (int)ceilf(std::min(yb, 1e6f) - .5f));
            for (int y = std::max(r0, (int)ceilf(std::max(ya, -1e6f) - .5f)); y < y1; y++) {
                const float Y = y + .5f; float a = 1e9f, b = -1e9f; for (int i = 0; i < p.n; i++) { const int j = i + 1 == p.n ? 0 : i + 1; if ((p.y[i] <= Y) == (p.y[j] <= Y)) continue; const float x = p.x[i] + (p.x[j] - p.x[i]) * (Y - p.y[i]) / (p.y[j] - p.y[i]); a = std::min(a, x); b = std::max(b, x); }
                const int x0 = std::max(0, (int)ceilf(std::max(a, -1e6f) - .5f)), x1 = std::min(w, (int)ceilf(std::min(b, 1e6f) - .5f)); if (x0 >= x1) continue;
                float iz = p.iz.at(x0 + .5f, Y), az = p.a.at(x0 + .5f, Y), bz = p.b.at(x0 + .5f, Y); u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w];
                for (int x = x0; x < x1; x++, iz += p.iz.x, az += p.a.x, bz += p.b.x) {
                    if (iz <= Z[x]) continue; Z[x] = iz; const float t = 1 / iz, u = sat(az * t), v = sat(bz * t); const int l = level(t * p.lod, std::min(6, T.bits)), n = (1 << T.bits) >> l;
                    const u32 c = T.m[l][(size_t)((int)(v * q.sv * n) & (n - 1)) * n + ((int)(u * q.su * n) & (n - 1))]; if (q.glow) { o[x] = c & 0xFFFFFF; continue; }
                    const float s = u * (q.lw - 1), r = v * (q.lh - 1); const int i = std::min((int)s, q.lw - 2), j = std::min((int)r, q.lh - 2), fx = (int)((s - i) * 16), fy = (int)((r - j) * 16); const u8* L = &q.light[(size_t)j * q.lw + i];
                    o[x] = shade(c, (u32)(((L[0] * (16 - fx) + L[1] * fx) * (16 - fy) + (L[q.lw] * (16 - fx) + L[q.lw + 1] * fx) * fy) >> 8));
                }
            }
        }
        // the ceiling, where nothing else is
        const float up = HROOM_Z - eye.z; const HvTex& T = K.tex[HT_CEIL];
        for (int y = r0; y < std::min(r1, (int)cy); y++) {
            const float t = up * f / (cy - y - .5f), iz = 1 / t; const int l = level(t * 128 / f * 2, 6), n = 128 >> l; const V3 step = right * (t / f), p = eye + fwd * t + step * (.5f - cx); u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w];
            for (int x = 0; x < w; x++) if (iz > Z[x]) { Z[x] = iz; const float X = p.x + step.x * x, Y = p.y + step.y * x; o[x] = shade(T.m[l][(size_t)((int)floorf(Y * n) & (n - 1)) * n + ((int)floorf(X * n) & (n - 1))], (u32)clampv(118 - 11 * hypotf(X - 2.4f, Y - 3.0f), 60.f, 128.f)); }
        }
    }
    // The floor: one distance for a whole row. What is clean shines, so it shows a little of what is above
    void floor_(const HvGame& G, int r0, int r1, bool shiny) {
        const HvKitchen& K = *G.k; const HvTex &C = K.tex[HT_TILE], &D = K.tex[HT_DIRTY]; const float S = 1 / .66f;
        for (int y = std::max(r0, (int)cy + 1); y < r1; y++) {
            const float t = eye.z * f / (y + .5f - cy), iz = 1 / t; const int l = level(t * 128 * S / f * sqrtf(std::max(1.f, t / eye.z)) * .8f, 6), n = 128 >> l; const V3 step = right * (t / f), p = eye + fwd * t + step * (.5f - cx);
            u32* o = &px[(size_t)y * w]; float* Z = &z[(size_t)y * w]; const int up = (int)(2 * cy) - y; const u32* mir = shiny && up >= 0 ? &px[(size_t)up * w] : nullptr;
            for (int x = 0; x < w; x++) {
                if (iz <= Z[x]) continue; Z[x] = iz; const float X = p.x + step.x * x, Y = p.y + step.y * x; const float gx = clampv(X / HCELL - .5f, 0.f, HGX - 1.01f), gy = clampv(Y / HCELL - .5f, 0.f, HGY - 1.01f);
                const int i = (int)gx, j = (int)gy, fx = (int)((gx - i) * 16), fy = (int)((gy - j) * 16), at = j * HGX + i; auto mix4 = [&](const u8* q) { return ((q[at] * (16 - fx) + q[at + 1] * fx) * (16 - fy) + (q[at + HGX] * (16 - fx) + q[at + HGX + 1] * fx) * fy) >> 8; };
                const int here = K.cell(X, Y), kind = G.ground[here], tx = (int)floorf(X * S * n) & (n - 1), ty = (int)floorf(Y * S * n) & (n - 1); const int light = mix4(K.light.data());
                const u32 dirt = D.m[l][(size_t)ty * n + tx]; int k = clampv((mix4(G.dust.data()) * 3 - (int)(dirt >> 24)) * 2, 0, 232); u32 c, m = 38;
                if (kind == HF_RUG) { const bool mat = X > 4; const HvTex& R = K.tex[mat ? HT_MAT : HT_RUG]; c = R.m[l][(size_t)((int)floorf(Y * n * 1.61f) & (n - 1)) * n + ((int)floorf(X * n * 1.25f) & (n - 1))]; m = 0; if (mat && Y > .24f && Y < .34f && G.letters(X, Y)) c = 0x201810; k = k * 3 / 4; }
                else c = C.m[l][(size_t)ty * n + tx];
                if (k) { const u32 r = ((c >> 16 & 255) * (256 - k) + (dirt >> 16 & 255) * k) >> 8, g = ((c >> 8 & 255) * (256 - k) + (dirt >> 8 & 255) * k) >> 8, b = ((c & 255) * (256 - k) + (dirt & 255) * k) >> 8; c = r << 16 | g << 8 | b; m = m * (256 - k) >> 8; }
                if (kind == HF_WET) { const float a = bNoise(X * 22 + G.clock * .5f, Y * 22, 61); c = mixu(c, a > .62f ? 0xD8FFFF : 0x38C8D8, .62f); m = 90; } else if (kind == HF_JAM) { const float a = bNoise(X * 60, Y * 60, 62); c = mixu(0x780818, 0xD82038, a); if (a > .74f) c = 0xFF9098; m = 60; }
                c = shade(c, light);
                if (mir && m) { const u32 q = mir[x]; const u32 r = ((c >> 16 & 255) * (256 - m) + (q >> 16 & 255) * m) >> 8, g = ((c >> 8 & 255) * (256 - m) + (q >> 8 & 255) * m) >> 8, b = ((c & 255) * (256 - m) + (q & 255) * m) >> 8; c = r << 16 | g << 8 | b; }
                o[x] = c;
            }
        }
    }
    bool spot(V3 p, float& X, float& Y, float& d) const { const V3 q = p - eye; d = dot(q, fwd); if (d < .06f) return false; X = cx + f * dot(q, right) / d; Y = cy - f * q.z / d; return true; }
    // a round thing: kind says which
    void ball(const HvKitchen& K, V3 p, float r, int kind, float turn, int r0, int r1) {
        float X, Y, d; if (!spot(p, X, Y, d)) return; const float R = r * f / d, iz = 1 / (d - r); const int light = std::max(40, (int)K.light[K.cell(p.x, p.y)]); if (X + R < 0 || X - R > w || Y + R < r0 || Y - R > r1) return;
        static const u32 COL[][3] = { { 0x7A4A18, 0xD8A050, 0xFFE0A0 }, { 0x1C6010, 0x58B828, 0xC8F890 }, { 0xA04810, 0xF09028, 0xFFD890 }, { 0x9C7020, 0xF0D060, 0xFFFFD0 }, { 0xA83C04, 0xF88C10, 0xFFE0A0 } }; const u32* c = COL[kind];
        if (R < .8f) { const int x = (int)X, y = (int)Y; if (x >= 0 && x < w && y >= r0 && y < r1 && z[(size_t)y * w + x] < iz) px[(size_t)y * w + x] = shade(c[1], light); return; }
        for (int y = std::max(r0, (int)(Y - R)); y < std::min(r1, (int)(Y + R) + 1); y++) for (int x = std::max(0, (int)(X - R)); x < std::min(w, (int)(X + R) + 1); x++) {
            const float u = (x + .5f - X) / R, v = (y + .5f - Y) / R; float q = hypotf(u, v); if (kind != 1 && kind != 4) q *= 1 + .22f * sinf(atan2f(v, u) * 3 + turn) + .10f * sinf(atan2f(v, u) * 7 + turn * 3); if (kind == 3 && q < .36f) continue;   // crumbs are not round, and a noodle has a hole
            if (q > 1 || z[(size_t)y * w + x] >= iz) continue; const float l = -.5f * u - .7f * v + .5f * sqrtf(std::max(0.f, 1 - q * q)); u32 e = l > .78f ? c[2] : l > .1f ? c[1] : c[0]; if (kind == 4 && bNoise(u * 9 + turn, v * 9, 63) > .7f) e = mixu(e, c[0], .5f);
            z[(size_t)y * w + x] = iz; px[(size_t)y * w + x] = shade(e, light);
        }
    }
    void sprite(const HvKitchen& K, const HvSpr& s, V3 foot, float size, int r0, int r1, bool glow) {   // foot: the middle of its lower edge
        float X, Y, d; if (!s.n || !spot(foot, X, Y, d)) return; const float R = size * f / d, iz = 1 / d; const int light = glow ? 128 : std::max(48, (int)K.light[K.cell(foot.x, foot.y)]);
        for (int y = std::max(r0, (int)(Y - R)); y < std::min(r1, (int)Y); y++) for (int x = std::max(0, (int)(X - R / 2)); x < std::min(w, (int)(X + R / 2)); x++) {
            const int u = (int)((x + .5f - X + R / 2) / R * s.n), v = (int)((y + .5f - Y + R) / R * s.n); if (u < 0 || v < 0 || u >= s.n || v >= s.n) continue; const u32 c = s.c[(size_t)v * s.n + u]; if (!(c >> 24) || z[(size_t)y * w + x] >= iz) continue;
            z[(size_t)y * w + x] = iz; px[(size_t)y * w + x] = shade(c, light);
        }
    }
    void things(const HvGame& G, const std::vector<HvSpr>* spr, int r0, int r1) {
        const HvKitchen& K = *G.k; for (auto& c : G.crumbs) ball(K, { c.x, c.y, c.z + c.r * .7f }, c.r, c.kind, c.turn, r0, r1); ball(K, { G.ox, G.oy, .038f }, .038f, 4, G.oturn, r0, r1);
        if (!spr) return; for (auto& s : G.socks) sprite(K, spr[HI_ALL][0], { s.x, s.y, 0 }, .17f, r0, r1, false);
        for (auto& i : G.items) { const auto& v = spr[i.what]; sprite(K, v[(int)(i.t * 9) % v.size()], { i.x, i.y, .035f + .015f * sinf(i.t * 3) }, .15f, r0, r1, true); }
    }
    void paint(const HvGame& G, const HvEye& e, const std::vector<HvSpr>* spr, int parts) {
        look(*G.k, e); const int n = parts; auto cut = [&](int i) { return h * i / n; };
        hvSplit(n, [&](int i) { walls(*G.k, cut(i), cut(i + 1)); }); const int top = (int)cy; auto low = [&](int i) { return top + (h - top) * i / n; };   // the floor is all in the lower half
        hvSplit(n, [&](int i) { floor_(G, low(i), low(i + 1), true); }); things(G, spr, 0, h);
    }
};
