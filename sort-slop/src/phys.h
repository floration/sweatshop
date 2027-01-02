// phys.h - rigid bodies for thousands of small things. Everything is in millimeters and seconds.
// A body is a convex core (point, segment, disc, box or a few corners) with a rounded skin. Contacts are found 120 times
// a second and solved in four small steps each. What lies still falls asleep and costs almost nothing until touched.
#pragma once
#include "base.h"
#include <thread>
#include <chrono>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <functional>

// ---- rotation
struct quat { float x, y, z, w; };
static inline quat qI() { quat q = { 0, 0, 0, 1 }; return q; }
static inline quat operator*(quat a, quat b) { quat r = { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; return r; }
static inline quat qnorm(quat q) { float l = 1 / sqrtf(tmax(1e-12f, q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w)); q.x *= l; q.y *= l; q.z *= l; q.w *= l; return q; }
static inline quat qaxis(vec3 a, float t) { float s = sinf(t / 2); a = norm(a); quat q = { a.x * s, a.y * s, a.z * s, cosf(t / 2) }; return q; }
static inline quat qconj(quat q) { q.x = -q.x; q.y = -q.y; q.z = -q.z; return q; }
static inline M34 qmat(quat q) { float x = q.x, y = q.y, z = q.z, w = q.w; M34 m = { {1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)}, {2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)}, {2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)}, {0, 0, 0} }; return m; }
static inline vec3 qrot(quat q, vec3 v) { vec3 u = V(q.x, q.y, q.z), t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static inline vec3 tdir(const M34& m, vec3 p) { return V(dot(m.x, p), dot(m.y, p), dot(m.z, p)); }   // into the frame
static inline quat qspin(quat q, vec3 w, float h) { quat d = { w.x * h * .5f, w.y * h * .5f, w.z * h * .5f, 0 }, r = d * q; q.x += r.x; q.y += r.y; q.z += r.z; q.w += r.w; return qnorm(q); }
static quat qrandom(Rng& r) { float a = r.f(), b = r.f() * 2 * PI, c = r.f() * 2 * PI, s = sqrtf(1 - a), t = sqrtf(a); quat q = { s * sinf(b), s * cosf(b), t * sinf(c), t * cosf(c) }; return q; }

// ---- helpers working at the same time
struct Crew {
    std::vector<std::thread> th; std::mutex m; std::condition_variable go, done; std::function<void(int)> fn; std::atomic<int> next{ 0 }; int jobs = 0, busy = 0; u32 gen = 0; bool quit = false;
    void start(int n) { for (int i = 0; i < n; i++) th.emplace_back([this] { u32 seen = 0; for (;;) { { std::unique_lock<std::mutex> l(m); go.wait(l, [&] { return quit || gen != seen; }); if (quit) return; seen = gen; } work(); { std::lock_guard<std::mutex> l(m); if (--busy == 0) done.notify_one(); } } }); }
    void work() { for (int i; (i = next++) < jobs;) fn(i); }
    void run(int n, std::function<void(int)> f) { if (th.empty() || n < 2) { for (int i = 0; i < n; i++) f(i); return; } { std::lock_guard<std::mutex> l(m); fn = f; jobs = n; next = 0; busy = (int)th.size(); gen++; } go.notify_all(); work(); std::unique_lock<std::mutex> l(m); done.wait(l, [&] { return busy == 0; }); }
    ~Crew() { { std::lock_guard<std::mutex> l(m); quit = true; } go.notify_all(); for (auto& t : th) t.join(); }
};

// ---- shapes
enum { SH_POINT, SH_SEG, SH_DISC, SH_BOX, SH_HULL };
struct Shape { int t = 0; float a = 0, b = 0, c = 0, r = 1; const vec3* h = 0; int nh = 0; float R = 1, vol = 1, pass = 1; vec3 iI = { 1,1,1 }; };   // seg along x; disc round y; iI: inverse inertia of one unit of mass; pass: the smallest square hole it fits through
static Shape finish(Shape s) {
    float x = s.r, y = s.r, z = s.r; if (s.t == SH_SEG) x += s.a; if (s.t == SH_DISC) { x += s.a; z += s.a; y += s.b; } if (s.t == SH_BOX) { x += s.a; y += s.b; z += s.c; } if (s.t == SH_HULL) { float m[3] = {}; for (int i = 0; i < s.nh; i++) { m[0] = tmax(m[0], fabsf(s.h[i].x)); m[1] = tmax(m[1], fabsf(s.h[i].y)); m[2] = tmax(m[2], fabsf(s.h[i].z)); } x += m[0]; y += m[1]; z += m[2]; }
    float R = 0; if (s.t == SH_SEG) R = s.a; if (s.t == SH_DISC) R = sqrtf(s.a * s.a + s.b * s.b); if (s.t == SH_BOX) R = sqrtf(s.a * s.a + s.b * s.b + s.c * s.c); for (int i = 0; i < s.nh; i++) R = tmax(R, len(s.h[i])); s.R = R + s.r;
    float k = s.t == SH_BOX ? 1 / 3.f : .22f; if (s.t == SH_POINT) k = .2f; float lo = .12f * s.R * s.R;   // very thin things get a little more inertia than they have, they would shiver otherwise
    s.iI = V(1 / tmax(lo, k * (y * y + z * z)), 1 / tmax(lo, k * (x * x + z * z)), 1 / tmax(lo, k * (x * x + y * y)));
    s.vol = s.t == SH_BOX ? 8 * x * y * z : s.t == SH_DISC ? 2 * PI * x * x * y : s.t == SH_SEG ? PI * s.r * s.r * (2 * s.a + 4 / 3.f * s.r) : 4 / 3.f * PI * x * y * z * (s.t == SH_HULL ? .9f : 1);
    float d[3] = { 2 * x, 2 * y, 2 * z }; std::sort(d, d + 3); s.pass = tmin(d[1], (d[0] + d[1]) * .7071f); if (s.t == SH_SEG || s.t == SH_POINT) s.pass = 2 * s.r; if (s.t == SH_DISC) s.pass = 2 * x; return s;   // round flat things would slip through a square hole standing on edge; the sieves do not allow that
}
static inline vec3 supp(const Shape& s, vec3 d) {
    switch (s.t) {
    case SH_SEG: return V(d.x < 0 ? -s.a : s.a, 0, 0);
    case SH_DISC: { float l = sqrtf(d.x * d.x + d.z * d.z); float k = l > 1e-9f ? s.a / l : 0; return V(d.x * k, d.y < 0 ? -s.b : s.b, d.z * k); }
    case SH_BOX: return V(d.x < 0 ? -s.a : s.a, d.y < 0 ? -s.b : s.b, d.z < 0 ? -s.c : s.c);
    case SH_HULL: { int k = 0; float m = -1e30f; for (int i = 0; i < s.nh; i++) { float e = dot(s.h[i], d); if (e > m) { m = e; k = i; } } return s.h[k]; }
    } return V(0, 0, 0);
}
// the corners of whatever side faces d (in the shape's own frame)
static int faceV(const Shape& s, vec3 d, vec3* o) {
    if (s.t == SH_SEG) { if (fabsf(d.x) > .30f) return 0; o[0] = V(-s.a, 0, 0); o[1] = V(s.a, 0, 0); return 2; }
    if (s.t == SH_DISC) {
        float l = sqrtf(d.x * d.x + d.z * d.z); if (fabsf(d.y) > .90f) { float y = d.y < 0 ? -s.b : s.b, cx = l > .03f ? d.x / l : 1, cz = l > .03f ? d.z / l : 0; o[0] = V(cx * s.a, y, cz * s.a); o[1] = V(-cz * s.a, y, cx * s.a); o[2] = V(-cx * s.a, y, -cz * s.a); o[3] = V(cz * s.a, y, -cx * s.a); return 4; }
        if (fabsf(d.y) < .30f && s.b > .2f) { float k = s.a / l; o[0] = V(d.x * k, -s.b, d.z * k); o[1] = V(d.x * k, s.b, d.z * k); return 2; } return 0;
    }
    if (s.t == SH_BOX) {
        float A[3] = { fabsf(d.x), fabsf(d.y), fabsf(d.z) }, H[3] = { s.a, s.b, s.c }, D[3] = { d.x, d.y, d.z }; int n = 0; bool fr[3]; for (int i = 0; i < 3; i++) fr[i] = A[i] < .30f;   // free along this axis: both corners count
        for (int i = 0; i < 8; i++) { float q[3]; bool ok = true; for (int k = 0; k < 3; k++) { bool up = (i >> k & 1) != 0; if (!fr[k] && up != (D[k] >= 0)) { ok = false; break; } q[k] = up ? H[k] : -H[k]; } if (ok && n < 6) o[n++] = V(q[0], q[1], q[2]); } return n > 1 ? n : 0;
    }
    if (s.t == SH_HULL) { float m = -1e30f; for (int i = 0; i < s.nh; i++) m = tmax(m, dot(s.h[i], d)); int n = 0; for (int i = 0; i < s.nh && n < 6; i++) if (dot(s.h[i], d) > m - .16f * s.R) o[n++] = s.h[i]; return n > 1 ? n : 0; }
    return 0;
}
static bool nearOn(const Shape& s, vec3 p, vec3& q) {
    switch (s.t) {
    case SH_POINT: q = V(0, 0, 0); return true;
    case SH_SEG: q = V(clampf(p.x, -s.a, s.a), 0, 0); return true;
    case SH_DISC: { float l = sqrtf(p.x * p.x + p.z * p.z), k = l > s.a ? s.a / l : 1; q = V(p.x * k, clampf(p.y, -s.b, s.b), p.z * k); return true; }
    case SH_BOX: q = V(clampf(p.x, -s.a, s.a), clampf(p.y, -s.b, s.b), clampf(p.z, -s.c, s.c)); return true;
    } return false;
}
struct Pose { vec3 x; M34 R; };
struct Mani { vec3 n; int c; vec3 pa[4], pb[4]; float s[4]; };   // n from A to B; pa, pb from each center, in world directions; s: gap

// distance between two cores (GJK). a, b: nearest points. false: they overlap.
struct SV { vec3 w, a, b; };
static vec3 triNear(SV* s, int& n) {
    vec3 a = s[0].w, b = s[1].w, c = s[2].w, ab = b - a, ac = c - a; float d1 = -dot(ab, a), d2 = -dot(ac, a); auto one = [&](int i) { s[0] = s[i]; n = 1; return s[0].w; }; auto two = [&](int i, int j, float t) { SV p = s[i], q = s[j]; s[0] = p; s[1] = q; n = 2; return p.w + (q.w - p.w) * t; };
    if (d1 <= 0 && d2 <= 0) return one(0); float d3 = -dot(ab, b), d4 = -dot(ac, b); if (d3 >= 0 && d4 <= d3) return one(1); float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return two(0, 1, d1 / (d1 - d3));
    float d5 = -dot(ab, c), d6 = -dot(ac, c); if (d6 >= 0 && d5 <= d6) return one(2); float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return two(0, 2, d2 / (d2 - d6)); float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return two(1, 2, (d4 - d3) / ((d4 - d3) + (d5 - d6)));
    float k = va + vb + vc; if (fabsf(k) < 1e-20f) return two(0, 1, clampf(d1 / tmax(1e-12f, dot(ab, ab)), 0, 1)); n = 3; return a + ab * (vb / k) + ac * (vc / k);
}
static vec3 simplexNear(SV* s, int& n, bool& in) {
    in = false; if (n == 1) return s[0].w;
    if (n == 2) { vec3 d = s[1].w - s[0].w; float t = -dot(s[0].w, d), l = dot(d, d); if (t <= 0 || l < 1e-16f) { n = 1; return s[0].w; } if (t >= l) { s[0] = s[1]; n = 1; return s[0].w; } return s[0].w + d * (t / l); }
    if (n == 3) return triNear(s, n);
    static const int F[4][4] = { {0,1,2,3},{0,2,3,1},{0,3,1,2},{1,3,2,0} }; float best = 1e30f; SV bs[3] = {}; int bn = 0; vec3 bv = V(0, 0, 0);
    for (auto& f : F) { vec3 a = s[f[0]].w, nn = cross(s[f[1]].w - a, s[f[2]].w - a); float o = -dot(a, nn), p = dot(s[f[3]].w - a, nn); if (o * p > 0 && fabsf(p) > 1e-12f) continue; SV t[4] = { s[f[0]], s[f[1]], s[f[2]] }; int m = 3; vec3 v = triNear(t, m); float l = dot(v, v); if (l < best) { best = l; bv = v; bn = m; for (int i = 0; i < m; i++) bs[i] = t[i]; } }
    if (!bn) { in = true; return V(0, 0, 0); } n = bn; for (int i = 0; i < n; i++) s[i] = bs[i]; return bv;
}
static bool gjk(const Shape& A, const M34& Ra, const Shape& B, const M34& Rb, vec3 d, vec3& pa, vec3& pb) {   // d: center of B seen from A. pa from A's center, pb from B's
    SV s[4]; int n = 0; vec3 v = -d; if (dot(v, v) < 1e-12f) v = V(0, 1, 0); bool in;
    for (int it = 0; it < 24; it++) {
        vec3 k = -v; SV q; q.a = mdir(Ra, supp(A, tdir(Ra, k))); q.b = mdir(Rb, supp(B, tdir(Rb, v))) + d; q.w = q.a - q.b; float vv = dot(v, v); if (n && vv - dot(v, q.w) <= 1e-5f * vv + 1e-9f) break; bool dup = false; for (int i = 0; i < n; i++) dup |= dot(s[i].w - q.w, s[i].w - q.w) < 1e-12f; if (dup) break;
        s[n++] = q; v = simplexNear(s, n, in); if (in || dot(v, v) < 1e-8f) return false;
    }
    // weights of the last simplex
    float w[3] = { 1, 0, 0 }; if (n == 2) { vec3 e = s[1].w - s[0].w; w[1] = clampf(-dot(s[0].w, e) / tmax(1e-16f, dot(e, e)), 0, 1); w[0] = 1 - w[1]; } if (n == 3) { vec3 a = s[1].w - s[0].w, b = s[2].w - s[0].w, c = v - s[0].w; float aa = dot(a, a), ab = dot(a, b), bb = dot(b, b), ca = dot(c, a), cb = dot(c, b), k = aa * bb - ab * ab; if (fabsf(k) > 1e-20f) { w[1] = (bb * ca - ab * cb) / k; w[2] = (aa * cb - ab * ca) / k; w[0] = 1 - w[1] - w[2]; } }
    pa = pb = V(0, 0, 0); for (int i = 0; i < n; i++) { pa = pa + s[i].a * w[i]; pb = pb + s[i].b * w[i]; } pb = pb - d; return true;
}
static void segNear(vec3 p, vec3 u, float a, vec3 q, vec3 v, float b, float& s, float& t) {   // p + u s, q + v t; |s| <= a, |t| <= b
    vec3 r = p - q; float uv = dot(u, v), c = dot(u, r), f = dot(v, r), k = 1 - uv * uv; s = k > 1e-5f ? clampf((uv * f - c) / k, -a, a) : 0; t = uv * s + f; if (t > b) t = b; else if (t < -b) t = -b; s = clampf(uv * t - c, -a, a); t = clampf(uv * s + f, -b, b);
}
static void thin(Mani& m, vec3* pa, vec3* pb, float* s, int c) {   // keep four: the deepest and the ones that lie farthest apart
    if (c <= 4) { m.c = c; for (int i = 0; i < c; i++) { m.pa[i] = pa[i]; m.pb[i] = pb[i]; m.s[i] = s[i]; } return; }
    bool used[32] = {}; m.c = 0; for (int k = 0; k < 4; k++) { int b = -1; float bv = -1e30f; for (int i = 0; i < c; i++) { if (used[i]) continue; float v = -s[i] + .02f * dot(pa[i], V(.8f, .1f, .59f)); if (k) { v = 1e30f; for (int j = 0; j < m.c; j++) { vec3 e = pa[i] - m.pa[j]; v = tmin(v, dot(e, e)); } if (v < 1e-3f) continue; } if (v > bv) { bv = v; b = i; } } if (b < 0) return; used[b] = true; m.pa[m.c] = pa[b]; m.pb[m.c] = pb[b]; m.s[m.c++] = s[b]; }
}
// two flat sides against each other: the corners of the area they share
static int facePoly(const Shape& s, vec3 d, vec3* o) {
    if (s.t == SH_DISC) { if (fabsf(d.y) < .93f) return 0; for (int i = 0; i < 8; i++) { static const float C[8] = { 1, .70711f, 0, -.70711f, -1, -.70711f, 0, .70711f }; o[i] = V(s.a * C[i], d.y < 0 ? -s.b : s.b, s.a * C[(i + 6) & 7]); } return 8; }
    if (s.t == SH_BOX) { float x = s.a, y = s.b, z = s.c; if (fabsf(d.x) > .93f) { if (d.x < 0) x = -x; o[0] = V(x, -y, -z); o[1] = V(x, y, -z); o[2] = V(x, y, z); o[3] = V(x, -y, z); return 4; } if (fabsf(d.y) > .93f) { if (d.y < 0) y = -y; o[0] = V(-x, y, -z); o[1] = V(x, y, -z); o[2] = V(x, y, z); o[3] = V(-x, y, z); return 4; } if (fabsf(d.z) > .93f) { if (d.z < 0) z = -z; o[0] = V(-x, -y, z); o[1] = V(x, -y, z); o[2] = V(x, y, z); o[3] = V(-x, y, z); return 4; } return 0; }
    if (s.t == SH_HULL) { float m = -1e30f; for (int i = 0; i < s.nh; i++) m = tmax(m, dot(s.h[i], d)); int n = 0; vec3 c = V(0, 0, 0); for (int i = 0; i < s.nh && n < 8; i++) if (dot(s.h[i], d) > m - .10f * s.R) { o[n++] = s.h[i]; c = c + s.h[i]; } if (n < 3) return 0; c = c * (1.f / n); vec3 u = norm(cross(fabsf(d.y) < .9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u); float a[8]; for (int i = 0; i < n; i++) a[i] = atan2f(dot(o[i] - c, w), dot(o[i] - c, u)); for (int i = 1; i < n; i++) for (int j = i; j && a[j] < a[j - 1]; j--) { std::swap(a[j], a[j - 1]); std::swap(o[j], o[j - 1]); } return n; }
    return 0;
}
static bool flatOn(const Shape& A, const M34& Ra, const Shape& B, const M34& Rb, vec3 d, float margin, float rr, float s0, Mani& m) {
    vec3 a[8], b[8]; const int na = facePoly(A, tdir(Ra, m.n), a); if (!na) return false; const int nb = facePoly(B, tdir(Rb, -m.n), b); if (!nb) return false; const vec3 n = m.n, t = norm(cross(fabsf(n.y) < .9f ? V(0, 1, 0) : V(1, 0, 0), n)), u = cross(n, t); struct Q { float x, y, h; } p[24], q[24], r[8]; int c = nb;
    for (int i = 0; i < na; i++) { vec3 w = mdir(Ra, a[i]); r[i] = { dot(w, t), dot(w, u), dot(w, n) }; } for (int i = 0; i < nb; i++) { vec3 w = mdir(Rb, b[i]) + d; p[i] = { dot(w, t), dot(w, u), dot(w, n) }; }
    float ar = 0; for (int i = 0; i < na; i++) { const Q& e = r[i], &f = r[(i + 1) % na]; ar += e.x * f.y - f.x * e.y; } const float sg = ar < 0 ? -1.f : 1.f;
    for (int i = 0; i < na && c; i++) { const Q& e = r[i], &f = r[(i + 1) % na]; float ex = (f.x - e.x) * sg, ey = (f.y - e.y) * sg; auto side = [&](const Q& z) { return ex * (z.y - e.y) - ey * (z.x - e.x); }; int o = 0; for (int j = 0; j < c && o < 22; j++) { const Q& g = p[j], &h = p[(j + 1) % c]; float sa = side(g), sb = side(h); if (sa >= 0) q[o++] = g; if ((sa >= 0) != (sb >= 0)) { float k = sa / (sa - sb); q[o++] = { g.x + (h.x - g.x) * k, g.y + (h.y - g.y) * k, g.h + (h.h - g.h) * k }; } } c = o; for (int j = 0; j < o; j++) p[j] = q[j]; }
    if (c < 3) return false; const Q e1 = { r[1].x - r[0].x, r[1].y - r[0].y, r[1].h - r[0].h }, &e0 = r[na / 2], e2 = { e0.x - r[0].x, e0.y - r[0].y, e0.h - r[0].h }; const float D = e1.x * e2.y - e1.y * e2.x; if (fabsf(D) < 1e-6f) return false; const float gx = (e1.h * e2.y - e2.h * e1.y) / D, gy = (e1.x * e2.h - e2.x * e1.h) / D;
    vec3 P[24], R[24]; float S[24]; int g = 0; float lo = 1e9f; for (int i = 0; i < c; i++) { float ha = r[0].h + gx * (p[i].x - r[0].x) + gy * (p[i].y - r[0].y), s = p[i].h - ha - rr; if (s > margin) continue; vec3 f = t * p[i].x + u * p[i].y; P[g] = f + n * (ha + A.r); R[g] = f + n * (p[i].h - B.r) - d; lo = tmin(lo, s); S[g++] = s; }
    if (g < 2 || lo > s0 + .25f) return false; thin(m, P, R, S, g); return true;
}
static bool collide(const Shape& A, const M34& Ra, const Shape& B, const M34& Rb, vec3 d, float margin, Mani& m) {
    vec3 a, b; float rr = A.r + B.r; m.c = 0;
    if (A.t == SH_POINT && B.t == SH_POINT) { float l2 = dot(d, d), q = rr + margin; if (l2 > q * q) return false; float l = sqrtf(l2); m.n = l > 1e-4f ? d * (1 / l) : V(0, 1, 0); m.c = 1; m.pa[0] = m.n * A.r; m.pb[0] = m.n * -B.r; m.s[0] = l - rr; return true; }
    bool ok; if (A.t <= SH_SEG && B.t <= SH_SEG) { float s, t; segNear(V(0, 0, 0), Ra.x, A.t ? A.a : 0, d, Rb.x, B.t ? B.a : 0, s, t); a = Ra.x * s; b = Rb.x * t; vec3 e = b + d - a; ok = dot(e, e) > 1e-6f; }
    else ok = gjk(A, Ra, B, Rb, d, a, b);
    vec3 P[16], Q[16]; float S[16]; int c = 0;
    if (ok) { vec3 e = b + d - a; float l = len(e); if (l > rr + margin) return false; m.n = e * (1 / l); P[0] = a + m.n * A.r; Q[0] = b - m.n * B.r; S[0] = l - rr; c = 1; }
    else {   // the cores themselves overlap: take the shortest way out along one of the sides
        float best = 1e30f; vec3 bn = V(0, 1, 0); auto ax = [&](vec3 n) { float l = len(n); if (l < 1e-5f) return; n = n * (1 / l); if (dot(n, d) < 0) n = -n; float o = dot(n, mdir(Ra, supp(A, tdir(Ra, n)))) - dot(n, mdir(Rb, supp(B, tdir(Rb, -n))) + d); if (o < best) { best = o; bn = n; } };
        ax(d); for (int k = 0; k < 2; k++) { const Shape& s = k ? B : A; const M34& R = k ? Rb : Ra; if (s.t == SH_BOX) { ax(R.x); ax(R.y); ax(R.z); } if (s.t == SH_DISC) { ax(R.y); ax(d - R.y * dot(d, R.y)); } }
        m.n = bn; a = mdir(Ra, supp(A, tdir(Ra, bn))); b = mdir(Rb, supp(B, tdir(Rb, -bn))); P[0] = a + bn * A.r; Q[0] = b - bn * B.r; S[0] = -best - rr; if (A.t != SH_HULL && B.t != SH_HULL) { vec3 mid = (a + b + d) * .5f; P[0] = mid; Q[0] = mid - d; } c = 1;
    }
    if (A.t >= SH_DISC && B.t >= SH_DISC && flatOn(A, Ra, B, Rb, d, margin, rr, S[0], m)) return true;
    vec3 f[8]; int k = A.t && B.t ? faceV(A, tdir(Ra, m.n), f) : 0; for (int i = 0; i < k; i++) { vec3 p = mdir(Ra, f[i]), q; if (!nearOn(B, tdir(Rb, p - d), q)) break; q = mdir(Rb, q) + d; vec3 e = q - p; float s = dot(e, m.n); vec3 side = e - m.n * s; if (s > rr + margin || dot(side, side) > .04f + .05f * s * s) continue; P[c] = p + m.n * A.r; Q[c] = q - d - m.n * B.r; S[c++] = s - rr; }
    k = A.t && B.t ? faceV(B, tdir(Rb, -m.n), f) : 0; for (int i = 0; i < k; i++) { vec3 p = mdir(Rb, f[i]) + d, q; if (!nearOn(A, tdir(Ra, p), q)) break; q = mdir(Ra, q); vec3 e = p - q; float s = dot(e, m.n); vec3 side = e - m.n * s; if (s > rr + margin || dot(side, side) > .04f + .05f * s * s) continue; P[c] = q + m.n * A.r; Q[c] = p - d - m.n * B.r; S[c++] = s - rr; }
    thin(m, P, Q, S, c); return m.c > 0;
}

// ---- the world
struct Body { vec3 x, v, w; quat q; u8 kind, st, zone, seed; float still; vec3 ax, ay; float slow; vec3 bx; float bt; vec3 cx; float ct; };   // st: 0 moving, 1 asleep, 2 somebody else carries it; ax, ay: where it was when it last got anywhere
struct Stuff { Shape sh; float dens = 1, mu = .5f, e = .1f; bool mag = false; int snd = 0; };
struct Box { vec3 c, h; };
struct Kin { vec3 xn = { 0,0,0 }; quat qn = { 0,0,0,1 }; vec3 x = { 0,0,0 }, v = { 0,0,0 }, w = { 0,0,0 }; quat q = { 0,0,0,1 }; std::vector<Box> box; float open = 0, wire = 0, half = 0, reach = 0, mu = .35f; bool on = false; };   // open: a mesh of square holes lies at local y 0
struct Hit { vec3 x; float v; u8 kind; int with; };   // with: another kind, or -1 for the furniture

struct World {
    std::vector<Body> b; const Stuff* st = 0; std::vector<Box> env; Kin kin[3]; float per = 0; Crew* crew = 0; std::vector<Hit> hits; float floorY = -1e9f; const float* hf = 0; int hnx = 0, hnz = 0; float hx0 = 0, hz0 = 0, hmin = 0;
    bool magOn = false; vec3 magX = { 0,0,0 }, magV = { 0,0,0 }; float magR = 24; int nAct = 0, nCon = 0; double tPairs = 0, tSolve = 0;
    struct Pair { int a, b; u32 tag; Mani m; float mu, e; bool fix; }; struct Con { int a, b; vec3 n, t, u, ra, rb; float s0, jn, jt, ju, mn, mt, mu2, mu, e, vn0, top; };
    struct Old { u64 key; vec3 pa[4], n; float jn[4]; vec3 jt[4]; int c; }; struct Vel { vec3 v, w, dx, dt; float im; vec3 I0, I1, I2; };
    std::vector<int> act, slot, cellOf, start, item; std::vector<u32> tab; std::vector<Old> old; std::vector<Vel> vel; std::vector<Con> con; std::vector<std::vector<Pair>> found; std::vector<std::vector<int>> wake; std::vector<Pair> pairs;
    static const int STILL = 1 << 28;

    vec3 delta(vec3 d) const { if (per > 0) { d.x -= per * roundf(d.x / per); d.z -= per * roundf(d.z / per); } return d; }
    // bodies were taken out and the rest moved up (to[old index] = new index, or -1): what the contacts remember goes along, or the whole pile would start from nothing and jolt
    void renumber(const std::vector<int>& to) { size_t m = 0; for (Old& o : old) { const u32 a = (u32)(o.key >> 32), lo = (u32)o.key, fl = lo & 0xC0000000u; u32 tag = lo & 0x3FFFFFFFu; if (a >= to.size() || to[a] < 0) continue; if (!fl) { if (tag >= to.size() || to[tag] < 0) continue; tag = (u32)to[tag]; } o.key = (u64)(u32)to[a] << 32 | fl | tag; old[m++] = o; } old.resize(m); }
    void take(std::vector<int> ix) { std::sort(ix.begin(), ix.end()); const int n0 = (int)b.size(); std::vector<int> who(n0), to(n0, -1); for (int i = 0; i < n0; i++) who[i] = i; for (size_t k = ix.size(); k--;) { const int L = (int)b.size() - 1; b[ix[k]] = b.back(); who[ix[k]] = who[L]; b.pop_back(); } for (int i = 0; i < (int)b.size(); i++) to[who[i]] = i; renumber(to); }
    void rouse(vec3 p, float r) { for (Body& k : b) if (k.st == 1) { vec3 d = k.x - p; if (dot(d, d) < r * r) { k.st = 0; k.still = 0; } } }
    int add(int kind, vec3 x, quat q, vec3 v = V(0, 0, 0), vec3 w = V(0, 0, 0)) { Body k = {}; k.kind = (u8)kind; k.x = x; k.q = q; k.v = v; k.w = w; k.seed = (u8)(b.size() * 73 + 11); b.push_back(k); return (int)b.size() - 1; }

    // one thing against a box whose sides run along the axes of its frame. p, R: the thing in that frame.
    static bool hitBox(const Shape& s, const M34& R, vec3 p, const Box& o, float margin, Mani& m) {
        vec3 d = o.c - p; float ex = o.h.x - fabsf(d.x), ey = o.h.y - fabsf(d.y), ez = o.h.z - fabsf(d.z); if (ex < -s.R - margin || ey < -s.R - margin || ez < -s.R - margin) return false;
        // in front of a side and nowhere near its edges: treat it as a plane
        float e[3] = { ex, ey, ez }, D[3] = { d.x, d.y, d.z }; int k = ex < ey ? (ex < ez ? 0 : 2) : (ey < ez ? 1 : 2); bool in = true; for (int i = 0; i < 3; i++) if (i != k && e[i] < s.R) in = false;
        if (in) {
            vec3 n = V(0, 0, 0); (k == 0 ? n.x : k == 1 ? n.y : n.z) = D[k] < 0 ? -1.f : 1.f; float gap = -e[k]; m.n = n; m.c = 0; vec3 f[8]; int c = s.t ? faceV(s, tdir(R, n), f) : 0; if (!c) { f[0] = supp(s, tdir(R, n)); c = 1; }
            vec3 P[8], Q[8]; float S[8]; int g = 0; for (int i = 0; i < c; i++) { vec3 q = mdir(R, f[i]) + n * s.r; float z = gap - dot(q, n); if (z < margin) { P[g] = q; Q[g] = q + n * z - d; S[g++] = z; } } if (!g) return false; thin(m, P, Q, S, g); return true;
        }
        Shape x; x.t = SH_BOX; x.r = tmin(.5f, tmin(o.h.x, tmin(o.h.y, o.h.z)) * .5f); x.a = o.h.x - x.r; x.b = o.h.y - x.r; x.c = o.h.z - x.r; static const M34 I = mI(); return collide(s, R, x, I, d, margin, m);
    }
    void furniture(int i, const Body& k, const M34& R, float margin, std::vector<Pair>& out) {
        const Stuff& s = st[k.kind]; Pair p; p.a = i; p.fix = true; auto put = [&](int w, u32 tag, float mu) { p.b = w; p.tag = tag; p.mu = sqrtf(mu * s.mu); p.e = s.e; out.push_back(p); };
        for (size_t j = 0; j < env.size(); j++) if (hitBox(s.sh, R, k.x, env[j], margin, p.m)) put(STILL, (u32)j, .5f);
        if (k.x.y - s.sh.R < floorY + margin) { Box f = { V(k.x.x, floorY - 50, k.x.z), V(1000, 50, 1000) }; if (hitBox(s.sh, R, k.x, f, margin, p.m)) put(STILL, 9999, .6f); }
        if (hf) { const int X = ifloor((k.x.x - hx0) * .1f), Z = ifloor((k.x.z - hz0) * .1f); if (X >= 0 && X < hnx && Z >= 0 && Z < hnz) { const float H = hf[Z * hnx + X]; if (H > hmin && k.x.y - s.sh.R < H + margin) { Box f = { V(k.x.x, H - 1000, k.x.z), V(1000, 1000, 1000) };   /* deep, so that whatever finds itself inside comes out at the top and never through the bottom of the bin */ if (hitBox(s.sh, R, k.x, f, margin, p.m)) put(STILL, (u32)(100000 + Z * hnx + X), .6f); } } }   /* what has settled for good: a grid of heights, 10 mm a cell */
        const float slack = margin; for (int g = 0; g < 3; g++) {
            const Kin& q = kin[g]; if (!q.on) continue; vec3 d = k.x - q.x; const float margin = tmin(14.f, slack + len(q.v + cross(q.w, d)) * (1.3f / 120)); if (dot(d, d) > (q.reach + s.sh.R + margin) * (q.reach + s.sh.R + margin)) continue; const M34 K = qmat(q.q); vec3 l = tdir(K, d); M34 L = { tdir(K, R.x), tdir(K, R.y), tdir(K, R.z), {0,0,0} }; auto back = [&]() { p.m.n = mdir(K, p.m.n); for (int c = 0; c < p.m.c; c++) { p.m.pa[c] = mdir(K, p.m.pa[c]); p.m.pb[c] = p.m.pa[c] + p.m.n * p.m.s[c] + d; } };
            for (size_t j = 0; j < q.box.size(); j++) if (hitBox(s.sh, L, l, q.box[j], margin, p.m)) { back(); put(STILL + 1 + g, (u32)(20000 + g * 4096 + j), q.mu); }
            if (q.open > 0 && fabsf(l.x) < q.half && fabsf(l.z) < q.half && fabsf(l.y) < s.sh.R + q.wire + margin) {
                const float pitch = q.open + 2 * q.wire;
                if (s.sh.pass >= q.open) { Box f = { V(l.x, 0, l.z), V(1000, q.wire, 1000) }; if (hitBox(s.sh, L, l, f, margin, p.m)) { back(); put(STILL + 1 + g, (u32)(20000 + g * 4096 + 900), q.mu); } }
                else for (int ax = 0; ax < 2; ax++) { float c = ax ? l.x : l.z, rg = s.sh.R + q.wire + margin; int a = (int)ceilf((c - rg) / pitch - .5f), z = (int)floorf((c + rg) / pitch - .5f); for (int w = a; w <= z; w++) { Shape x; x.t = SH_SEG; x.a = q.half; x.r = q.wire; float at = (w + .5f) * pitch; if (fabsf(at) > q.half) continue; static const M34 X = mI(), Z = mRY(-PI / 2); vec3 o = ax ? V(at - l.x, -l.y, -l.z) : V(-l.x, -l.y, at - l.z); if (collide(s.sh, L, x, ax ? Z : X, o, margin, p.m)) { back(); put(STILL + 1 + g, (u32)(20000 + g * 4096 + 1000 + ax * 500 + w + 250), q.mu * .6f); } } }
            }
        }
    }
    static u32 mixc(int x, int y, int z) { u32 h = (u32)x * 73856093u ^ (u32)y * 19349663u ^ (u32)z * 83492791u; return h ^ (h >> 15); }
    static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

    void step(float dt, int sub = 4) {
        double t0 = now(); const int n = (int)b.size(); float mr = .5f; act.clear(); slot.assign(n, -1); hits.clear();
        for (Kin& k : kin) if (k.on && (dot(k.v, k.v) > 1 || dot(k.w, k.w) > 1e-4f)) for (Body& q : b) if (q.st == 1) { vec3 d = q.x - k.x; float r = k.reach + 6; if (dot(d, d) < r * r) { q.st = 0; q.still = 0; } }
        for (int i = 0; i < n; i++) if (b[i].st < 2) { mr = tmax(mr, st[b[i].kind].sh.R); if (!b[i].st) { slot[i] = (int)act.size(); act.push_back(i); } } const int A = nAct = (int)act.size(); if (!A) { nCon = 0; old.clear(); return; }
        // ---- who is near whom
        float cs = 2 * mr + .5f; int wrap = 0; if (per > 0) { wrap = tmax(3, (int)(per / cs)); cs = per / wrap; } const float ic = 1 / cs; int bits = 10; while ((1 << bits) < n * 2) bits++; const u32 mask = (1u << bits) - 1; start.assign((size_t)mask + 2, 0); cellOf.resize(n); item.resize(n);
        auto cell = [&](vec3 p, int* c) { c[0] = ifloor(p.x * ic); c[1] = ifloor(p.y * ic); c[2] = ifloor(p.z * ic); if (wrap) { c[0] = ((c[0] % wrap) + wrap) % wrap; c[2] = ((c[2] % wrap) + wrap) % wrap; } };
        for (int i = 0; i < n; i++) { if (b[i].st > 1) { cellOf[i] = -1; continue; } int c[3]; cell(b[i].x, c); cellOf[i] = (int)(mixc(c[0], c[1], c[2]) & mask); start[cellOf[i] + 1]++; } for (u32 i = 0; i <= mask; i++) start[i + 1] += start[i]; { static thread_local std::vector<int> at; at.assign(start.begin(), start.end() - 1); for (int i = 0; i < n; i++) if (cellOf[i] >= 0) item[at[cellOf[i]]++] = i; }
        const int CH = 64, jobs = (A + CH - 1) / CH; if ((int)found.size() < jobs) { found.resize(jobs); wake.resize(jobs); } std::vector<M34>& rot = rots; rot.resize(A); for (int i = 0; i < A; i++) rot[i] = qmat(b[act[i]].q);
        const float wakeSp = 110 * clampf(A / 800.f, 1, 8);
        auto job = [&](int jb) {
            std::vector<Pair>& out = found[jb]; out.clear(); wake[jb].clear();
            for (int ai = jb * CH; ai < tmin(A, (jb + 1) * CH); ai++) {
                int i = act[ai]; const Body& k = b[i]; const Stuff& s = st[k.kind]; const M34& R = rot[ai]; float sp = len(k.v), fm = clampf(sp * dt * 1.2f, .35f, 9.0f); furniture(ai, k, R, fm, out); int c[3]; cell(k.x, c); u32 seen[27]; int ns = 0;
                for (int dz = -1; dz <= 1; dz++) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
                    int X = c[0] + dx, Z = c[2] + dz; if (wrap) { X = (X + wrap) % wrap; Z = (Z + wrap) % wrap; } u32 h = mixc(X, c[1] + dy, Z) & mask; bool dup = false; for (int q = 0; q < ns; q++) dup |= seen[q] == h; if (dup) continue; seen[ns++] = h;
                    for (int q = start[h]; q < start[h + 1]; q++) {
                        int j = item[q]; if (j == i || (slot[j] >= 0 && j < i)) continue; const Body& o = b[j]; const Stuff& t = st[o.kind]; vec3 d = delta(o.x - k.x); vec3 rv = k.v - o.v; float mg = clampf(len(rv) * dt * 1.2f, .25f, 9.0f), rr = s.sh.R + t.sh.R + mg; if (dot(d, d) > rr * rr) continue;
                        Pair p; if (!collide(s.sh, R, t.sh, slot[j] >= 0 ? rot[slot[j]] : qmat(o.q), d, mg, p.m)) continue; p.a = ai; p.b = slot[j] >= 0 ? slot[j] : STILL; p.tag = (u32)j; p.fix = false; p.mu = sqrtf(s.mu * t.mu); p.e = tmin(s.e, t.e); out.push_back(p); if (o.st == 1 && sp > wakeSp && k.slow < .25f) wake[jb].push_back(j);   /* what only twitches in place wakes nobody */
                    } } } };
        if (crew && A > 96) crew->run(jobs, job); else for (int i = 0; i < jobs; i++) job(i);
        pairs.clear(); for (int i = 0; i < jobs; i++) pairs.insert(pairs.end(), found[i].begin(), found[i].end()); double t1 = now(); tPairs += t1 - t0;
        // ---- velocities: everything awake, then the furniture, then the tools
        vel.resize(A + 4); for (int i = 0; i < A; i++) { const Body& k = b[act[i]]; const Stuff& s = st[k.kind]; Vel& v = vel[i]; v.v = k.v; v.w = k.w; v.dx = v.dt = V(0, 0, 0); v.im = 1 / (s.sh.vol * s.dens * 1e-3f); const M34& R = rot[i]; vec3 a = s.sh.iI * v.im; v.I0 = V(a.x * R.x.x * R.x.x + a.y * R.y.x * R.y.x + a.z * R.z.x * R.z.x, a.x * R.x.x * R.x.y + a.y * R.y.x * R.y.y + a.z * R.z.x * R.z.y, a.x * R.x.x * R.x.z + a.y * R.y.x * R.y.z + a.z * R.z.x * R.z.z); v.I1 = V(v.I0.y, a.x * R.x.y * R.x.y + a.y * R.y.y * R.y.y + a.z * R.z.y * R.z.y, a.x * R.x.y * R.x.z + a.y * R.y.y * R.y.z + a.z * R.z.y * R.z.z); v.I2 = V(v.I0.z, v.I1.z, a.x * R.x.z * R.x.z + a.y * R.y.z * R.y.z + a.z * R.z.z * R.z.z); }
        for (int i = 0; i < 4; i++) { Vel& v = vel[A + i]; v = Vel(); v.v = v.w = v.dx = v.dt = v.I0 = v.I1 = v.I2 = V(0, 0, 0); v.im = 0; if (i) { v.v = kin[i - 1].v; v.w = kin[i - 1].w; } }
        auto inv = [](const Vel& v, vec3 a) { return V(dot(v.I0, a), dot(v.I1, a), dot(v.I2, a)); };
        // ---- contacts, starting from last time's forces
        int tb = 10; while ((1 << tb) < (int)old.size() * 2) tb++; const u32 tm = (1u << tb) - 1; tab.assign((size_t)tm + 1, ~0u); auto hk = [](u64 k) { k *= 0x9E3779B97F4A7C15ull; return (u32)(k >> 40); }; for (size_t i = 0; i < old.size(); i++) { u32 h = hk(old[i].key) & tm; while (tab[h] != ~0u) h = (h + 1) & tm; tab[h] = (u32)i; }
        con.clear(); auto key = [&](const Pair& p) { return (u64)act[p.a] << 32 | (p.b > STILL ? 0x80000000u : p.fix ? 0x40000000u : 0u) | p.tag; };
        for (const Pair& p : pairs) {
            int ib = p.b >= STILL ? A + (p.b - STILL) : p.b; const Vel& a = vel[p.a], &z = vel[ib]; u64 k = key(p); const Old* o = 0; if (!old.empty()) { u32 h = hk(k) & tm; while (tab[h] != ~0u) { if (old[tab[h]].key == k) { o = &old[tab[h]]; break; } h = (h + 1) & tm; } }
            vec3 t, u; MBframe(p.m.n, t, u); float near2 = sq(.35f * st[b[act[p.a]].kind].sh.R) + .05f; bool used[4] = {};
            for (int c = 0; c < p.m.c; c++) {
                Con q; q.a = p.a; q.b = ib; q.n = p.m.n; q.t = t; q.u = u; q.ra = p.m.pa[c]; q.rb = p.m.pb[c]; q.s0 = p.m.s[c]; q.jn = q.jt = q.ju = 0; q.mu = p.mu; q.e = p.e; q.top = 0; auto ef = [&](vec3 d) { vec3 x = cross(q.ra, d), y = cross(q.rb, d); return 1 / (a.im + z.im + dot(x, inv(a, x)) + dot(y, inv(z, y))); }; q.mn = ef(q.n); q.mt = ef(t); q.mu2 = ef(u);
                q.vn0 = dot(z.v + cross(z.w, q.rb) - a.v - cross(a.w, q.ra), q.n);
                if (o && dot(o->n, q.n) > .9f) { int bj = -1; float bd = near2; for (int j = 0; j < o->c; j++) if (!used[j]) { vec3 e = o->pa[j] - q.ra; float l = dot(e, e); if (l < bd) { bd = l; bj = j; } } if (bj >= 0) { used[bj] = true; q.jn = o->jn[bj]; q.jt = dot(o->jt[bj], t); q.ju = dot(o->jt[bj], u); } } con.push_back(q);
            }
        }
        nCon = (int)con.size(); if (per <= 0) sub = A > 2500 ? 2 : A > 1200 ? 3 : sub;   /* a crowd is solved more coarsely; nobody can tell in a landslide */
        const float h = dt / sub, ih = 1 / h;
        auto push = [&](Con& c, vec3 P) { Vel& a = vel[c.a], &z = vel[c.b]; a.v = a.v - P * a.im; a.w = a.w - inv(a, cross(c.ra, P)); if (z.im > 0) { z.v = z.v + P * z.im; z.w = z.w + inv(z, cross(c.rb, P)); } };
        for (int ss = 0; ss < sub; ss++) {
            for (int i = 0; i < A; i++) { Vel& v = vel[i]; v.v.y -= 9810 * h; if (magOn && st[b[act[i]].kind].mag) { vec3 x = b[act[i]].x + v.dx, d = magX - x; float l = sqrtf(d.x * d.x + d.z * d.z), k = l > magR ? (l - magR) / l : 0; vec3 e = V(d.x * k, d.y, d.z * k); float r = len(e), R = st[b[act[i]].kind].sh.R; if (r < 70) { float g = tmin(70000.f, 9810 * 9 * sq(20 / tmax(4.f, r - R * .5f))); v.v = v.v + e * (g * h / tmax(r, .5f)); if (r < R + 7) { float f = 1 - expf(-30 * h); v.v = v.v + (magV - v.v) * f; v.w = v.w * (1 - f); } } } }
            for (Con& c : con) push(c, c.n * c.jn + c.t * c.jt + c.u * c.ju);
            for (int pass = 0; pass < 2; pass++) {
                for (Con& c : con) {
                    Vel& a = vel[c.a], &z = vel[c.b]; vec3 rv = z.v + cross(z.w, c.rb) - a.v - cross(a.w, c.ra); float s = c.s0 + dot(z.dx + cross(z.dt, c.rb) - a.dx - cross(a.dt, c.ra), c.n), bias = 0;
                    if (s > 0) bias = s * ih; else if (!pass) bias = tmax(.22f * tmin(0.f, s + .04f) * ih, c.b == A ? -50.f : -260.f);   /* out of the furniture, and out of the pile a bin has buried, only gently: a piece that finds itself inside it must not be shot out */
                    float j = -(dot(rv, c.n) + bias) * c.mn, o = c.jn; c.jn = tmax(0.f, o + j); j = c.jn - o; c.top = tmax(c.top, c.jn); if (j != 0) push(c, c.n * j);
                    rv = z.v + cross(z.w, c.rb) - a.v - cross(a.w, c.ra); float x = c.jt - dot(rv, c.t) * c.mt, y = c.ju - dot(rv, c.u) * c.mu2, m = c.mu * c.jn, l = sqrtf(x * x + y * y); if (l > m) { float k = l > 1e-12f ? m / l : 0; x *= k; y *= k; } vec3 P = c.t * (x - c.jt) + c.u * (y - c.ju); c.jt = x; c.ju = y; push(c, P);
                }
                if (!pass) for (int i = 0; i < A + 4; i++) { Vel& v = vel[i]; if (i < A) { float l = dot(v.v, v.v); if (l > 4000.f * 4000.f) v.v = v.v * (4000 / sqrtf(l)); } v.dx = v.dx + v.v * h; v.dt = v.dt + v.w * h; }
            }
        }
        for (Con& c : con) if (c.vn0 < -140 && c.top > 0 && c.e > 0) { Vel& a = vel[c.a], &z = vel[c.b]; vec3 rv = z.v + cross(z.w, c.rb) - a.v - cross(a.w, c.ra); float j = -(dot(rv, c.n) + c.e * c.vn0) * c.mn, o = c.jn; c.jn = tmax(0.f, o + j); push(c, c.n * (c.jn - o)); }
        // ---- write back, remember the forces, decide who sleeps
        touch.assign(A, 0); for (Con& c : con) if (c.jn > 0) { if (touch[c.a] < 250) touch[c.a]++; if (c.b < A && touch[c.b] < 250) touch[c.b]++; }
        const float hurry = clampf(A / 800.f, 1, 8);   // the more is moving at once, the sooner things come to rest; what is hemmed in on all sides rests soonest
        for (int i = 0; i < A; i++) {
            Body& k = b[act[i]]; const Shape& s = st[k.kind].sh; Vel& v = vel[i]; k.x = k.x + v.dx; if (per > 0) { k.x.x -= per * floorf(k.x.x / per); k.x.z -= per * floorf(k.x.z / per); } k.q = qspin(k.q, v.dt, 1); if (v.v.y > 700 && dot(k.v, k.v) < 400.f * 400.f) { v.v = v.v * (250 / len(v.v)); v.w = v.w * .2f; }   /* nothing that was lying about gets shot into the air by being squeezed */ k.v = v.v; k.w = v.w;
            if (touch[i]) { float wl = len(k.w), cut = (s.t == SH_POINT ? 260.f : 60.f) / s.R * dt; k.w = wl > cut ? k.w * ((1 - cut / wl) * (1 - 1.2f * dt)) : V(0, 0, 0); if (s.t == SH_POINT) { float vl = sqrtf(k.v.x * k.v.x + k.v.z * k.v.z), c2 = 520 * dt; if (fabsf(k.v.y) < 30) { float f = vl > c2 ? 1 - c2 / vl : 0; k.v.x *= f; k.v.z *= f; } } }
            float m = len(k.v) + len(k.w) * s.R * .7f; const float ease = hurry * (touch[i] >= 9 ? 3.f : 1.f); const bool deep = touch[i] >= 3; const float lim = deep ? 150.f : 60.f;   /* held from three sides and still twitching: that is a pile rumbling, not something going anywhere */ k.slow = touch[i] && m < lim ? tmin(8.f, k.slow + dt * ease) : m > lim * 2 ? 0 : tmax(0.f, k.slow - dt); const float lazy = tmax(0.f, k.slow - .5f);   /* what has only crept for a while comes to rest */
            if (touch[i] && m < lim) { float f = 1 - tmin(40.f, (deep ? 26 : 5) + 12 * lazy) * dt; k.v = k.v * f; k.w = k.w * f; } vec3 up = rot[i].y * s.R, e = k.x - k.ax, f = up - k.ay; if (!touch[i] || m > lim * 2 || dot(e, e) > (.09f + .25f * lazy) * ease || dot(f, f) > (.12f + .25f * lazy) * ease) { k.still = 0; k.ax = k.x; k.ay = up; } else { k.still += dt * ease; if (k.still > .35f) { k.st = 1; k.v = k.w = V(0, 0, 0); } }
            { vec3 g = k.x - k.bx; if (dot(g, g) > 2.25f) { k.bx = k.x; k.bt = 0; } else if ((k.bt += dt * hurry) > 1.5f && touch[i]) { k.st = 1; k.v = k.w = V(0, 0, 0); k.bt = 0; } }   /* rattling on the spot is not going anywhere either */
            { vec3 g = k.x - k.cx; if (dot(g, g) > sq(2 * s.R + 8)) { k.cx = k.x; k.ct = 0; } else if ((k.ct += dt) > 4 && touch[i] && m < 300 && k.st == 0) { k.st = 1; k.v = k.w = V(0, 0, 0); k.ct = 0; } }   /* nor is rolling about in one hollow for four seconds */
        }
        for (int i = 0; i < jobs; i++) for (int j : wake[i]) if (b[j].st == 1) { b[j].st = 0; b[j].still = 0; }
        old.clear(); size_t at = 0; for (const Pair& p : pairs) { Old o; o.key = key(p); o.n = p.m.n; o.c = p.m.c; float top = 0, vn = 0; for (int c = 0; c < p.m.c; c++) { const Con& q = con[at++]; o.pa[c] = q.ra; o.jn[c] = q.jn; o.jt[c] = q.t * q.jt + q.u * q.ju; top = tmax(top, q.top); vn = tmin(vn, q.vn0); } if (top > 0) old.push_back(o); if (top > 0 && vn < -70 && hits.size() < 400 && b[act[p.a]].slow < .3f) {   /* what only creeps in a pile does not knock */ Hit z = { b[act[p.a]].x, -vn, b[act[p.a]].kind, p.fix ? -1 : (int)b[p.tag].kind }; hits.push_back(z); } }
        tSolve += now() - t1;
    }
    std::vector<M34> rots; std::vector<u8> touch;
    static float sq(float x) { return x * x; }
    static void MBframe(vec3 d, vec3& u, vec3& w) { u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)); w = cross(d, u); }
};
