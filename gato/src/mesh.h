// mesh.h - turned and sawn toy shapes, and the solid world the cat walks on: every shape also leaves simple triangles for collision.
#pragma once
#include "base.h"

struct WV { vec3 p, n; u32 c; u8 mat, seed, a, b; };   // 32 bytes
// what a surface is made of; the number after WOOD is the direction of the grain
enum { WOOD_Y, WOOD_X, WOOD_Z, GLOSS, LAWN, ROAD, GLASS, LEAF, WATER, SLAB };
struct Tri { vec3 a, b, c, n; };
struct P2 { float r, y; };

struct Builder {
    std::vector<WV> v; std::vector<u32> ix; std::vector<Tri> tri; M34 M = mI(); std::vector<M34> st; bool solid = true; u8 mat = WOOD_Y, seed = 1; int seedN = 1;
    void push(const M34& m) { st.push_back(M); M = M * m; } void pop() { M = st.back(); st.pop_back(); }
    void next() { seed = (u8)(++seedN * 37 % 251); }
    u32 vert(vec3 p, vec3 n, u32 c) { WV w; w.p = mpt(M, p); w.n = norm(mdir(M, n)); w.c = c; w.mat = mat; w.seed = seed; vec3 g = norm(mat == WOOD_X ? M.x : mat == WOOD_Z ? M.z : M.y); float q = 1 / (fabsf(g.x) + fabsf(g.y) + fabsf(g.z)); float ox = g.x * q, oy = g.y * q; if (g.z < 0) { float t = (1 - fabsf(oy)) * (ox < 0 ? -1 : 1); oy = (1 - fabsf(ox)) * (oy < 0 ? -1 : 1); ox = t; } w.a = (u8)((ox + 1) * 127.5f + .5f); w.b = (u8)((oy + 1) * 127.5f + .5f); v.push_back(w); return (u32)v.size() - 1; }
    void face(u32 a, u32 b, u32 c) { ix.push_back(a); ix.push_back(b); ix.push_back(c); }
    void wall(vec3 a, vec3 b, vec3 c) { if (!solid) return; Tri t = { mpt(M, a), mpt(M, b), mpt(M, c), V(0, 1, 0) }; vec3 n = cross(t.b - t.a, t.c - t.a); if (len(n) < 1e-9f) return; t.n = norm(n); tri.push_back(t); }
    void solidBox(vec3 c, vec3 s) {
        vec3 h = s * .5f; auto q = [&](vec3 o, vec3 u, vec3 w) { wall(c + o - u - w, c + o + u - w, c + o + u + w); wall(c + o - u - w, c + o + u + w, c + o - u + w); }; const vec3 X = V(h.x, 0, 0), Y = V(0, h.y, 0), Z = V(0, 0, h.z);
        q(X, Y, Z); q(-X, Z, Y); q(Y, Z, X); q(-Y, X, Z); q(Z, X, Y); q(-Z, Y, X);
    }
    // a box with rounded edges, c is its middle
    void box(vec3 c, vec3 s, u32 col, float rad = .03f, int m = -1) {
        u8 keep = mat; if (m >= 0) mat = (u8)m; next(); const float h[3] = { s.x / 2, s.y / 2, s.z / 2 }; float lo = tmin(h[0], tmin(h[1], h[2])); float r = tmin(rad, lo * .9f); const int K = rad > .045f && lo > .06f ? 6 : 4;
        for (int d = 0; d < 3; d++) { int u = (d + 1) % 3, w = (d + 2) % 3; for (int sg = -1; sg <= 1; sg += 2) { u32 base = (u32)v.size();
            auto at = [&](float a, int i) { return K == 6 ? (i == 0 ? -a : i == 1 ? -a + r * .42f : i == 2 ? -a + r : i == 3 ? a - r : i == 4 ? a - r * .42f : a) : (i == 0 ? -a : i == 1 ? -a + r : i == 2 ? a - r : a); };
            for (int i = 0; i < K; i++) for (int j = 0; j < K; j++) { float p[3], q[3]; p[d] = sg * h[d]; p[u] = at(h[u], i); p[w] = at(h[w], j); vec3 n; for (int k = 0; k < 3; k++) q[k] = clampf(p[k], -(h[k] - r), h[k] - r); n = norm(V(p[0] - q[0], p[1] - q[1], p[2] - q[2])); vert(c + V(q[0], q[1], q[2]) + n * r, n, col); }
            for (int i = 0; i + 1 < K; i++) for (int j = 0; j + 1 < K; j++) { u32 a = base + i * K + j, b = a + K, e = b + 1, f = a + 1; if (sg > 0) { face(a, b, e); face(a, e, f); } else { face(a, e, b); face(a, f, e); } } } }
        solidBox(c, s); mat = keep;
    }
    // turned on a lathe: radius and height from bottom to top; sharp corners stay sharp
    void lathe(const std::vector<P2>& P, u32 col, int n = 24, int m = -1) {
        u8 keep = mat; if (m >= 0) mat = (u8)m; next(); int k = (int)P.size(); std::vector<vec3> sn(k); for (int i = 0; i + 1 < k; i++) sn[i] = norm(V(P[i + 1].y - P[i].y, P[i].r - P[i + 1].r, 0));
        for (int i = 0; i + 1 < k; i++) { vec3 a = sn[i], b = sn[i]; if (i > 0 && dot(sn[i], sn[i - 1]) > .55f) a = norm(sn[i] + sn[i - 1]); if (i + 2 < k && dot(sn[i], sn[i + 1]) > .55f) b = norm(sn[i] + sn[i + 1]); u32 base = (u32)v.size();
            for (int j = 0; j <= n; j++) { float t = 2 * PI * j / n, cs = cosf(t), s = sinf(t); vert(V(P[i].r * cs, P[i].y, P[i].r * s), V(a.x * cs, a.y, a.x * s), col); vert(V(P[i + 1].r * cs, P[i + 1].y, P[i + 1].r * s), V(b.x * cs, b.y, b.x * s), col); }
            for (int j = 0; j < n; j++) { u32 q = base + j * 2; face(q, q + 1, q + 3); face(q, q + 3, q + 2); } }
        if (solid) { const int N = 9; for (int i = 0; i + 1 < k; i++) for (int j = 0; j < N; j++) { float t = 2 * PI * j / N, t2 = 2 * PI * (j + 1) / N; vec3 a = V(P[i].r * cosf(t), P[i].y, P[i].r * sinf(t)), b = V(P[i].r * cosf(t2), P[i].y, P[i].r * sinf(t2)), c = V(P[i + 1].r * cosf(t2), P[i + 1].y, P[i + 1].r * sinf(t2)), d = V(P[i + 1].r * cosf(t), P[i + 1].y, P[i + 1].r * sinf(t)); wall(a, d, c); wall(a, c, b); } }
        mat = keep;
    }
    void ball(vec3 c, vec3 r, u32 col, int n = 14, int m = -1) {
        u8 keep = mat; if (m >= 0) mat = (u8)m; next(); u32 base = (u32)v.size(); const int w = n * 2;
        for (int i = 0; i <= n; i++) for (int j = 0; j <= w; j++) { float a = PI * i / n, b = 2 * PI * j / w; vec3 d = V(sinf(a) * cosf(b), cosf(a), sinf(a) * sinf(b)); vert(c + V(d.x * r.x, d.y * r.y, d.z * r.z), V(d.x / r.x, d.y / r.y, d.z / r.z), col); }
        for (int i = 0; i < n; i++) for (int j = 0; j < w; j++) { u32 a = base + i * (w + 1) + j, b = a + w + 1; face(a, a + 1, b + 1); face(a, b + 1, b); }
        if (solid) { const int N = 6, W = 10; auto at = [&](int i, int j) { float a = PI * i / N, b = 2 * PI * j / W; return c + V(sinf(a) * cosf(b) * r.x, cosf(a) * r.y, sinf(a) * sinf(b) * r.z); }; for (int i = 0; i < N; i++) for (int j = 0; j < W; j++) { wall(at(i, j), at(i, j + 1), at(i + 1, j + 1)); wall(at(i, j), at(i + 1, j + 1), at(i + 1, j)); } }
        mat = keep;
    }
    void ball(vec3 c, float r, u32 col, int n = 14, int m = -1) { ball(c, V(r, r, r), col, n, m); }
    // a rod through points, getting thinner from r0 to r1
    void tube(const std::vector<vec3>& P, float r0, float r1, u32 col, int n = 8, int m = -1) {
        u8 keep = mat; if (m >= 0) mat = (u8)m; next(); int k = (int)P.size(); u32 base = (u32)v.size(); vec3 up = V(.13f, .21f, .97f);
        for (int i = 0; i < k; i++) { vec3 t = norm(P[tmin(i + 1, k - 1)] - P[tmax(i - 1, 0)]); vec3 a = cross(t, up); if (len(a) < .1f) a = cross(t, V(1, 0, 0)); a = norm(a); up = norm(cross(a, t)); float r = lerpf(r0, r1, i / (float)(k - 1)); for (int j = 0; j <= n; j++) { float q = 2 * PI * j / n; vec3 d = a * cosf(q) + up * sinf(q); vert(P[i] + d * r, d, col); } }
        for (int i = 0; i + 1 < k; i++) for (int j = 0; j < n; j++) { u32 a = base + i * (n + 1) + j, b = a + n + 1; face(a, a + 1, b + 1); face(a, b + 1, b); }
        for (int e = 0; e < 2; e++) { int i = e ? k - 1 : 0; float r = e ? r1 : r0; if (r < .004f) continue; vec3 t = norm(e ? P[k - 1] - P[k - 2] : P[0] - P[1]); u32 c = vert(P[i] + t * r * .35f, t, col); for (int j = 0; j <= n; j++) { u32 o = base + i * (n + 1) + j; WV w = v[o]; w.n = norm(w.n * .6f + norm(mdir(M, t))); v.push_back(w); } for (int j = 0; j < n; j++) face(c, c + 1 + j, c + 2 + j); }
        if (solid) for (int i = 0; i + 1 < k; i++) { vec3 t = norm(P[i + 1] - P[i]), a = cross(t, V(.13f, .21f, .97f)); if (len(a) < .1f) a = cross(t, V(1, 0, 0)); a = norm(a); vec3 b = cross(a, t); float r = lerpf(r0, r1, (i + .5f) / (k - 1)); vec3 q[4] = { a * r, b * r, a * -r, b * -r }; for (int j = 0; j < 4; j++) { vec3 x = q[j], y = q[(j + 1) % 4]; wall(P[i] + x, P[i + 1] + x, P[i + 1] + y); wall(P[i] + x, P[i + 1] + y, P[i] + y); } }
        mat = keep;
    }
    // a convex outline in x and y, sawn out z0 to z1
    void slab(const std::vector<P2>& P, float z0, float z1, u32 col, int m = -1) {
        u8 keep = mat; if (m >= 0) mat = (u8)m; next(); int k = (int)P.size();
        for (int e = 0; e < 2; e++) { float z = e ? z1 : z0; vec3 n = V(0, 0, e ? 1.f : -1.f); u32 b = (u32)v.size(); for (int i = 0; i < k; i++) vert(V(P[i].r, P[i].y, z), n, col); for (int i = 1; i + 1 < k; i++) { if (e) face(b, b + i, b + i + 1); else face(b, b + i + 1, b + i); wall(V(P[0].r, P[0].y, z), V(P[i].r, P[i].y, z), V(P[i + 1].r, P[i + 1].y, z)); } }
        for (int i = 0; i < k; i++) { P2 a = P[i], b = P[(i + 1) % k]; vec3 n = norm(V(b.y - a.y, a.r - b.r, 0)); u32 q = vert(V(a.r, a.y, z0), n, col); vert(V(b.r, b.y, z0), n, col); vert(V(b.r, b.y, z1), n, col); vert(V(a.r, a.y, z1), n, col); face(q, q + 1, q + 2); face(q, q + 2, q + 3); wall(V(a.r, a.y, z0), V(b.r, b.y, z0), V(b.r, b.y, z1)); wall(V(a.r, a.y, z0), V(b.r, b.y, z1), V(a.r, a.y, z1)); }
        mat = keep;
    }
};

// ---- the solid world: triangles in a grid of cells
struct Solid {
    std::vector<Tri> t; static const int N = 128; float S = 1.0f, O = -64.0f, OZ = -76.0f; std::vector<std::vector<u32>> cell; float (*land)(float, float) = 0;
    int cx(float x) const { return (int)clampf((x - O) / S, 0, N - 1); } int cz(float z) const { return (int)clampf((z - OZ) / S, 0, N - 1); }
    void build(std::vector<Tri>& src) { t.swap(src); cell.assign(N * N, std::vector<u32>()); for (u32 i = 0; i < t.size(); i++) { const Tri& q = t[i]; int x0 = cx(tmin(q.a.x, tmin(q.b.x, q.c.x))), x1 = cx(tmax(q.a.x, tmax(q.b.x, q.c.x))), z0 = cz(tmin(q.a.z, tmin(q.b.z, q.c.z))), z1 = cz(tmax(q.a.z, tmax(q.b.z, q.c.z))); for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) cell[z * N + x].push_back(i); } }
    vec3 landN(float x, float z) const { const float e = .15f; return norm(V(land(x - e, z) - land(x + e, z), 2 * e, land(x, z - e) - land(x, z + e))); }
    // the highest thing to stand on under (x, z) that is not above top
    float ground(float x, float z, float top, vec3* n = 0) const {
        float best = land(x, z); bool hit = false; vec3 bn = V(0, 1, 0);
        for (u32 i : cell[cz(z) * N + cx(x)]) { const Tri& q = t[i]; if (fabsf(q.n.y) < .15f) continue; float d1 = (q.b.x - q.a.x) * (z - q.a.z) - (q.b.z - q.a.z) * (x - q.a.x), d2 = (q.c.x - q.b.x) * (z - q.b.z) - (q.c.z - q.b.z) * (x - q.b.x), d3 = (q.a.x - q.c.x) * (z - q.c.z) - (q.a.z - q.c.z) * (x - q.c.x); if (!((d1 >= 0 && d2 >= 0 && d3 >= 0) || (d1 <= 0 && d2 <= 0 && d3 <= 0))) continue; float y = q.a.y - (q.n.x * (x - q.a.x) + q.n.z * (z - q.a.z)) / q.n.y; if (y <= top && y > best) { best = y; bn = q.n.y < 0 ? -q.n : q.n; hit = true; } }
        if (n) *n = hit ? bn : (best <= .01f ? V(0, 1, 0) : landN(x, z)); return best;
    }
    // distance along a ray to the first solid thing, or far
    float ray(vec3 o, vec3 d, float far_, vec3* n = 0) const {
        float best = far_; float x = o.x, z = o.z; int ix = ifloor((x - O) / S), iz = ifloor((z - OZ) / S), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1; float tdx = fabsf(d.x) > 1e-7f ? S / fabsf(d.x) : 1e9f, tdz = fabsf(d.z) > 1e-7f ? S / fabsf(d.z) : 1e9f, tx = fabsf(d.x) > 1e-7f ? ((ix + (sx > 0)) * S + O - x) / d.x : 1e9f, tz = fabsf(d.z) > 1e-7f ? ((iz + (sz > 0)) * S + OZ - z) / d.z : 1e9f, at = 0;
        for (int guard = 0; guard < 300 && at <= best; guard++) { if (ix >= 0 && iz >= 0 && ix < N && iz < N) for (u32 i : cell[iz * N + ix]) { const Tri& q = t[i]; vec3 e1 = q.b - q.a, e2 = q.c - q.a, p = cross(d, e2); float det = dot(e1, p); if (fabsf(det) < 1e-9f) continue; float inv = 1 / det; vec3 s = o - q.a; float u = dot(s, p) * inv; if (u < 0 || u > 1) continue; vec3 r = cross(s, e1); float v = dot(d, r) * inv; if (v < 0 || u + v > 1) continue; float k = dot(e2, r) * inv; if (k > 1e-4f && k < best) { best = k; if (n) *n = dot(q.n, d) > 0 ? -q.n : q.n; } } if (tx < tz) { at = tx; tx += tdx; ix += sx; } else { at = tz; tz += tdz; iz += sz; } }
        if (d.y < 0) { float k = 0; for (int i = 0; i < 48 && k < best; i++) { vec3 p = o + d * k; float h = p.y - land(p.x, p.z); if (h < .004f) { best = k; if (n) *n = V(0, 1, 0); break; } k += tmax(h * .6f, .01f); } } return best;
    }
    static vec3 nearest(vec3 p, const Tri& t) {
        vec3 ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a; float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return t.a; vec3 bp = p - t.b; float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return t.b; float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return t.a + ab * (d1 / (d1 - d3));
        vec3 cp = p - t.c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return t.c; float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return t.a + ac * (d2 / (d2 - d6)); float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6))); float k = 1 / (va + vb + vc); return t.a + ab * (vb * k) + ac * (vc * k);
    }
    // pushes a ball out of everything; returns the summed push. flat: only sideways, and things low enough to step on don't count
    vec3 pushOut(vec3 c, float r, bool flat, float stepY) const {
        vec3 sum = V(0, 0, 0); for (int it = 0; it < 3; it++) { float deep = 1e-4f; vec3 best = V(0, 0, 0); int x0 = cx(c.x - r), x1 = cx(c.x + r), z0 = cz(c.z - r), z1 = cz(c.z + r);
            for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) for (u32 i : cell[z * N + x]) { const Tri& q = t[i]; if (flat && fabsf(q.n.y) > .8f) continue; vec3 n = nearest(c, q); if (flat && tmax(q.a.y, tmax(q.b.y, q.c.y)) < stepY) continue; vec3 d = c - n; float l = len(d); if (l >= r || l < 1e-6f) continue; if (flat) { d.y = 0; float h = len(d); if (h < 1e-5f) continue; float want = sqrtf(tmax(0.0f, r * r - (c.y - n.y) * (c.y - n.y))); if (want - h > deep) { deep = want - h; best = d * ((want - h) / h); } } else if (r - l > deep) { deep = r - l; best = d * ((r - l) / l); } }
            if (deep <= 1e-4f) break; c += best; sum += best; } return sum;
    }
};
