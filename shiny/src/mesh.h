// mesh.h - everything on the bench is built from these each frame: beveled boxes, turned parts, bent wire, glow and smoke.
#pragma once
#include "render.h"

enum { K_PLAIN, K_WOOD, K_METAL, K_LEATHER, K_LAP, K_SKIN, K_COAL, K_GLOW, K_VELVET, K_RAINBOW, K_METEOR, K_THEME = 35 };
struct Mat { vec3 c; float rough, metal, heat; int kind; };
static inline Mat mat(vec3 c, float rough = .6f, float metal = 0, int kind = K_PLAIN, float heat = 0) { Mat m = { c, rough, metal, heat, kind }; return m; }
static const Mat STEEL = { { .56f, .57f, .58f }, .24f, 1, 0, K_METAL }, DARKSTEEL = { { .20f, .20f, .22f }, .36f, 1, 0, K_METAL }, BRASSM = { { .86f, .62f, .28f }, .26f, 1, 0, K_METAL }, WOODM = { { .34f, .17f, .085f }, .5f, 0, 0, K_WOOD }, GRIP = { { .50f, .25f, .10f }, .42f, 0, 0, K_WOOD }, RUBBER = { { .035f, .035f, .04f }, .6f, 0, 0, K_PLAIN };

struct MB {
    std::vector<Vtx>* o; X3 m; Mat t; std::vector<size_t>* parts = 0;   // parts: where each closed shape begins, if anybody wants to weigh them
    struct End { vec3 a, b; float r; size_t from, to; int line; const char* file; }; std::vector<End>* ends = 0;   // ends: every end of a rod that has to be soldered to something, for the self test. a: the end, b: the way back along the rod. from, to: its own corners. line, file: which code made it
    void joins(vec3 a, vec3 b, float r0, float r1, size_t from, int line = __builtin_LINE(), const char* file = __builtin_FILE()) { if (!ends) return; a = m.pt(a); b = m.pt(b); if (r0 > r1 * .5f) ends->push_back({ a, b, r0, from, o->size(), line, file }); if (r1 > r0 * .5f) ends->push_back({ b, a, r1, from, o->size(), line, file }); }   // an end that runs to a point is meant to stand free
    void part() { if (parts) parts->push_back(o->size()); }
    void at(const X3& x) { m = x; } void use(const Mat& q) { t = q; }
    static u8 un(float f) { return (u8)(clampf(f, 0, 1) * 255 + .5f); }
    Vtx mk(vec3 p, vec3 n, float u, float v) const { return raw(m.pt(p), norm(m.dir(n)), t.c, t.rough, t.metal, t.heat, t.kind, u, v); }
    static Vtx raw(vec3 w, vec3 d, vec3 c, float rough, float metal, float heat, int kind, float u, float v) {
        Vtx q; q.x = w.x; q.y = w.y; q.z = w.z; q.n[0] = (i16)(d.x * 32767); q.n[1] = (i16)(d.y * 32767); q.n[2] = (i16)(d.z * 32767); q.n[3] = 0; q.c[0] = un(sqrtf(tmax(c.x, 0.f))); q.c[1] = un(sqrtf(tmax(c.y, 0.f))); q.c[2] = un(sqrtf(tmax(c.z, 0.f))); q.c[3] = 255;
        q.m[0] = un(rough); q.m[1] = un(metal); q.m[2] = un(heat); q.m[3] = (u8)kind; q.u = u; q.v = v; return q; }
    void tri(const Vtx& a, const Vtx& b, const Vtx& c) { o->push_back(a); o->push_back(b); o->push_back(c); }
    void quad(const Vtx& a, const Vtx& b, const Vtx& c, const Vtx& d) { tri(a, b, c); tri(a, c, d); }
    void face(vec3 a, vec3 b, vec3 c, vec3 d, vec3 from) { vec3 n = norm(cross(b - a, d - a)); if (dot(n, (a + c) * .5f - from) < 0) n = n * -1.f; float w = len(b - a), h = len(d - a); quad(mk(a, n, 0, 0), mk(b, n, w, 0), mk(c, n, w, h), mk(d, n, 0, h)); }
    void box(vec3 c, vec3 h, float b = .02f) {   // beveled, so edges catch the light
        part(); b = tmin(b, tmin(h.x, tmin(h.y, h.z)) * .9f); auto P = [&](int ax, float sx, float sy, float sz) { return c + V(sx * (h.x - (ax == 0 ? 0 : b)), sy * (h.y - (ax == 1 ? 0 : b)), sz * (h.z - (ax == 2 ? 0 : b))); };
        for (int s = -1; s <= 1; s += 2) { float q = (float)s; face(P(0, q, -1, -1), P(0, q, -1, 1), P(0, q, 1, 1), P(0, q, 1, -1), c); face(P(1, -1, q, 1), P(1, 1, q, 1), P(1, 1, q, -1), P(1, -1, q, -1), c); face(P(2, -1, -1, q), P(2, 1, -1, q), P(2, 1, 1, q), P(2, -1, 1, q), c); }
        for (int s = -1; s <= 1; s += 2) for (int r = -1; r <= 1; r += 2) { float a = (float)s, d = (float)r; face(P(0, a, d, -1), P(0, a, d, 1), P(1, a, d, 1), P(1, a, d, -1), c); face(P(0, a, -1, d), P(0, a, 1, d), P(2, a, 1, d), P(2, a, -1, d), c); face(P(1, -1, a, d), P(1, 1, a, d), P(2, 1, a, d), P(2, -1, a, d), c); }
        for (int k = 0; k < 8; k++) { float a = k & 1 ? 1.f : -1.f, d = k & 2 ? 1.f : -1.f, e = k & 4 ? 1.f : -1.f; vec3 n = norm(V(a, d, e)); tri(mk(P(0, a, d, e), n, 0, 0), mk(P(1, a, d, e), n, 0, 0), mk(P(2, a, d, e), n, 0, 0)); }
    }
    void lathe(const vec2* p, int n, int seg = 32, bool smoothY = false) {   // profile (radius, y) spun round the y axis
        part(); for (int i = 0; i + 1 < n; i++) { vec2 a = p[i], b = p[i + 1]; auto NN = [&](int j) { int j0 = tmax(j, 0), j1 = tmin(j + 1, n - 1); return V2(p[j1].y - p[j0].y, -(p[j1].x - p[j0].x)); }; vec2 na = NN(i), nb = na; if (smoothY) { vec2 q = NN(tmax(i - 1, 0)), r = NN(tmin(i + 1, n - 2)); nb = V2(na.x + r.x, na.y + r.y); na = V2(na.x + q.x, na.y + q.y); }
            for (int k = 0; k < seg; k++) { float t0 = k * TAU / seg, t1 = (k + 1) * TAU / seg; auto Q = [&](vec2 r, vec2 nn, float th) { return mk(V(cosf(th) * r.x, r.y, sinf(th) * r.x), V(cosf(th) * nn.x, nn.y, sinf(th) * nn.x), th * .5f, r.y); }; quad(Q(a, na, t0), Q(a, na, t1), Q(b, nb, t1), Q(b, nb, t0)); } }
    }
    void cyl(float r, float y0, float y1, int seg = 28, float b = .015f) { b = tmin(b, r * .5f); vec2 p[6] = { V2(0, y0), V2(r - b, y0), V2(r, y0 + b), V2(r, y1 - b), V2(r - b, y1), V2(0, y1) }; lathe(p, 6, seg); }
    void sphere(vec3 c, float r, int seg = 14) { part(); X3 k = m; m.p = m.pt(c); int nr = seg / 2; for (int i = 0; i < nr; i++) for (int j = 0; j < seg; j++) { auto Q = [&](int a, int b) { float th = a * PI / nr, ph = b * TAU / seg; vec3 n = V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); return mk(n * r, n, ph, th); }; quad(Q(i, j), Q(i, j + 1), Q(i + 1, j + 1), Q(i + 1, j)); } m = k; }
    void tube(const vec3* p, int n, const float* r, int seg = 10, bool caps = true) {   // bent wire with a radius per point
        part(); const bool ring = !caps && n > 3 && len(p[0] - p[n - 1]) < 1e-4f; auto dir = [&](int i) { return ring && (i == 0 || i == n - 1) ? norm(p[1] - p[n - 2]) : norm(p[tmin(i + 1, n - 1)] - p[tmax(i - 1, 0)]); };
        std::vector<vec3> A(n), B(n); vec3 d0 = dir(0); vec3 a = norm(cross(d0, fabsf(d0.y) > .8f ? V(1, 0, 0) : V(0, 1, 0))); for (int i = 0; i < n; i++) { vec3 d = dir(i); a = norm(a - d * dot(a, d)); A[i] = a; }
        const float turn = ring ? atan2f(dot(d0, cross(A[n - 1], A[0])), dot(A[n - 1], A[0])) : 0;   // a closed loop comes back turned a little: share that out, so its end meets its beginning
        for (int i = 0; i < n; i++) { const float t = turn * i / (n - 1); B[i] = cross(dir(i), A[i]); if (ring) { const vec3 u = A[i], v = B[i]; A[i] = u * cosf(t) + v * sinf(t); B[i] = v * cosf(t) - u * sinf(t); } } float l = 0;
        for (int i = 0; i + 1 < n; i++) { float l1 = l + len(p[i + 1] - p[i]); for (int k = 0; k < seg; k++) { auto Q = [&](int j, int kk, float ll) { float t0 = kk * TAU / seg; vec3 nn = A[j] * cosf(t0) + B[j] * sinf(t0); return mk(p[j] + nn * r[j], nn, ll, t0 * .1f); }; quad(Q(i, k, l), Q(i, k + 1, l), Q(i + 1, k + 1, l1), Q(i + 1, k, l1)); } l = l1; }
        if (caps) { for (int e = 0; e < 2; e++) { int j = e ? n - 1 : 0; vec3 d = norm(e ? p[n - 1] - p[n - 2] : p[0] - p[1]); for (int k = 0; k < seg; k++) { auto Q = [&](int kk) { float t0 = kk * TAU / seg; return mk(p[j] + (A[j] * cosf(t0) + B[j] * sinf(t0)) * r[j], d, 0, 0); }; tri(mk(p[j], d, 0, 0), Q(k), Q(k + 1)); } } sphere(p[0], r[0], 8); sphere(p[n - 1], r[n - 1], 8); }   // the flat ends hide in the round ones, but a weight can only be worked out for a closed surface
    }
    void rod(vec3 a, vec3 b, float r0, float r1, int seg = 12, bool caps = true, int line = __builtin_LINE(), const char* file = __builtin_FILE()) { vec3 p[2] = { a, b }; float r[2] = { r0, r1 }; const size_t from = o->size(); tube(p, 2, r, seg, caps); joins(a, b, r0, r1, from, line, file); }
    void torus(vec3 c, vec3 ax, float R, float r, int seg = 40) { vec3 u = norm(cross(ax, fabsf(ax.y) > .8f ? V(1, 0, 0) : V(0, 1, 0))), v = cross(ax, u); std::vector<vec3> p(seg + 1); std::vector<float> q(seg + 1, r); for (int i = 0; i <= seg; i++) { float t0 = i * TAU / seg; p[i] = c + u * (cosf(t0) * R) + v * (sinf(t0) * R); } tube(p.data(), seg + 1, q.data(), 8, false); }
};
// light and smoke: billboards facing the camera
struct FX {
    std::vector<Vtx>* o; vec3 r, u, f;
    void quad(vec3 c, vec3 a, vec3 b, vec3 col, float al, float bright, float cover, int kind) { Vtx q[4]; static const float S[4][2] = { {-1,-1},{1,-1},{1,1},{-1,1} }; for (int i = 0; i < 4; i++) { q[i] = MB::raw(c + a * S[i][0] + b * S[i][1], V(0, 1, 0), col, bright, cover, 0, kind, S[i][0], S[i][1]); q[i].c[3] = MB::un(al); } o->push_back(q[0]); o->push_back(q[1]); o->push_back(q[2]); o->push_back(q[0]); o->push_back(q[2]); o->push_back(q[3]); }
    void puff(vec3 c, float sz, vec3 col, float al, float bright = 0, float cover = 0) { quad(c, r * sz, u * sz, col, al, bright, cover, 0); }
    void beam(vec3 a, vec3 b, float w, vec3 col, float al, float bright) { vec3 d = b - a, s = norm(cross(d, f)) * w; quad((a + b) * .5f, d * .5f, s, col, al, bright, 0, 1); }
};
