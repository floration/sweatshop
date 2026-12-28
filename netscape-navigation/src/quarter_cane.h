// quarter_cane.h - what he sees of himself while he walks: the right fist around the shaft of the crowbar, and the empty left one. All of it is
// triangles (quarter_poly.h) and painted anew for every picture. One unit of a model is 10 centimeters, everything else is in meters.
#pragma once
#include "quarter_poly.h"

struct QlCane {
    std::unique_ptr<QlArm> arm; QlMesh bar;
    void make() { arm = std::make_unique<QlArm>(QH_FIST, 1.75f); bar.build(qlBarMap, { -1.40f, -.15f, -.62f }, { 1.0f, .42f, .32f }, { .034f, .034f, .034f }); bar.build(qlBarMap, { -1.36f, -.08f, -QL_BAR - .5f }, { -.90f, .42f, -.50f }, { .030f, .030f, .16f }); }
};

// where a model is, seen from the eye: x to the right, y ahead, z up. mid: the point of the model that is at o
struct QlFrame { V3 o, x, y, z, mid; V3 dir(V3 n) const { return x * n.x + y * n.y + z * n.z; } V3 to(V3 p) const { return o + dir(p - mid) * .1f; } };
struct QlPart {                                              // g: for an arm, how its hand is turned. The skin near the wrist goes with that
    const QlMesh* m; QlFrame f; bool bends = false; QlFrame g = {};
    V3 to(const QlMesh::Corner& c) const { const V3 p = f.to(c.p); return bends && c.bend > 0 ? p + (g.to(c.p) - p) * c.bend : p; }
    V3 dir(V3 n, float bend) const { const V3 p = f.dir(n); return bends && bend > 0 ? norm(p + (g.dir(n) - p) * bend) : p; }
};
// a fist around a stick. at: the middle of the fist, up: along the stick, on the side of the thumb. The hand turns around the stick until it points away from the elbow
static void qlFist(std::vector<QlPart>& o, const QlCane& C, V3 at, V3 up, V3 elbow, bool left) {
    const V3 x = up * -1, a = at - elbow, y = norm(a - x * dot(a, x)); QlFrame h = { at, x, y, hvCross(x, y), QL_GRIP }; const V3 w = h.to(C.arm->wrist), sy = norm(w - elbow), sx = norm(x - sy * dot(x, sy)); QlFrame s = { w, sx, sy, hvCross(sx, sy), {} };
    if (left) for (QlFrame* f : { &h, &s }) for (V3* v : { &f->o, &f->x, &f->y, &f->z }) v->x = -v->x;   // everything was worked out in a mirror
    o.push_back({ &C.arm->hand, h }); QlFrame g = h; g.mid = h.mid - C.arm->wrist; o.push_back({ &C.arm->sleeve, s, true, g });
}
static void qlHoldBar(std::vector<QlPart>& o, const QlCane& C, V3 at, V3 tip, V3 elbow) {   // tip: where the lower end of the crowbar points
    const V3 up = norm(at - tip), hook = V3{ -.62f, .58f, .50f }, x = norm(hook - up * dot(hook, up)); qlFist(o, C, at, up, elbow, false); o.push_back({ &C.bar, { at, x, hvCross(up, x), up, { -1.13f, .17f, -1.02f } } });
}

struct QlSeen { float x, y, iz; };                           // a dot of the picture, and how near it is
// what is looked through. As it is, the eye is at 0, 0, 0 and looks along y. flat: without perspective, and the table (z = 0) is not squeezed: one dot
// is as wide as it is high, and what stands on the table leans away. The magnifying glass shows it like that, or one could not read anything
struct QlLens {
    V3 eye = {}, fwd = { 0, 1, 0 }, up = { 0, 0, 1 }; float f = 1, cx = 0, cy = 0; bool flat = false; V3 sun = norm(V3{ -.5f, -.55f, .75f }); static constexpr float LEAN = .404f, NEAR0 = 100;
    QlSeen at(V3 p) const { const V3 q = p - eye; if (flat) return { cx + f * q.x, cy - f * (q.y + LEAN * q.z), NEAR0 - dot(q, fwd) }; const float d = dot(q, fwd); return d < .05f ? QlSeen{ 0, 0, 0 } : QlSeen{ cx + f * dot(q, hvCross(fwd, up)) / d, cy - f * dot(q, up) / d, 1 / d }; }
    V3 ray(float x, float y) const { return flat ? fwd : norm(fwd + hvCross(fwd, up) * ((x - cx) / f) + up * ((cy - y) / f)); }
    float per(V3 p) const { return flat ? f : f / std::max(.05f, dot(p - eye, fwd)); }   // so many dots for one meter there
};
struct QlPainter {                                           // first which triangle each dot belongs to, then what it looks like
    struct Dot { float iz; int part, tri; float a, b; }; std::vector<Dot> dots; std::vector<QlSeen> at; int w = 0, h = 0, first = 0; typedef HvSkin Skin(int, V3, V3);
    float near_(int x, int y) const { if (y < first || y >= h || x < 0 || x >= w) return 0; const Dot& d = dots[(size_t)y * w + x]; return d.part < 0 ? 0 : d.iz; }   // of what was painted there, 0: nothing
    void paint(u32* px, int W, int H, float f, const std::vector<QlPart>& P, float light) { paint(px, W, H, f, P, C4{ light, light, light, 1 }); }
    void paint(u32* px, int W, int H, float f, const std::vector<QlPart>& P, C4 light) { QlLens l; l.f = f; l.cx = W * .5f; l.cy = H * .5f; paint(px, W, H, l, P, light, qlSkin); }
    void paint(u32* px, int W, int H, const QlLens& L, const std::vector<QlPart>& P, C4 light, Skin* skin) {
        w = W; h = H; dots.resize((size_t)w * h); size_t n = 0; for (auto& q : P) n += q.m->v.size(); at.resize(n); n = 0; std::vector<int> from;
        for (auto& q : P) { from.push_back((int)n); for (auto& c : q.m->v) at[n++] = L.at(q.to(c)); }
        const V3 sun = L.sun; float high = (float)h; for (auto& s : at) if (s.iz > 0) high = std::min(high, s.y); const int top = std::max(0, (int)high), parts = 6; first = top; if (top >= h) return;   // nothing to do above the hands
        hvSplit(parts, [&](int part) {
            const int r0 = top + (h - top) * part / parts, r1 = top + (h - top) * (part + 1) / parts; std::fill(dots.begin() + (size_t)r0 * w, dots.begin() + (size_t)r1 * w, Dot{ 0, -1, 0, 0, 0 });
            for (int k = 0; k < (int)P.size(); k++) for (size_t i = 0; i < P[k].m->t.size(); i++) {
                const auto& T = P[k].m->t[i]; const int o = from[k]; const QlSeen &a = at[o + T.a], &b = at[o + T.b], &c = at[o + T.c]; if (a.iz <= 0 || b.iz <= 0 || c.iz <= 0) continue; const int y0 = std::max(r0, (int)ceilf(std::min({ a.y, b.y, c.y }) - .5f)), y1 = std::min(r1 - 1, (int)floorf(std::max({ a.y, b.y, c.y }) - .5f)); if (y0 > y1) continue;
                const int x0 = std::max(0, (int)ceilf(std::min({ a.x, b.x, c.x }) - .5f)), x1 = std::min(w - 1, (int)floorf(std::max({ a.x, b.x, c.x }) - .5f)); const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); if (x0 > x1 || fabsf(area) < 1e-6f) continue; const float q = 1 / area;
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const float X = x + .5f, Y = y + .5f, u = ((b.x - X) * (c.y - Y) - (b.y - Y) * (c.x - X)) * q, v = ((c.x - X) * (a.y - Y) - (c.y - Y) * (a.x - X)) * q; if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue; const float iz = a.iz * u + b.iz * v + c.iz * (1 - u - v); Dot& d = dots[(size_t)y * w + x]; if (iz > d.iz) d = { iz, k, (int)i, a.iz * u / iz, b.iz * v / iz }; }
            }
            for (int y = r0; y < r1; y++) for (int x = 0; x < w; x++) {
                const Dot& d = dots[(size_t)y * w + x]; if (d.part < 0) continue; const QlPart& q = P[d.part]; const auto& T = q.m->t[d.tri]; const auto &a = q.m->v[T.a], &b = q.m->v[T.b], &c = q.m->v[T.c]; const float e = 1 - d.a - d.b;
                const V3 p = a.t * d.a + b.t * d.b + c.t * e, m = q.m->normal(T, d.a, d.b);   // T.hard decides how much of the flat side one sees
 const float open = a.open * d.a + b.open * d.b + c.open * e; const C4 o = mulc(hvLit(skin(T.m, p, m), L.ray(x + .5f, y + .5f), q.dir(m, a.bend * d.a + b.bend * d.b + c.bend * e), sun, open), .55f + .45f * open); px[(size_t)y * w + x] = bDither(satc({ o.r * light.r, o.g * light.g, o.b * light.b, 1 }), x, y);
            }
        });
    }
};
