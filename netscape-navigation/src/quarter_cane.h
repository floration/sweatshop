// quarter_cane.h - the crowbar he walks with, and the hand on it, as real models made of triangles. They are cut out of the same shapes that
// quarter_hand.h describes, once while loading, and then painted for every picture. One unit of a model is 10 centimeters.
#pragma once
#include "quarter_play.h"

struct QlMesh {
    struct Corner { V3 p, n; float open; }; struct Tri { int a, b, c; int m; }; std::vector<Corner> v; std::vector<Tri> t;   // open: how much light gets there
    // map: what is made into triangles. around: everything that takes light away. cell: how fine
    template <class M, class A> void build(const M& map, const A& around, V3 lo, V3 hi, V3 cell) {
        const int nx = (int)ceilf((hi.x - lo.x) / cell.x) + 1, ny = (int)ceilf((hi.y - lo.y) / cell.y) + 1, nz = (int)ceilf((hi.z - lo.z) / cell.z) + 1; std::vector<float> d((size_t)nx * ny * nz); auto id = [&](int i, int j, int k) { return ((size_t)k * ny + j) * nx + i; }; auto at = [&](int i, int j, int k) { return V3{ lo.x + i * cell.x, lo.y + j * cell.y, lo.z + k * cell.z }; };
        pRows(nz, [&](int k) { for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) d[id(i, j, k)] = map(at(i, j, k)).d; }); std::vector<int> own(d.size(), -1); const int first = (int)v.size();
        for (int k = 0; k + 1 < nz; k++) for (int j = 0; j + 1 < ny; j++) for (int i = 0; i + 1 < nx; i++) {   // one corner in every cell that the surface goes through, in the middle of where it does
            V3 sum = {}; int n = 0; for (int e = 0; e < 12; e++) { const int ax = e >> 2, b = e & 1, c = e >> 1 & 1; int q[3] = { i, j, k }; q[(ax + 1) % 3] += b; q[(ax + 2) % 3] += c; int r[3] = { q[0], q[1], q[2] }; r[ax]++; const float x = d[id(q[0], q[1], q[2])], y = d[id(r[0], r[1], r[2])]; if ((x < 0) == (y < 0)) continue; const V3 A = at(q[0], q[1], q[2]), B = at(r[0], r[1], r[2]); sum = sum + A + (B - A) * (x / (x - y)); n++; }
            if (n) { own[id(i, j, k)] = (int)v.size(); v.push_back({ sum * (1.f / n), {}, 1 }); }
        }
        for (int k = 1; k + 1 < nz; k++) for (int j = 1; j + 1 < ny; j++) for (int i = 1; i + 1 < nx; i++) for (int ax = 0; ax < 3; ax++) {
            int r[3] = { i, j, k }; r[ax]++; if ((d[id(i, j, k)] < 0) == (d[id(r[0], r[1], r[2])] < 0)) continue; int q[4]; for (int s = 0; s < 4; s++) { int o[3] = { i, j, k }; if (s == 1 || s == 2) o[(ax + 1) % 3]--; if (s >= 2) o[(ax + 2) % 3]--; q[s] = own[id(o[0], o[1], o[2])]; }
            if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) continue; const int m = map((v[q[0]].p + v[q[1]].p + v[q[2]].p + v[q[3]].p) * .25f).m; t.push_back({ q[0], q[1], q[2], m }); t.push_back({ q[0], q[2], q[3], m });
        }
        const int n = (int)v.size() - first; pRows(n / 64 + 1, [&](int b) { for (int i = b * 64; i < std::min(n, b * 64 + 64); i++) { Corner& c = v[first + i]; c.n = pNormal(map, c.p, .012f); float shut = 0; for (float r : { .06f, .14f, .30f }) shut += std::max(0.f, 1 - around(c.p + c.n * r).d / r) / 3; c.open = 1 - .85f * shut; } });
    }
};

struct QlCane {
    QlMesh hand, bar;
    void make() {
        const QlHand H(QH_FIST); auto all = [&](V3 p) { return pMin(qlFistMap(H, p), qlBarMap(p)); }; auto fist = [&](V3 p) { return qlFistMap(H, p); };
        hand.build(fist, all, { -.95f, -1.60f, -.25f }, { .60f, .60f, .85f }, { .042f, .042f, .042f }); hand.build(fist, fist, { -.60f, -4.3f, -.30f }, { .60f, -1.50f, .90f }, { .08f, .14f, .08f });   // the arm does not have to be as fine
        bar.build(qlBarMap, all, { -1.40f, -.15f, -.62f }, { 1.0f, .42f, .32f }, { .034f, .034f, .034f }); bar.build(qlBarMap, all, { -1.36f, -.08f, -QL_BAR - .5f }, { -.90f, .42f, -.50f }, { .030f, .030f, .16f });
    }
};

// where a model is, seen from the eye: x to the right, y ahead, z up, in meters
struct QlFrame { V3 o, x, y, z, mid; V3 dir(V3 n) const { return x * n.x + y * n.y + z * n.z; } V3 to(V3 p) const { return o + dir(p - mid) * .1f; } };
struct QlHold {                                              // how the hand and the crowbar are held. tip: where its lower end is
    QlFrame hand, bar;
    QlHold(V3 at, V3 tip, V3 elbow) {
        const V3 mid = { -.10f, .08f, .07f }, right = { 1, 0, 0 }; const V3 z = norm(at + V3{ -.103f, 0, 0 } - tip), x = norm(right - z * dot(right, z)); bar = { at, x, hvCross(z, x), z, mid };
        const V3 y = norm(at - elbow), hx = norm(x - y * dot(x, y)); hand = { at, hx, y, hvCross(hx, y), mid };
    }
};
struct QlPainter {                                           // first which triangle each dot belongs to, then what it looks like
    struct Dot { float iz; int tri; float a, b; }; std::vector<Dot> dots; struct Seen { float x, y, iz; }; std::vector<Seen> at; int w = 0, h = 0;
    void paint(u32* px, int W, int H, float f, const QlCane& C, const QlHold& K, float light) {
        w = W; h = H; dots.resize((size_t)w * h); const QlMesh* M[2] = { &C.hand, &C.bar }; const QlFrame* F[2] = { &K.hand, &K.bar }; const int split = (int)C.hand.v.size(), tris = (int)C.hand.t.size(); at.resize(C.hand.v.size() + C.bar.v.size()); size_t n = 0;
        for (int k = 0; k < 2; k++) for (auto& c : M[k]->v) { const V3 p = F[k]->to(c.p); at[n++] = p.y < .05f ? Seen{ 0, 0, 0 } : Seen{ w * .5f + f * p.x / p.y, h * .5f - f * p.z / p.y, 1 / p.y }; }
        const V3 sun = norm(V3{ -.5f, -.55f, .75f }); float high = (float)h; for (auto& s : at) if (s.iz > 0) high = std::min(high, s.y); const int top = std::max(0, (int)high), parts = 4; if (top >= h) return;   // nothing to do above the hand
        hvSplit(parts, [&](int part) {
            const int r0 = top + (h - top) * part / parts, r1 = top + (h - top) * (part + 1) / parts; std::fill(dots.begin() + (size_t)r0 * w, dots.begin() + (size_t)r1 * w, Dot{ 0, -1, 0, 0 });
            for (int k = 0; k < 2; k++) for (size_t i = 0; i < M[k]->t.size(); i++) {
                const auto& T = M[k]->t[i]; const int o = k ? split : 0; const Seen &a = at[o + T.a], &b = at[o + T.b], &c = at[o + T.c]; if (a.iz <= 0 || b.iz <= 0 || c.iz <= 0) continue; const int y0 = std::max(r0, (int)ceilf(std::min({ a.y, b.y, c.y }) - .5f)), y1 = std::min(r1 - 1, (int)floorf(std::max({ a.y, b.y, c.y }) - .5f)); if (y0 > y1) continue;
                const int x0 = std::max(0, (int)ceilf(std::min({ a.x, b.x, c.x }) - .5f)), x1 = std::min(w - 1, (int)floorf(std::max({ a.x, b.x, c.x }) - .5f)); const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); if (x0 > x1 || fabsf(area) < 1e-6f) continue; const float q = 1 / area;
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const float X = x + .5f, Y = y + .5f, u = ((b.x - X) * (c.y - Y) - (b.y - Y) * (c.x - X)) * q, v = ((c.x - X) * (a.y - Y) - (c.y - Y) * (a.x - X)) * q; if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue; const float iz = a.iz * u + b.iz * v + c.iz * (1 - u - v); Dot& d = dots[(size_t)y * w + x]; if (iz > d.iz) d = { iz, (int)i + (k ? tris : 0), u, v }; }
            }
            for (int y = r0; y < r1; y++) for (int x = 0; x < w; x++) {
                const Dot& d = dots[(size_t)y * w + x]; if (d.tri < 0) continue; const int k = d.tri >= tris; const auto& T = M[k]->t[d.tri - (k ? tris : 0)]; const auto &a = M[k]->v[T.a], &b = M[k]->v[T.b], &c = M[k]->v[T.c]; const float e = 1 - d.a - d.b;
                const V3 p = a.p * d.a + b.p * d.b + c.p * e, m = norm(a.n * d.a + b.n * d.b + c.n * e); const float open = a.open * d.a + b.open * d.b + c.open * e; px[(size_t)y * w + x] = bDither(satc(mulc(hvLit(qlSkin(T.m, p, m), norm(V3{ (x + .5f - w * .5f) / f, 1, (h * .5f - y - .5f) / f }), F[k]->dir(m), sun, open), light * (.55f + .45f * open))), x, y);
            }
        });
    }
};
