// figures.h - procedural Crazy Bones style figures.
// Each figure is a handful of crude mesh parts (ellipsoids, rounded boxes, tapered bent tubes) plus a detailed signed
// distance field: the same parts, smooth-unioned, with eye sockets, grooves, teeth, warts, scales, wrinkles etc.
// The detail never becomes geometry. Every mesh part gets its own region of the figure's 128x128 texture, and each
// texel is baked from the detailed SDF: the part's surface point is projected onto the detailed surface, then
// ambient occlusion, curvature (convex edges light, crevices dark) and a soft key light are baked into one grey value,
// quantized to 16 levels with an ordered dither. The plastic colour is applied later, so the texture is pure
// shadow and highlight, like light falling on a one-colour moulded figure.
#pragma once
#include "engine.h"
#include <thread>
#include <atomic>

enum { PR_ELL, PR_TUBE, PR_PAT };
enum { M_ADD, M_SUB };
enum { PAT_BUMPS, PAT_SCALES, PAT_STRIPES, PAT_RINGS, PAT_WRINKLE, PAT_FUR, PAT_SPIRAL, PAT_CRACKS, PAT_GRAIN, PAT_RIBS };
enum { EYE_DOME, EYE_BIG, EYE_HOLE, EYE_SOCKET, EYE_SLIT, EYE_HAPPY, EYE_WINK, EYE_SLEEPY, EYE_ANGRY };

struct Prim {
    int type = PR_ELL;
    V3 c = { 0, 0, 0 }, ax = { 1, 0, 0 }, ay = { 0, 1, 0 }, az = { 0, 0, 1 }, r = { 1, 1, 1 }; float sq = 1, taper = 0;   // ellipsoid / rounded box
    V3 a = { 0, 0, 0 }, m = { 0, 0, 0 }, b = { 0, 0, 0 }; float r0 = 0.1f, r1 = 0.1f;                               // tube (quadratic bezier a-m-b)
    int pat = 0, cnt = 8; V3 dir = { 0, 1, 0 }; float sc = 0.1f, amp = 0.01f, rad = 1;                               // pattern
    static const int K = 8; V3 tp[K + 1]; float tlen[K + 1]; float L = 0; V3 pn = { 0, 0, 1 };                      // derived
    V3 bc = { 0, 0, 0 }; float br = 1;
};
struct Op { Prim p; int mode = M_ADD; float k = 0.05f; bool mesh = false; float dens = 1; int tx = 0, ty = 0, tw = 0, th = 0, segU = 8, segV = 6; };
struct FV { V3 p, n; float u, v; };
struct Figure { const char* name = ""; const char* blurb = ""; std::vector<Op> ops, pats; std::vector<FV> tris; float sdf(V3 p) const; };

static V3 bez(V3 a, V3 m, V3 b, float t) { float s = 1 - t; return a * (s * s) + m * (2 * s * t) + b * (t * t); }
static float tubeR0(const Prim& P) { return std::max(P.r0, 0.004f); }
static float tubeR1(const Prim& P) { return std::max(P.r1, 0.004f); }

static void derive(Prim& P) {
    if (P.type == PR_ELL) {
        P.bc = P.c; float mx = std::max(P.r.x, std::max(P.r.y, P.r.z));
        P.br = (P.sq < 1 ? len(P.r) : mx) * (1 + fabsf(P.taper)) + 0.01f;
    } else if (P.type == PR_TUBE) {
        for (int i = 0; i <= Prim::K; i++) P.tp[i] = bez(P.a, P.m, P.b, (float)i / Prim::K);
        P.tlen[0] = 0; for (int i = 1; i <= Prim::K; i++) P.tlen[i] = P.tlen[i - 1] + len(P.tp[i] - P.tp[i - 1]); P.L = P.tlen[Prim::K];
        V3 pn = cross(P.m - P.a, P.b - P.a);
        if (len(pn) < 1e-5f) { V3 d = norm(P.b - P.a); pn = cross(d, fabsf(d.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0)); }
        P.pn = norm(pn);
        V3 c = { 0, 0, 0 }; for (int i = 0; i <= Prim::K; i++) c = c + P.tp[i]; c = c * (1.0f / (Prim::K + 1));
        float mr = 0; for (int i = 0; i <= Prim::K; i++) mr = std::max(mr, len(P.tp[i] - c));
        P.bc = c; P.br = mr + std::max(tubeR0(P), tubeR1(P)) + 0.01f;
    } else { P.bc = P.c; P.br = P.rad; }
}

static float sdPrim(const Prim& P, V3 p) {
    if (P.type == PR_ELL) {
        V3 d = p - P.c; V3 q = { dot(d, P.ax), dot(d, P.ay), dot(d, P.az) };
        if (P.taper != 0) { float f = std::max(0.2f, 1 + P.taper * q.y / P.r.y); q.x /= f; q.z /= f; }
        V3 r = P.r;
        if (P.sq >= 0.99f) {
            float k0 = len(v3(q.x / r.x, q.y / r.y, q.z / r.z)), k1 = len(v3(q.x / (r.x * r.x), q.y / (r.y * r.y), q.z / (r.z * r.z)));
            return k1 > 1e-7f ? k0 * (k0 - 1) / k1 : -std::min(r.x, std::min(r.y, r.z));
        }
        float rr = std::min(r.x, std::min(r.y, r.z)) * std::max(P.sq, 0.06f);
        V3 qq = { fabsf(q.x) - (r.x - rr), fabsf(q.y) - (r.y - rr), fabsf(q.z) - (r.z - rr) };
        return len(v3(std::max(qq.x, 0.f), std::max(qq.y, 0.f), std::max(qq.z, 0.f))) + std::min(std::max(qq.x, std::max(qq.y, qq.z)), 0.f) - rr;
    }
    float best = 1e9f, ra = tubeR0(P), rb = tubeR1(P);
    for (int i = 0; i < Prim::K; i++) {
        V3 a = P.tp[i], ba = P.tp[i + 1] - a; float h = clampf(dot(p - a, ba) / std::max(dot(ba, ba), 1e-9f), 0, 1);
        float d = len(p - a - ba * h) - lerpf(ra, rb, (i + h) / Prim::K); best = std::min(best, d);
    }
    return best;
}

// ---- noise for the surface patterns
static float vnoise3(V3 p) {
    int xi = (int)floorf(p.x), yi = (int)floorf(p.y), zi = (int)floorf(p.z); float fx = p.x - xi, fy = p.y - yi, fz = p.z - zi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    auto h = [&](int a, int b, int c) { return hashf(xi + a, yi + b, zi + c); };
    float x00 = lerpf(h(0, 0, 0), h(1, 0, 0), fx), x10 = lerpf(h(0, 1, 0), h(1, 1, 0), fx), x01 = lerpf(h(0, 0, 1), h(1, 0, 1), fx), x11 = lerpf(h(0, 1, 1), h(1, 1, 1), fx);
    return lerpf(lerpf(x00, x10, fy), lerpf(x01, x11, fy), fz);
}
static void cell3(V3 p, float& f1, float& f2) {
    int xi = (int)floorf(p.x), yi = (int)floorf(p.y), zi = (int)floorf(p.z); f1 = f2 = 9;
    for (int dz = -1; dz <= 1; dz++) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int cx = xi + dx, cy = yi + dy, cz = zi + dz;
        V3 f = { cx + 0.1f + 0.8f * hashf(cx, cy, cz), cy + 0.1f + 0.8f * hashf(cx + 917, cy, cz), cz + 0.1f + 0.8f * hashf(cx, cy + 917, cz) };
        float d = len(p - f); if (d < f1) { f2 = f1; f1 = d; } else if (d < f2) f2 = d;
    }
}
static void perp(V3 d, V3& e1, V3& e2) { e1 = norm(cross(d, fabsf(d.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0))); e2 = cross(d, e1); }

static float patDisp(const Prim& P, V3 p) {
    float dist = len(p - P.c); if (dist >= P.rad) return 0;
    float w = 1 - smooth01(P.rad * 0.6f, P.rad, dist);
    V3 q = p * (1.0f / P.sc); float f = 0;
    switch (P.pat) {
    case PAT_BUMPS: { float f1, f2; cell3(q, f1, f2); f = 1 - smooth01(0.0f, 0.42f, f1); } break;
    case PAT_SCALES: { float f1, f2; cell3(q, f1, f2); f = 1 - smooth01(0.0f, 0.13f, f2 - f1); } break;
    case PAT_CRACKS: { V3 wq = q + v3(vnoise3(q * 1.7f), vnoise3(q * 1.7f + v3(4, 1, 7)), vnoise3(q * 1.7f + v3(2, 9, 3))) * 0.5f; float f1, f2; cell3(wq, f1, f2); f = 1 - smooth01(0.0f, 0.06f, f2 - f1); } break;
    case PAT_STRIPES: { float t = dot(q, P.dir); t -= floorf(t); f = smooth01(0.55f, 0.95f, fabsf(t - 0.5f) * 2); } break;
    case PAT_RINGS: { V3 v = p - P.c; float a = dot(v, P.dir); float rr = len(v - P.dir * a) / P.sc; rr -= floorf(rr); f = smooth01(0.55f, 0.95f, fabsf(rr - 0.5f) * 2); } break;
    case PAT_WRINKLE: { float n = vnoise3(q) * 2 - 1 + 0.5f * (vnoise3(q * 2.03f + v3(5.2f, 1.3f, 7.7f)) * 2 - 1); f = 1 - smooth01(0.0f, 0.13f, fabsf(n)); } break;
    case PAT_FUR: { V3 qq = q - P.dir * (dot(q, P.dir) * 0.85f); float n = vnoise3(qq * 1.6f) * 2 - 1; f = 1 - smooth01(0.0f, 0.22f, fabsf(n)); } break;
    case PAT_SPIRAL: case PAT_RIBS: {
        V3 v = p - P.c, e1, e2; perp(P.dir, e1, e2); float ang = atan2f(dot(v, e2), dot(v, e1)) / (2 * PI);
        float t = P.pat == PAT_SPIRAL ? dot(v, P.dir) / P.sc + ang * P.cnt : ang * P.cnt; t -= floorf(t);
        f = smooth01(0.5f, 0.95f, fabsf(t - 0.5f) * 2);
    } break;
    case PAT_GRAIN: f = vnoise3(q) - 0.5f; break;
    }
    return P.amp * f * w;
}

static float smin(float a, float b, float k) { if (k <= 0) return std::min(a, b); float h = std::max(k - fabsf(a - b), 0.0f) / k; return std::min(a, b) - h * h * k * 0.25f; }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }

float Figure::sdf(V3 p) const {
    float d = 1e9f;
    for (const Op& o : ops) {
        float bd = len(p - o.p.bc) - o.p.br;
        if (o.mode == M_ADD) { if (bd > d + o.k) continue; d = smin(d, sdPrim(o.p, p), o.k); }
        else { if (bd > o.k - d) continue; d = smax(d, -sdPrim(o.p, p), o.k); }
    }
    if (d < 0.3f) for (const Op& o : pats) d += patDisp(o.p, p);
    return d;
}

// ---- mesh part surfaces (u around, v bottom->top / start->end)
static V3 surfPoint(const Prim& P, float u, float v) {
    float th = u * 2 * PI;
    if (P.type == PR_ELL) {
        float ph = (v - 0.5f) * PI;
        V3 dl = norm(v3(P.r.x * cosf(ph) * sinf(th), P.r.y * sinf(ph), P.r.z * cosf(ph) * cosf(th)));
        V3 d = P.ax * dl.x + P.ay * dl.y + P.az * dl.z; float lo = 0, hi = P.br * 1.3f + 0.05f;
        for (int i = 0; i < 24; i++) { float mid = (lo + hi) * 0.5f; if (sdPrim(P, P.c + d * mid) < 0) lo = mid; else hi = mid; }
        return P.c + d * ((lo + hi) * 0.5f);
    }
    const int K = Prim::K; float r0 = tubeR0(P), r1 = tubeR1(P), L = P.L;
    float s = -r0 + v * (L + r0 + r1); V3 C, T; float rad;
    if (s <= 0) { T = norm(P.tp[1] - P.tp[0]); C = P.tp[0] + T * s; float qq = s / r0; rad = r0 * sqrtf(std::max(0.0f, 1 - qq * qq)); }
    else if (s >= L) { T = norm(P.tp[K] - P.tp[K - 1]); C = P.tp[K] + T * (s - L); float qq = (s - L) / r1; rad = r1 * sqrtf(std::max(0.0f, 1 - qq * qq)); }
    else {
        int i = 0; while (i < K - 1 && P.tlen[i + 1] < s) i++;
        float sl = P.tlen[i + 1] - P.tlen[i], h = sl > 1e-7f ? clampf((s - P.tlen[i]) / sl, 0, 1) : 0;
        C = lerp3(P.tp[i], P.tp[i + 1], h); T = norm(P.tp[i + 1] - P.tp[i]); rad = lerpf(r0, r1, (i + h) / K);
    }
    V3 e2 = norm(cross(T, P.pn)), e1 = cross(e2, T);
    return C + (e2 * cosf(th) + e1 * sinf(th)) * rad;
}
static V3 primNormal(const Prim& P, V3 p) {
    const float e = 0.002f;
    return norm(v3(sdPrim(P, p + v3(e, 0, 0)) - sdPrim(P, p - v3(e, 0, 0)), sdPrim(P, p + v3(0, e, 0)) - sdPrim(P, p - v3(0, e, 0)), sdPrim(P, p + v3(0, 0, e)) - sdPrim(P, p - v3(0, 0, e))));
}

// ---------------------------------------------------------------- the builder the 50 recipes use
static void eulerAxes(V3 rotDeg, V3& ax, V3& ay, V3& az) {
    float p = rotDeg.x * PI / 180, y = rotDeg.y * PI / 180, r = rotDeg.z * PI / 180;
    auto R = [&](V3 v) {
        V3 a = { v.x * cosf(r) - v.y * sinf(r), v.x * sinf(r) + v.y * cosf(r), v.z };      // roll about z
        V3 b = { a.x, a.y * cosf(p) - a.z * sinf(p), a.y * sinf(p) + a.z * cosf(p) };      // pitch about x (+ tips top forward)
        return V3{ b.x * cosf(y) + b.z * sinf(y), b.y, -b.x * sinf(y) + b.z * cosf(y) };   // yaw about y (+ turns front to +x)
    };
    ax = R(v3(1, 0, 0)); ay = R(v3(0, 1, 0)); az = R(v3(0, 0, 1));
}
static void fwdAxes(V3 f, V3& ax, V3& ay, V3& az) {
    az = norm(f); V3 up = fabsf(az.y) > 0.95f ? v3(0, 0, -1) : v3(0, 1, 0);
    ax = norm(cross(up, az)); ay = cross(az, ax);
}
static void mirrorPrim(Prim& P) {
    P.c.x = -P.c.x; P.ax.x = -P.ax.x; P.ay.x = -P.ay.x; P.az.x = -P.az.x; P.a.x = -P.a.x; P.m.x = -P.m.x; P.b.x = -P.b.x; P.dir.x = -P.dir.x;
}

struct FB {
    std::vector<Op> ops;
    V3 hc = { 0, 1, 0 }, hr = { 0.8f, 0.8f, 0.8f }; float htaper = 0;
    float hR() const { return (hr.x + hr.z) * 0.5f; }

    Op& push(const Prim& p, int mode, float k, bool mesh) { Op o; o.p = p; o.mode = mode; o.k = k; o.mesh = mesh; derive(o.p); ops.push_back(o); return ops.back(); }
    static Prim E(V3 c, V3 r, V3 rot, float sq, float taper) { Prim p; p.type = PR_ELL; p.c = c; p.r = r; p.sq = sq; p.taper = taper; eulerAxes(rot, p.ax, p.ay, p.az); return p; }
    static Prim EN(V3 c, V3 r, V3 n, float sq) { Prim p; p.type = PR_ELL; p.c = c; p.r = r; p.sq = sq; fwdAxes(n, p.ax, p.ay, p.az); return p; }
    static Prim T(V3 a, V3 m, V3 b, float r0, float r1) { Prim p; p.type = PR_TUBE; p.a = a; p.m = m; p.b = b; p.r0 = r0; p.r1 = r1; return p; }

    // mesh parts
    void ell(V3 c, V3 r, V3 rot = { 0, 0, 0 }, float k = 0.06f, float sq = 1, float taper = 0) { push(E(c, r, rot, sq, taper), M_ADD, k, true); }
    void ellN(V3 c, V3 r, V3 n, float k = 0.03f, float sq = 1) { push(EN(c, r, n, sq), M_ADD, k, true); }
    void tube(V3 a, V3 m, V3 b, float r0, float r1, float k = 0.05f) { push(T(a, m, b, r0, r1), M_ADD, k, true); }
    void stick(V3 a, V3 b, float r0, float r1, float k = 0.05f) { tube(a, (a + b) * 0.5f, b, r0, r1, k); }
    // detail only (lives in the texture)
    void cut(V3 c, V3 r, V3 rot = { 0, 0, 0 }, float k = 0.02f, float sq = 1) { push(E(c, r, rot, sq, 0), M_SUB, k, false); }
    void cutN(V3 c, V3 r, V3 n, float k = 0.02f, float sq = 1) { push(EN(c, r, n, sq), M_SUB, k, false); }
    void bump(V3 c, V3 r, V3 rot = { 0, 0, 0 }, float k = 0.02f, float sq = 1) { push(E(c, r, rot, sq, 0), M_ADD, k, false); }
    void bumpN(V3 c, V3 r, V3 n, float k = 0.02f, float sq = 1) { push(EN(c, r, n, sq), M_ADD, k, false); }
    void groove(V3 a, V3 m, V3 b, float r, float k = 0.012f) { push(T(a, m, b, r, r), M_SUB, k, false); }
    void ridge(V3 a, V3 m, V3 b, float r, float k = 0.02f) { push(T(a, m, b, r, r), M_ADD, k, false); }
    void pat(int type, V3 c, float rad, float sc, float amp, V3 dir = { 0, 1, 0 }, int cnt = 8) {
        Prim p; p.type = PR_PAT; p.pat = type; p.c = c; p.rad = rad; p.sc = sc; p.amp = amp; p.dir = norm(dir); p.cnt = cnt; Op& o = push(p, M_ADD, 0, false); o.dens = -1;   // dens -1 marks a pattern
    }
    template <class F> void sym(F fn) { size_t s = ops.size(); fn(); size_t e = ops.size(); for (size_t i = s; i < e; i++) { Op o = ops[i]; mirrorPrim(o.p); derive(o.p); ops.push_back(o); } }

    // points on the head (yaw: 0 = front, + toward +x; el: + up; degrees)
    V3 hlocal(float yaw, float el) const {
        float y = yaw * PI / 180, e = el * PI / 180; V3 l = { hr.x * cosf(e) * sinf(y), hr.y * sinf(e), hr.z * cosf(e) * cosf(y) };
        float f = std::max(0.2f, 1 + htaper * l.y / hr.y); l.x *= f; l.z *= f; return l;
    }
    V3 hn(float yaw, float el) const { V3 a = hlocal(yaw - 0.5f, el), b = hlocal(yaw + 0.5f, el), c = hlocal(yaw, el - 0.5f), d = hlocal(yaw, el + 0.5f); V3 n = norm(cross(b - a, d - c)); return n; }
    V3 hp(float yaw, float el, float out = 0) const { return hc + hlocal(yaw, el) + hn(yaw, el) * out; }
    V3 tangentUp(float yaw, float el) const { V3 n = hn(yaw, el); return norm(v3(0, 1, 0) - n * n.y); }

    void head(V3 c, V3 r, float sq = 1, float taper = 0, float k = 0.06f) { hc = c; hr = r; htaper = taper; ell(c, r, { 0, 0, 0 }, k, sq, taper); ops.back().dens = 1.35f; }
    // a curve along the head surface, made of short straight tubes (cut in or added on)
    void arc(float y1, float e1, float y2, float e2, float bulge, float r, bool cutIn, float out = 0, float k = 0.012f, int n = 6) {
        V3 prev = hp(y1, e1, out);
        for (int i = 1; i <= n; i++) {
            float t = (float)i / n; V3 p = hp(lerpf(y1, y2, t), lerpf(e1, e2, t) + bulge * 4 * t * (1 - t), out);
            push(T(prev, (prev + p) * 0.5f, p, r, r), cutIn ? M_SUB : M_ADD, k, false); prev = p;
        }
    }
    void eye(float yaw, float el, float r, int st, float out = 0) {
        V3 n = hn(yaw, el), p = hp(yaw, el, out); float rd = r / hR() * 57.3f;
        switch (st) {
        case EYE_DOME: ellN(p - n * (r * 0.35f), { r, r, r * 0.8f }, n, 0.02f); cutN(p + n * (r * 0.62f), v3(r, r, r) * 0.3f, n, 0.01f); break;
        case EYE_BIG:
            ellN(p - n * (r * 0.3f), { r, r * 1.1f, r * 0.75f }, n, 0.02f);
            cutN(p + n * (r * 1.12f), v3(r, r, r) * 0.7f, n, 0.01f); bumpN(p + n * (r * 0.4f), v3(r, r, r) * 0.2f, n, 0.01f); break;
        case EYE_HOLE:
            cutN(p, { r, r * 0.85f, r * 0.7f }, n, 0.03f); bumpN(p - n * (r * 0.45f), v3(r, r, r) * 0.56f, n, 0.02f);
            cutN(p + n * (r * 0.24f), v3(r, r, r) * 0.18f, n, 0.01f); break;
        case EYE_SOCKET: cutN(p + n * (r * 0.1f), { r, r * 1.05f, r * 0.95f }, n, 0.05f); break;
        case EYE_SLIT: arc(yaw - rd, el + rd * 0.12f, yaw + rd, el - rd * 0.12f, 0, r * 0.16f, true, out, 0.012f, 4);
                       arc(yaw - rd * 1.1f, el + rd * 0.45f, yaw + rd * 1.1f, el + rd * 0.3f, rd * 0.1f, r * 0.22f, false, out, 0.03f, 4); break;
        case EYE_HAPPY: arc(yaw - rd, el - rd * 0.25f, yaw + rd, el - rd * 0.25f, rd * 0.7f, r * 0.15f, true, out, 0.012f, 5); break;
        case EYE_WINK: arc(yaw - rd, el, yaw + rd, el, -rd * 0.25f, r * 0.14f, true, out, 0.012f, 4); break;
        case EYE_SLEEPY: {
            ellN(p - n * (r * 0.35f), { r, r, r * 0.8f }, n, 0.02f); V3 up = tangentUp(yaw, el);
            bumpN(p - n * (r * 0.32f) + up * (r * 0.3f), { r * 1.08f, r * 0.72f, r * 0.86f }, n, 0.015f);
            cutN(p + n * (r * 0.6f) - up * (r * 0.35f), v3(r, r, r) * 0.22f, n, 0.01f);
        } break;
        case EYE_ANGRY:
            ellN(p - n * (r * 0.35f), { r, r, r * 0.8f }, n, 0.02f); cutN(p + n * (r * 0.62f), v3(r, r, r) * 0.3f, n, 0.01f);
            arc(yaw + rd * 1.2f, el + rd * 1.35f, yaw - rd * 1.1f, el + rd * 0.55f, 0, r * 0.3f, false, r * 0.25f, 0.04f, 4); break;
        }
    }
    void mouth(float el, float halfYaw, float curve, float r = 0.035f) {   // a line cut in; curve > 0 smiles
        arc(-halfYaw, el + curve, halfYaw, el + curve, -curve, r, true, 0, 0.012f, 8);
        V3 a = hp(-halfYaw, el + curve), b = hp(halfYaw, el + curve); cut(a, v3(r, r, r) * 1.6f); cut(b, v3(r, r, r) * 1.6f);
    }
    void mouthOpen(float el, float halfYaw, float halfH, float depth, float yaw = 0) {
        V3 p = hp(yaw, el), n = hn(yaw, el);
        float w = hr.x * sinf(halfYaw * PI / 180) * 1.05f, h = hr.y * sinf(halfH * PI / 180) * 1.05f;
        cutN(p + n * (depth * 0.15f), { w, h, depth }, n, 0.03f);
    }
    void teeth(float el, float halfYaw, int count, float size, float out, float yaw0 = 0) {
        for (int i = 0; i < count; i++) {
            float yw = yaw0 + lerpf(-halfYaw, halfYaw, (i + 0.5f) / count); V3 n = hn(yw, el);
            bumpN(hp(yw, el, out), { size * 0.85f, size * 1.15f, size * 0.7f }, n, 0.006f, 0.45f);
        }
    }
    void nostrils(V3 c, float spacing, float r, V3 n) { V3 s = norm(cross(v3(0, 1, 0), n)); cutN(c + s * spacing, v3(r, r * 0.8f, r * 1.3f), n, 0.01f); cutN(c - s * spacing, v3(r, r * 0.8f, r * 1.3f), n, 0.01f); }
    void foot(float x, float z, float r, int toes = 3) {
        V3 c = { x, r * 0.55f, z }; ell(c, { r * 0.85f, r * 0.55f, r * 1.2f }, { 0, x * 25, 0 }, 0.05f);
        float hx = x / hr.x, hz = z / hr.z, qq = 1 - hx * hx - hz * hz, hb = qq > 0 ? hc.y - hr.y * sqrtf(qq) : hc.y;   // head underside above the foot
        if (hb > r * 0.9f) stick(v3(x, r * 0.6f, z - r * 0.25f), v3(x * 0.9f, hb + r * 0.6f, z * 0.6f - r * 0.2f), r * 0.42f, r * 0.42f, 0.06f);
        for (int i = 0; i < toes - 1; i++) { float t = (i + 1.0f) / toes - 0.5f; V3 f = c + v3(t * r * 1.5f, r * 0.15f, r * 1.05f);
            groove(f + v3(0, r * 0.3f, -r * 0.25f), f + v3(0, r * 0.1f, r * 0.05f), f + v3(0, -r * 0.35f, r * 0.12f), r * 0.07f); }
    }
};

// ---------------------------------------------------------------- the 50 figures
typedef void (*Recipe)(FB& f);
struct FigDef { const char* name; const char* blurb; Recipe fn; };
static const V3 UP = { 0, 1, 0 };

static const FigDef FIGS[] = {
{ "GRINBO", "ALL TEETH, NO THOUGHTS", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.82f, 0.72f, 0.72f });
    f.sym([&] { f.eye(25, 24, 0.17f, EYE_DOME); f.foot(0.36f, 0.12f, 0.22f); f.bump(f.hp(42, -8, -0.05f), { 0.17f, 0.13f, 0.12f }); });
    f.mouthOpen(-14, 48, 11, 0.2f); f.teeth(-6.5f, 40, 9, 0.065f, -0.03f); f.teeth(-22, 34, 8, 0.06f, -0.035f);
    f.arc(-52, -4, 52, -4, -14, 0.03f, false, 0.0f, 0.03f, 8);
} },
{ "SNAGGLE", "ONE TOOTH, ZERO REGRETS", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.72f, 0.8f, 0.7f }, 1, -0.3f);
    f.eye(24, 26, 0.21f, EYE_BIG); f.eye(-26, 22, 0.15f, EYE_SLIT);
    f.ellN(f.hp(0, -28, -0.15f), { 0.55f, 0.22f, 0.32f }, f.hn(0, -28), 0.08f);
    f.mouth(-14, 34, -4, 0.04f);
    f.tube(f.hp(14, -20, -0.05f), f.hp(15, -10, 0.1f), f.hp(17, 2, 0.17f), 0.07f, 0.025f, 0.02f);
    f.sym([&] { f.ellN(f.hp(78, 15, -0.05f), { 0.14f, 0.2f, 0.08f }, f.hn(78, 15)); f.foot(0.3f, 0.1f, 0.2f, 2); });
    f.pat(PAT_WRINKLE, f.hp(0, 50), 0.6f, 0.25f, 0.025f);
} },
{ "HORNET", "BUTTS HEADS FOR FUN", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.75f, 0.7f, 0.7f });
    f.sym([&] {
        V3 hb = f.hp(40, 42, -0.12f); f.tube(hb, hb + v3(0.45f, 0.2f, 0.0f), hb + v3(0.4f, 0.75f, 0.1f), 0.17f, 0.01f, 0.06f);
        f.pat(PAT_RINGS, hb, 0.5f, 0.07f, 0.012f, norm(v3(0.6f, 0.4f, 0)));
        f.eye(22, 18, 0.15f, EYE_ANGRY); f.foot(0.34f, 0.1f, 0.21f);
    });
    f.mouth(-20, 30, -8, 0.045f); f.nostrils(f.hp(0, 0, 0.02f), 0.09f, 0.035f, f.hn(0, 0));
    f.bumpN(f.hp(0, 3, -0.04f), { 0.16f, 0.12f, 0.12f }, f.hn(0, 3), 0.04f);
} },
{ "CYCLOPOP", "SEES HALF AS MUCH, TWICE AS HARD", [](FB& f) {
    f.head({ 0, 1.05f, 0 }, { 0.66f, 0.88f, 0.66f });
    f.eye(0, 22, 0.38f, EYE_BIG);
    f.stick(f.hp(0, 85, -0.1f), f.hp(0, 85, 0.45f) + v3(0, 0, -0.1f), 0.16f, 0.02f, 0.05f);
    f.mouthOpen(-30, 16, 9, 0.22f); f.teeth(-23, 10, 2, 0.06f, -0.03f);
    f.sym([&] { f.foot(0.3f, 0.12f, 0.2f); f.stick(f.hp(85, -15, -0.1f), f.hp(85, -15, 0.25f) + v3(0, -0.25f, 0.1f), 0.08f, 0.07f, 0.04f); });
} },
{ "BLOBBLE", "LEFT IN THE SUN TOO LONG", [](FB& f) {
    f.head({ 0, 0.8f, 0 }, { 0.85f, 0.75f, 0.8f }, 1, -0.45f);
    f.sym([&] {
        f.eye(24, 18, 0.16f, EYE_SLEEPY);
        f.stick(f.hp(55, -10, -0.1f), f.hp(62, -40, 0.05f), 0.11f, 0.08f, 0.08f);
        f.bump(f.hp(62, -42, 0.04f), { 0.1f, 0.12f, 0.1f }, { 0, 0, 0 }, 0.05f);
    });
    f.stick(f.hp(-10, -20, -0.1f), f.hp(-12, -45, 0.06f), 0.09f, 0.07f, 0.08f);
    f.arc(-30, -12, 30, -12, 0, 0.035f, true, 0, 0.012f, 8);
    f.arc(-30, -12, 0, -16, 0, 0.02f, false, 0.02f, 0.02f, 4);
    f.pat(PAT_BUMPS, f.hc, 1.4f, 0.22f, -0.02f);
} },
{ "SPIKO", "DO NOT PET", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.75f, 0.72f, 0.72f });
    for (int i = 0; i < 5; i++) { float e = 30 + i * 30.0f; V3 b = f.hp(0, e, -0.1f), n = f.hn(0, e); f.stick(b, b + n * (0.55f - fabsf(i - 2.0f) * 0.08f) + v3(0, 0.1f, 0), 0.16f, 0.01f, 0.05f); }
    f.sym([&] { f.eye(25, 16, 0.18f, EYE_HOLE); f.foot(0.34f, 0.1f, 0.2f); });
    f.mouthOpen(-22, 32, 7, 0.12f); f.teeth(-17.5f, 28, 8, 0.055f, -0.02f); f.teeth(-26.5f, 26, 7, 0.055f, -0.02f);
} },
{ "PINCHA", "WAVES HELLO WITH SCISSORS", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.68f, 0.66f, 0.64f });
    f.sym([&] {
        V3 s = f.hp(80, -10, -0.15f), e = s + v3(0.45f, 0.55f, 0.15f);
        f.tube(s, s + v3(0.35f, 0.05f, 0.1f), e, 0.1f, 0.08f, 0.04f);
        f.ell(e + v3(0.06f, 0.22f, 0.04f), { 0.13f, 0.26f, 0.13f }, { 0, 0, -18 }, 0.04f);
        f.ell(e + v3(0.2f, 0.18f, 0.04f), { 0.09f, 0.2f, 0.1f }, { 0, 0, -35 }, 0.03f);
        f.pat(PAT_BUMPS, e + v3(0.1f, 0.2f, 0), 0.35f, 0.07f, -0.008f);
        f.eye(22, 22, 0.16f, EYE_DOME); f.foot(0.3f, 0.1f, 0.18f);
    });
    f.mouth(-18, 20, 6, 0.035f); f.pat(PAT_SCALES, f.hc, 1.0f, 0.18f, 0.012f);
} },
{ "NOGGIN", "PUT TOGETHER ON A TUESDAY", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.72f, 0.82f, 0.68f }, 0.28f);
    f.groove(f.hp(-45, 45), f.hp(0, 52, 0.02f), f.hp(45, 45), 0.025f);
    for (int i = 0; i < 6; i++) { float y = -35 + i * 14.0f; f.groove(f.hp(y, 40), f.hp(y, 47), f.hp(y, 54), 0.018f); }
    f.sym([&] {
        f.stick(f.hp(88, -15, -0.1f), f.hp(88, -15, 0.25f), 0.08f, 0.08f, 0.02f);
        f.eye(24, 15, 0.15f, EYE_HOLE); f.foot(0.32f, 0.1f, 0.2f, 2);
    });
    f.ell(f.hp(0, 92, -0.06f), { 0.66f, 0.1f, 0.62f }, { 0, 0, 0 }, 0.02f, 0.35f);
    f.pat(PAT_FUR, f.hp(0, 92), 0.6f, 0.1f, 0.02f, { 1, 0, 0 });
    f.mouth(-22, 28, 0, 0.04f); f.groove(f.hp(-6, -16), f.hp(-6, -22), f.hp(-6, -28), 0.015f);
    f.groove(f.hp(6, -16), f.hp(6, -22), f.hp(6, -28), 0.015f);
} },
{ "TUSKER", "SNORTS WHEN HE LAUGHS", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.88f, 0.66f, 0.72f });
    V3 sn = f.hp(0, -8, -0.08f); f.ellN(sn, { 0.32f, 0.22f, 0.22f }, v3(0, 0.1f, 1));
    f.nostrils(sn + v3(0, 0, 0.21f), 0.1f, 0.05f, v3(0, 0, 1));
    f.sym([&] {
        V3 b = f.hp(28, -32, -0.05f); f.tube(b, b + v3(0.12f, 0.08f, 0.18f), b + v3(0.18f, 0.48f, 0.15f), 0.075f, 0.01f, 0.03f);
        f.eye(32, 22, 0.12f, EYE_DOME);
        f.ellN(f.hp(70, 38, -0.04f), { 0.24f, 0.16f, 0.06f }, f.hn(70, 38) + v3(0, 0.6f, 0)); f.foot(0.38f, 0.08f, 0.21f, 2);
    });
    f.mouth(-32, 25, 5, 0.035f); f.pat(PAT_WRINKLE, f.hc, 1.3f, 0.3f, 0.02f);
} },
{ "BUGSY", "TUNES IN TO RADIO GNAT", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.68f, 0.62f, 0.66f });
    f.sym([&] {
        V3 b = f.hp(20, 60, -0.05f); V3 t = b + v3(0.35f, 0.65f, 0.1f);
        f.tube(b, b + v3(0.0f, 0.45f, 0.1f), t, 0.04f, 0.03f, 0.03f); f.ell(t, { 0.09f, 0.09f, 0.09f }, { 0, 0, 0 }, 0.02f);
        f.eye(36, 14, 0.26f, EYE_BIG);
        V3 m = f.hp(14, -30, -0.03f); f.tube(m, m + v3(0.08f, -0.1f, 0.12f), m + v3(-0.04f, -0.18f, 0.2f), 0.06f, 0.015f, 0.02f);
        f.foot(0.28f, 0.08f, 0.17f, 2);
    });
    f.pat(PAT_STRIPES, f.hc, 1.3f, 0.22f, 0.02f, { 0, 0.4f, -1 });
    f.mouth(-20, 12, -3, 0.03f);
} },
{ "SKULLY", "ALREADY DIED OF LAUGHTER", [](FB& f) {
    f.head({ 0, 1.1f, 0 }, { 0.7f, 0.72f, 0.72f });
    f.ell({ 0, 0.42f, 0.18f }, { 0.48f, 0.3f, 0.42f }, { 0, 0, 0 }, 0.12f, 0.6f);
    f.sym([&] { f.eye(28, 8, 0.24f, EYE_SOCKET); f.bump(f.hp(55, 25, -0.06f), { 0.2f, 0.12f, 0.14f }); });
    f.cutN(f.hp(0, -14), { 0.07f, 0.12f, 0.12f }, f.hn(0, -14), 0.02f);
    f.cut({ 0, 0.46f, 0.6f }, { 0.36f, 0.03f, 0.2f }, { 0, 0, 0 }, 0.01f);
    for (int i = -3; i <= 3; i++) { float x = i * 0.09f; f.groove(v3(x, 0.6f, 0.58f), v3(x, 0.46f, 0.6f), v3(x, 0.32f, 0.55f), 0.014f); }
    f.pat(PAT_CRACKS, f.hp(25, 60), 0.5f, 0.3f, 0.03f);
} },
{ "GULP", "ATE THE LAST ONE", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.82f, 0.8f, 0.78f });
    f.mouthOpen(2, 50, 26, 0.45f);
    f.tube({ 0, 0.68f, 0.45f }, { 0, 0.62f, 0.98f }, { 0.05f, 0.3f, 1.02f }, 0.15f, 0.12f, 0.03f);
    f.groove({ 0, 0.8f, 0.6f }, { 0, 0.75f, 0.95f }, { 0.04f, 0.38f, 1.12f }, 0.02f);
    f.teeth(24, 40, 6, 0.07f, -0.06f);
    f.sym([&] { f.eye(18, 52, 0.12f, EYE_DOME, 0.02f); f.foot(0.38f, 0.1f, 0.2f); });
} },
{ "PUFFLE", "HOLDS ITS BREATH FOREVER", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.82f, 0.8f, 0.8f });
    V3 lp = f.hp(0, -12, -0.05f); f.ellN(lp, { 0.16f, 0.13f, 0.16f }, v3(0, 0, 1)); f.cutN(lp + v3(0, 0, 0.16f), { 0.07f, 0.05f, 0.1f }, v3(0, 0, 1), 0.02f);
    f.sym([&] {
        f.eye(40, 15, 0.15f, EYE_DOME);
        f.ellN(f.hp(90, 0, -0.03f), { 0.28f, 0.2f, 0.05f }, v3(1, 0, 0.3f), 0.03f);
    });
    f.pat(PAT_BUMPS, f.hc, 1.4f, 0.16f, -0.03f);
    f.stick({ 0, 0.45f, -0.6f }, { 0, 0.42f, -1.0f }, 0.1f, 0.2f, 0.06f);
} },
{ "WIZZLE", "KNOWS ONE SPELL (BADLY)", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.62f, 0.62f, 0.62f });
    f.ell(f.hp(0, 52, -0.02f), { 0.85f, 0.07f, 0.8f }, { -6, 0, 0 }, 0.04f);
    V3 hb = f.hp(0, 64, -0.05f); f.tube(hb, hb + v3(0.05f, 0.65f, -0.15f), hb + v3(-0.35f, 0.75f, -0.4f), 0.5f, 0.03f, 0.05f);
    f.pat(PAT_WRINKLE, hb + v3(0, 0.4f, 0), 0.7f, 0.3f, 0.02f);
    V3 bd = f.hp(0, -38, -0.15f); f.ell(bd + v3(0, -0.12f, 0.05f), { 0.46f, 0.42f, 0.3f }, { -15, 0, 0 }, 0.08f, 1, -0.5f);
    f.pat(PAT_FUR, bd + v3(0, -0.2f, 0.2f), 0.6f, 0.07f, 0.025f, { 0, 1, 0.3f });
    f.ellN(f.hp(0, 2, -0.06f), { 0.12f, 0.15f, 0.16f }, v3(0, -0.3f, 1));
    f.sym([&] { f.eye(26, 18, 0.12f, EYE_SLIT); f.foot(0.26f, 0.05f, 0.17f, 2); });
} },
{ "KNUCKLES", "TELL HIM HE'S SHORT. GO ON.", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.68f, 0.68f, 0.64f });
    f.sym([&] {
        V3 s = f.hp(85, -20, -0.15f), h = s + v3(0.32f, 0.35f, 0.22f);
        f.stick(s, h, 0.12f, 0.1f, 0.05f);
        f.ell(h + v3(0.05f, 0.12f, 0.05f), { 0.2f, 0.2f, 0.22f }, { 0, -20, 0 }, 0.04f, 0.45f);
        for (int i = 0; i < 3; i++) { V3 k = h + v3(0.05f, 0.12f, 0.05f) + v3(0.0f, 0.12f - i * 0.1f, 0.2f); f.groove(k + v3(-0.15f, 0.0f, -0.02f), k, k + v3(0.15f, 0.0f, -0.08f), 0.015f); }
        f.eye(22, 16, 0.14f, EYE_ANGRY); f.foot(0.32f, 0.1f, 0.2f);
    });
    f.mouthOpen(-24, 26, 6, 0.1f); f.teeth(-20, 22, 7, 0.05f, -0.02f); f.teeth(-28, 20, 6, 0.05f, -0.02f);
    f.cut(f.hp(0, 60, 0.05f), { 0.5f, 0.05f, 0.3f }, { 20, 0, 0 }, 0.03f);
} },
{ "DIGGA", "HAS NEVER SEEN THE SKY", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.72f, 0.66f, 0.7f });
    V3 s = f.hp(0, -5, -0.1f); f.tube(s, s + v3(0, 0.0f, 0.25f), s + v3(0, -0.05f, 0.45f), 0.2f, 0.12f, 0.06f);
    f.ell(s + v3(0, -0.02f, 0.55f), { 0.1f, 0.09f, 0.09f }, { 0, 0, 0 }, 0.02f);
    f.nostrils(s + v3(0, -0.04f, 0.64f), 0.04f, 0.025f, v3(0, 0, 1));
    f.sym([&] {
        f.eye(24, 18, 0.12f, EYE_SLIT);
        V3 p = f.hp(50, -45, -0.05f); f.ell(p + v3(0.1f, -0.1f, 0.2f), { 0.24f, 0.07f, 0.22f }, { 15, 20, 0 }, 0.04f);
        for (int i = 0; i < 3; i++) f.groove(p + v3(0.0f + i * 0.1f, -0.08f, 0.15f), p + v3(0.02f + i * 0.1f, -0.1f, 0.3f), p + v3(0.03f + i * 0.11f, -0.16f, 0.42f), 0.015f);
    });
    f.pat(PAT_FUR, f.hp(0, 60), 0.8f, 0.14f, 0.01f, { 0, 1, 0 });
} },
{ "FANGO", "ONLY DRINKS TOMATO JUICE", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.66f, 0.72f, 0.64f });
    f.ell(f.hp(0, 40, -0.2f), { 0.7f, 0.5f, 0.66f }, { -10, 0, 0 }, 0.05f);
    f.sym([&] { f.arc(48, 34, 0, 16, 4, 0.05f, false, 0.06f, 0.03f, 5); });
    f.sym([&] {
        V3 b = f.hp(80, 30, -0.1f); f.tube(b, b + v3(0.2f, 0.1f, -0.02f), b + v3(0.42f, 0.48f, -0.1f), 0.17f, 0.01f, 0.05f);
        f.eye(24, 12, 0.13f, EYE_ANGRY);
        V3 t = f.hp(14, -24, -0.02f); f.stick(t, t + v3(0, -0.2f, 0.05f), 0.04f, 0.006f, 0.02f);
        f.foot(0.3f, 0.08f, 0.18f, 2);
    });
    f.mouth(-22, 26, 4, 0.04f);
} },
{ "GOBBO", "STOLE YOUR LEFT SOCK", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.66f, 0.62f, 0.66f });
    f.sym([&] {
        V3 b = f.hp(88, 10, -0.1f); f.tube(b, b + v3(0.35f, 0.08f, -0.05f), b + v3(0.7f, 0.3f, -0.15f), 0.18f, 0.01f, 0.05f);
        f.groove(b + v3(0.1f, 0.0f, 0.05f), b + v3(0.35f, 0.08f, 0.04f), b + v3(0.6f, 0.25f, -0.06f), 0.03f);
        f.eye(24, 18, 0.15f, EYE_DOME); f.foot(0.3f, 0.08f, 0.2f);
    });
    V3 n = f.hp(0, 5, -0.05f); f.tube(n, n + v3(0, 0.05f, 0.3f), n + v3(0, -0.22f, 0.32f), 0.11f, 0.04f, 0.03f);
    f.mouth(-24, 40, 12, 0.04f); f.teeth(-22, 26, 6, 0.045f, -0.02f);
    f.pat(PAT_WRINKLE, f.hp(0, 45), 0.5f, 0.2f, 0.02f);
} },
{ "ROCKO", "HARD HEADED, LITERALLY", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.78f, 0.75f, 0.72f }, 0.55f);
    f.bump(f.hp(40, 50, -0.12f), { 0.3f, 0.25f, 0.28f }, { 10, 20, 0 }, 0.08f, 0.5f);
    f.bump(f.hp(-50, -20, -0.12f), { 0.28f, 0.3f, 0.25f }, { 0, 0, 30 }, 0.08f, 0.5f);
    f.ridge(f.hp(-40, 30, 0.02f), f.hp(0, 30, 0.08f), f.hp(40, 30, 0.02f), 0.09f, 0.05f);
    f.sym([&] { f.eye(20, 18, 0.11f, EYE_HOLE); f.foot(0.34f, 0.08f, 0.22f, 2); });
    f.mouth(-22, 22, -2, 0.035f);
    f.pat(PAT_CRACKS, f.hc, 1.4f, 0.4f, 0.014f); f.pat(PAT_BUMPS, f.hc, 1.4f, 0.16f, 0.006f);
} },
{ "SQUIDGE", "EIGHT ARMS, NO HUGS", [](FB& f) {
    f.head({ 0, 1.15f, 0 }, { 0.6f, 0.75f, 0.6f });
    for (int i = 0; i < 5; i++) {
        float a = (i / 5.0f) * 2 * PI + 0.3f; V3 d = v3(sinf(a), 0, cosf(a));
        V3 s = f.hc + d * 0.3f + v3(0, -0.55f, 0); V3 e = s + d * 0.55f + v3(0, -0.5f, 0);
        f.tube(s, s + d * 0.15f + v3(0, -0.5f, 0), e + v3(0, 0.25f, 0), 0.13f, 0.03f, 0.05f);
        f.pat(PAT_BUMPS, e, 0.3f, 0.06f, 0.012f);
    }
    f.sym([&] { f.eye(22, 4, 0.19f, EYE_BIG); });
    f.ellN(f.hp(0, -25, -0.02f), { 0.07f, 0.06f, 0.08f }, f.hn(0, -25)); f.cutN(f.hp(0, -25, 0.06f), { 0.03f, 0.03f, 0.05f }, f.hn(0, -25));
    f.pat(PAT_BUMPS, f.hp(0, 60), 0.6f, 0.14f, -0.015f);
} },
{ "BUCKY", "CHEWED THROUGH THE BOX", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.76f, 0.72f, 0.72f });
    V3 m = f.hp(0, -22, -0.04f), n = f.hn(0, -22);
    f.sym([&] {
        f.ellN(m + v3(0.065f, -0.1f, 0.03f), { 0.06f, 0.11f, 0.04f }, n, 0.01f, 0.3f);
        f.bump(f.hp(30, -12, -0.08f), { 0.2f, 0.17f, 0.15f });
        f.eye(24, 20, 0.14f, EYE_DOME);
        f.ellN(f.hp(55, 60, -0.03f), { 0.14f, 0.14f, 0.06f }, f.hn(55, 60)); f.cutN(f.hp(55, 60, 0.05f), { 0.08f, 0.08f, 0.04f }, f.hn(55, 60));
        for (int i = 0; i < 3; i++) f.cut(f.hp(28 + i * 5.0f, -10 - i * 2.0f, 0.01f), v3(0.02f, 0.02f, 0.02f));
        f.foot(0.32f, 0.1f, 0.2f);
    });
    f.ellN(f.hp(0, -6, -0.05f), { 0.11f, 0.08f, 0.08f }, f.hn(0, -6)); f.mouth(-18, 14, 4, 0.03f);
    f.ell({ 0, 0.2f, -0.75f }, { 0.32f, 0.08f, 0.42f }, { -20, 0, 0 }, 0.05f);
    f.pat(PAT_SCALES, { 0, 0.2f, -0.8f }, 0.45f, 0.07f, 0.012f);
} },
{ "HELMO", "SAFETY THIRD", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.66f, 0.66f, 0.66f });
    f.ell(f.hp(0, 40, -0.25f) + v3(0, 0, -0.05f), { 0.78f, 0.55f, 0.78f }, { -8, 0, 0 }, 0.02f);
    f.ell(f.hp(0, 32, 0.08f), { 0.55f, 0.05f, 0.2f }, { -10, 0, 0 }, 0.02f, 0.5f);
    f.tube(f.hp(0, 40, 0.15f), f.hp(0, 80, 0.2f), f.hp(0, 120, 0.12f), 0.07f, 0.06f, 0.03f);
    for (int i = 0; i < 6; i++) { float y = -70 + i * 28.0f; if (fabsf(y) < 20) continue; f.bump(f.hp(y, 22, 0.22f), v3(0.035f, 0.035f, 0.035f), { 0, 0, 0 }, 0.01f); }
    f.groove(f.hp(-80, 24, 0.22f), f.hp(0, 15, 0.22f), f.hp(80, 24, 0.22f), 0.02f);
    f.sym([&] { f.eye(18, 10, 0.14f, EYE_DOME); f.foot(0.3f, 0.08f, 0.2f); });
    f.mouth(-28, 18, 6, 0.035f);
} },
{ "CONEY", "BRAIN FREEZE, PERMANENT", [](FB& f) {
    f.tube({ 0, 1.0f, 0 }, { 0, 0.55f, 0 }, { 0, 0.05f, 0 }, 0.42f, 0.04f, 0.03f);
    f.pat(PAT_STRIPES, { 0, 0.5f, 0 }, 0.7f, 0.13f, 0.025f, { 1, 0.6f, 0 }); f.pat(PAT_STRIPES, { 0, 0.5f, 0 }, 0.7f, 0.13f, 0.025f, { -1, 0.6f, 0 });
    f.head({ 0, 1.3f, 0 }, { 0.6f, 0.52f, 0.6f });
    for (int i = 0; i < 7; i++) { float a = i * 0.9f; V3 d = v3(sinf(a), 0, cosf(a)); f.ell(f.hc + d * 0.5f + v3(0, -0.28f, 0), { 0.18f, 0.16f + (i % 3) * 0.05f, 0.18f }, { 0, a * 57, 0 }, 0.12f); }
    f.ell(f.hp(0, 88, -0.02f), { 0.12f, 0.12f, 0.12f }, { 0, 0, 0 }, 0.04f);
    f.sym([&] { f.eye(22, 20, 0.12f, EYE_HAPPY); });
    f.mouthOpen(-5, 18, 9, 0.12f); f.pat(PAT_BUMPS, f.hp(0, 70), 0.5f, 0.1f, -0.012f);
} },
{ "BOLT-9", "BEEP. BOOP. RUDE.", [](FB& f) {
    f.head({ 0, 1.05f, 0 }, { 0.7f, 0.62f, 0.6f }, 0.2f);
    f.ell({ 0, 0.3f, 0 }, { 0.42f, 0.3f, 0.36f }, { 0, 0, 0 }, 0.04f, 0.3f);
    f.stick(f.hp(0, 90, -0.05f), f.hp(0, 90, 0.4f), 0.03f, 0.03f, 0.02f); f.ell(f.hp(0, 90, 0.45f), { 0.08f, 0.08f, 0.08f }, { 0, 0, 0 }, 0.01f);
    f.sym([&] {
        f.eye(24, 15, 0.15f, EYE_HOLE);
        f.stick(f.hp(88, 0, -0.05f), f.hp(88, 0, 0.15f), 0.12f, 0.12f, 0.01f);
        f.cut(f.hp(88, 0, 0.17f), { 0.02f, 0.1f, 0.1f }, { 0, 0, 0 }, 0.005f, 0.2f);
        f.bump(f.hp(45, 40, 0.0f), v3(0.03f, 0.03f, 0.03f), { 0, 0, 0 }, 0.005f); f.bump(f.hp(45, -40, 0.0f), v3(0.03f, 0.03f, 0.03f), { 0, 0, 0 }, 0.005f);
        f.stick({ 0.25f, 0.2f, 0.05f }, { 0.25f, -0.02f, 0.05f }, 0.1f, 0.12f, 0.02f);
    });
    f.cutN(f.hp(0, -24), { 0.3f, 0.09f, 0.06f }, f.hn(0, -24), 0.01f, 0.25f);
    for (int i = -3; i <= 3; i++) f.ridge(f.hp(i * 8.0f, -18, -0.05f), f.hp(i * 8.0f, -24, -0.03f), f.hp(i * 8.0f, -30, -0.05f), 0.015f, 0.005f);
} },
{ "TRUMPO", "NEVER FORGETS YOUR NAME. OR YOU.", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.72f, 0.7f, 0.68f });
    V3 b = f.hp(0, -5, -0.1f); f.tube(b, b + v3(0, -0.45f, 0.45f), b + v3(0.05f, -0.2f, 0.75f), 0.2f, 0.09f, 0.05f);
    f.pat(PAT_STRIPES, b + v3(0, -0.3f, 0.5f), 0.45f, 0.06f, 0.015f, { 0, 1, 0.5f });
    f.cut(b + v3(0.05f, -0.2f, 0.84f), { 0.06f, 0.06f, 0.05f }, { 0, 0, 0 }, 0.01f);
    f.sym([&] {
        f.ellN(f.hp(80, 5, 0.05f) + v3(0.08f, 0, -0.05f), { 0.45f, 0.5f, 0.07f }, v3(0.4f, 0, 1), 0.06f);
        f.pat(PAT_WRINKLE, f.hp(80, 5, 0.1f) + v3(0.2f, 0, 0), 0.4f, 0.12f, 0.02f);
        f.eye(28, 20, 0.11f, EYE_DOME);
        V3 t = f.hp(20, -25, -0.05f); f.tube(t, t + v3(0.05f, -0.15f, 0.15f), t + v3(0.08f, -0.08f, 0.32f), 0.05f, 0.01f, 0.02f);
        f.foot(0.32f, 0.08f, 0.22f, 4);
    });
} },
{ "CHOMPA", "SMILES WITH ITS WHOLE FACE", [](FB& f) {
    f.head({ 0, 0.7f, 0 }, { 0.6f, 0.45f, 0.95f });
    f.cut({ 0, 0.62f, 0.55f }, { 0.65f, 0.035f, 0.7f }, { 0, 0, 0 }, 0.01f);
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 7; i++) {
        float z = 0.15f + i * 0.11f, x = s * (0.5f - i * 0.04f) * sqrtf(std::max(0.05f, 1 - (z * z) / 1.1f));
        f.bump({ x, 0.61f + ((i & 1) ? 0.04f : -0.04f), z }, { 0.035f, 0.06f, 0.035f }, { 0, 0, 0 }, 0.005f, 0.4f);
    }
    f.sym([&] {
        f.ell({ 0.25f, 1.05f, 0.15f }, { 0.17f, 0.15f, 0.17f }, { 0, 0, 0 }, 0.08f);
        f.bump({ 0.25f, 1.14f, 0.24f }, { 0.15f, 0.06f, 0.1f }, { 0, 0, -10 }, 0.03f);
        f.cut({ 0.25f, 1.08f, 0.3f }, { 0.11f, 0.02f, 0.06f }, { 0, 0, -10 }, 0.01f);
        f.bump({ 0.08f, 0.88f, 0.9f }, { 0.04f, 0.04f, 0.04f }); f.cut({ 0.08f, 0.92f, 0.9f }, v3(0.02f, 0.02f, 0.02f));
        f.foot(0.38f, 0.2f, 0.2f, 3);
    });
    f.pat(PAT_SCALES, { 0, 1, -0.3f }, 1.1f, 0.15f, 0.012f);
    f.tube({ 0, 0.5f, -0.7f }, { 0, 0.3f, -1.1f }, { 0.25f, 0.15f, -1.3f }, 0.25f, 0.04f, 0.08f);
} },
{ "PRICKLE", "HUGGER (REGRETTED)", [](FB& f) {
    f.tube({ 0, 0.35f, 0 }, { 0, 0.9f, 0 }, { 0, 1.5f, 0 }, 0.42f, 0.4f, 0.03f);
    f.hc = { 0, 1.0f, 0 }; f.hr = { 0.42f, 0.6f, 0.42f };
    f.sym([&] {
        V3 s = { 0.38f, 0.85f, 0 }; f.tube(s, s + v3(0.35f, 0.0f, 0), s + v3(0.35f, 0.45f, 0), 0.14f, 0.13f, 0.06f);
        f.eye(25, 15, 0.09f, EYE_HOLE);
    });
    f.pat(PAT_RIBS, { 0, 1, 0 }, 3.0f, 1, 0.03f, { 0, 1, 0 }, 14);
    f.pat(PAT_BUMPS, { 0, 1, 0 }, 3.0f, 0.14f, -0.006f);
    f.mouthOpen(-10, 15, 8, 0.1f);
    for (int i = 0; i < 5; i++) { float a = i * 1.256f; f.ell(v3(sinf(a) * 0.1f, 1.92f, cosf(a) * 0.1f), { 0.08f, 0.04f, 0.08f }, { 0, a * 57, 20 }, 0.02f); }
} },
{ "FLUFF", "MOSTLY HAIR, SOME CREATURE", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.78f, 0.78f, 0.74f });
    for (int i = 0; i < 4; i++) { float y = -30 + i * 20.0f; V3 b = f.hp(y, 70, -0.1f); f.tube(b, b + v3(0, 0.25f, 0.05f), b + v3(y * 0.008f, 0.3f, 0.2f), 0.09f, 0.01f, 0.05f); }
    f.sym([&] { f.eye(22, 8, 0.15f, EYE_SLEEPY); f.foot(0.32f, 0.12f, 0.16f); });
    f.ellN(f.hp(0, -8, -0.02f), { 0.07f, 0.05f, 0.05f }, f.hn(0, -8)); f.mouth(-20, 10, 3, 0.025f);
    f.pat(PAT_FUR, f.hc, 1.4f, 0.1f, 0.014f, { 0, 1, 0 });
} },
{ "KING KRUNK", "RULES A KINGDOM OF ONE", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.68f, 0.66f, 0.64f });
    f.ell(f.hp(0, 75, -0.05f), { 0.5f, 0.15f, 0.48f }, { 0, 0, 0 }, 0.02f, 0.5f);
    for (int i = 0; i < 6; i++) { float a = i * PI / 3; V3 b = f.hp(0, 75, 0.05f) + v3(sinf(a) * 0.42f, 0, cosf(a) * 0.4f); f.stick(b, b + v3(sinf(a) * 0.05f, 0.25f, cosf(a) * 0.05f), 0.08f, 0.01f, 0.02f); f.bump(b + v3(0, 0.27f, 0), v3(0.04f, 0.04f, 0.04f)); }
    f.bump(f.hp(0, 74, 0.12f), { 0.08f, 0.06f, 0.04f }, { 0, 0, 45 }, 0.01f, 0.4f);
    f.sym([&] {
        V3 m = f.hp(4, -14, -0.03f); f.tube(m, m + v3(0.18f, 0.0f, 0.05f), m + v3(0.35f, 0.15f, -0.05f), 0.08f, 0.02f, 0.03f);
        f.eye(24, 18, 0.13f, EYE_DOME); f.foot(0.3f, 0.08f, 0.2f);
    });
    f.ellN(f.hp(0, -2, -0.05f), { 0.14f, 0.14f, 0.13f }, f.hn(0, -2)); f.mouth(-30, 15, -5, 0.03f);
} },
{ "CHOMPLE", "THE WORM GOT THERE FIRST", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.8f, 0.72f, 0.78f });
    f.cut(f.hp(0, 90, 0.1f), { 0.25f, 0.15f, 0.25f }, { 0, 0, 0 }, 0.12f);
    f.stick(f.hp(0, 88, -0.2f), f.hp(0, 88, 0.3f) + v3(0.08f, 0, 0), 0.05f, 0.04f, 0.04f);
    f.ell(f.hp(0, 88, 0.2f) + v3(0.25f, 0, 0), { 0.22f, 0.04f, 0.1f }, { 0, 20, 15 }, 0.02f);
    V3 bc = f.hp(-80, 10, 0.15f); f.cut(bc, { 0.32f, 0.38f, 0.32f }, { 0, 0, 0 }, 0.03f);
    for (int i = 0; i < 5; i++) f.cut(bc + v3(0.0f, -0.3f + i * 0.15f, 0.25f), v3(0.08f, 0.08f, 0.08f), { 0, 0, 0 }, 0.02f);
    V3 w = f.hp(-60, 15, -0.05f); f.tube(w, w + v3(-0.2f, 0.1f, 0.1f), w + v3(-0.3f, 0.35f, 0.25f), 0.08f, 0.08f, 0.03f);
    f.pat(PAT_STRIPES, w + v3(-0.25f, 0.25f, 0.15f), 0.25f, 0.05f, 0.012f, { 0, 1, 0 });
    f.bump(w + v3(-0.28f, 0.4f, 0.32f), v3(0.025f, 0.025f, 0.025f)); f.bump(w + v3(-0.22f, 0.42f, 0.3f), v3(0.025f, 0.025f, 0.025f));
    f.sym([&] { f.eye(20, 22, 0.14f, EYE_DOME); f.foot(0.3f, 0.08f, 0.2f); });
    f.mouth(-12, 22, 8, 0.035f);
} },
{ "GHOULIE", "BOO (SHY ABOUT IT)", [](FB& f) {
    f.head({ 0, 1.15f, 0 }, { 0.6f, 0.62f, 0.58f });
    f.ell({ 0, 0.45f, 0 }, { 0.62f, 0.55f, 0.58f }, { 0, 0, 0 }, 0.25f, 1, -0.35f);
    for (int i = 0; i < 8; i++) { float a = i * PI / 4 + 0.2f; f.cut(v3(sinf(a) * 0.72f, -0.05f, cosf(a) * 0.7f), v3(0.16f, 0.22f, 0.16f), { 0, 0, 0 }, 0.06f); }
    f.sym([&] { f.eye(22, 12, 0.15f, EYE_SOCKET); V3 s = { 0.5f, 0.75f, 0.1f }; f.tube(s, s + v3(0.25f, 0.15f, 0.1f), s + v3(0.38f, 0.55f, 0.15f), 0.14f, 0.07f, 0.08f); });
    f.mouthOpen(-22, 12, 13, 0.25f);
    f.pat(PAT_WRINKLE, { 0, 0.4f, 0 }, 0.8f, 0.35f, 0.02f);
} },
{ "HAMMERHEAD HAL", "CAN SEE BOTH SIDES OF AN ARGUMENT", [](FB& f) {
    f.ell({ 0, 0.55f, 0 }, { 0.48f, 0.55f, 0.5f }, { 0, 0, 0 }, 0.1f, 1, -0.2f);
    f.head({ 0, 1.15f, 0.05f }, { 0.95f, 0.26f, 0.42f });
    f.sym([&] { f.eye(84, 0, 0.13f, EYE_DOME); for (int i = 0; i < 3; i++) f.groove(v3(0.35f + i * 0.08f, 0.85f, 0.32f), v3(0.38f + i * 0.08f, 0.7f, 0.38f), v3(0.4f + i * 0.08f, 0.55f, 0.38f), 0.018f); f.foot(0.28f, 0.05f, 0.2f, 2); });
    f.ell({ 0, 1.62f, -0.1f }, { 0.06f, 0.3f, 0.25f }, { -30, 0, 0 }, 0.08f);
    f.cut({ 0, 0.85f, 0.42f }, { 0.3f, 0.05f, 0.15f }, { 0, 0, 0 }, 0.02f);
    for (int i = -3; i <= 3; i++) f.bump({ i * 0.075f, 0.86f, 0.49f - fabsf((float)i) * 0.015f }, { 0.03f, 0.05f, 0.03f }, { 0, 0, 0 }, 0.004f, 0.4f);
} },
{ "NAPPY", "FIVE MORE MINUTES", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.74f, 0.68f, 0.7f });
    V3 b = f.hp(0, 55, -0.25f); f.tube(b, b + v3(0.1f, 0.65f, -0.1f), b + v3(0.6f, 0.45f, -0.3f), 0.5f, 0.05f, 0.04f);
    f.ell(b + v3(0.66f, 0.38f, -0.3f), { 0.13f, 0.13f, 0.13f }, { 0, 0, 0 }, 0.03f);
    f.pat(PAT_FUR, b + v3(0.66f, 0.38f, -0.3f), 0.15f, 0.04f, 0.02f);
    f.ridge(f.hp(-70, 48, 0.0f), f.hp(0, 48, 0.08f), f.hp(70, 48, 0.0f), 0.08f, 0.04f);
    f.sym([&] { f.eye(25, 12, 0.15f, EYE_WINK); f.foot(0.32f, 0.08f, 0.2f); });
    f.mouthOpen(-22, 7, 7, 0.1f);
    f.bump(f.hp(-8, -32, 0.0f), { 0.035f, 0.08f, 0.035f }, { 0, 0, 0 }, 0.02f);
} },
{ "RAZZ", "BLOWS RASPBERRIES AT DOGS", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.74f, 0.72f, 0.7f });
    f.eye(26, 20, 0.2f, EYE_BIG); f.eye(-26, 18, 0.16f, EYE_WINK);
    f.arc(-40, 38, -12, 34, 3, 0.05f, false, 0.03f, 0.03f, 4); f.arc(12, 44, 42, 40, 3, 0.05f, false, 0.03f, 0.03f, 4);
    f.mouthOpen(-20, 20, 5, 0.1f, 8);
    V3 t = f.hp(10, -20, -0.05f); f.tube(t, t + v3(0.18f, -0.05f, 0.18f), t + v3(0.32f, -0.3f, 0.2f), 0.13f, 0.11f, 0.03f);
    f.groove(t + v3(0.05f, 0.03f, 0.08f), t + v3(0.24f, -0.02f, 0.28f), t + v3(0.38f, -0.3f, 0.3f), 0.018f);
    f.sym([&] { f.foot(0.32f, 0.1f, 0.2f); });
} },
{ "BONEHEAD", "IT'S NOT A HAT", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.72f, 0.7f, 0.7f });
    f.stick(v3(-0.95f, 1.45f, 0), v3(0.95f, 1.45f, 0), 0.08f, 0.08f, 0.02f);
    f.sym([&] {
        f.ell(v3(1.0f, 1.53f, 0), { 0.12f, 0.12f, 0.12f }, { 0, 0, 0 }, 0.04f); f.ell(v3(1.0f, 1.37f, 0), { 0.12f, 0.12f, 0.12f }, { 0, 0, 0 }, 0.04f);
        f.eye(22, 18, 0.14f, EYE_ANGRY); f.foot(0.32f, 0.08f, 0.2f);
    });
    f.mouth(-18, 34, 10, 0.04f); f.teeth(-16, 22, 6, 0.045f, -0.02f);
    f.pat(PAT_CRACKS, v3(0, 1.45f, 0), 0.4f, 0.15f, 0.012f);
} },
{ "PIGGO", "ROLLS IN IT", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.8f, 0.72f, 0.74f });
    V3 s = f.hp(0, -5, -0.08f); f.ellN(s, { 0.26f, 0.2f, 0.16f }, v3(0, 0, 1));
    f.nostrils(s + v3(0, 0, 0.16f), 0.09f, 0.05f, v3(0, 0, 1));
    f.sym([&] {
        f.ellN(f.hp(45, 55, -0.03f) + v3(0, 0.05f, 0.05f), { 0.17f, 0.24f, 0.05f }, f.hn(45, 55) + v3(0, 0, 1.2f));
        f.eye(28, 22, 0.1f, EYE_DOME); f.bump(f.hp(40, -10, -0.06f), { 0.17f, 0.14f, 0.12f });
        f.foot(0.32f, 0.1f, 0.18f, 2);
    });
    f.mouth(-30, 22, 8, 0.03f);
    V3 t = { 0, 0.75f, -0.72f }; f.tube(t, t + v3(0.3f, 0.2f, -0.3f), t + v3(-0.05f, 0.35f, -0.3f), 0.05f, 0.04f, 0.04f);
} },
{ "HOOTS", "WHO? WHO? (YOU.)", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.72f, 0.85f, 0.66f }, 1, 0.1f);
    f.sym([&] {
        V3 c = f.hp(24, 18, 0.0f), n = f.hn(24, 18);
        f.ellN(c - n * 0.04f, { 0.26f, 0.26f, 0.06f }, n, 0.04f);
        f.pat(PAT_RINGS, c, 0.28f, 0.06f, 0.012f, n);
        f.bumpN(c + n * 0.04f, v3(0.09f, 0.09f, 0.05f), n, 0.01f);
        V3 t = f.hp(40, 75, -0.1f); f.stick(t, t + v3(0.15f, 0.3f, 0), 0.12f, 0.01f, 0.05f);
        f.ell(f.hp(82, -25, -0.1f), { 0.15f, 0.45f, 0.3f }, { 0, 20, 10 }, 0.05f);
        f.pat(PAT_SCALES, f.hp(85, -25, 0), 0.3f, 0.08f, 0.012f);
        for (int i = 0; i < 3; i++) f.stick(v3(0.22f, 0.12f, 0.15f), v3(0.15f + i * 0.08f, 0.02f, 0.4f), 0.05f, 0.02f, 0.03f);
    });
    V3 bk = f.hp(0, 2, -0.05f); f.tube(bk, bk + v3(0, 0.0f, 0.15f), bk + v3(0, -0.15f, 0.12f), 0.08f, 0.01f, 0.02f);
    f.pat(PAT_SCALES, f.hp(0, -40), 0.6f, 0.11f, 0.015f);
} },
{ "FROGGO", "LICK AT YOUR OWN RISK", [](FB& f) {
    f.head({ 0, 0.62f, 0 }, { 0.95f, 0.55f, 0.82f }, 1, -0.15f);
    f.sym([&] {
        f.ell(f.hp(32, 50, -0.12f) + v3(0, 0.12f, 0), { 0.24f, 0.22f, 0.24f }, { 0, 0, 0 }, 0.12f);
        V3 ec = f.hp(32, 50, -0.12f) + v3(0, 0.12f, 0) + v3(0, 0.08f, 0.2f); f.cutN(ec + v3(0, 0, 0.06f), { 0.11f, 0.04f, 0.05f }, v3(0, 0.3f, 1), 0.01f);
        V3 h = v3(0.6f, 0.06f, 0.55f); f.ell(h, { 0.2f, 0.05f, 0.16f }, { 0, 30, 0 }, 0.04f);
        for (int i = 0; i < 3; i++) f.bump(h + v3(-0.12f + i * 0.12f, 0.03f, 0.15f - fabsf(i - 1.0f) * 0.05f), v3(0.04f, 0.035f, 0.04f));
    });
    f.mouth(-12, 62, 5, 0.035f); f.nostrils(f.hp(0, 18, 0.0f), 0.08f, 0.025f, f.hn(0, 18));
    f.pat(PAT_BUMPS, f.hp(0, 60), 0.8f, 0.14f, -0.012f);
} },
{ "GRUMP", "WAS BETTER IN THE OLD DAYS", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.68f, 0.72f, 0.66f });
    f.sym([&] {
        f.ell(f.hp(35, -35, -0.15f), { 0.3f, 0.32f, 0.28f }, { 0, 0, 10 }, 0.1f);
        f.eye(24, 14, 0.14f, EYE_SLEEPY);
        f.stick(f.hp(30, 75, -0.03f), f.hp(30, 75, 0.15f) + v3(0.2f, 0.1f, 0), 0.015f, 0.01f, 0.01f);
    });
    f.mouth(-32, 22, -10, 0.04f);
    for (int i = 0; i < 3; i++) f.arc(-30, 40 + i * 7.0f, 30, 40 + i * 7.0f, 3, 0.022f, true, 0, 0.01f, 6);
    f.ellN(f.hp(0, -4, -0.05f), { 0.12f, 0.16f, 0.12f }, f.hn(0, -4));
    f.ell({ 0, 0.28f, 0 }, { 0.4f, 0.28f, 0.35f }, { 0, 0, 0 }, 0.1f); f.sym([&] { f.foot(0.26f, 0.05f, 0.18f); });
} },
{ "STUMPY", "HAS BEEN SAT ON. A LOT.", [](FB& f) {
    f.head({ 0, 0.75f, 0 }, { 0.7f, 0.68f, 0.7f }, 0.5f);
    f.pat(PAT_RINGS, f.hp(0, 90), 0.75f, 0.09f, 0.018f, { 0, 1, 0 });
    f.pat(PAT_RIBS, f.hc, 2.0f, 1, 0.016f, { 0, 1, 0 }, 18);
    f.pat(PAT_WRINKLE, f.hc, 2.0f, 0.4f, 0.008f);
    for (int i = 0; i < 4; i++) { float a = i * PI / 2 + 0.7f; V3 d = v3(sinf(a), 0, cosf(a)); f.tube(d * 0.5f + v3(0, 0.2f, 0), d * 0.85f + v3(0, 0.15f, 0), d * 1.0f + v3(0, 0.02f, 0), 0.16f, 0.04f, 0.08f); }
    f.sym([&] { f.eye(22, 18, 0.14f, EYE_HOLE); });
    f.mouthOpen(-22, 18, 6, 0.12f);
    V3 t = f.hp(-60, 60, -0.1f); f.stick(t, t + v3(-0.3f, 0.35f, 0.05f), 0.06f, 0.02f, 0.04f); f.ell(t + v3(-0.38f, 0.42f, 0.05f), { 0.12f, 0.05f, 0.07f }, { 0, 0, 40 }, 0.02f);
} },
{ "DRILLO", "POKES HOLES IN YOUR STORY", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.7f, 0.68f, 0.68f });
    V3 b = f.hp(0, 50, -0.1f); V3 tip = b + v3(0, 0.75f, 0.35f);
    f.stick(b, tip, 0.17f, 0.008f, 0.04f);
    f.pat(PAT_SPIRAL, b, 1.0f, 0.12f, 0.02f, norm(tip - b), 2);
    f.ridge(f.hp(0, 40, 0.0f), f.hp(0, 90, 0.08f), f.hp(0, 150, 0.0f), 0.1f, 0.06f);
    f.pat(PAT_FUR, f.hp(0, 100), 0.5f, 0.06f, 0.02f, { 0, 0, 1 });
    f.sym([&] { f.eye(26, 16, 0.17f, EYE_BIG); f.arc(16, 30, 38, 34, 0, 0.03f, false, 0.06f, 0.01f, 3); f.foot(0.3f, 0.08f, 0.2f, 2); });
    f.mouth(-24, 22, 8, 0.03f); f.nostrils(f.hp(0, -8, 0.0f), 0.08f, 0.03f, f.hn(0, -8));
} },
{ "CRABBY", "WALKS AWAY FROM PROBLEMS SIDEWAYS", [](FB& f) {
    f.head({ 0, 0.55f, 0 }, { 0.85f, 0.4f, 0.6f }, 0.8f);
    f.sym([&] {
        V3 s = { 0.2f, 0.85f, 0.35f }; f.stick(s, s + v3(0.08f, 0.45f, 0.05f), 0.05f, 0.04f, 0.04f); f.ell(s + v3(0.08f, 0.5f, 0.05f), { 0.12f, 0.12f, 0.12f }, { 0, 0, 0 }, 0.02f);
        f.cut(s + v3(0.09f, 0.52f, 0.17f), v3(0.04f, 0.04f, 0.04f));
        V3 a = { 0.75f, 0.6f, 0.3f }; f.tube(a, a + v3(0.25f, 0.15f, 0.15f), a + v3(0.35f, 0.4f, 0.35f), 0.1f, 0.09f, 0.04f);
        f.ell(a + v3(0.38f, 0.58f, 0.42f), { 0.18f, 0.25f, 0.13f }, { 20, 20, -15 }, 0.04f);
        f.cut(a + v3(0.42f, 0.7f, 0.52f), { 0.06f, 0.15f, 0.2f }, { 20, 20, -15 }, 0.02f);
        for (int i = 0; i < 3; i++) { V3 l = v3(0.6f, 0.35f, -0.25f + i * 0.22f); f.tube(l, l + v3(0.3f, 0.15f, 0), l + v3(0.45f, -0.33f, 0.05f), 0.06f, 0.02f, 0.03f); }
    });
    f.mouth(5, 20, 6, 0.03f); f.pat(PAT_BUMPS, f.hp(0, 80), 0.9f, 0.12f, -0.01f);
} },
{ "MUMBO", "UNWRAP AT YOUR PERIL", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.68f, 0.76f, 0.66f });
    f.pat(PAT_STRIPES, f.hc, 1.5f, 0.16f, 0.02f, { 0.25f, 1, 0.1f });
    f.pat(PAT_WRINKLE, f.hc, 1.5f, 0.25f, 0.005f);
    f.eye(24, 16, 0.15f, EYE_HOLE); f.eye(-24, 16, 0.13f, EYE_SLIT);
    f.mouth(-22, 18, -4, 0.03f);
    V3 e = f.hp(-60, 40, -0.05f); f.tube(e, e + v3(-0.3f, 0.0f, 0.2f), e + v3(-0.35f, -0.45f, 0.3f), 0.1f, 0.08f, 0.03f);
    f.sym([&] { V3 s = f.hp(80, -20, -0.15f); f.stick(s, s + v3(0.15f, 0.0f, 0.5f), 0.12f, 0.1f, 0.05f); f.pat(PAT_STRIPES, s + v3(0.1f, 0, 0.3f), 0.35f, 0.1f, 0.02f, { 0, 0.3f, 1 }); f.foot(0.3f, 0.08f, 0.2f, 2); });
} },
{ "ZORP", "TAKE ME TO YOUR LUNCH", [](FB& f) {
    f.head({ 0, 1.35f, 0 }, { 0.78f, 0.62f, 0.7f }, 1, 0.3f);
    f.pat(PAT_WRINKLE, f.hp(0, 70), 0.9f, 0.18f, 0.03f);
    f.sym([&] { f.cutN(f.hp(25, 0, 0.04f), { 0.26f, 0.13f, 0.12f }, f.hn(25, 0), 0.03f); f.ops.back().p.ax = norm(f.ops.back().p.ax + v3(0, 0.35f, 0)); derive(f.ops.back().p); f.bumpN(f.hp(25, 0, -0.1f), { 0.2f, 0.1f, 0.1f }, f.hn(25, 0)); });
    f.mouth(-30, 10, 2, 0.02f);
    f.ell({ 0, 0.45f, 0 }, { 0.3f, 0.4f, 0.26f }, { 0, 0, 0 }, 0.12f, 1, -0.2f);
    f.sym([&] { f.stick({ 0.25f, 0.6f, 0.05f }, { 0.5f, 0.3f, 0.25f }, 0.07f, 0.05f, 0.04f); f.foot(0.18f, 0.03f, 0.13f, 2); });
} },
{ "SPROUT", "WATER TWICE A DAY", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.76f, 0.72f, 0.74f }, 1, -0.2f);
    f.stick(f.hp(0, 85, -0.15f), f.hp(0, 85, 0.25f), 0.2f, 0.06f, 0.06f);
    f.sym([&] { V3 b = f.hp(0, 88, 0.2f); f.ell(b + v3(0.25f, 0.15f, 0), { 0.28f, 0.05f, 0.13f }, { 0, 0, 30 }, 0.03f); f.groove(b + v3(0.05f, 0.04f, 0), b + v3(0.25f, 0.18f, 0.0f), b + v3(0.45f, 0.3f, 0), 0.012f);
                f.eye(24, 18, 0.13f, EYE_HAPPY); f.bump(f.hp(38, -2, -0.06f), { 0.14f, 0.1f, 0.1f }); f.foot(0.3f, 0.08f, 0.2f); });
    f.mouth(-15, 24, 10, 0.035f); f.pat(PAT_RIBS, f.hc, 1.5f, 1, 0.012f, { 0, 1, 0 }, 16);
} },
{ "CHUBS", "SECOND BREAKFAST, THIRD LUNCH", [](FB& f) {
    f.ell({ 0, 0.55f, 0.05f }, { 0.82f, 0.58f, 0.75f }, { 0, 0, 0 }, 0.12f);
    f.head({ 0, 1.28f, 0.08f }, { 0.5f, 0.45f, 0.48f });
    f.ell({ 0, 0.95f, 0.22f }, { 0.4f, 0.14f, 0.32f }, { 0, 0, 0 }, 0.12f);
    f.cut({ 0, 0.45f, 0.82f }, v3(0.05f, 0.05f, 0.05f), { 0, 0, 0 }, 0.03f);
    f.sym([&] { f.eye(25, 15, 0.1f, EYE_DOME); f.bump(f.hp(40, -12, -0.05f), { 0.13f, 0.1f, 0.1f }); f.stick({ 0.75f, 0.7f, 0.2f }, { 0.95f, 0.55f, 0.35f }, 0.1f, 0.08f, 0.06f); f.foot(0.38f, 0.1f, 0.16f); });
    f.mouth(-22, 15, 6, 0.03f); f.arc(-40, -45, 40, -45, -10, 0.03f, true, 0, 0.02f, 6);
} },
{ "DIZZY", "SPUN AROUND ONE TOO MANY TIMES", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.74f, 0.74f, 0.7f });
    f.ops.back().p.ax = norm(v3(0.97f, 0.24f, 0)); f.ops.back().p.ay = norm(v3(-0.24f, 0.97f, 0)); derive(f.ops.back().p);
    f.sym([&] { V3 c = f.hp(26, 18, 0.0f), n = f.hn(26, 18); f.ellN(c - n * 0.06f, { 0.2f, 0.2f, 0.12f }, n, 0.02f); f.pat(PAT_RINGS, c, 0.22f, 0.05f, 0.016f, n); f.foot(0.32f, 0.08f, 0.2f); });
    f.mouthOpen(-22, 16, 7, 0.1f, -6);
    V3 t = f.hp(-6, -22, -0.05f); f.tube(t, t + v3(-0.05f, -0.15f, 0.12f), t + v3(-0.15f, -0.3f, 0.12f), 0.1f, 0.09f, 0.03f);
    V3 s = f.hp(10, 85, -0.05f); V3 prev = s;
    for (int i = 1; i <= 8; i++) { float a = i * 1.4f; V3 p = s + v3(cosf(a) * 0.1f - 0.1f, i * 0.06f, sinf(a) * 0.1f); f.stick(prev, p, 0.035f, 0.035f, 0.01f); prev = p; }
} },
{ "JACKO", "CARVED HIMSELF", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.86f, 0.7f, 0.8f });
    f.pat(PAT_RIBS, f.hc, 2.0f, 1, 0.045f, { 0, 1, 0 }, 9);
    f.stick(f.hp(0, 90, -0.12f), f.hp(0, 90, 0.25f) + v3(0.08f, 0, -0.05f), 0.11f, 0.07f, 0.05f);
    f.ell(f.hp(0, 88, 0.05f) + v3(-0.22f, 0, 0.05f), { 0.22f, 0.04f, 0.14f }, { 0, -20, -15 }, 0.03f);
    f.sym([&] { f.cutN(f.hp(26, 20, 0.02f), { 0.13f, 0.13f, 0.2f }, f.hn(26, 20), 0.01f, 0.08f); f.ops.back().p.ax = norm(v3(0.7f, 0.7f, 0)); f.ops.back().p.ay = norm(v3(-0.7f, 0.7f, 0)); derive(f.ops.back().p); });
    f.cutN(f.hp(0, 2, 0.02f), { 0.07f, 0.07f, 0.15f }, f.hn(0, 2), 0.01f, 0.08f);
    f.mouthOpen(-22, 40, 6, 0.2f);
    for (int i = 0; i < 4; i++) f.bump(f.hp(-27 + i * 18.0f, -15, -0.04f), { 0.05f, 0.08f, 0.05f }, { 0, 0, 0 }, 0.01f, 0.3f);
    for (int i = 0; i < 3; i++) f.bump(f.hp(-18 + i * 18.0f, -29, -0.04f), { 0.05f, 0.07f, 0.05f }, { 0, 0, 0 }, 0.01f, 0.3f);
} },
{ "BRAWN", "SKIPPED NECK DAY, BICEP DAY, EVERY DAY", [](FB& f) {
    f.head({ 0, 1.22f, 0.05f }, { 0.42f, 0.4f, 0.42f }, 0.7f);
    f.ell({ 0, 0.6f, 0 }, { 0.75f, 0.52f, 0.55f }, { 0, 0, 0 }, 0.15f, 1, 0.3f);
    f.sym([&] {
        f.ell({ 0.75f, 0.85f, 0.05f }, { 0.28f, 0.3f, 0.28f }, { 0, 0, 0 }, 0.08f);
        f.stick({ 0.85f, 0.75f, 0.05f }, { 0.95f, 0.35f, 0.15f }, 0.16f, 0.13f, 0.06f);
        f.ell({ 0.98f, 0.22f, 0.2f }, { 0.16f, 0.16f, 0.16f }, { 0, 0, 0 }, 0.04f, 0.5f);
        f.eye(28, 12, 0.09f, EYE_ANGRY); f.foot(0.32f, 0.05f, 0.18f, 2);
    });
    f.groove({ 0, 0.95f, 0.5f }, { 0, 0.7f, 0.58f }, { 0, 0.45f, 0.52f }, 0.03f);
    f.groove({ -0.45f, 0.85f, 0.45f }, { 0, 0.72f, 0.56f }, { 0.45f, 0.85f, 0.45f }, 0.025f);
    f.mouth(-28, 14, -4, 0.025f);
} },
{ "SPLAT", "FELL FROM A GREAT HEIGHT", [](FB& f) {
    f.head({ 0, 0.4f, 0 }, { 0.95f, 0.36f, 0.85f }, 1, -0.3f);
    for (int i = 0; i < 6; i++) { float a = i * 1.05f + 0.4f; V3 d = v3(sinf(a), 0, cosf(a)); f.ell(d * 0.95f + v3(0, 0.08f, 0), { 0.18f, 0.08f, 0.22f }, { 0, a * 57, 0 }, 0.1f); }
    f.sym([&] { f.eye(25, 45, 0.15f, EYE_DOME, -0.02f); });
    f.mouthOpen(10, 30, 15, 0.15f); f.teeth(18, 20, 4, 0.05f, -0.04f);
    f.stick(f.hp(0, 80, -0.1f), f.hp(0, 80, 0.45f) + v3(0.1f, 0, 0), 0.12f, 0.08f, 0.06f); f.ell(f.hp(0, 80, 0.55f) + v3(0.12f, 0, 0), { 0.12f, 0.15f, 0.12f }, { 0, 0, 0 }, 0.04f);
} },
};
static const int NFIG = (int)(sizeof FIGS / sizeof FIGS[0]);
static_assert(sizeof FIGS / sizeof FIGS[0] == 50, "there should be 50 figures");

// ---------------------------------------------------------------- build: fit, atlas, mesh, bake
static void finishFigure(const FigDef& def, Figure& F, u8* texOut) {
    FB f; def.fn(f); F.name = def.name; F.blurb = def.blurb;
    // fit: feet on y = 0, centred, at most 2.0 tall / 2.3 wide / 2.2 deep
    V3 lo = { 1e9f, 1e9f, 1e9f }, hi = { -1e9f, -1e9f, -1e9f };
    for (auto& o : f.ops) if (o.mesh) for (int j = 0; j <= 10; j++) for (int i = 0; i < 16; i++) {
        V3 p = surfPoint(o.p, i / 16.0f, j / 10.0f);
        lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) }; hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) };
    }
    float s = std::min(2.0f / std::max(hi.y - lo.y, 0.1f), std::min(2.3f / std::max(hi.x - lo.x, 0.1f), 2.2f / std::max(hi.z - lo.z, 0.1f)));
    V3 piv = { (lo.x + hi.x) * 0.5f, lo.y, (lo.z + hi.z) * 0.5f };
    auto X = [&](V3 p) { return (p - piv) * s; };
    for (auto& o : f.ops) {
        Prim& P = o.p; P.c = X(P.c); P.a = X(P.a); P.m = X(P.m); P.b = X(P.b); P.r = P.r * s; P.r0 *= s; P.r1 *= s; P.sc *= s; P.amp *= s; P.rad *= s; o.k *= s;
        if (P.type == PR_PAT && P.pat == PAT_RIBS) P.sc = 1;
        derive(P);
    }
    Op grain; grain.p.type = PR_PAT; grain.p.pat = PAT_GRAIN; grain.p.c = { 0, 1, 0 }; grain.p.rad = 50; grain.p.sc = 0.06f; grain.p.amp = 0.004f; derive(grain.p);
    for (auto& o : f.ops) { if (o.p.type == PR_PAT) F.pats.push_back(o); else F.ops.push_back(o); }
    F.pats.push_back(grain);

    // atlas: one region per mesh part, sized by its surface, shelf packed into TEXN x TEXN
    std::vector<int> parts; for (int i = 0; i < (int)F.ops.size(); i++) if (F.ops[i].mesh) parts.push_back(i);
    auto dims = [&](const Op& o, float sc, int& w, int& h) {
        float C, H; const Prim& P = o.p;
        if (P.type == PR_ELL) { C = 2 * PI * sqrtf((P.r.x * P.r.x + P.r.z * P.r.z) * 0.5f); H = PI * sqrtf((P.r.y * P.r.y + 0.25f * (P.r.x + P.r.z) * (P.r.x + P.r.z)) * 0.5f); }
        else { C = 2 * PI * std::max((P.r0 + P.r1) * 0.5f, 0.03f); H = P.L + P.r0 + P.r1; }
        float d = sqrtf(o.dens); w = std::max(4, std::min(TEXN - 2, (int)(C * sc * d))); h = std::max(4, std::min(TEXN - 2, (int)(H * sc * d)));
    };
    auto tryPack = [&](float sc, bool commit) {
        std::vector<std::pair<int, int>> order; for (int pi : parts) { int w, h; dims(F.ops[pi], sc, w, h); order.push_back({ -h, pi }); }
        std::sort(order.begin(), order.end());
        int x = 0, y = 0, rowH = 0;
        for (auto& e : order) {
            Op& o = F.ops[e.second]; int w, h; dims(o, sc, w, h);
            if (x + w + 2 > TEXN) { x = 0; y += rowH; rowH = 0; }
            if (y + h + 2 > TEXN) return false;
            if (commit) { o.tx = x + 1; o.ty = y + 1; o.tw = w; o.th = h; }
            x += w + 2; rowH = std::max(rowH, h + 2);
        }
        return true;
    };
    float a = 2, b = 400; for (int it = 0; it < 24; it++) { float m = (a + b) * 0.5f; if (tryPack(m, false)) a = m; else b = m; }
    tryPack(a, true);

    // mesh: each part as a (segU x segV) grid; triangles fully buried inside another part are dropped
    for (int pi : parts) {
        Op& o = F.ops[pi]; const Prim& P = o.p;
        if (P.type == PR_ELL) { float ar = (P.r.x + P.r.z) * 0.5f; o.segU = std::max(8, std::min(16, (int)(6 + ar * 12))); o.segV = std::max(5, std::min(10, (int)(o.segU * 0.6f) + 1)); }
        else { float ar = (P.r0 + P.r1) * 0.5f; o.segU = std::max(5, std::min(10, (int)(5 + ar * 25))); o.segV = std::max(5, std::min(12, (int)(4 + P.L * 5))); }
        int U = o.segU, Vn = o.segV; std::vector<FV> g((U + 1) * (Vn + 1)); std::vector<char> buried(g.size());
        for (int j = 0; j <= Vn; j++) for (int i = 0; i <= U; i++) {
            float u = (float)i / U, v = (float)j / Vn; V3 p = surfPoint(P, u, v);
            FV& fv = g[j * (U + 1) + i]; fv.p = p; fv.n = primNormal(P, p); fv.u = (o.tx + u * o.tw) / TEXN; fv.v = (o.ty + v * o.th) / TEXN;
            bool bur = false; for (int pj : parts) if (pj != pi && sdPrim(F.ops[pj].p, p) < -0.015f) { bur = true; break; }
            buried[j * (U + 1) + i] = bur;
        }
        auto tri = [&](int a0, int b0, int c0) {
            if (buried[a0] && buried[b0] && buried[c0]) return;
            if (len(cross(g[b0].p - g[a0].p, g[c0].p - g[a0].p)) < 1e-7f) return;
            F.tris.push_back(g[a0]); F.tris.push_back(g[b0]); F.tris.push_back(g[c0]);
        };
        for (int j = 0; j < Vn; j++) for (int i = 0; i < U; i++) {
            int i0 = j * (U + 1) + i, i1 = i0 + 1, i2 = i0 + U + 1, i3 = i2 + 1; tri(i0, i1, i3); tri(i0, i3, i2);
        }
    }

    // bake: project the part's surface point onto the detailed SDF, then AO + curvature + soft key light
    std::vector<float> val(TEXN * TEXN, -1.0f);
    auto grad = [&](V3 p) {
        const float e = 0.0025f;
        V3 k1 = { 1, -1, -1 }, k2 = { -1, -1, 1 }, k3 = { -1, 1, -1 }, k4 = { 1, 1, 1 };
        return norm(k1 * F.sdf(p + k1 * e) + k2 * F.sdf(p + k2 * e) + k3 * F.sdf(p + k3 * e) + k4 * F.sdf(p + k4 * e));
    };
    const V3 LB = norm(v3(-0.35f, 0.75f, 0.6f));
    for (int pi : parts) {
        const Op& o = F.ops[pi];
        for (int j = -1; j <= o.th; j++) for (int i = -1; i <= o.tw; i++) {
            int X0 = o.tx + i, Y0 = o.ty + j; if (X0 < 0 || Y0 < 0 || X0 >= TEXN || Y0 >= TEXN) continue;
            float u = (i + 0.5f) / o.tw, v = clampf((j + 0.5f) / o.th, 0.002f, 0.998f);
            V3 p = surfPoint(o.p, u, v), p0 = p, n0 = primNormal(o.p, p0);
            {   // cast straight in (or out) along the crude surface's normal to find what's under this texel
                float d0 = F.sdf(p), sgn = d0 > 0 ? -1.0f : 1.0f, tr = 0, lim = d0 > 0 ? 0.7f : 0.35f; V3 q = p; bool hit = false;
                for (int it = 0; it < 48; it++) { float dd = F.sdf(q); if (fabsf(dd) < 3e-4f || (dd > 0) != (d0 > 0)) { hit = true; break; } tr += fabsf(dd); if (tr > lim) break; q = p + n0 * (sgn * tr); }
                if (hit) p = q;
            }
            for (int it = 0; it < 3; it++) { float d = F.sdf(p); if (fabsf(d) < 2e-4f) break; p = p - grad(p) * d; }
            V3 n = grad(p);
            float occ = 0, sca = 1;
            for (int k = 0; k < 6; k++) { float h = 0.015f + 0.065f * k; occ += (h - F.sdf(p + n * h)) * sca; sca *= 0.75f; }
            float ao = clampf(1 - 1.7f * occ, 0, 1);
            float recess = clampf(dot(p0 - p, n0) * 4.5f, 0, 0.82f);   // carved in below the crude mesh: darker the deeper it goes
            ao *= 1 - recess;
            V3 t1, t2; perp(n, t1, t2); const float e = 0.022f;
            float cs = F.sdf(p + t1 * e) + F.sdf(p - t1 * e) + F.sdf(p + t2 * e) + F.sdf(p - t2 * e);
            float cv = clampf(cs / (4 * e) * 3.6f, -1, 1);
            float dl = std::max(0.0f, dot(n, LB));
            float t = (0.5f + 0.16f * (dl - 0.5f) + 0.05f * n.y) * powf(ao, 1.2f);
            t += cv > 0 ? 0.3f * cv : 0.4f * cv;
            val[Y0 * TEXN + X0] = clampf(t, 0, 1);
        }
    }
    for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        float t = val[y * TEXN + x]; if (t < 0) t = 0.5f;
        int idx = (int)floorf(t * 15.0f + BAYER4[(y & 3) * 4 + (x & 3)] / 16.0f); idx = idx < 0 ? 0 : idx > 15 ? 15 : idx;
        u8 g = (u8)(idx * 17); u8* px = texOut + (y * TEXN + x) * 4; px[0] = px[1] = px[2] = g; px[3] = 255;
    }
}

static std::vector<Figure> g_figs;
// builds every figure on all cores; tex receives NFIG layers of TEXN x TEXN RGBA starting at layer 'firstLayer'
static void buildFigures(std::vector<u8>& tex, int firstLayer) {
    g_figs.assign(NFIG, Figure());
    std::atomic<int> next(0);
    auto work = [&] { for (;;) { int i = next++; if (i >= NFIG) break; finishFigure(FIGS[i], g_figs[i], &tex[(size_t)(firstLayer + i) * TEXN * TEXN * 4]); } };
    int nt = std::max(1, std::min(16, (int)std::thread::hardware_concurrency()));
    std::vector<std::thread> th; for (int i = 0; i < nt; i++) th.emplace_back(work); for (auto& t : th) t.join();
}
