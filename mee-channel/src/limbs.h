// limbs.h - limbs that have been cut off. Every one is a body of its own: it drops, tips over, slides off the trunk and ends up
// lying along the ground, with its twigs and leaves pressed flat under their own weight.
//
// A bough is four weights held apart by fixed distances: butt, tip, and one on either side of the fan of twigs. Four weights in
// one plane can only come to rest with that plane on the ground.
#pragma once
#include "world.h"

struct Bough {
    vec3 p[4], v[4]; float d[6] = {}, L = 1, hw = 0.1f, rb = 0.02f, re = 0.005f, core = 1, T = 0.1f, side = 1, flat = 0; int hits = 0;   // rb, re, core: the bare stick, its radius at both ends and its length. T: how thick the twigs lie. side: which way off the trunk
    static constexpr float MID = 0.55f;
    float rad(float u) const { return lerpf(rb, re, clampf(u / core, 0, 1)); }
};
struct BoughV { float u, s, n; vec3 nr; float uv[2]; u32 c; int b; bool stick; };   // a corner of its shape: along, across, up from the fan
struct Brush { // a handful of limbs that came off together
    int wi = -1, g = 0, G = 1; float t = 0, R = 1; vec3 c = { 0,0,0 }; std::vector<Bough> b; std::vector<BoughV> v; u32 nw = 0; bool rest = false, dirty = true, heard = false; GBuf vb;   // nw: that many corners are wood, the others leaves
    vec3 A = { 0,0,0 }, ax = { 0,1,0 }, lat = { 1,0,0 }; float s0 = 0, s1 = 0; bool beside = false;   // the trunk they came off
};

static inline vec3 unpackN(u32 n) { auto k = [](u32 v) { return (float)(int8_t)(u8)v / 127.0f; }; return V(k(n), k(n >> 8), k(n >> 16)); }
static const int BOUGH_E[6][2] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 2 }, { 1, 3 }, { 2, 3 } };

// one limb out of its corners in tree space (meters, y up the trunk). wood[0..sides*6) is the bare stick. in: how much of it was inside the trunk
static inline void addBough(Brush& q, const std::vector<Vtx>& wood, const std::vector<Vtx>& leaf, int sides, float in, const mat3& m, vec3 o, std::vector<BoughV>& vw, std::vector<BoughV>& vl) {
    auto P = [](const Vtx& x) { return V(x.p[0], x.p[1], x.p[2]); }; if ((int)wood.size() < sides * 6) return; vec3 a = V(0, 0, 0), e = a; for (int i = 0; i < sides; i++) { a += P(wood[i * 6]) * (1.0f / sides); e += P(wood[i * 6 + 5]) * (1.0f / sides); }
    Bough b; float l = len(e - a); if (l < 1e-3f) return; vec3 X = (e - a) * (1 / l), S = cross(X, V(0, 1, 0)); S = len(S) < 0.2f ? norm(cross(X, V(1, 0, 0))) : norm(S); vec3 N = cross(X, S); in = tmin(in, l * 0.5f); a += X * in; b.rb = len(P(wood[0]) - a + X * in); b.re = len(P(wood[5]) - e); b.core = l - in;
    const int id = (int)q.b.size(); float um = b.core, sm = 0; auto put = [&](const Vtx& x, bool stick, std::vector<BoughV>& out) { vec3 r = P(x) - a, n = unpackN(x.n); BoughV w; w.u = dot(r, X); if (w.u < 0) w.u *= stick ? 0.0f : 0.3f; w.s = dot(r, S); w.n = dot(r, N); w.nr = V(dot(n, X), dot(n, S), dot(n, N)); w.uv[0] = x.uv[0]; w.uv[1] = x.uv[1]; w.c = x.c; w.b = id; w.stick = stick; um = tmax(um, w.u); sm = tmax(sm, fabsf(w.s)); out.push_back(w); };
    for (size_t i = 0; i < wood.size(); i++) put(wood[i], (int)i < sides * 6, vw); for (const Vtx& x : leaf) put(x, false, vl);
    const bool turn = dot(cross(P(wood[1]) - P(wood[0]), P(wood[2]) - P(wood[0])), unpackN(wood[0].n)) > 0; for (int i = 1; i + 1 < sides; i++) { /* the fresh cut */ BoughV w[3]; const int k[3] = { 0, turn ? i + 1 : i, turn ? i : i + 1 }; for (int j = 0; j < 3; j++) { vec3 r = P(wood[k[j] * 6]) - a; w[j] = { 0, dot(r, S), dot(r, N), V(-1, 0, 0), { 1, 0 }, mcol(0.88f, 0.72f, 0.48f, M_PLAIN), id, true }; vw.push_back(w[j]); } }
    b.L = um; b.hw = clampf(sm * 0.6f, 0.10f * um, 0.6f * um); b.T = clampf(um * 0.10f, 0.05f, 0.30f); vec3 l4[4] = { a, a + X * um, a + X * (um * Bough::MID) - S * b.hw, a + X * (um * Bough::MID) + S * b.hw }, mid = V(0, 0, 0); for (int i = 0; i < 4; i++) { b.p[i] = o + m * l4[i]; b.v[i] = V(rnd(-0.3f, 0.3f), rnd(-0.2f, 0.1f), rnd(-0.3f, 0.3f)); mid += b.p[i] * 0.25f; }
    for (int i = 0; i < 6; i++) b.d[i] = len(b.p[BOUGH_E[i][0]] - b.p[BOUGH_E[i][1]]); float k = dot(mid - q.A, q.lat); b.side = fabsf(k) < 0.05f ? (rnd() < 0.5f ? -1.0f : 1.0f) : k < 0 ? -1.0f : 1.0f; q.b.push_back(b);
}

// one short step. What starts out inside the ground or the trunk is eased out, not shot out
template<class GF> static inline void stepBough(Bough& b, const Brush& q, const TreeDef& d, float h, GF ground) {
    vec3 was[4]; float gy[4], tr[4]; bool hit[4] = {};
    for (int i = 0; i < 4; i++) {
        was[i] = b.p[i]; vec3 r = b.p[i] - q.A; float s = dot(r, q.ax), l = dot(r, q.lat) * b.side; tr[i] = -1e9f; b.v[i].y -= GRAV * h; b.v[i] = b.v[i] * (1 - 0.5f * h);
        if (q.beside && s > 0 && s < q.s1 - q.s0) { const float rr = radY(d, q.s0 + s); if (l < rr + 0.02f) { if (r.y - q.ax.y * s < rr + 0.02f) tr[i] = tmin(rr + 0.02f, l + 3 * h); else b.v[i] += q.lat * (b.side * 3 * h); } }   // beside or under the trunk it slides out, above it tips over to its side
        b.p[i] += b.v[i] * h; float g = ground(b.p[i].x, b.p[i].z) + (i == 0 ? b.rb : 0.02f); gy[i] = was[i].y >= g - 0.01f ? g : tmin(g, was[i].y + 2.5f * h); }
    for (int it = 0; it < 8; it++) {
        for (int e = 0; e < 6; e++) { vec3 &x = b.p[BOUGH_E[e][0]], &y = b.p[BOUGH_E[e][1]], r = y - x; float l = len(r); if (l < 1e-5f) continue; r = r * ((l - b.d[e]) * 0.5f / l); x += r; y -= r; }
        for (int i = 0; i < 4; i++) { if (tr[i] > -1e8f) { float l = dot(b.p[i] - q.A, q.lat) * b.side; if (l < tr[i]) b.p[i] += q.lat * (b.side * (tr[i] - l)); } if (b.p[i].y < gy[i]) { b.p[i].y = gy[i]; hit[i] = true; } } }
    b.hits = 0; for (int i = 0; i < 4; i++) { b.v[i] = (b.p[i] - was[i]) * (1 / h); if (hit[i]) { b.hits++; float f = 1 - tmin(1.0f, 9 * h); b.v[i].x *= f; b.v[i].z *= f; b.v[i].y = tmin(b.v[i].y, 0.2f); } }
}
// returns true while anything still moves
template<class GF> static inline bool stepBrush(Brush& q, const TreeDef& d, float dt, GF ground, bool& landed) {
    q.t += dt; if (q.rest) return false; const int n = tmax(1, (int)(dt * 240 + 0.5f)); bool still = true; q.c = V(0, 0, 0); landed = false;
    for (Bough& b : q.b) { for (int i = 0; i < n; i++) stepBough(b, q, d, dt / n, ground); landed |= b.hits > 1; float v = 0; for (int i = 0; i < 4; i++) { v = tmax(v, len(b.v[i])); q.c += b.p[i] * (0.25f / q.b.size()); } if (b.hits > 2 || (b.hits > 0 && v < 0.4f && q.t > 0.5f) || q.t > 3.5f) b.flat = approach(b.flat, 1, dt * 2.6f); /* on a hump it may balance on two of its weights; the twigs sag down all the same */ if (b.flat < 1 || (v > 0.12f && q.t < 4.5f)) still = false; }
    q.R = 0.5f; for (Bough& b : q.b) for (int i = 0; i < 4; i++) q.R = tmax(q.R, len(b.p[i] - q.c) + 0.3f); q.rest = still; q.dirty = true; return true;
}
// where all its corners are now, in the world
template<class GF> static inline void brushMesh(const Brush& q, GF ground, Vtx* out) {
    struct F { vec3 ax, S, N, sag; }; std::vector<F> f; for (const Bough& b : q.b) { F k; k.ax = (b.p[1] - b.p[0]) * (1 / b.L); k.S = (b.p[3] - b.p[2]) * (0.5f / b.hw); k.N = norm(cross(k.ax, k.S)); k.sag = (b.p[2] + b.p[3]) * 0.5f - mixv(b.p[0], b.p[1], Bough::MID); f.push_back(k); }
    for (size_t i = 0; i < q.v.size(); i++) {
        const BoughV& w = q.v[i]; const Bough& b = q.b[w.b]; const F& k = f[w.b]; const bool leaf = i >= q.nw; float t = clampf(w.u / b.L, 0, 1), x = w.n / b.T, n = w.stick ? w.n : lerpf(w.n, b.T * x / (1 + fabsf(x)), b.flat); vec3 p = b.p[0] + k.ax * w.u + k.sag * (4 * t * (1 - t)) + k.S * w.s + k.N * n, nr = k.ax * w.nr.x + k.S * w.nr.y + k.N * w.nr.z;
        if (b.flat > 0) { const float sg = k.N.y < 0 ? -1.0f : 1.0f, r = b.rad(w.u), h = w.stick ? r + n * sg : tmin(r, 0.05f) + (n * sg + b.T) * 0.5f + 0.006f; p.y = lerpf(p.y, ground(p.x, p.z) + h, smooth(0, 1, b.flat)); if (leaf) nr = nr * (1 - 0.7f * b.flat) + V(0, 0.7f * b.flat, 0); }
        u32 c = w.c; if (leaf) c = withA(c, 1 - 0.8f * b.flat); /* the wind hardly gets at it down there */ out[i] = vt(p, norm(nr), w.uv[0], w.uv[1], c); }
}
