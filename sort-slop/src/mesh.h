// mesh.h - the modeling kit: hard shapes (boxes, lathes, tubes, crystals, plates) plus soft ones, which are
// round cones melted together as a distance field and turned into triangles with surface nets.
#pragma once
#include "base.h"

#ifdef _MSC_VER   // the shape makers are called thousands of times in models.h; pasting them in everywhere made the compiler crawl
#define SHAPE __declspec(noinline) void
#else
#define SHAPE __attribute__((noinline)) void
#endif
struct MV { vec3 p, n; u32 c; u8 ro, me, ki, em; i16 uv[2]; u8 bn[4]; };   // c.a: baked shade, or how solid glass is. bn: two bones, how much of the second, which of the wearer's colors
enum { K_PLAIN, K_CRYSTAL, K_FUR, K_STONE, K_WOOD, K_IRID, K_GLASS, K_BAND, K_OPAL, K_STRIPE, K_CONCRETE = 20, K_PLANK, K_PARQ, K_MARBLE, K_GRASS, K_PAVE, K_BRICK, K_PLASTER, K_BASE, K_ASPHALT, K_FLAT };

struct MB {
    std::vector<MV> v; std::vector<u32> ix, gx; M34 t = mI(); u32 c = ~0u; u8 ro = 150, me = 0, ki = 0, em = 0;
    struct Pr { vec3 a, b; float ra, rb; u32 c; int ty; }; std::vector<Pr> pr;   // ty 0 round cone, 1 ellipsoid (b = radii), +2 cuts away
    Rng rn;

    MB& col(u32 h, float a = 1) { c = HEX(h, a); return *this; }
    MB& mat(float r, float m = 0, int k = 0, float e = 0) { ro = (u8)(r * 255); me = (u8)(m * 255); ki = (u8)k; em = (u8)(e * 255); return *this; }
    u32 vt(vec3 p, vec3 n) { MV q = {}; q.p = mpt(t, p); float a = dot(t.x, t.x), b = dot(t.y, t.y), d = dot(t.z, t.z); q.n = norm(mdir(t, V(n.x / a, n.y / b, n.z / d))); q.c = c; q.ro = ro; q.me = me; q.ki = ki; q.em = em; v.push_back(q); return (u32)v.size() - 1; }
    void tri(u32 a, u32 b, u32 d) { auto& x = ki == K_GLASS ? gx : ix; x.push_back(a); x.push_back(b); x.push_back(d); }
    SHAPE tri3(vec3 a, vec3 b, vec3 d) { vec3 n = norm(cross(b - a, d - a)); u32 i = vt(a, n), j = vt(b, n), k = vt(d, n); tri(i, j, k); }
    SHAPE quad(vec3 a, vec3 b, vec3 d, vec3 e) { vec3 n = norm(cross(b - a, d - a)); u32 i = vt(a, n), j = vt(b, n), k = vt(d, n), l = vt(e, n); tri(i, j, k); tri(i, k, l); }
    // box from center and half sizes, with chamfered edges
    SHAPE box(vec3 o, vec3 h, float bv = 0.012f) {
        bv = tmin(bv, tmin(h.x, tmin(h.y, h.z)) * 0.45f); float H[3] = { h.x, h.y, h.z }; auto P = [&](int a, float va, int b, float vb, int d, float vd) { float q[3]; q[a] = va; q[b] = vb; q[d] = vd; return o + V(q[0], q[1], q[2]); };
        for (int a = 0; a < 3; a++) { int b = (a + 1) % 3, d = (a + 2) % 3; float ib = H[b] - bv, id = H[d] - bv;
            for (int s = -1; s <= 1; s += 2) { quad(P(a, s * H[a], b, -ib, d, -id), P(a, s * H[a], b, ib, d, -id), P(a, s * H[a], b, ib, d, id), P(a, s * H[a], b, -ib, d, id));
                for (int r = -1; r <= 1; r += 2) quad(P(a, s * H[a], b, r * ib, d, -id), P(a, s * H[a], b, r * ib, d, id), P(a, s * (H[a] - bv), b, r * H[b], d, id), P(a, s * (H[a] - bv), b, r * H[b], d, -id)); } }
        for (int i = 0; i < 8; i++) { float x = i & 1 ? 1.f : -1.f, y = i & 2 ? 1.f : -1.f, z = i & 4 ? 1.f : -1.f; tri3(o + V(x * h.x, y * (h.y - bv), z * (h.z - bv)), o + V(x * (h.x - bv), y * h.y, z * (h.z - bv)), o + V(x * (h.x - bv), y * (h.y - bv), z * h.z)); }
    }
    SHAPE bx(float x, float y, float z, float hx, float hy, float hz, float bv = 0.012f) { box(V(x, y, z), V(hx, hy, hz), bv); }
    static void frame(vec3 d, vec3& u, vec3& w) { u = norm(cross(fabsf(d.y) < 0.95f ? V(0, 1, 0) : V(1, 0, 0), d)); w = cross(d, u); }
    SHAPE ball(vec3 o, vec3 r, int n = 14) {
        int m = n / 2 + 1; u32 b = (u32)v.size(); for (int j = 0; j <= m; j++) for (int i = 0; i <= n; i++) { float a = 2 * PI * i / n, e = PI * j / m; vec3 d = V(sinf(a) * sinf(e), cosf(e), cosf(a) * sinf(e)); vt(o + V(d.x * r.x, d.y * r.y, d.z * r.z), V(d.x / r.x, d.y / r.y, d.z / r.z)); }
        for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) { u32 q = b + j * (n + 1) + i; tri(q, q + 1, q + n + 2); tri(q, q + n + 2, q + n + 1); }
    }
    SHAPE ball(vec3 o, float r, int n = 14) { ball(o, V(r, r, r), n); }
    SHAPE cyl(vec3 a, vec3 b, float r0, float r1, int n = 14, bool caps = true) {
        vec3 d = norm(b - a), u, w; frame(d, u, w); float sl = (r0 - r1) / tmax(1e-6f, len(b - a)); u32 q = (u32)v.size();
        for (int i = 0; i <= n; i++) { float t2 = 2 * PI * i / n; vec3 k = u * cosf(t2) + w * sinf(t2); vt(a + k * r0, k + d * sl); vt(b + k * r1, k + d * sl); }
        for (int i = 0; i < n; i++) { u32 e = q + i * 2; tri(e, e + 1, e + 3); tri(e, e + 3, e + 2); }
        if (caps) for (int s = 0; s < 2; s++) { float r = s ? r1 : r0; if (r < 1e-4f) continue; vec3 o = s ? b : a, nn = s ? d : -d; u32 m = vt(o, nn); for (int i = 0; i <= n; i++) { float t2 = 2 * PI * i / n; vt(o + (u * cosf(t2) + w * sinf(t2)) * r, nn); } for (int i = 0; i < n; i++) tri(m, m + 1 + i, m + 2 + i); }
    }
    SHAPE vcyl(float x, float z, float y0, float y1, float r0, float r1, int n = 16) { cyl(V(x, y0, z), V(x, y1, z), r0, r1, n); }
    // a tube through points, smoothed, with a radius at each one
    SHAPE tube(const std::vector<vec3>& p, const std::vector<float>& r, int n = 8, int sub = 5) {
        std::vector<vec3> q; std::vector<float> s; int m = (int)p.size(); if (sub < 2) { q = p; s = r; } else for (int i = 0; i + 1 < m; i++) { vec3 a = p[tmax(0, i - 1)], b = p[i], d = p[i + 1], e = p[tmin(m - 1, i + 2)]; for (int k = 0; k < sub; k++) { float t2 = k / (float)sub, tt = t2 * t2, t3 = tt * t2; q.push_back((b * 2 + (d - a) * t2 + (a * 2 - b * 5 + d * 4 - e) * tt + (b * 3 - a - d * 3 + e) * t3) * 0.5f); s.push_back(lerpf(r[i], r[i + 1], t2)); } }
        if (sub >= 2) { q.push_back(p[m - 1]); s.push_back(r[m - 1]); } int N = (int)q.size(); u32 b0 = (u32)v.size(); vec3 u, w; frame(norm(q[1] - q[0]), u, w);
        for (int i = 0; i < N; i++) { vec3 d = norm(q[tmin(N - 1, i + 1)] - q[tmax(0, i - 1)]); u = norm(u - d * dot(u, d)); w = cross(d, u); for (int k = 0; k <= n; k++) { float a = 2 * PI * k / n; vec3 e = u * cosf(a) + w * sinf(a); vt(q[i] + e * s[i], e); } }
        for (int i = 0; i + 1 < N; i++) for (int k = 0; k < n; k++) { u32 e = b0 + i * (n + 1) + k; tri(e, e + 1, e + n + 2); tri(e, e + n + 2, e + n + 1); }
        if (s[0] > 0.004f) ball(q[0], s[0], n); if (s[N - 1] > 0.004f) ball(q[N - 1], s[N - 1], n);
    }
    SHAPE tube(const std::vector<vec3>& p, float r, int n = 8, int sub = 5) { tube(p, std::vector<float>(p.size(), r), n, sub); }
    SHAPE bone(vec3 a, vec3 b, float r) { cyl(a, b, r * 0.72f, r * 0.72f, 7, false); ball(a, r * 1.15f, 8); ball(b, r * 1.15f, 8); }
    // spin a profile (radius, height) round the y axis; soft corners share a normal
    SHAPE lathe(const std::vector<std::pair<float, float>>& p, int n = 28, bool facet = false) {
        int m = (int)p.size(); auto nr = [&](int i) { float dx = p[i + 1].first - p[i].first, dy = p[i + 1].second - p[i].second, l = tmax(1e-6f, sqrtf(dx * dx + dy * dy)); return V(dy / l, -dx / l, 0); };
        for (int i = 0; i + 1 < m; i++) { auto ln = [&](int j) { float dx = p[j + 1].first - p[j].first, dy = p[j + 1].second - p[j].second; return sqrtf(dx * dx + dy * dy) + 1e-6f; };   /* long faces weigh more, so a flat stays flat next to its chamfer */
            vec3 n0 = nr(i), n1 = n0; if (i > 0 && dot(nr(i - 1), n0) > 0.6f) n0 = norm(n0 * ln(i) + nr(i - 1) * ln(i - 1)); if (i + 2 < m && dot(nr(i + 1), n1) > 0.6f) n1 = norm(n1 * ln(i) + nr(i + 1) * ln(i + 1));
            for (int k = 0; k < n; k++) { float a = 2 * PI * k / n, b = 2 * PI * (k + 1) / n; auto P = [&](int j, float g) { return V(p[j].first * sinf(g), p[j].second, p[j].first * cosf(g)); }; auto Nn = [&](vec3 q, float g) { return V(q.x * sinf(g), q.y, q.x * cosf(g)); };
                if (facet) { quad(P(i, a), P(i, b), P(i + 1, b), P(i + 1, a)); continue; } u32 e = vt(P(i, a), Nn(n0, a)); vt(P(i, b), Nn(n0, b)); vt(P(i + 1, b), Nn(n1, b)); vt(P(i + 1, a), Nn(n1, a)); tri(e, e + 1, e + 2); tri(e, e + 2, e + 3); } }
    }
    SHAPE torus(vec3 o, vec3 ax, float R, float r, int n = 28, int m = 8, float arc = 2 * PI) {
        vec3 u, w; frame(norm(ax), u, w); u32 b = (u32)v.size(); ax = norm(ax); for (int i = 0; i <= n; i++) { float a = arc * i / n; vec3 d = u * cosf(a) + w * sinf(a); for (int k = 0; k <= m; k++) { float e = 2 * PI * k / m; vec3 q = d * cosf(e) + ax * sinf(e); vt(o + d * R + q * r, q); } }
        for (int i = 0; i < n; i++) for (int k = 0; k < m; k++) { u32 e = b + i * (m + 1) + k; tri(e, e + 1, e + m + 2); tri(e, e + m + 2, e + m + 1); }
    }
    // crystal: a prism with a pointed end; color runs from c0 at the root to c1 at the tip
    SHAPE prism(vec3 a, vec3 d, float r, float l, u32 c0, u32 c1, int n = 6, float tip = 0.28f) {
        d = norm(d); vec3 u, w; frame(d, u, w); float tw = rn.f() * 6; auto P = [&](float h, float q, int i) { float g = tw + 2 * PI * i / n; return a + d * h + (u * cosf(g) + w * sinf(g)) * q; }; float h = l * (1 - tip);
        for (int i = 0; i < n; i++) { vec3 p0 = P(0, r, i), p1 = P(0, r, i + 1), p2 = P(h, r, i + 1), p3 = P(h, r, i), p4 = a + d * l; vec3 nn = norm(cross(p1 - p0, p3 - p0)); c = c0; u32 e = vt(p0, nn); vt(p1, nn); c = c1; vt(p2, nn); vt(p3, nn); tri(e, e + 1, e + 2); tri(e, e + 2, e + 3); tri3(p3, p2, p4); }
    }
    // a displaced ball: rocks, nuggets, soil
    SHAPE lump(vec3 o, vec3 r, float amp, u32 seed, bool facet = false, int n = 24, float freq = 1.7f) {
        int m = n / 2; auto P = [&](int i, int j) { float a = 2 * PI * (i % n) / n, e = PI * j / m; vec3 d = V(sinf(a) * sinf(e), cosf(e), cosf(a) * sinf(e)); float q = 1 + amp * 2 * (noise3(d * freq + V(9, 9, 9), seed) - 0.5f) + amp * 0.8f * (noise3(d * freq * 2.7f + V(9, 9, 9), seed + 1) - 0.5f); return o + V(d.x * r.x, d.y * r.y, d.z * r.z) * q; };
        if (facet) { for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) { if (j > 0) tri3(P(i, j), P(i + 1, j), P(i + 1, j + 1)); if (j < m - 1) tri3(P(i, j), P(i + 1, j + 1), P(i, j + 1)); } return; }
        u32 b = (u32)v.size(); for (int j = 0; j <= m; j++) for (int i = 0; i <= n; i++) { vec3 p = P(i, j), q = norm(p - o); if (j > 0 && j < m) q = norm(cross(P(i, j + 1) - P(i, j - 1), P(i + 1, j) - P(i + n - 1, j))); vt(p, q); }
        for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) { u32 e = b + j * (n + 1) + i; tri(e, e + 1, e + n + 2); tri(e, e + n + 2, e + n + 1); }
    }
    // flat shape in the xy plane from an outline, as a fan from its middle; bulge lifts the middle toward the viewer
    SHAPE plate(const float* p, int n, float z, float sc = 1, float mx = 1, float bulge = 0) { float cx = 0, cy = 0; for (int i = 0; i < n; i++) { cx += p[i * 2]; cy += p[i * 2 + 1]; } cx /= n; cy /= n; auto P = [&](int i) { i %= n; return V((cx + (p[i * 2] - cx) * sc) * mx, cy + (p[i * 2 + 1] - cy) * sc, z); }; for (int i = 0; i < n; i++) tri3(V(cx * mx, cy, z + bulge), P(i), P(i + 1)); }

    // ---- soft shapes
    SHAPE rc(vec3 a, vec3 b, float ra, float rb) { Pr q = { a, b, ra, rb, c, 0 }; pr.push_back(q); }
    SHAPE rc2(vec3 a, vec3 b, float ra, float rb) { rc(a, b, ra, rb); a.x = -a.x; b.x = -b.x; rc(a, b, ra, rb); }
    SHAPE el(vec3 a, vec3 r) { Pr q = { a, r, 0, 0, c, 1 }; pr.push_back(q); }
    SHAPE el2(vec3 a, vec3 r) { el(a, r); a.x = -a.x; el(a, r); }
    void cut(vec3 a, vec3 r) { Pr q = { a, r, 0, 0, c, 3 }; pr.push_back(q); }
    void cut2(vec3 a, vec3 r) { cut(a, r); a.x = -a.x; cut(a, r); }
    static float pd(const Pr& q, vec3 p) {
        if (q.ty & 1) { vec3 d = p - q.a, e = V(d.x / q.b.x, d.y / q.b.y, d.z / q.b.z), g = V(e.x / q.b.x, e.y / q.b.y, e.z / q.b.z); float k0 = len(e), k1 = len(g); return k1 < 1e-6f ? -tmin(q.b.x, tmin(q.b.y, q.b.z)) : k0 * (k0 - 1) / k1; }
        vec3 ab = q.b - q.a; float l = dot(ab, ab), h = l > 1e-9f ? clampf(dot(p - q.a, ab) / l, 0, 1) : 0; return len(p - q.a - ab * h) - lerpf(q.ra, q.rb, h);
    }
    float sd(vec3 p, float k, u32* cc = 0) const {
        float d = 1e9f, w[4] = {}; for (const Pr& q : pr) { if (q.ty & 2) continue; float e = pd(q, p); if (cc) { float s = 1 / (e * e * e * e + 1e-9f); if (e < 0) s = 1e9f * (1 + -e * 50); for (int i = 0; i < 3; i++) w[i] += s * (q.c >> (i * 8) & 255); w[3] += s; } float h = tmax(k - fabsf(d - e), 0.0f) / k; d = tmin(d, e) - h * h * k * 0.25f; }
        for (const Pr& q : pr) if (q.ty & 2) { float e = -pd(q, p), k2 = k * 0.6f, h = tmax(k2 - fabsf(d - e), 0.0f) / k2; if (cc && e > d - k * 0.3f) { float s = 4e9f; for (int i = 0; i < 3; i++) w[i] += s * (q.c >> (i * 8) & 255); w[3] += s; } d = tmax(d, e) + h * h * k2 * 0.25f; }
        if (cc) { *cc = 0xff000000u; for (int i = 0; i < 3; i++) *cc |= (u32)clampf(w[i] / w[3], 0, 255) << (i * 8); } return d;
    }
    SHAPE melt(float k = 0.08f, int res = 44) {
        if (pr.empty()) return; vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; auto grow = [&](vec3 p, vec3 r) { lo = V(tmin(lo.x, p.x - r.x), tmin(lo.y, p.y - r.y), tmin(lo.z, p.z - r.z)); hi = V(tmax(hi.x, p.x + r.x), tmax(hi.y, p.y + r.y), tmax(hi.z, p.z + r.z)); };
        for (const Pr& q : pr) { if (q.ty & 2) continue; if (q.ty & 1) grow(q.a, q.b); else { grow(q.a, V(q.ra, q.ra, q.ra)); grow(q.b, V(q.rb, q.rb, q.rb)); } }
        vec3 e = hi - lo; float h = tmax(e.x, tmax(e.y, e.z)) / res; lo = lo - V(h, h, h) * 2.3f; int X = (int)(e.x / h) + 6, Y = (int)(e.y / h) + 6, Z = (int)(e.z / h) + 6; std::vector<float> g((size_t)X * Y * Z); std::vector<int> id((size_t)X * Y * Z, -1); auto at = [&](int x, int y, int z) { return ((size_t)z * Y + y) * X + x; };
        for (int z = 0; z < Z; z++) for (int y = 0; y < Y; y++) for (int x = 0; x < X; x++) g[at(x, y, z)] = sd(lo + V(x * h, y * h, z * h), k);
        u32 keep = c;
        for (int z = 0; z + 1 < Z; z++) for (int y = 0; y + 1 < Y; y++) for (int x = 0; x + 1 < X; x++) {
            float q[8]; int m = 0; for (int i = 0; i < 8; i++) { q[i] = g[at(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2))]; if (q[i] < 0) m |= 1 << i; } if (m == 0 || m == 255) continue; vec3 s = V(0, 0, 0); int n = 0;
            for (int i = 0; i < 8; i++) for (int a = 0; a < 3; a++) { int j = i | 1 << a; if (j == i || ((m >> i & 1) == (m >> j & 1))) continue; float t2 = q[i] / (q[i] - q[j]); vec3 p = V((float)(i & 1), (float)(i >> 1 & 1), (float)(i >> 2)); (a == 0 ? p.x : a == 1 ? p.y : p.z) += t2; s = s + p; n++; }
            vec3 p = lo + (V((float)x, (float)y, (float)z) + s * (1.0f / n)) * h; float ep = h * 0.5f; vec3 nn = V(sd(p + V(ep, 0, 0), k) - sd(p - V(ep, 0, 0), k), sd(p + V(0, ep, 0), k) - sd(p - V(0, ep, 0), k), sd(p + V(0, 0, ep), k) - sd(p - V(0, 0, ep), k)); sd(p, k, &c); id[at(x, y, z)] = (int)vt(p, norm(nn));
        }
        for (int z = 1; z + 1 < Z; z++) for (int y = 1; y + 1 < Y; y++) for (int x = 1; x + 1 < X; x++) { bool s = g[at(x, y, z)] < 0; static const int D[3][3] = { {1,0,0},{0,1,0},{0,0,1} };
            for (int a = 0; a < 3; a++) { if ((g[at(x + D[a][0], y + D[a][1], z + D[a][2])] < 0) == s) continue; const int* u = D[(a + 1) % 3], *w = D[(a + 2) % 3]; int i0 = id[at(x, y, z)], i1 = id[at(x - u[0], y - u[1], z - u[2])], i2 = id[at(x - u[0] - w[0], y - u[1] - w[1], z - u[2] - w[2])], i3 = id[at(x - w[0], y - w[1], z - w[2])]; if (i0 < 0 || i1 < 0 || i2 < 0 || i3 < 0) continue; tri(i0, i1, i2); tri(i0, i2, i3); } }
        c = keep; pr.clear();
    }
    // stand it on the ground, centered, no wider than w or taller than h
    void fit(float w, float h) {
        if (v.empty()) return; vec3 lo = v[0].p, hi = lo; for (MV& q : v) { lo = V(tmin(lo.x, q.p.x), tmin(lo.y, q.p.y), tmin(lo.z, q.p.z)); hi = V(tmax(hi.x, q.p.x), tmax(hi.y, q.p.y), tmax(hi.z, q.p.z)); }
        float s = tmin(w / tmax(hi.x - lo.x, hi.z - lo.z), h / (hi.y - lo.y)); vec3 o = V((lo.x + hi.x) / 2, lo.y, (lo.z + hi.z) / 2); for (MV& q : v) q.p = (q.p - o) * s;
    }
};
