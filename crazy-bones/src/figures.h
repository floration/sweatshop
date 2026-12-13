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

enum { PR_ELL, PR_TUBE, PR_PAT, PR_TOR };
enum { M_ADD, M_SUB };
enum { PAT_BUMPS, PAT_SCALES, PAT_STRIPES, PAT_RINGS, PAT_WRINKLE, PAT_FUR, PAT_SPIRAL, PAT_CRACKS, PAT_GRAIN, PAT_RIBS, PAT_SHINGLE, PAT_BRICKS, PAT_GRID, PAT_GYRI };
enum { EYE_DOME, EYE_BIG, EYE_HOLE, EYE_SOCKET, EYE_SLIT, EYE_HAPPY, EYE_WINK, EYE_SLEEPY, EYE_ANGRY, EYE_ALMOND, EYE_BALL, EYE_X, EYE_DOT };

struct Prim {
    int type = PR_ELL; int tm = 0;   // tm: taper mode, 0 = narrows x and z, 1 = narrows x only (wedges)
    V3 c = { 0, 0, 0 }, ax = { 1, 0, 0 }, ay = { 0, 1, 0 }, az = { 0, 0, 1 }, r = { 1, 1, 1 }; float sq = 1, taper = 0;   // ellipsoid (sq 1) / rounded box (0..1) / rounded cylinder (sq < 0); torus: r.x major, r.y minor
    V3 a = { 0, 0, 0 }, m = { 0, 0, 0 }, b = { 0, 0, 0 }; float r0 = 0.1f, r1 = 0.1f;                               // tube (quadratic bezier a-m-b)
    int pat = 0, cnt = 8; V3 dir = { 0, 1, 0 }; float sc = 0.1f, amp = 0.01f, rad = 1;                               // pattern
    static const int K = 8; V3 tp[K + 1]; float tlen[K + 1]; float L = 0; V3 pn = { 0, 0, 1 };                      // derived
    V3 bc = { 0, 0, 0 }; float br = 1;
};
struct Op { Prim p; int mode = M_ADD; float k = 0.05f; bool mesh = false; float dens = 1; int mask = -1; int tx = 0, ty = 0, tw = 0, th = 0, segU = 8, segV = 6; };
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
    } else if (P.type == PR_TOR) { P.bc = P.c; P.br = P.r.x + P.r.y + 0.01f; }
    else { P.bc = P.c; P.br = P.rad; }
}

static float sdPrim(const Prim& P, V3 p) {
    if (P.type == PR_ELL) {
        V3 d = p - P.c; V3 q = { dot(d, P.ax), dot(d, P.ay), dot(d, P.az) }; float sf = 1;
        if (P.taper != 0) { float f = std::max(0.12f, 1 + P.taper * q.y / P.r.y); q.x /= f; if (P.tm == 0) q.z /= f; sf = std::min(1.0f, f); }
        V3 r = P.r;
        if (P.sq < 0) {   // rounded cylinder along y
            float rm = std::min(r.x, r.z), rr = std::min(-P.sq, 0.95f) * std::min(rm, r.y), qx = q.x * rm / r.x, qz = q.z * rm / r.z;
            float a = sqrtf(qx * qx + qz * qz) - (rm - rr), b = fabsf(q.y) - (r.y - rr);
            return (std::min(std::max(a, b), 0.f) + len(v3(std::max(a, 0.f), std::max(b, 0.f), 0)) - rr) * sf;
        }
        if (P.sq >= 0.99f) {
            float k0 = len(v3(q.x / r.x, q.y / r.y, q.z / r.z)), k1 = len(v3(q.x / (r.x * r.x), q.y / (r.y * r.y), q.z / (r.z * r.z)));
            return (k1 > 1e-7f ? k0 * (k0 - 1) / k1 : -std::min(r.x, std::min(r.y, r.z))) * sf;
        }
        float rr = std::min(r.x, std::min(r.y, r.z)) * std::max(P.sq, 0.06f);
        V3 qq = { fabsf(q.x) - (r.x - rr), fabsf(q.y) - (r.y - rr), fabsf(q.z) - (r.z - rr) };
        return (len(v3(std::max(qq.x, 0.f), std::max(qq.y, 0.f), std::max(qq.z, 0.f))) + std::min(std::max(qq.x, std::max(qq.y, qq.z)), 0.f) - rr) * sf;
    }
    if (P.type == PR_TOR) {
        V3 d = p - P.c; float x = dot(d, P.ax), y = dot(d, P.ay), z = dot(d, P.az), a = sqrtf(x * x + z * z) - P.r.x;
        return sqrtf(a * a + y * y) - P.r.y;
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
static void cell3c(V3 p, float& f1, float& f2, V3& cc) {   // same, plus the nearest feature point
    int xi = (int)floorf(p.x), yi = (int)floorf(p.y), zi = (int)floorf(p.z); f1 = f2 = 9; cc = p;
    for (int dz = -1; dz <= 1; dz++) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int cx = xi + dx, cy = yi + dy, cz = zi + dz;
        V3 f = { cx + 0.1f + 0.8f * hashf(cx, cy, cz), cy + 0.1f + 0.8f * hashf(cx + 917, cy, cz), cz + 0.1f + 0.8f * hashf(cx, cy + 917, cz) };
        float d = len(p - f); if (d < f1) { f2 = f1; f1 = d; cc = f; } else if (d < f2) f2 = d;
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
    case PAT_WRINKLE: { float n = vnoise3(q) + 0.5f * vnoise3(q * 2.03f + v3(5.2f, 1.3f, 7.7f)); f = smooth01(0.5f, 1.0f, n); } break;   // soft lumps and folds
    case PAT_GYRI: { float n = vnoise3(q) * 2 - 1 + 0.5f * (vnoise3(q * 2.03f + v3(5.2f, 1.3f, 7.7f)) * 2 - 1); f = 1 - smooth01(0.0f, 0.16f, fabsf(n)); } break;   // brain folds
    case PAT_FUR: { V3 qq = q - P.dir * (dot(q, P.dir) * 0.85f); float n = vnoise3(qq * 1.6f); f = smooth01(0.3f, 0.75f, n); } break;
    case PAT_SHINGLE: {   // overlapping scales: each cell rises toward its free edge (P.dir), then drops onto the next
        float f1, f2; V3 cc; cell3c(q, f1, f2, cc); float h = clampf(0.5f + dot(q - cc, P.dir) * 1.3f, 0, 1);
        f = 1 - h * smooth01(0.0f, 0.12f, f2 - f1);
    } break;
    case PAT_BRICKS: {
        float r = floorf(q.y), fy = q.y - r, hh = (q.x + q.z) * 0.5f + r * 0.5f, fx = hh - floorf(hh);
        f = 1 - smooth01(0.04f, 0.12f, std::min(std::min(fy, 1 - fy), std::min(fx, 1 - fx) * 2));
    } break;
    case PAT_GRID: {   // kernels / tiles wrapped around the axis P.dir: cnt around, sc along, alternate columns offset
        V3 v = p - P.c, e1, e2; perp(P.dir, e1, e2); float ang = (atan2f(dot(v, e2), dot(v, e1)) / (2 * PI) + 0.5f) * P.cnt, ra = floorf(ang);
        float al = dot(v, P.dir) / P.sc + ((((int)ra) & 1) ? 0.5f : 0.0f), fa = ang - ra, fl = al - floorf(al);
        f = 1 - smooth01(0.03f, 0.17f, std::min(std::min(fa, 1 - fa), std::min(fl, 1 - fl)));
    } break;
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
    if (d < 0.3f) for (const Op& o : pats) {
        if (o.mask < 0) { d += patDisp(o.p, p); continue; }
        float md = sdPrim(ops[o.mask].p, p); if (md > 0.07f) continue;   // this texture belongs to one part only
        d += patDisp(o.p, p) * (1 - smooth01(0.0f, 0.07f, md));
    }
    return d;
}

// ---- mesh part surfaces (u around, v bottom->top / start->end)
static V3 surfPoint(const Prim& P, float u, float v) {
    float th = u * 2 * PI;
    if (P.type == PR_TOR) {
        float ph = v * 2 * PI + PI; V3 rad = P.ax * cosf(th) + P.az * sinf(th);
        return P.c + rad * (P.r.x + P.r.y * cosf(ph)) + P.ay * (P.r.y * sinf(ph));
    }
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
    bool hasHead = false; Prim headP;   // the head part, for placing things on its real surface
    int fm = 0;                         // face mode for eye/mouth/arc/teeth: 0 = (yaw, el) degrees on the head, 1 = (x, y) projected from the front
    int lastMesh = -1;
    float hR() const { return (hr.x + hr.z) * 0.5f; }

    Op& push(const Prim& p, int mode, float k, bool mesh) { Op o; o.p = p; o.mode = mode; o.k = k; o.mesh = mesh; derive(o.p); ops.push_back(o); if (mesh) lastMesh = (int)ops.size() - 1; return ops.back(); }
    static Prim TO(V3 c, V3 n, float R, float r) { Prim p; p.type = PR_TOR; p.c = c; p.r = { R, r, r }; V3 a, b, z; fwdAxes(n, a, b, z); p.ax = a; p.ay = norm(n); p.az = b; return p; }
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
    template <class F> void sym(F fn) {
        size_t s = ops.size(); fn(); size_t e = ops.size();
        for (size_t i = s; i < e; i++) { Op o = ops[i]; mirrorPrim(o.p); derive(o.p); if (o.mask >= (int)s && o.mask < (int)e) o.mask += (int)(e - s); ops.push_back(o); }
    }
    // extra mesh shapes
    void box(V3 c, V3 r, V3 rot = { 0, 0, 0 }, float sq = 0.3f, float taper = 0, float k = 0.05f) { ell(c, r, rot, k, sq, taper); }
    void cyl(V3 c, V3 r, V3 rot = { 0, 0, 0 }, float round = 0.3f, float taper = 0, float k = 0.05f) { ell(c, r, rot, k, -std::max(round, 0.02f), taper); }
    void wedge(V3 c, V3 r, V3 rot = { 0, 0, 0 }, float sq = 0.3f, float taper = -0.9f, float k = 0.05f) { Prim p = E(c, r, rot, sq, taper); p.tm = 1; push(p, M_ADD, k, true); }
    void cone(V3 a, V3 b, float r, float k = 0.04f) { stick(a, b, r, 0.008f, k); }
    void tor(V3 c, V3 n, float R, float r, float k = 0.04f) { push(TO(c, n, R, r), M_ADD, k, true); }
    void ring(V3 c, V3 n, float R, float r, bool cutIn = true, float k = 0.01f) { push(TO(c, n, R, r), cutIn ? M_SUB : M_ADD, k, false); }
    void rollLast(float deg) { Prim& P = ops.back().p; float a = deg * PI / 180, c = cosf(a), s = sinf(a); V3 x = P.ax, y = P.ay; P.ax = x * c + y * s; P.ay = y * c - x * s; derive(P); }
    void hand(V3 s, V3 e, float r, float k = 0.04f) { stick(s, e, r, r * 0.85f, k); ell(e, v3(r, r, r) * 1.45f, { 0, 0, 0 }, k); }
    // a texture on the last mesh part only
    void patOn(int type, float sc, float amp, V3 dir = { 0, 1, 0 }, int cnt = 8, int part = -1) {
        int m = part < 0 ? lastMesh : part; V3 c = ops[m].p.bc; float rad = ops[m].p.br * 1.1f + 0.05f;
        pat(type, c, rad, sc, amp, dir, cnt); ops.back().mask = m;
    }
    // flat tongue: two flattened lobes with a groove down the middle
    void tongue(V3 base, V3 dir, float L, float w, float droop = 0.6f) {
        V3 d1 = norm(dir), d2 = norm(d1 + v3(0, -droop, 0)), c1 = base + d1 * (L * 0.3f), c2 = c1 + d1 * (L * 0.22f) + d2 * (L * 0.25f);
        ellN(c1, { w, w * 0.26f, L * 0.36f }, d1, 0.04f); ellN(c2, { w * 0.92f, w * 0.24f, L * 0.3f }, d2, 0.05f);
        V3 a1, u1, z1, a2, u2, z2; fwdAxes(d1, a1, u1, z1); fwdAxes(d2, a2, u2, z2);
        groove(c1 - d1 * (L * 0.2f) + u1 * (w * 0.25f), c1 + d1 * (L * 0.15f) + u1 * (w * 0.27f), c2 + d2 * (L * 0.15f) + u2 * (w * 0.22f), w * 0.08f);
    }
    // corkscrew tail starting at s heading 'back'
    void curl(V3 s, V3 back, float R, float r, int n = 10, float turns = 1.5f) {
        V3 b = norm(back), e1, e2; perp(b, e1, e2); V3 prev = s;
        for (int i = 1; i <= n; i++) {
            float t = (float)i / n, a = t * turns * 2 * PI, rad = R * (1 - 0.4f * t);
            V3 p = s + b * (t * R * 1.8f) + (e1 * (1 - cosf(a)) + e2 * sinf(a)) * rad; stick(prev, p, r, r, 0.015f); prev = p;
        }
    }
    // bat wing on the +x side (use inside sym)
    void batWing(V3 sh, float span) {
        V3 wr = sh + v3(span * 0.42f, span * 0.38f, -0.12f); stick(sh, wr, 0.06f, 0.045f, 0.03f);
        for (int i = 0; i < 3; i++) {
            float a = (42 - i * 40.0f) * PI / 180; V3 d = norm(v3(cosf(a), sinf(a), -0.12f)), tip = wr + d * (span * (0.78f - i * 0.14f));
            stick(wr, tip, 0.03f, 0.012f, 0.02f);
            V3 dd = norm(tip - sh); float L = len(tip - sh);
            ellN((sh + tip) * 0.5f + v3(0, -0.05f - i * 0.02f, -0.02f), { 0.022f, span * 0.2f, L * 0.5f }, dd, 0.03f);
        }
    }

    // points on the head (yaw: 0 = front, + toward +x; el: + up; degrees), found on the head part's real surface
    V3 hlocal(float yaw, float el) const {
        float y = yaw * PI / 180, e = el * PI / 180; V3 l = { hr.x * cosf(e) * sinf(y), hr.y * sinf(e), hr.z * cosf(e) * cosf(y) };
        float f = std::max(0.2f, 1 + htaper * l.y / hr.y); l.x *= f; l.z *= f; return l;
    }
    V3 hs(float yaw, float el) const {
        if (!hasHead) return hc + hlocal(yaw, el);
        float y = yaw * PI / 180, e = el * PI / 180; V3 d = norm(v3(hr.x * cosf(e) * sinf(y), hr.y * sinf(e), hr.z * cosf(e) * cosf(y)));
        float lo = 0, hi = headP.br * 1.6f + 0.1f;
        for (int i = 0; i < 26; i++) { float mid = (lo + hi) * 0.5f; if (sdPrim(headP, hc + d * mid) < 0) lo = mid; else hi = mid; }
        return hc + d * ((lo + hi) * 0.5f);
    }
    V3 hn(float yaw, float el) const {
        if (hasHead) return primNormal(headP, hs(yaw, el));
        V3 a = hlocal(yaw - 0.5f, el), b = hlocal(yaw + 0.5f, el), c = hlocal(yaw, el - 0.5f), d = hlocal(yaw, el + 0.5f); return norm(cross(b - a, d - c));
    }
    V3 hp(float yaw, float el, float out = 0) const { return hs(yaw, el) + hn(yaw, el) * out; }
    // the figure so far (mesh parts), and points on it seen from the front
    float sdNow(V3 p) const { float d = 1e9f; for (const Op& o : ops) if (o.mesh && o.mode == M_ADD) d = smin(d, sdPrim(o.p, p), o.k); return d; }
    V3 gradNow(V3 p) const { const float e = 0.002f; return norm(v3(sdNow(p + v3(e, 0, 0)) - sdNow(p - v3(e, 0, 0)), sdNow(p + v3(0, e, 0)) - sdNow(p - v3(0, e, 0)), sdNow(p + v3(0, 0, e)) - sdNow(p - v3(0, 0, e)))); }
    V3 ray(V3 o, V3 dir) const { dir = norm(dir); float t = 0; for (int i = 0; i < 200; i++) { float d = sdNow(o + dir * t); if (d < 1e-4f) break; t += std::max(d, 0.002f); if (t > 9) return o + dir * 4.0f; } return o + dir * t; }
    V3 fs(float x, float y) const { return ray(v3(x, y, 4), v3(0, 0, -1)); }
    V3 fp(float x, float y, float out = 0) const { V3 s = fs(x, y); return s + gradNow(s) * out; }
    V3 fn(float x, float y) const { return gradNow(fs(x, y)); }
    V3 sp(float a, float b, float out = 0) const { return fm == 0 ? hp(a, b, out) : fp(a, b, out); }
    V3 sn(float a, float b) const { return fm == 0 ? hn(a, b) : fn(a, b); }
    float su(float r) const { return fm == 0 ? r / hR() * 57.3f : r; }
    V3 tangentUp(float a, float b) const { V3 n = sn(a, b); return norm(v3(0, 1, 0) - n * n.y); }

    void head(V3 c, V3 r, float sq = 1, float taper = 0, float k = 0.06f) { hc = c; hr = r; htaper = taper; ell(c, r, { 0, 0, 0 }, k, sq, taper); ops.back().dens = 1.35f; headP = ops.back().p; hasHead = true; }
    // a curve along the surface, made of short straight tubes (cut in or added on)
    void arc(float y1, float e1, float y2, float e2, float bulge, float r, bool cutIn, float out = 0, float k = 0.012f, int n = 6) {
        V3 prev = sp(y1, e1, out);
        for (int i = 1; i <= n; i++) {
            float t = (float)i / n; V3 p = sp(lerpf(y1, y2, t), lerpf(e1, e2, t) + bulge * 4 * t * (1 - t), out);
            push(T(prev, (prev + p) * 0.5f, p, r, r), cutIn ? M_SUB : M_ADD, k, false); prev = p;
        }
    }
    void eye(float yaw, float el, float r, int st, float out = 0) {
        V3 n = sn(yaw, el), p = sp(yaw, el, out); float rd = su(r);
        switch (st) {
        case EYE_ALMOND: {
            float sl = yaw >= 0 ? 28.0f : -28.0f;
            cutN(p + n * (r * 0.2f), { r * 1.5f, r * 0.72f, r * 0.6f }, n, 0.03f); rollLast(sl);
            bumpN(p - n * (r * 0.32f), { r * 1.3f, r * 0.58f, r * 0.5f }, n, 0.02f); rollLast(sl);
        } break;
        case EYE_BALL: ellN(p - n * (r * 0.1f), { r, r, r }, n, 0.02f); cutN(p + n * (r * 0.92f), v3(r, r, r) * 0.34f, n, 0.01f); break;
        case EYE_X: arc(yaw - rd, el + rd, yaw + rd, el - rd, 0, r * 0.2f, true, out, 0.012f, 3); arc(yaw - rd, el - rd, yaw + rd, el + rd, 0, r * 0.2f, true, out, 0.012f, 3); break;
        case EYE_DOT: cutN(p, { r * 0.8f, r, r * 0.8f }, n, 0.015f); break;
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
        V3 a = sp(-halfYaw, el + curve), b = sp(halfYaw, el + curve); cut(a, v3(r, r, r) * 1.6f); cut(b, v3(r, r, r) * 1.6f);
    }
    void mouthOpen(float el, float halfYaw, float halfH, float depth, float yaw = 0) {
        V3 p = sp(yaw, el), n = sn(yaw, el);
        float w = fm ? halfYaw * 1.05f : hr.x * sinf(halfYaw * PI / 180) * 1.05f, h = fm ? halfH * 1.05f : hr.y * sinf(halfH * PI / 180) * 1.05f;
        cutN(p + n * (depth * 0.15f), { w, h, depth }, n, 0.03f);
    }
    void teeth(float el, float halfYaw, int count, float size, float out, float yaw0 = 0) {
        for (int i = 0; i < count; i++) {
            float yw = yaw0 + lerpf(-halfYaw, halfYaw, (i + 0.5f) / count); V3 n = sn(yw, el);
            bumpN(sp(yw, el, out), { size * 0.85f, size * 1.15f, size * 0.7f }, n, 0.006f, 0.45f);
        }
    }
    // pointy teeth (cones pointing 'dir') along a row
    void fangs(float el, float halfYaw, int count, float size, V3 dir, float out = -0.01f) {
        for (int i = 0; i < count; i++) {
            float yw = lerpf(-halfYaw, halfYaw, (i + 0.5f) / count); V3 b = sp(yw, el, out); bump(b + dir * (size * 0.4f), { size * 0.5f, size, size * 0.45f }, { 0, 0, 0 }, 0.006f);
            ops.back().p.taper = dir.y > 0 ? -0.9f : 0.9f; derive(ops.back().p);
        }
    }
    void nostrils(V3 c, float spacing, float r, V3 n) { V3 s = norm(cross(v3(0, 1, 0), n)); cutN(c + s * spacing, v3(r, r * 0.8f, r * 1.3f), n, 0.01f); cutN(c - s * spacing, v3(r, r * 0.8f, r * 1.3f), n, 0.01f); }
    void foot(float x, float z, float r, int toes = 3, bool leg = true) {
        V3 c = { x, r * 0.55f, z }; ell(c, { r * 0.85f, r * 0.55f, r * 1.2f }, { 0, x * 25, 0 }, 0.05f);
        float hx = x / hr.x, hz = z / hr.z, qq = 1 - hx * hx - hz * hz, hb = qq > 0 ? hc.y - hr.y * sqrtf(qq) : hc.y;   // head underside above the foot
        if (leg && hb > r * 0.9f) stick(v3(x, r * 0.6f, z - r * 0.25f), v3(x * 0.9f, hb + r * 0.6f, z * 0.6f - r * 0.2f), r * 0.42f, r * 0.42f, 0.06f);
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
{ "SNAGGLE", "BUILT BY ANCIENTS, BADLY", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.5f, 0.85f, 0.5f }, 0.12f, -0.86f);   // pyramid
    f.patOn(PAT_STRIPES, 0.24f, 0.014f, { 0, 1, 0 });   // stepped like a ziggurat
    f.fm = 1;
    f.eye(0, 0.95f, 0.3f, EYE_BIG);
    f.arc(-0.28f, 1.3f, 0.28f, 1.3f, 0.06f, 0.05f, false, 0.02f, 0.03f, 6);   // one big brow
    f.mouthOpen(0.44f, 0.34f, 0.1f, 0.26f);
    f.teeth(0.48f, 0.3f, 6, 0.05f, -0.03f);
    { V3 b = f.fp(0.16f, 0.34f, -0.04f); f.tube(b, b + v3(0.01f, 0.12f, 0.08f), b + v3(0.03f, 0.3f, 0.1f), 0.06f, 0.02f, 0.02f); }   // the snaggle tooth
    f.sym([&] {
        V3 s = f.fp(0.5f, 0.55f, -0.08f); f.hand(s, s + v3(0.32f, 0.22f, 0.12f), 0.07f);
        f.foot(0.4f, 0.92f, 0.17f, 2, false);
    });
} },
{ "HORNET", "BUTTS HEADS FOR FUN", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.75f, 0.7f, 0.7f });
    f.sym([&] {
        V3 hb = f.hp(40, 42, -0.12f); f.tube(hb, hb + v3(0.45f, 0.2f, 0.0f), hb + v3(0.4f, 0.75f, 0.1f), 0.17f, 0.01f, 0.06f);
        f.patOn(PAT_RINGS, 0.07f, 0.012f, norm(v3(0.6f, 0.4f, 0)));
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
    });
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
    f.head({ 0, 0.88f, 0 }, { 0.54f, 0.64f, 0.5f }, 0.28f);
    f.groove(f.hp(-45, 45), f.hp(0, 52, 0.02f), f.hp(45, 45), 0.025f);
    for (int i = 0; i < 6; i++) { float y = -35 + i * 14.0f; f.groove(f.hp(y, 40), f.hp(y, 47), f.hp(y, 54), 0.018f); }
    f.sym([&] {
        f.stick(f.hp(88, -15, -0.1f), f.hp(88, -15, 0.25f), 0.08f, 0.08f, 0.02f);
        f.eye(24, 15, 0.13f, EYE_HOLE); f.foot(0.26f, 0.1f, 0.2f, 2);
    });
    f.ell(f.hp(0, 92, -0.06f), { 0.5f, 0.1f, 0.47f }, { 0, 0, 0 }, 0.02f, 0.35f);
    f.patOn(PAT_FUR, 0.1f, 0.015f, { 1, 0, 0 });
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
    f.mouth(-32, 25, 5, 0.035f);
    f.curl(f.hp(180, -25, -0.04f), v3(0.1f, 0.3f, -1), 0.13f, 0.035f, 12, 1.6f);   // corkscrew tail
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
{ "SKULLY", "WATCHES YOU SLEEP", [](FB& f) {
    f.head({ 0, 1.24f, -0.06f }, { 0.76f, 0.64f, 0.82f }); f.ops.back().dens = 0.7f;                // big round cranium
    f.box({ 0, 0.8f, 0.14f }, { 0.48f, 0.3f, 0.5f }, { 0, 0, 0 }, 0.7f, 0.3f, 0.1f); f.ops.back().dens = 2.2f;   // face, pinched in under it
    f.box({ 0, 0.42f, 0.18f }, { 0.36f, 0.16f, 0.42f }, { 0, 0, 0 }, 0.6f, 0.2f, 0.08f); f.ops.back().dens = 1.8f;   // jaw
    f.fm = 1;
    f.sym([&] {
        f.cutN(f.hp(80, -4, 0.12f), { 0.24f, 0.3f, 0.2f }, f.hn(80, -4), 0.12f);                    // temple dents
        f.cutN(f.fp(0.23f, 0.92f, -0.03f), { 0.19f, 0.16f, 0.2f }, f.fn(0.23f, 0.92f), 0.04f); f.rollLast(20);   // slanted sockets
        f.arc(0.05f, 0.97f, 0.46f, 1.13f, 0.0f, 0.06f, false, 0.02f, 0.04f, 4);                     // angry brow ridge
        f.bumpN(f.fp(0.21f, 0.9f, -0.15f), v3(0.035f, 0.035f, 0.035f), f.fn(0.21f, 0.9f), 0.01f);   // pinprick pupils
        f.bumpN(f.fp(0.38f, 0.76f, -0.06f), { 0.13f, 0.07f, 0.1f }, f.fn(0.38f, 0.76f), 0.04f);     // cheekbones
        f.cutN(f.fp(0.045f, 0.72f, 0.0f), { 0.045f, 0.1f, 0.12f }, f.fn(0.045f, 0.72f), 0.015f); f.rollLast(25);   // nose hole
    });
    f.arc(-0.3f, 0.56f, 0.3f, 0.56f, 0, 0.025f, true, 0, 0.01f, 8);
    f.teeth(0.63f, 0.28f, 8, 0.055f, -0.025f); f.teeth(0.49f, 0.26f, 8, 0.05f, -0.025f);
    for (int i = -4; i <= 4; i++) { float x = i * 0.07f; f.groove(f.fp(x, 0.68f), f.fp(x, 0.56f, 0.01f), f.fp(x, 0.44f), 0.011f); }
} },
{ "GULP", "ATE THE LAST ONE", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.82f, 0.8f, 0.78f });
    f.mouthOpen(2, 50, 26, 0.45f);
    f.tongue({ 0, 0.62f, 0.4f }, { 0, -0.15f, 1 }, 0.75f, 0.24f, 1.1f);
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
    f.pat(PAT_BUMPS, f.hc, 1.4f, 0.16f, -0.02f);
    f.stick({ 0, 0.45f, -0.6f }, { 0, 0.42f, -1.0f }, 0.1f, 0.2f, 0.06f);
    const float sp[][2] = { { 0, 70 }, { 40, 45 }, { -40, 45 }, { 70, 42 }, { -70, 42 }, { 120, 40 }, { -120, 40 }, { 180, 50 }, { 150, -10 }, { -150, -10 }, { 42, -38 }, { -42, -38 } };
    for (auto& s : sp) { V3 b = f.hp(s[0], s[1], -0.06f), n = f.hn(s[0], s[1]); f.cone(b, b + n * 0.32f, 0.075f, 0.03f); }   // spines
} },
{ "WIZZLE", "KNOWS ONE SPELL (BADLY)", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.62f, 0.62f, 0.62f });
    f.ell(f.hc + v3(0, 0.4f, -0.03f), { 0.86f, 0.07f, 0.82f }, { -4, 0, 0 }, 0.04f);   // brim, centred on the head
    V3 hb = f.hc + v3(0, 0.44f, -0.04f); f.tube(hb, hb + v3(0.04f, 0.62f, -0.06f), hb + v3(-0.3f, 0.78f, -0.28f), 0.5f, 0.03f, 0.05f);
    f.patOn(PAT_WRINKLE, 0.3f, 0.02f);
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
} },
{ "FANGO", "ONLY DRINKS TOMATO JUICE", [](FB& f) {
    f.head({ 0, 0.75f, 0 }, { 0.62f, 0.68f, 0.6f });
    f.sym([&] {
        V3 b = f.hp(80, 30, -0.1f); f.tube(b, b + v3(0.2f, 0.1f, -0.02f), b + v3(0.36f, 0.48f, -0.1f), 0.15f, 0.01f, 0.05f);
        f.eye(24, 16, 0.17f, EYE_BALL);
        f.arc(10, 30, 42, 40, 0, 0.045f, false, 0.03f, 0.03f, 4);   // brows
        V3 t = f.hp(14, -24, -0.02f); f.stick(t, t + v3(0, -0.2f, 0.05f), 0.04f, 0.006f, 0.02f);
        f.batWing(f.hp(110, 5, -0.15f), 1.0f);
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
} },
{ "ROCKO", "HARD HEADED, LITERALLY", [](FB& f) {
    f.head({ 0, 0.92f, 0 }, { 0.56f, 0.72f, 0.54f }, 0.45f);
    f.bump(f.hp(45, 60, -0.1f), { 0.24f, 0.2f, 0.22f }, { 10, 20, 0 }, 0.08f, 0.5f);
    f.bump(f.hp(-60, -30, -0.1f), { 0.2f, 0.24f, 0.2f }, { 0, 0, 30 }, 0.08f, 0.5f);
    f.ridge(f.hp(-42, 28, 0.0f), f.hp(0, 28, 0.03f), f.hp(42, 28, 0.0f), 0.08f, 0.04f);   // flat heavy brow
    f.ellN(f.hp(0, 4, -0.1f), { 0.1f, 0.24f, 0.13f }, f.hn(0, 4), 0.04f, 0.5f);           // long nose
    f.sym([&] { f.eye(22, 16, 0.12f, EYE_SLIT); f.foot(0.28f, 0.08f, 0.2f, 2); });
    f.mouth(-30, 18, 0, 0.03f);
    f.pat(PAT_BUMPS, f.hc, 1.4f, 0.16f, 0.006f);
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
    f.head({ 0, 0.98f, 0 }, { 0.56f, 0.86f, 0.54f }, -0.7f);   // upright tube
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
    f.ell({ 0, 0.2f, -0.68f }, { 0.32f, 0.08f, 0.42f }, { -20, 0, 0 }, 0.05f);
    f.patOn(PAT_SHINGLE, 0.07f, 0.012f, { 0, 0, -1 });
} },
{ "HELMO", "ONE SMALL STEP, ONE BIG HEAD", [](FB& f) {
    f.box({ 0, 0.4f, 0 }, { 0.42f, 0.32f, 0.32f }, { 0, 0, 0 }, 0.75f, 0, 0.08f);         // suit
    f.box({ 0, 0.55f, -0.36f }, { 0.36f, 0.3f, 0.14f }, { 0, 0, 0 }, 0.4f, 0, 0.05f);      // backpack
    f.tor({ 0, 0.7f, 0 }, { 0, 1, 0 }, 0.36f, 0.08f, 0.04f);                               // neck ring
    f.head({ 0, 1.22f, 0 }, { 0.64f, 0.6f, 0.62f });                                       // helmet bubble
    V3 vp = f.hp(0, 4), vn = f.hn(0, 4);
    f.cutN(vp, { 0.42f, 0.36f, 0.3f }, vn, 0.03f);                                         // open visor...
    V3 fc = { 0, 1.18f, 0.02f }; f.bump(fc, { 0.5f, 0.48f, 0.54f }, { 0, 0, 0 }, 0.02f);   // ...with the face inside
    f.ring(vp - vn * 0.01f, vn, 0.42f, 0.045f, false, 0.02f);                              // visor rim
    auto fpt = [&](float x, float y) { return fc + norm(v3(x / 0.5f, y / 0.48f, 1.0f)) * 0.53f; };
    f.sym([&] {
        V3 e = fpt(0.15f, 0.07f), en = norm(e - fc); f.bumpN(e, v3(0.08f, 0.09f, 0.06f), en, 0.01f); f.cutN(e + en * 0.055f, v3(0.03f, 0.03f, 0.03f), en, 0.005f);
        f.cyl(f.hp(90, 0, -0.02f), { 0.14f, 0.06f, 0.14f }, { 0, 0, 90 }, 0.4f);           // ear pucks
        f.hand({ 0.38f, 0.58f, 0.05f }, { 0.6f, 0.28f, 0.14f }, 0.1f);
        f.foot(0.22f, 0.04f, 0.17f, 2, false);
        f.bump({ 0.12f, 0.42f, 0.33f }, v3(0.04f, 0.04f, 0.03f), { 0, 0, 0 }, 0.01f);      // suit buttons
    });
    f.groove(fpt(-0.12f, -0.12f), fpt(0, -0.18f), fpt(0.12f, -0.12f), 0.022f);              // smile
    f.cut({ 0, 0.42f, 0.34f }, { 0.08f, 0.06f, 0.04f }, { 0, 0, 0 }, 0.01f);
    V3 a = f.hp(-40, 55, -0.03f); f.stick(a, a + v3(-0.08f, 0.32f, 0), 0.025f, 0.02f, 0.02f); f.ell(a + v3(-0.08f, 0.36f, 0), v3(0.05f, 0.05f, 0.05f), { 0, 0, 0 }, 0.02f);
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
    V3 b = f.hp(0, -5, -0.1f), m1 = b + v3(0, -0.42f, 0.32f), b1 = b + v3(0.02f, -0.66f, 0.48f);   // trunk hangs, then curls up at the end
    f.tube(b, m1, b1, 0.21f, 0.14f, 0.05f);
    for (int i = 0; i < 7; i++) {   // skin folds around the trunk
        float t = 0.3f + i * 0.1f, s = 1 - t; V3 p = b * (s * s) + m1 * (2 * s * t) + b1 * (t * t), tg = (m1 - b) * (2 * s) + (b1 - m1) * (2 * t);
        f.ring(p, tg, lerpf(0.21f, 0.14f, t), 0.016f, true, 0.008f);
    }
    V3 m2 = b1 + v3(0.01f, -0.08f, 0.14f), b2 = b1 + v3(0.03f, 0.04f, 0.25f); f.tube(b1, m2, b2, 0.14f, 0.13f, 0.04f);
    V3 td = norm(b2 - m2); f.ellN(b2, { 0.15f, 0.15f, 0.07f }, td, 0.03f);   // flared tip
    f.nostrils(b2 + td * 0.065f, 0.055f, 0.035f, td);
    f.sym([&] {
        V3 ec = f.hp(80, 5, 0.05f) + v3(0.08f, 0, -0.05f), en = norm(v3(0.4f, 0, 1));
        f.ellN(ec, { 0.45f, 0.5f, 0.07f }, en, 0.06f);
        f.cutN(ec + en * 0.075f + v3(-0.03f, 0.02f, 0), { 0.33f, 0.38f, 0.05f }, en, 0.03f);   // inside of the ear
        f.ridge(ec + en * 0.03f + v3(-0.12f, 0.15f, 0), ec + en * 0.03f + v3(-0.2f, 0.0f, 0.0f), ec + en * 0.03f + v3(-0.1f, -0.2f, 0), 0.025f, 0.02f);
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
    f.tube({ 0, 0.5f, -0.7f }, { 0, 0.3f, -1.1f }, { 0.25f, 0.15f, -1.3f }, 0.25f, 0.04f, 0.08f);
    f.pat(PAT_SHINGLE, { 0, 0.8f, -0.4f }, 1.4f, 0.2f, 0.016f, { 0, -0.3f, -1 });
    for (int i = 0; i < 4; i++) { float z = -0.2f - i * 0.18f; V3 b = v3(0, 0.66f + 0.45f * sqrtf(1 - z * z / 0.9f), z); f.cone(b, b + v3(0, 0.2f, -0.06f), 0.07f, 0.03f); }   // back ridge spikes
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
{ "ONION", "MAKES EVERYONE CRY", [](FB& f) {
    f.head({ 0, 0.8f, 0 }, { 0.74f, 0.66f, 0.74f });
    V3 top = f.hc + v3(0.06f, 1.12f, -0.03f);
    f.tube(f.hp(0, 90, -0.3f), f.hc + v3(0, 0.9f, 0), top, 0.32f, 0.02f, 0.14f);     // pointy neck
    f.stick(top, top + v3(-0.12f, 0.12f, 0.02f), 0.025f, 0.006f, 0.01f); f.stick(top, top + v3(0.1f, 0.15f, -0.03f), 0.025f, 0.006f, 0.01f);
    for (int i = 0; i < 7; i++) { float a = i * 0.9f; V3 d = v3(sinf(a), 0, cosf(a)), s = f.hc + d * 0.12f + v3(0, -0.6f, 0);
        f.tube(s, s + d * 0.12f + v3(0, -0.1f, 0), s + d * (0.22f + (i % 3) * 0.05f) + v3(0, -0.12f, 0), 0.03f, 0.015f, 0.02f); }   // roots
    f.pat(PAT_RIBS, f.hc, 2.4f, 1, 0.013f, { 0, 1, 0 }, 22);   // onion skin lines, top to bottom
    f.sym([&] {
        f.eye(24, 14, 0.13f, EYE_DOME);
        f.arc(10, 34, 38, 27, 0, 0.035f, false, 0.03f, 0.03f, 4);       // worried brows
        f.arc(27, 2, 31, -26, 0, 0.028f, false, 0.0f, 0.02f, 4);        // tear streams
        f.bumpN(f.hp(31, -30, -0.01f), { 0.055f, 0.075f, 0.04f }, f.hn(31, -30), 0.01f);
        f.foot(0.3f, 0.1f, 0.18f);
    });
    f.mouth(-24, 16, -6, 0.035f);
} },
{ "KING KRUNK", "RULES A KINGDOM OF ONE", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.68f, 0.66f, 0.64f });
    V3 cc = f.hc + v3(0, 0.57f, -0.03f);   // crown sits square on top
    f.cyl(cc, { 0.46f, 0.13f, 0.44f }, { 0, 0, 0 }, 0.3f, 0.15f, 0.02f);
    for (int i = 0; i < 6; i++) { float a = i * PI / 3; V3 b = cc + v3(sinf(a) * 0.44f, 0.08f, cosf(a) * 0.42f); f.stick(b, b + v3(sinf(a) * 0.06f, 0.25f, cosf(a) * 0.06f), 0.08f, 0.01f, 0.02f); f.bump(b + v3(sinf(a) * 0.06f, 0.27f, cosf(a) * 0.06f), v3(0.04f, 0.04f, 0.04f)); }
    f.bumpN(cc + v3(0, 0, 0.47f), { 0.08f, 0.06f, 0.04f }, v3(0, 0, 1), 0.01f, 0.4f);
    f.ring(cc + v3(0, -0.07f, 0), { 0, 1, 0 }, 0.42f, 0.025f, true);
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
    V3 w = f.hp(-62, 15, -0.1f), wm = w + v3(-0.34f, 0.06f, 0.12f), we = w + v3(-0.4f, 0.4f, 0.26f);   // the worm
    f.tube(w, wm, we, 0.11f, 0.1f, 0.03f);
    for (int i = 0; i < 7; i++) { float t = 0.2f + i * 0.11f, s = 1 - t; V3 p = w * (s * s) + wm * (2 * s * t) + we * (t * t), tg = (wm - w) * (2 * s) + (we - wm) * (2 * t); f.ring(p, tg, lerpf(0.11f, 0.1f, t), 0.014f, true, 0.006f); }
    V3 wh = we + norm(we - wm) * 0.1f; f.ell(wh, v3(0.14f, 0.13f, 0.14f), { 0, 0, 0 }, 0.04f);
    for (int s = -1; s <= 1; s += 2) { V3 en = norm(v3(s * 0.38f, 0.25f, 1)), e = wh + en * 0.12f; f.bumpN(e, v3(0.04f, 0.045f, 0.03f), en, 0.006f); f.cutN(e + en * 0.03f, v3(0.014f, 0.014f, 0.014f), en, 0.003f); }
    f.groove(wh + norm(v3(-0.4f, -0.2f, 1)) * 0.14f, wh + norm(v3(0, -0.4f, 1)) * 0.14f, wh + norm(v3(0.4f, -0.2f, 1)) * 0.14f, 0.012f);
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
    V3 b = f.hc + v3(0, 0.44f, -0.05f);   // nightcap pulled down over the crown
    f.tube(b, b + v3(0.04f, 0.62f, -0.1f), b + v3(0.56f, 0.5f, -0.36f), 0.56f, 0.05f, 0.04f);
    f.patOn(PAT_WRINKLE, 0.22f, 0.015f);
    f.ell(b + v3(0.62f, 0.44f, -0.38f), { 0.13f, 0.13f, 0.13f }, { 0, 0, 0 }, 0.03f);
    f.patOn(PAT_BUMPS, 0.04f, -0.012f);
    f.tor(f.hc + v3(0, 0.4f, -0.04f), { 0, 1, -0.08f }, 0.58f, 0.085f, 0.03f);   // rolled brim
    f.sym([&] { f.eye(25, 12, 0.15f, EYE_WINK); f.foot(0.32f, 0.08f, 0.2f); });
    f.mouthOpen(-22, 7, 7, 0.1f);
    f.bump(f.hp(-8, -32, 0.0f), { 0.035f, 0.08f, 0.035f }, { 0, 0, 0 }, 0.02f);
} },
{ "RAZZ", "BLOWS RASPBERRIES AT DOGS", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.74f, 0.72f, 0.7f });
    f.eye(26, 20, 0.2f, EYE_BIG); f.eye(-26, 18, 0.16f, EYE_WINK);
    f.arc(-40, 38, -12, 34, 3, 0.05f, false, 0.03f, 0.03f, 4); f.arc(12, 44, 42, 40, 3, 0.05f, false, 0.03f, 0.03f, 4);
    f.mouthOpen(-20, 20, 5, 0.1f, 8);
    f.tongue(f.hp(8, -20, -0.12f), v3(0.3f, -0.1f, 1), 0.55f, 0.17f, 1.2f);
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
    f.patOn(PAT_SPIRAL, 0.12f, 0.02f, norm(tip - b), 2);
    f.tube(f.hp(0, 40, -0.06f), f.hp(0, 90, 0.1f), f.hp(0, 150, -0.06f), 0.09f, 0.07f, 0.05f);   // mohawk
    f.patOn(PAT_FUR, 0.06f, 0.02f, { 0, 0, 1 });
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
{ "CHEDDA", "AGED TO PERFECTION. SMELLS LIKE IT", [](FB& f) {
    f.wedge({ 0, 0.86f, 0 }, { 0.46f, 0.8f, 0.36f }, { 0, 0, 0 }, 0.12f, -0.85f);   // a standing wedge of cheese
    f.fm = 1;
    const float holes[][3] = { { 0.3f, 0.32f, 0.09f }, { -0.42f, 0.22f, 0.07f }, { 0.04f, 1.38f, 0.05f }, { -0.18f, 0.24f, 0.05f }, { 0.48f, 0.12f, 0.05f }, { 0.12f, 1.12f, 0.045f } };
    for (auto& h : holes) f.cutN(f.fp(h[0], h[1], 0.02f), v3(h[2], h[2], h[2] * 1.4f), f.fn(h[0], h[1]), 0.015f);
    for (int i = 0; i < 4; i++) { V3 p = { (i - 1.5f) * 0.36f, 0.25f + (i & 1) * 0.3f - i * 0.03f, -0.36f }; f.cut(p, v3(0.08f, 0.08f, 0.1f), { 0, 0, 0 }, 0.015f); }
    f.sym([&] { f.eye(0.15f, 0.88f, 0.1f, EYE_DOME); f.arc(0.06f, 1.0f, 0.24f, 1.05f, 0, 0.025f, false, 0.02f, 0.02f, 3);
                V3 s = f.fp(0.4f, 0.55f, -0.1f); f.hand(s, s + v3(0.3f, -0.05f, 0.1f), 0.06f); f.foot(0.32f, 0.1f, 0.16f, 2, false); });
    f.mouthOpen(0.6f, 0.2f, 0.07f, 0.1f); f.teeth(0.65f, 0.16f, 4, 0.045f, -0.02f);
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
// ------------------------------------------------ series 2
{ "BOOLY", "HAUNTS ONE (1) CLOSET", [](FB& f) {
    f.cyl({ 0, 0.55f, 0 }, { 0.56f, 0.5f, 0.52f }, { 0, 0, 0 }, 0.25f, -0.28f, 0.1f);   // sheet, flaring out
    f.head({ 0, 1.15f, 0 }, { 0.55f, 0.6f, 0.52f }, 1, 0, 0.2f);
    for (int i = 0; i < 8; i++) { float a = i * PI / 4 + 0.39f; V3 d = v3(sinf(a), 0, cosf(a)); f.ell(d * 0.64f + v3(0, 0.1f + (i & 1) * 0.07f, 0), { 0.17f, 0.12f, 0.17f }, { 0, a * 57.3f, 0 }, 0.08f); }   // wavy hem
    f.sym([&] {
        f.cutN(f.hp(20, 6, 0.02f), { 0.11f, 0.17f, 0.12f }, f.hn(20, 6), 0.04f);
        V3 s = f.hp(84, -35, -0.12f); f.tube(s, s + v3(0.22f, 0.02f, 0.12f), s + v3(0.32f, 0.36f, 0.32f), 0.14f, 0.05f, 0.08f);   // BOO arms
    });
    f.mouthOpen(-24, 11, 13, 0.25f);
    f.pat(PAT_STRIPES, { 0, 0.4f, 0 }, 0.75f, 0.22f, 0.01f, { 1, 0, 0.6f });   // sheet folds
} },
{ "GLEEP", "PROBES FOR FUN", [](FB& f) {
    f.head({ 0, 1.32f, 0 }, { 0.68f, 0.58f, 0.6f }, 1, 0.55f);   // light bulb skull, tiny chin
    f.stick({ 0, 0.85f, 0 }, { 0, 0.6f, 0 }, 0.08f, 0.09f, 0.04f);
    f.ell({ 0, 0.4f, 0 }, { 0.24f, 0.3f, 0.2f }, { 0, 0, 0 }, 0.06f, 1, 0.25f);
    f.sym([&] {
        f.eye(32, -6, 0.2f, EYE_ALMOND);
        f.hand({ 0.2f, 0.55f, 0 }, { 0.42f, 0.25f, 0.18f }, 0.04f);
        f.stick({ 0.13f, 0.2f, 0 }, { 0.16f, 0.06f, 0.04f }, 0.05f, 0.05f, 0.03f); f.foot(0.17f, 0.08f, 0.1f, 2, false);
    });
    f.cut(f.hp(0, -38, 0.0f), v3(0.012f, 0.012f, 0.012f)); f.cut(f.hp(4, -38, 0.0f), v3(0.012f, 0.012f, 0.012f));
    f.mouth(-52, 7, 0, 0.018f);
    f.pat(PAT_WRINKLE, f.hp(0, 80), 0.5f, 0.12f, 0.01f);
} },
{ "KABOOM", "SHORT FUSE", [](FB& f) {
    f.head({ 0, 0.86f, 0 }, { 0.76f, 0.74f, 0.74f });
    V3 cp = f.hp(-18, 60, -0.06f); f.cyl(cp, { 0.2f, 0.13f, 0.2f }, { 0, 0, 16 }, 0.25f);
    V3 a = cp + v3(-0.04f, 0.12f, 0), e = a + v3(-0.12f, 0.45f, 0.05f); f.tube(a, a + v3(-0.32f, 0.15f, 0), e, 0.045f, 0.04f, 0.02f);
    f.patOn(PAT_SPIRAL, 0.05f, 0.008f, { -0.5f, 0.5f, 0 }, 1);
    for (int i = 0; i < 7; i++) { float t = i * 0.9f; V3 d = norm(v3(cosf(t), sinf(t) * 0.8f + 0.4f, sinf(t * 1.7f) * 0.5f)); f.cone(e, e + d * (0.12f + (i & 1) * 0.07f), 0.035f, 0.01f); }   // spark
    f.ring(f.hc, { 0, 1, 0 }, 0.75f, 0.03f, true, 0.01f);
    for (int i = 0; i < 12; i++) { float t = i * PI / 6; f.bump(f.hc + v3(sinf(t) * 0.74f, 0.07f, cosf(t) * 0.72f), v3(0.035f, 0.035f, 0.035f), { 0, 0, 0 }, 0.01f); }
    f.sym([&] { f.eye(25, 18, 0.15f, EYE_ANGRY); f.foot(0.36f, 0.1f, 0.2f); });
    f.mouthOpen(-26, 28, 7, 0.12f); f.teeth(-22.5f, 24, 7, 0.05f, -0.02f); f.teeth(-30, 22, 6, 0.05f, -0.02f);
} },
{ "CHUM", "JUST HERE FOR THE SNACKS", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.52f, 0.95f, 0.6f }, 1, -0.45f);   // bullet body bursting up
    f.ell(f.hp(180, 10, -0.05f) + v3(0, 0.2f, -0.05f), { 0.05f, 0.34f, 0.26f }, { -35, 0, 0 }, 0.05f, 1, -0.75f);   // dorsal fin
    f.sym([&] {
        f.ell(f.hp(90, -40, -0.05f) + v3(0.18f, -0.08f, 0.05f), { 0.34f, 0.045f, 0.17f }, { 0, -20, -28 }, 0.05f);   // side fins
        f.eye(52, 22, 0.075f, EYE_DOME);
        for (int i = 0; i < 3; i++) f.arc(64 + i * 7.0f, 2, 66 + i * 7.0f, -18, 3, 0.017f, true, 0, 0.01f, 3);   // gills
        f.ell({ 0.28f, 0.12f, -0.55f }, { 0.36f, 0.05f, 0.15f }, { 0, 50, -15 }, 0.05f);   // tail flukes
    });
    f.mouthOpen(-20, 36, 11, 0.2f);
    f.fangs(-12.5f, 32, 9, 0.07f, { 0, -1, 0 }); f.fangs(-28, 28, 8, 0.065f, { 0, 1, 0 });
    f.arc(-70, -42, 70, -42, -8, 0.02f, true, 0, 0.01f, 8);   // belly line
} },
{ "DEVVY", "DID IT ON PURPOSE", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.64f, 0.7f, 0.6f }, 1, 0.32f);
    f.cone(f.hp(0, -72, -0.08f), f.hp(0, -72, 0.05f) + v3(0, -0.3f, 0.12f), 0.1f, 0.03f);   // goatee
    f.ell({ 0, 0.25f, -0.02f }, { 0.3f, 0.26f, 0.26f }, { 0, 0, 0 }, 0.08f);
    f.sym([&] {
        V3 b = f.hp(32, 52, -0.08f); f.tube(b, b + v3(0.22f, 0.12f, 0.02f), b + v3(0.26f, 0.52f, 0.1f), 0.14f, 0.01f, 0.05f);
        f.patOn(PAT_RINGS, 0.06f, 0.008f, { 0.4f, 0.8f, 0 });
        V3 e = f.hp(88, 12, -0.08f); f.cone(e, e + v3(0.3f, 0.12f, -0.08f), 0.1f, 0.03f);   // pointy ears
        f.eye(24, 18, 0.14f, EYE_ANGRY); f.foot(0.24f, 0.08f, 0.17f, 2);
        f.hand({ 0.25f, 0.38f, 0.05f }, { 0.48f, 0.42f, 0.25f }, 0.06f);
    });
    f.mouth(-28, 40, 14, 0.04f); f.teeth(-26, 26, 6, 0.04f, -0.02f);
    V3 t = { 0, 0.15f, -0.25f }; f.tube(t, t + v3(0.1f, -0.1f, -0.45f), t + v3(0.35f, 0.45f, -0.55f), 0.06f, 0.035f, 0.04f);
    f.ell(t + v3(0.37f, 0.58f, -0.56f), { 0.13f, 0.14f, 0.035f }, { 0, -50, 0 }, 0.02f, 1, -0.8f);   // arrow tail
} },
{ "GRIMGOR", "SHOWS UP UNINVITED", [](FB& f) {
    f.box({ 0, 0.72f, -0.05f }, { 0.68f, 0.46f, 0.46f }, { 12, 0, 0 }, 0.65f, 0.3f, 0.12f);   // hulking shoulders
    f.patOn(PAT_WRINKLE, 0.18f, 0.016f);
    f.head({ 0, 1.1f, 0.32f }, { 0.36f, 0.34f, 0.36f }, 1, 0, 0.14f);
    f.ell({ 0, 0.9f, 0.48f }, { 0.32f, 0.15f, 0.22f }, { 0, 0, 0 }, 0.08f);   // jutting jaw
    f.sym([&] {
        V3 b = f.hp(55, 40, -0.08f); f.tube(b, b + v3(0.4f, 0.12f, -0.15f), b + v3(0.38f, -0.25f, 0.15f), 0.11f, 0.015f, 0.04f);   // ram horns
        V3 c = f.hp(22, 72, -0.06f); f.cone(c, c + v3(0.06f, 0.32f, -0.05f), 0.07f, 0.03f);
        f.cone({ 0.16f, 0.96f, 0.62f }, { 0.18f, 1.18f, 0.64f }, 0.05f, 0.02f);   // tusks
        f.eye(26, 12, 0.09f, EYE_ANGRY);
        V3 s = { 0.6f, 0.95f, 0.1f }; f.tube(s, s + v3(0.3f, -0.2f, 0.12f), s + v3(0.32f, -0.72f, 0.28f), 0.16f, 0.13f, 0.06f); f.ell(s + v3(0.32f, -0.8f, 0.3f), { 0.18f, 0.15f, 0.2f }, { 0, 0, 0 }, 0.05f, 0.6f);
        f.batWing({ 0.3f, 1.05f, -0.35f }, 0.6f);
        f.foot(0.34f, -0.05f, 0.2f, 3, false);
    });
    f.mouth(-35, 18, -3, 0.025f);
} },
{ "ROTTY", "BRAAAINS? NAH, SNACKS", [](FB& f) {
    f.box({ 0, 0.48f, 0 }, { 0.36f, 0.34f, 0.26f }, { 0, 0, -6 }, 0.55f, 0, 0.08f);
    f.head({ 0, 1.15f, 0.02f }, { 0.58f, 0.58f, 0.54f });
    f.ops.back().p.ax = norm(v3(0.96f, -0.26f, 0)); f.ops.back().p.ay = norm(v3(0.26f, 0.96f, 0)); derive(f.ops.back().p);   // lolling head
    f.ell(f.hp(-35, 52, -0.18f), { 0.28f, 0.2f, 0.26f }, { 0, 0, 20 }, 0.05f);   // exposed brain
    f.patOn(PAT_GYRI, 0.14f, 0.016f);
    f.eye(24, 12, 0.15f, EYE_BALL); f.eye(-24, 18, 0.11f, EYE_X);
    f.arc(-10, 48, 40, 34, 0, 0.022f, true, 0, 0.01f, 5);   // stitches
    for (int i = 0; i < 5; i++) { float y = -2 + i * 10.0f, e = 45 - i * 2.8f; f.arc(y, e + 6, y + 1, e - 6, 0, 0.014f, false, 0.0f, 0.006f, 1); }
    f.mouthOpen(-30, 20, 6, 0.1f, 8); f.teeth(-26, 14, 3, 0.05f, -0.02f, 8);
    f.ellN(f.hp(88, 5, -0.03f), { 0.12f, 0.16f, 0.06f }, f.hn(88, 5));
    f.hand({ 0.3f, 0.7f, 0.1f }, { 0.36f, 0.72f, 0.65f }, 0.08f); f.hand({ -0.3f, 0.65f, 0.1f }, { -0.32f, 0.55f, 0.6f }, 0.08f);   // reaching
    f.foot(0.18f, 0.0f, 0.17f, 2); f.foot(-0.2f, 0.1f, 0.17f, 2);
} },
{ "SHROOMY", "A REAL FUN GUY", [](FB& f) {
    f.head({ 0, 0.52f, 0 }, { 0.38f, 0.52f, 0.36f }, -0.5f, -0.12f);   // stem
    f.ell({ 0, 1.2f, 0 }, { 0.98f, 0.45f, 0.92f }, { 0, 0, 0 }, 0.06f);   // cap
    int cap = f.lastMesh;
    f.ell({ 0, 0.98f, 0 }, { 0.84f, 0.08f, 0.8f }, { 0, 0, 0 }, 0.03f);  // gills
    f.patOn(PAT_RIBS, 1, 0.014f, { 0, 1, 0 }, 40);
    const float sp[][3] = { { 0, 80, 0.13f }, { 50, 30, 0.12f }, { -60, 35, 0.14f }, { 150, 40, 0.13f }, { -140, 20, 0.11f }, { 95, 15, 0.1f }, { 10, 30, 0.09f } };
    for (auto& s : sp) { float y = s[0] * PI / 180, e = s[1] * PI / 180; V3 n = norm(v3(sinf(y) * cosf(e) / 0.98f, sinf(e) / 0.45f, cosf(y) * cosf(e) / 0.92f));
        V3 p = v3(0, 1.2f, 0) + v3(0.98f * sinf(y) * cosf(e), 0.45f * sinf(e), 0.92f * cosf(y) * cosf(e)); f.bumpN(p - n * 0.02f, v3(s[2], s[2], 0.035f), n, 0.02f); }   // spots
    (void)cap;
    f.sym([&] { f.eye(26, 25, 0.1f, EYE_DOME); f.foot(0.22f, 0.1f, 0.15f, 2, false); });
    f.mouth(-5, 16, 6, 0.03f);
} },
{ "GOOBER", "NOT ACTUALLY A NUT", [](FB& f) {
    f.ell({ 0, 0.52f, 0 }, { 0.5f, 0.52f, 0.48f }, { 0, 0, 0 }, 0.06f);
    f.ell({ 0, 0.98f, 0 }, { 0.36f, 0.24f, 0.34f }, { 0, 0, 0 }, 0.2f);   // waist
    f.head({ 0, 1.38f, 0.02f }, { 0.47f, 0.46f, 0.45f }, 1, 0, 0.2f);
    f.pat(PAT_RIBS, { 0, 1, 0 }, 2.5f, 1, 0.012f, { 0, 1, 0 }, 14); f.pat(PAT_GRID, { 0, 1, 0 }, 2.5f, 0.17f, 0.008f, { 0, 1, 0 }, 12);   // shell net
    f.sym([&] {
        f.eye(24, 8, 0.12f, EYE_DOME); f.arc(10, 30, 38, 26, 0, 0.03f, false, 0.02f, 0.02f, 3);
        f.hand({ 0.45f, 0.65f, 0.05f }, { 0.65f, 0.45f, 0.2f }, 0.04f);
        f.stick({ 0.2f, 0.1f, 0.05f }, { 0.22f, -0.12f, 0.05f }, 0.045f, 0.045f, 0.02f); f.foot(0.24f, 0.12f, 0.12f, 2, false);
    });
    f.mouth(-20, 22, 9, 0.03f);
} },
{ "DUNKO", "HOLE-Y MOLY", [](FB& f) {
    f.tor({ 0, 1.0f, 0 }, { 0, 0, 1 }, 0.62f, 0.36f, 0.04f);
    f.push(FB::TO({ 0, 1.03f, 0.07f }, { 0, 0, 1 }, 0.62f, 0.33f), M_ADD, 0.01f, false);   // icing layer
    for (int i = 0; i < 7; i++) { float a = -2.4f + i * 0.4f + (i & 1) * 0.1f; V3 d = v3(cosf(a), sinf(a), 0); f.bump(v3(0, 1, 0) + d * 0.88f + v3(0, -0.04f, 0.22f), { 0.06f, 0.1f + (i % 3) * 0.04f, 0.05f }, { 0, 0, a * 57.3f + 90 }, 0.03f); }   // drips
    for (int i = 0; i < 22; i++) {   // sprinkles
        float a = i * 2.39996f, rr = 0.5f + 0.24f * hashf(i, 3, 7); V3 c = v3(cosf(a) * rr, 1 + sinf(a) * rr, 0); c = f.ray(c + v3(0, 0, 2), v3(0, 0, -1)) + v3(0, 0, 0.03f);
        float o = hashf(i, 9, 1) * PI; V3 d = v3(cosf(o), sinf(o), 0) * 0.045f; f.ridge(c - d, c, c + d, 0.017f, 0.005f);
    }
    f.fm = 1;
    f.sym([&] { f.eye(0.3f, 1.47f, 0.1f, EYE_DOME); f.foot(0.3f, 0.12f, 0.16f, 2, false); f.hand(v3(0.85f, 0.9f, 0), v3(1.08f, 0.7f, 0.15f), 0.05f); });
    f.mouthOpen(0.5f, 0.2f, 0.06f, 0.1f); f.arc(-0.26f, 0.6f, 0.26f, 0.6f, -0.1f, 0.025f, true, 0, 0.01f, 6);
} },
{ "PEEPS", "HATCHED A PLAN", [](FB& f) {
    f.ell({ 0, 0.5f, 0 }, { 0.62f, 0.56f, 0.6f }, { 0, 0, 0 }, 0.05f);   // shell cup
    int sh = f.lastMesh;
    for (int i = 0; i < 11; i++) { float a = i * 2 * PI / 11; V3 d = v3(sinf(a), 0, cosf(a)), b = d * 0.5f + v3(0, 0.82f, 0); f.cone(b, b + d * 0.05f + v3(0, (i & 1) ? 0.2f : 0.11f, 0), 0.1f, 0.02f); }   // jagged rim
    f.head({ 0, 1.12f, 0.02f }, { 0.48f, 0.46f, 0.46f });
    f.patOn(PAT_FUR, 0.07f, 0.012f, { 0, 1, 0 });
    V3 hb = { 0.05f, 1.6f, -0.02f }; f.ell(hb, { 0.4f, 0.2f, 0.38f }, { 0, 0, 14 }, 0.04f);   // shell hat
    for (int i = 0; i < 9; i++) { float a = i * 2 * PI / 9; V3 d = v3(sinf(a) * 0.36f, -0.08f - sinf(a) * 0.09f, cosf(a) * 0.34f); f.cone(hb + d, hb + d + v3(0, (i & 1) ? -0.13f : -0.07f, 0), 0.07f, 0.02f); }
    V3 bk = f.hp(0, -6, -0.06f); f.cone(bk, bk + v3(0, -0.04f, 0.26f), 0.1f, 0.02f); f.groove(bk + v3(-0.1f, -0.01f, 0.04f), bk + v3(0, -0.03f, 0.14f), bk + v3(0.1f, -0.01f, 0.04f), 0.012f);
    f.sym([&] { f.eye(26, 16, 0.09f, EYE_DOME); f.ellN(f.hp(85, -45, -0.05f) + v3(0.05f, 0, 0), { 0.08f, 0.22f, 0.15f }, v3(1, 0.3f, 0), 0.04f); });
    f.pat(PAT_BUMPS, { 0, 0.4f, 0 }, 0.8f, 0.2f, 0.006f); f.ops.back().mask = sh;
} },
{ "DILL", "IN A REAL PICKLE", [](FB& f) {
    f.tube({ 0, 0.42f, 0 }, { 0.32f, 1.05f, 0 }, { -0.05f, 1.62f, 0.02f }, 0.42f, 0.36f, 0.05f);
    f.patOn(PAT_BUMPS, 0.13f, -0.016f);
    f.fm = 1;
    f.sym([&] { f.eye(0.24f, 1.28f, 0.12f, EYE_SLEEPY); f.hand(v3(0.45f, 0.85f, 0.05f), v3(0.72f, 0.62f, 0.2f), 0.045f); f.foot(0.22f, 0.12f, 0.15f, 2); });
    f.mouth(1.0f, 0.18f, -0.04f, 0.03f); f.arc(0.14f, 1.06f, 0.26f, 1.1f, 0, 0.025f, true, 0, 0.01f, 2);   // smirk
    for (int i = 0; i < 8; i++) { float a = i * 2.1f; V3 c = v3(sinf(a) * 0.4f + 0.1f, 0.4f + i * 0.17f, cosf(a) * 0.4f); f.bump(c, v3(0.045f, 0.045f, 0.045f), { 0, 0, 0 }, 0.02f); }   // warts
} },
{ "KAROT", "SEES IN THE DARK", [](FB& f) {
    f.tube({ 0, 1.55f, 0 }, { 0.04f, 0.95f, 0.02f }, { -0.04f, 0.3f, 0.05f }, 0.48f, 0.08f, 0.05f);
    f.patOn(PAT_STRIPES, 0.15f, 0.012f, { 0.05f, 1, 0.1f });
    for (int i = 0; i < 4; i++) { float a = i * 1.57f + 0.4f; V3 d = v3(sinf(a), 0, cosf(a)), b = v3(0, 1.85f, 0);
        f.tube(b + v3(0, -0.15f, 0), b + d * 0.12f + v3(0, 0.12f, 0), b + d * 0.3f + v3(0, 0.22f, 0), 0.06f, 0.03f, 0.03f);
        f.ell(b + d * 0.36f + v3(0, 0.27f, 0), { 0.12f, 0.15f, 0.04f }, { 0, a * 57.3f + 90, 0 }, 0.02f); }   // leafy top
    f.fm = 1;
    f.sym([&] { f.eye(0.2f, 1.42f, 0.12f, EYE_BIG); f.stick({ 0.2f, 0.55f, 0.05f }, { 0.28f, 0.12f, 0.05f }, 0.05f, 0.05f, 0.03f); f.foot(0.3f, 0.12f, 0.14f, 2, false);
                f.hand(v3(0.4f, 1.15f, 0.05f), v3(0.68f, 0.95f, 0.15f), 0.045f); });
    f.mouthOpen(1.12f, 0.14f, 0.07f, 0.1f); f.teeth(1.16f, 0.06f, 2, 0.045f, -0.02f);
} },
{ "NUTSO", "HOARDS EVERYTHING", [](FB& f) {
    f.head({ 0, 0.82f, 0 }, { 0.58f, 0.66f, 0.56f }, 1, 0.38f);
    f.cone(f.hc + v3(0, -0.6f, 0), f.hc + v3(0, -0.82f, 0.02f), 0.1f, 0.03f);
    f.ell(f.hc + v3(0, 0.5f, -0.02f), { 0.72f, 0.32f, 0.7f }, { 0, 0, 0 }, 0.04f);   // cap
    f.patOn(PAT_SHINGLE, 0.12f, 0.014f, { 0, -1, 0 });
    f.stick(f.hc + v3(0, 0.78f, -0.02f), f.hc + v3(0.1f, 0.98f, -0.04f), 0.06f, 0.045f, 0.02f);
    f.sym([&] { f.eye(26, 10, 0.13f, EYE_ANGRY); f.foot(0.24f, 0.1f, 0.15f, 2); f.hand(f.hp(80, -20, -0.05f), f.hp(80, -20, -0.05f) + v3(0.22f, -0.12f, 0.2f), 0.05f); });
    f.mouthOpen(-25, 14, 5, 0.08f); f.teeth(-20, 6, 2, 0.06f, -0.025f);
} },
{ "SLOWPOKE", "ON HIS WAY. STILL.", [](FB& f) {
    f.tube({ 0, 0.16f, -0.72f }, { 0, 0.1f, 0.35f }, { 0, 0.68f, 0.55f }, 0.11f, 0.24f, 0.08f);   // foot and neck
    f.head({ 0, 0.95f, 0.56f }, { 0.3f, 0.3f, 0.3f }, 1, 0, 0.1f);
    V3 sc = { 0, 0.72f, -0.28f }; f.ell(sc, { 0.34f, 0.6f, 0.62f }, { 0, 0, 0 }, 0.06f);   // shell
    f.sym([&] {
        for (int i = 0; i < 4; i++) { float R = 0.12f + i * 0.13f; float xs = 0.34f * sqrtf(std::max(0.05f, 1 - (R / 0.6f) * (R / 0.6f))); f.ring(sc + v3(xs, 0.03f * i, -0.03f * i), { 1, 0, 0 }, R, 0.026f, true, 0.01f); }   // spiral-ish whorls
        V3 s = f.hp(22, 60, -0.05f); f.stick(s, s + v3(0.1f, 0.38f, 0.05f), 0.035f, 0.03f, 0.02f); V3 e = s + v3(0.11f, 0.42f, 0.06f); f.ell(e, v3(0.07f, 0.07f, 0.07f), { 0, 0, 0 }, 0.02f);
        f.cutN(e + v3(0, 0, 0.065f), v3(0.025f, 0.025f, 0.02f), { 0, 0, 1 }, 0.005f);
    });
    f.mouth(-15, 28, 8, 0.025f);
    f.patOn(PAT_WRINKLE, 0.12f, 0.01f, { 0, 1, 0 }, 8, 0);
} },
{ "TELLY", "NOTHING GOOD ON", [](FB& f) {
    f.head({ 0, 1.15f, 0 }, { 0.72f, 0.55f, 0.48f }, 0.25f);
    f.cutN({ -0.1f, 1.16f, 0.5f }, { 0.47f, 0.36f, 0.1f }, { 0, 0, 1 }, 0.02f, 0.35f);   // screen
    f.sym([&] { f.bump({ 0.08f, 1.24f, 0.42f }, { 0.05f, 0.07f, 0.03f }, { 0, 0, 0 }, 0.01f); });
    f.bump({ -0.1f, 1.24f, 0.42f }, { 0.05f, 0.07f, 0.03f }, { 0, 0, 0 }, 0.01f); f.bump({ -0.28f, 1.24f, 0.42f }, { 0.05f, 0.07f, 0.03f }, { 0, 0, 0 }, 0.01f);
    f.ridge({ -0.32f, 1.06f, 0.42f }, { -0.1f, 0.96f, 0.44f }, { 0.12f, 1.06f, 0.42f }, 0.025f, 0.008f);   // the cartoon on screen
    for (int i = 0; i < 2; i++) { V3 k = { 0.56f, 1.3f - i * 0.25f, 0.48f }; f.cyl(k, { 0.06f, 0.04f, 0.06f }, { 90, 0, 0 }, 0.3f); f.groove(k + v3(0, 0.05f, 0.04f), k + v3(0, 0, 0.045f), k + v3(0, -0.05f, 0.04f), 0.01f); }
    for (int i = 0; i < 5; i++) f.groove({ 0.72f, 1.35f - i * 0.1f, 0.25f }, { 0.73f, 1.35f - i * 0.1f, 0 }, { 0.72f, 1.35f - i * 0.1f, -0.25f }, 0.016f);
    f.sym([&] { V3 a = { 0.15f, 1.65f, -0.05f }; f.stick(a, a + v3(0.3f, 0.45f, 0), 0.025f, 0.018f, 0.02f); f.ell(a + v3(0.32f, 0.48f, 0), v3(0.05f, 0.05f, 0.05f), { 0, 0, 0 }, 0.02f);
                f.stick({ 0.3f, 0.65f, 0 }, { 0.34f, 0.15f, 0.05f }, 0.05f, 0.04f, 0.03f); f.foot(0.36f, 0.1f, 0.15f, 2, false); });
} },
{ "BINNIE", "LIVES ON TRASH. LOVES IT.", [](FB& f) {
    f.head({ 0, 0.75f, 0 }, { 0.52f, 0.75f, 0.52f }, -0.15f, 0.15f);   // can, wider at the top
    f.patOn(PAT_RIBS, 1, 0.022f, { 0, 1, 0 }, 16);
    f.ring({ 0, 1.3f, 0 }, { 0, 1, 0 }, 0.58f, 0.03f, false, 0.02f);
    f.cyl({ 0, 1.68f, 0.0f }, { 0.64f, 0.06f, 0.64f }, { -20, 0, 6 }, 0.5f);   // lid, popped open at the front
    V3 hd = { 0, 1.82f, 0.05f }; f.tube(hd + v3(-0.14f, 0, 0), hd + v3(0, 0.16f, 0.06f), hd + v3(0.14f, 0, 0), 0.03f, 0.03f, 0.02f);
    f.sym([&] {
        V3 e = { 0.17f, 1.62f, 0.42f }; f.ellN(e, v3(0.12f, 0.12f, 0.12f), v3(0, 0.1f, 1), 0.02f); f.cutN(e + v3(0, 0.0f, 0.12f), v3(0.04f, 0.04f, 0.03f), { 0, 0, 1 }, 0.005f);   // peeking eyes
        f.tor({ 0.6f, 0.95f, 0 }, { 1, 0, 0 }, 0.1f, 0.03f, 0.02f);   // handles
        f.foot(0.26f, 0.1f, 0.16f, 2, false);
    });
    f.tube({ -0.3f, 1.45f, 0.42f }, { -0.45f, 1.3f, 0.55f }, { -0.42f, 1.05f, 0.58f }, 0.05f, 0.04f, 0.03f);   // banana peel hanging out
    f.ell({ -0.42f, 1.0f, 0.58f }, { 0.07f, 0.06f, 0.05f }, { 0, 0, 0 }, 0.02f);
} },
{ "WICKY", "BURNS THE MIDNIGHT OIL", [](FB& f) {
    f.cyl({ 0, 0.08f, 0 }, { 0.62f, 0.07f, 0.62f }, { 0, 0, 0 }, 0.6f);   // dish
    f.head({ 0, 0.85f, 0 }, { 0.4f, 0.72f, 0.4f }, -0.3f);
    f.tor(f.hc + v3(0, 0.66f, 0), { 0, 1, 0 }, 0.34f, 0.07f, 0.03f);   // melted rim
    const float dr[][2] = { { 0.9f, 0.35f }, { 1.9f, 0.6f }, { 2.7f, 0.25f }, { 3.5f, 0.75f }, { 4.4f, 0.4f }, { 5.4f, 0.55f } };
    for (auto& d : dr) { V3 s = v3(sinf(d[0]) * 0.41f, 1.5f, cosf(d[0]) * 0.41f); f.tube(s, s + v3(0, -d[1] * 0.5f, 0), s + v3(sinf(d[0]) * 0.02f, -d[1], cosf(d[0]) * 0.02f), 0.06f, 0.075f, 0.04f); }
    f.stick({ 0, 1.52f, 0 }, { 0.02f, 1.7f, 0 }, 0.03f, 0.025f, 0.02f);
    f.ell({ 0.02f, 1.86f, 0 }, { 0.13f, 0.22f, 0.13f }, { 0, 0, -8 }, 0.03f, 1, -0.75f);   // flame
    f.tor({ 0.66f, 0.12f, 0 }, { 0, 0, 1 }, 0.12f, 0.035f, 0.02f);
    f.sym([&] { f.eye(24, 20, 0.11f, EYE_SLEEPY); });
    f.mouthOpen(-12, 7, 7, 0.08f);
} },
{ "TWINKS", "WISHES ON ITSELF", [](FB& f) {
    f.ell({ 0, 0.95f, 0 }, { 0.42f, 0.42f, 0.28f }, { 0, 0, 0 }, 0.06f);
    for (int i = 0; i < 5; i++) { float A = 90 + i * 72.0f, ar = A * PI / 180; V3 d = v3(cosf(ar), sinf(ar), 0);
        f.ell(v3(0, 0.95f, 0) + d * 0.58f, { 0.32f, 0.5f, 0.2f }, { 0, 0, A - 90 }, 0.12f, 1, -0.82f); }   // five points
    f.fm = 1;
    f.sym([&] { f.eye(0.15f, 1.02f, 0.11f, EYE_BIG); f.bump(f.fp(0.27f, 0.86f, -0.02f), v3(0.07f, 0.045f, 0.03f), { 0, 0, 0 }, 0.02f); });
    f.mouthOpen(0.8f, 0.09f, 0.05f, 0.08f); f.arc(-0.14f, 0.84f, 0.14f, 0.84f, -0.06f, 0.02f, true, 0, 0.01f, 5);
} },
{ "MOONY", "UP ALL NIGHT", [](FB& f) {
    V3 m = { -0.42f, 1.05f, 0 };
    f.tube(m, m + v3(0.02f, 0.62f, 0), m + v3(0.66f, 0.85f, 0), 0.4f, 0.04f, 0.06f);
    f.tube(m, m + v3(0.02f, -0.62f, 0), m + v3(0.66f, -0.85f, 0), 0.4f, 0.04f, 0.06f);
    for (int i = 0; i < 3; i++) { float a = i * 2.1f; f.ell(v3(0.2f + cosf(a) * 0.3f, 0.12f, sinf(a) * 0.2f), { 0.26f, 0.16f, 0.24f }, { 0, 0, 0 }, 0.1f); }   // cloud seat
    f.fm = 1;
    f.eye(-0.32f, 1.18f, 0.1f, EYE_WINK); f.eye(-0.62f, 1.16f, 0.09f, EYE_WINK);
    f.arc(-0.58f, 0.9f, -0.3f, 0.9f, -0.07f, 0.025f, true, 0, 0.01f, 5);
    const float cr[][3] = { { -0.5f, 1.45f, 0.07f }, { -0.3f, 0.6f, 0.06f }, { -0.1f, 1.65f, 0.05f }, { -0.62f, 0.85f, 0.05f } };
    for (auto& c : cr) { f.cutN(f.fp(c[0], c[1], 0.01f), v3(c[2], c[2], c[2] * 0.6f), f.fn(c[0], c[1]), 0.02f); f.ring(f.fp(c[0], c[1], -0.005f), f.fn(c[0], c[1]), c[2] * 1.05f, 0.018f, false, 0.01f); }   // craters
} },
{ "NIMBO", "RAINS ON PARADES", [](FB& f) {
    f.box({ 0, 0.68f, 0 }, { 0.86f, 0.18f, 0.42f }, { 0, 0, 0 }, 0.8f);
    const float pf[][4] = { { 0, 1.0f, 0, 0.5f }, { -0.52f, 0.86f, 0, 0.38f }, { 0.55f, 0.88f, 0, 0.4f }, { -0.22f, 1.32f, -0.05f, 0.36f }, { 0.26f, 1.36f, -0.08f, 0.34f } };
    for (auto& p : pf) f.ell({ p[0], p[1], p[2] }, v3(p[3], p[3] * 0.9f, p[3] * 0.85f), { 0, 0, 0 }, 0.1f);
    for (int i = 0; i < 3; i++) { float x = -0.45f + i * 0.45f; f.stick({ x, 0.55f, 0.1f }, { x, 0.3f, 0.12f }, 0.02f, 0.02f, 0.03f); f.ell({ x, 0.18f, 0.12f }, { 0.09f, 0.15f, 0.09f }, { 0, 0, 0 }, 0.03f, 1, -0.6f); }   // rain
    f.stick({ 0.7f, 0.6f, 0.1f }, { 0.85f, 0.35f, 0.15f }, 0.04f, 0.04f, 0.02f); f.stick({ 0.85f, 0.35f, 0.15f }, { 0.72f, 0.3f, 0.15f }, 0.04f, 0.04f, 0.01f); f.stick({ 0.72f, 0.3f, 0.15f }, { 0.86f, 0.02f, 0.18f }, 0.04f, 0.015f, 0.01f);   // zap
    f.fm = 1;
    f.sym([&] { f.eye(0.2f, 1.05f, 0.12f, EYE_ANGRY); });
    f.mouth(0.78f, 0.2f, -0.06f, 0.03f);
} },
{ "SCORCH", "HOT TEMPERED", [](FB& f) {
    f.cyl({ 0, 0.16f, 0 }, { 0.16f, 0.62f, 0.16f }, { 0, 0, 90 }, 0.4f);   // log
    f.patOn(PAT_STRIPES, 0.06f, 0.01f, { 0, 1, 0.3f });
    f.head({ 0, 0.75f, 0 }, { 0.5f, 0.55f, 0.45f }, 1, -0.2f);
    const float fl[][4] = { { 0, 1.2f, 0.12f, 0.95f }, { 0.25f, 1.05f, 0.18f, 0.75f }, { -0.28f, 1.0f, -0.15f, 0.7f }, { 0.08f, 1.1f, -0.25f, 0.85f } };
    for (auto& t : fl) { V3 b = { t[0], t[1] - 0.25f, t[2] * 0.5f }; f.tube(b, b + v3(t[2], t[3] * 0.5f, 0), b + v3(-t[2] * 0.6f, t[3], 0), 0.22f, 0.015f, 0.08f); }
    f.pat(PAT_FUR, { 0, 1.2f, 0 }, 1.2f, 0.25f, 0.012f, { 0, 1, 0 });
    f.sym([&] { f.eye(24, 12, 0.12f, EYE_ANGRY); f.tube(f.hp(80, -20, -0.1f), f.hp(80, -20, 0.1f) + v3(0.1f, 0.2f, 0), f.hp(80, -20, 0.1f) + v3(0.05f, 0.45f, 0.05f), 0.1f, 0.015f, 0.05f); });
    f.mouthOpen(-22, 24, 9, 0.14f); f.teeth(-14, 18, 5, 0.045f, -0.02f);
} },
{ "NOODLE", "OVERTHINKS EVERYTHING", [](FB& f) {
    f.sym([&] { f.ell({ 0.27f, 1.12f, 0 }, { 0.38f, 0.5f, 0.62f }, { 0, 0, -8 }, 0.08f); f.patOn(PAT_GYRI, 0.2f, 0.022f); });   // hemispheres
    f.ell({ 0, 0.78f, -0.38f }, { 0.4f, 0.2f, 0.22f }, { 0, 0, 0 }, 0.1f); f.patOn(PAT_STRIPES, 0.05f, 0.012f, { 0, 1, 0 });   // little brain
    f.tube({ 0, 0.75f, -0.15f }, { 0, 0.35f, -0.1f }, { 0, 0.18f, 0.25f }, 0.13f, 0.08f, 0.05f);   // brain stem
    f.groove({ 0, 1.62f, 0.1f }, { 0, 1.62f, -0.2f }, { 0, 1.3f, -0.55f }, 0.03f);
    f.fm = 1;
    f.sym([&] { f.eye(0.2f, 1.0f, 0.15f, EYE_BALL); f.foot(0.28f, 0.1f, 0.16f, 2, false); f.stick({ 0.2f, 0.75f, 0 }, { 0.26f, 0.18f, 0.08f }, 0.045f, 0.045f, 0.03f); });
    f.mouth(0.72f, 0.14f, 0.04f, 0.025f);
} },
{ "OGLE", "HAS ITS EYE ON YOU", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.74f, 0.74f, 0.74f });
    V3 ic = f.hp(0, 8), in = f.hn(0, 8);
    f.cutN(ic + in * 0.06f, { 0.38f, 0.38f, 0.09f }, in, 0.02f);   // iris
    f.pat(PAT_RIBS, ic, 0.4f, 1, 0.009f, in, 18);
    f.cutN(ic + in * 0.02f, v3(0.15f, 0.15f, 0.15f), in, 0.02f);   // pupil
    f.bumpN(f.hp(-10, 18, -0.04f), v3(0.06f, 0.06f, 0.03f), f.hn(-10, 18), 0.01f);   // glint
    const float vn[][5] = { { 150, 30, 55, 32, 8 }, { -150, 20, -50, 26, -6 }, { 160, -20, 60, -20, -8 }, { -140, -35, -48, -18, 6 }, { 100, 60, 40, 40, 5 } };
    for (auto& v : vn) { f.arc(v[0], v[1], v[2], v[3], v[4], 0.022f, false, 0.0f, 0.012f, 7); f.arc(lerpf(v[0], v[2], 0.5f), lerpf(v[1], v[3], 0.5f), lerpf(v[0], v[2], 0.5f) + 12, lerpf(v[1], v[3], 0.5f) + 14, 0, 0.014f, false, 0.0f, 0.01f, 3); }   // veins
    V3 t = f.hp(180, -25, -0.1f); f.tube(t, t + v3(0.05f, -0.2f, -0.35f), t + v3(0.3f, -0.55f, -0.4f), 0.16f, 0.08f, 0.06f);   // optic nerve
    f.sym([&] { f.foot(0.3f, 0.05f, 0.18f, 3); });
} },
{ "SIR CLANK", "SURPRISINGLY HOLLOW", [](FB& f) {
    f.head({ 0, 1.05f, 0 }, { 0.54f, 0.72f, 0.52f }, -0.35f);   // bucket helm
    f.cutN(f.hp(0, 18, 0.04f), { 0.42f, 0.04f, 0.15f }, f.hn(0, 18), 0.01f, 0.4f);   // eye slit
    f.cutN(f.hp(0, -10, 0.04f), { 0.04f, 0.28f, 0.15f }, f.hn(0, -10), 0.01f, 0.4f);   // breath slit
    f.sym([&] { f.bumpN(f.hp(18, 18, -0.12f), v3(0.05f, 0.025f, 0.03f), f.hn(18, 18), 0.005f);
                for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) f.cutN(f.hp(25 + j * 9.0f, -14 - i * 9.0f, 0.01f), v3(0.022f, 0.022f, 0.03f), f.hn(25 + j * 9.0f, -14 - i * 9.0f), 0.005f); });
    f.ring({ 0, 1.52f, 0 }, { 0, 1, 0 }, 0.5f, 0.03f, false, 0.01f);
    for (int i = 0; i < 12; i++) { float a = i * PI / 6; f.bump(v3(sinf(a) * 0.53f, 1.44f, cosf(a) * 0.51f), v3(0.03f, 0.03f, 0.03f), { 0, 0, 0 }, 0.005f); }
    f.ridge(f.hp(0, 5, 0.02f), f.hp(0, 40, 0.03f), f.hp(0, 75, 0.02f), 0.04f, 0.02f);
    V3 p = { 0, 1.75f, -0.05f }; f.tube(p, p + v3(0, 0.38f, -0.1f), p + v3(0, 0.3f, -0.5f), 0.12f, 0.06f, 0.04f);   // plume
    f.patOn(PAT_FUR, 0.06f, 0.016f, { 0, 0, 1 });
    f.sym([&] { f.ell({ 0.58f, 0.62f, 0 }, { 0.2f, 0.14f, 0.22f }, { 0, 0, -25 }, 0.06f); f.foot(0.26f, 0.08f, 0.17f, 1, false); f.ring({ 0.26f, 0.12f, 0.1f }, { 0, 0, 1 }, 0.12f, 0.015f); });
} },
{ "CAP'N PEG", "ARR, MOSTLY", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.64f, 0.64f, 0.62f });
    V3 hc = f.hc + v3(0, 0.56f, -0.03f);   // tricorn, centred
    f.ell(hc + v3(0, 0.1f, 0), { 0.44f, 0.2f, 0.42f }, { 0, 0, 0 }, 0.04f);
    for (int i = 0; i < 3; i++) { float a = i * 2.094f; V3 d = v3(sinf(a), 0, cosf(a)); f.ell(hc + d * 0.4f + v3(0, 0.08f, 0), { 0.45f, 0.06f, 0.2f }, { 28, a * 57.3f, 0 }, 0.05f); }
    f.ring(f.hc + v3(0, 0.56f, -0.03f), { 0, 1, 0 }, 0.52f, 0.025f, false, 0.01f);
    f.eye(24, 14, 0.12f, EYE_DOME); f.arc(10, 28, 38, 30, 0, 0.03f, false, 0.03f, 0.02f, 3);
    f.bumpN(f.hp(-24, 14, -0.02f), { 0.17f, 0.15f, 0.04f }, f.hn(-24, 14), 0.01f);   // eye patch
    f.arc(-60, 50, -24, 22, 0, 0.022f, false, 0.0f, 0.01f, 4); f.arc(-24, 10, -88, 0, 0, 0.022f, false, 0.0f, 0.01f, 4);
    f.ell(f.hp(0, -48, -0.15f), { 0.5f, 0.32f, 0.32f }, { 20, 0, 0 }, 0.08f);   // beard
    f.patOn(PAT_FUR, 0.07f, 0.02f, { 0, 1, 0 });
    f.mouth(-22, 18, 6, 0.03f); f.teeth(-19, 4, 1, 0.05f, -0.02f, 8);
    V3 s = f.hp(85, -30, -0.1f); f.stick(s, s + v3(0.25f, -0.15f, 0.15f), 0.07f, 0.06f, 0.04f);   // hook
    V3 h = s + v3(0.28f, -0.17f, 0.17f); f.tube(h, h + v3(0.12f, -0.02f, 0.05f), h + v3(0.12f, 0.12f, 0.08f), 0.025f, 0.012f, 0.01f);
    f.hand(f.hp(-85, -30, -0.1f), f.hp(-85, -30, -0.1f) + v3(-0.25f, -0.15f, 0.15f), 0.06f);
    f.foot(-0.26f, 0.1f, 0.17f, 2); f.stick({ 0.24f, 0.3f, 0.05f }, { 0.24f, 0.0f, 0.08f }, 0.06f, 0.045f, 0.03f);   // peg leg
} },
{ "HAGGIE", "BREWS SOUP. ASK WHAT KIND.", [](FB& f) {
    f.head({ 0, 0.92f, 0 }, { 0.58f, 0.66f, 0.56f });
    V3 hb = f.hc + v3(0, 0.5f, -0.03f);
    f.ell(hb, { 0.95f, 0.06f, 0.9f }, { -4, 0, 4 }, 0.04f);   // brim, centred
    f.tube(hb, hb + v3(0.05f, 0.52f, -0.08f), hb + v3(-0.32f, 0.75f, -0.32f), 0.44f, 0.03f, 0.05f);
    f.ring(hb + v3(0, 0.1f, 0), { 0, 1, 0 }, 0.42f, 0.03f, true, 0.01f);
    f.bump(hb + v3(0, 0.1f, 0.42f), { 0.09f, 0.08f, 0.03f }, { 0, 0, 0 }, 0.01f, 0.3f);
    V3 n = f.hp(0, 2, -0.05f); f.tube(n, n + v3(0, 0.03f, 0.35f), n + v3(0, -0.2f, 0.42f), 0.11f, 0.035f, 0.03f);   // hooked nose
    f.bump(n + v3(0.06f, 0.02f, 0.25f), v3(0.035f, 0.035f, 0.035f), { 0, 0, 0 }, 0.01f);
    f.cone(f.hp(0, -62, -0.1f), f.hp(0, -62, 0.1f) + v3(0, -0.12f, 0.12f), 0.12f, 0.03f);   // chin
    f.eye(24, 18, 0.12f, EYE_ANGRY); f.eye(-24, 16, 0.15f, EYE_BIG);
    f.mouth(-30, 30, 10, 0.035f); f.teeth(-28, 14, 2, 0.045f, -0.02f, 6);
    f.sym([&] { for (int i = 0; i < 3; i++) { V3 h = f.hp(70 + i * 15.0f, 30, -0.05f); f.tube(h, h + v3(0.12f, -0.3f, 0), h + v3(0.08f + i * 0.03f, -0.65f, -0.05f), 0.05f, 0.02f, 0.03f); }
                f.foot(0.26f, 0.12f, 0.17f, 2); });
} },
{ "HONKERS", "NOT FUNNY. NEVER WAS.", [](FB& f) {
    f.head({ 0, 0.95f, 0 }, { 0.66f, 0.64f, 0.62f });
    f.ell(f.hp(0, 2, -0.05f), v3(0.19f, 0.19f, 0.19f), { 0, 0, 0 }, 0.03f);   // ball nose
    f.sym([&] {
        for (int i = 0; i < 3; i++) { f.ell(f.hp(75 + i * 14.0f, 30 - i * 22.0f, -0.05f), v3(0.21f, 0.21f, 0.21f), { 0, 0, 0 }, 0.08f); f.patOn(PAT_BUMPS, 0.06f, -0.012f); }   // hair puffs
        f.eye(24, 22, 0.12f, EYE_DOME); f.arc(14, 46, 36, 46, 6, 0.025f, false, 0.03f, 0.01f, 3); f.arc(24, 6, 24, -4, 0, 0.018f, true, 0, 0.01f, 2);
        f.ellN({ 0.16f, 0.36f, 0.42f }, { 0.17f, 0.12f, 0.06f }, v3(0.3f, 0, 1), 0.03f);   // bow tie
        f.foot(0.3f, 0.2f, 0.25f, 1);
    });
    f.ell({ 0, 0.37f, 0.45f }, v3(0.07f, 0.07f, 0.06f), { 0, 0, 0 }, 0.02f);
    f.arc(-46, -12, 46, -12, -20, 0.05f, false, 0.04f, 0.04f, 8);   // big painted lip line
    f.mouthOpen(-20, 36, 9, 0.12f);
    V3 c = f.hc + v3(0.05f, 0.58f, -0.02f); f.cone(c, c + v3(0.14f, 0.5f, 0), 0.22f, 0.03f); f.ell(c + v3(0.15f, 0.55f, 0), v3(0.08f, 0.08f, 0.08f), { 0, 0, 0 }, 0.02f);
} },
{ "TIKITOK", "CARVED, NOT STIRRED", [](FB& f) {
    f.head({ 0, 0.9f, 0 }, { 0.5f, 0.88f, 0.46f }, 0.22f);
    f.patOn(PAT_FUR, 0.16f, 0.008f, { 0, 1, 0 });
    for (int i = 0; i < 5; i++) { float a = -50 + i * 25.0f; f.ell(f.hc + v3(sinf(a * PI / 180) * 0.4f, 1.05f, -0.1f), { 0.12f, 0.36f, 0.04f }, { 0, 0, -a }, 0.05f); }   // feathers
    f.fm = 1;
    f.ridge(f.fp(-0.44f, 1.38f, 0.0f), f.fp(0, 1.38f, 0.03f), f.fp(0.44f, 1.38f, 0.0f), 0.07f, 0.03f);
    f.sym([&] { f.eye(0.22f, 1.18f, 0.16f, EYE_HOLE); f.box({ 0.52f, 1.05f, 0 }, { 0.08f, 0.25f, 0.14f }, { 0, 0, 0 }, 0.4f); });
    f.bumpN(f.fp(0, 0.96f, -0.05f), { 0.11f, 0.17f, 0.08f }, { 0, 0, 1 }, 0.02f, 0.5f);
    f.cutN(f.fp(0, 0.55f, 0.03f), { 0.34f, 0.17f, 0.12f }, { 0, 0, 1 }, 0.02f, 0.3f);   // big mouth
    f.teeth(0.65f, 0.27f, 5, 0.06f, -0.04f); f.teeth(0.45f, 0.27f, 5, 0.06f, -0.04f);
    for (int i = 0; i < 3; i++) f.groove(f.fp(-0.48f, 0.15f + i * 0.08f, -0.01f), f.fp(0, 0.15f + i * 0.08f, 0.0f), f.fp(0.48f, 0.15f + i * 0.08f, -0.01f), 0.014f);
} },
{ "GLOOP", "LEAVES A TRAIL", [](FB& f) {
    f.ell({ 0, 0.1f, 0.05f }, { 0.86f, 0.12f, 0.8f }, { 0, 0, 0 }, 0.12f);   // puddle
    f.head({ 0, 0.68f, 0 }, { 0.52f, 0.6f, 0.48f }, 1, -0.25f, 0.15f);
    f.sym([&] { V3 s = f.hp(80, -10, -0.1f); f.tube(s, s + v3(0.25f, 0.0f, 0.1f), s + v3(0.35f, -0.5f, 0.15f), 0.13f, 0.1f, 0.12f); });   // melting arms
    for (int i = 0; i < 3; i++) { V3 d = f.hp(-30 + i * 30.0f, -40, -0.05f); f.tube(d, d + v3(0, -0.12f, 0.06f), d + v3(0, -0.22f, 0.1f), 0.06f, 0.05f, 0.06f); }   // drips
    f.eye(22, 22, 0.17f, EYE_BALL); f.eye(-24, 16, 0.11f, EYE_BALL);
    f.mouthOpen(-14, 20, 9, 0.12f, -4);
    f.pat(PAT_BUMPS, { 0, 0.6f, 0 }, 1.2f, 0.14f, -0.01f);
    for (int i = 0; i < 4; i++) f.bump(f.hp(60 + i * 60.0f, 25 - i * 10.0f, -0.01f), v3(0.05f, 0.05f, 0.05f), { 0, 0, 0 }, 0.01f);
} },
{ "WEBSTER", "EIGHT LEGS, ZERO CHILL", [](FB& f) {
    f.ell({ 0, 0.82f, -0.48f }, { 0.5f, 0.46f, 0.56f }, { 0, 0, 0 }, 0.06f);   // abdomen
    f.patOn(PAT_FUR, 0.06f, 0.012f, { 0, 0, 1 });
    f.bump({ 0, 1.2f, -0.55f }, { 0.12f, 0.14f, 0.1f }, { 0, 0, 0 }, 0.02f); f.bump({ 0, 1.24f, -0.3f }, { 0.08f, 0.1f, 0.1f }, { 0, 0, 0 }, 0.02f);
    f.head({ 0, 0.72f, 0.32f }, { 0.4f, 0.38f, 0.38f });
    f.sym([&] {
        f.eye(22, 20, 0.11f, EYE_BALL); f.eye(14, 45, 0.06f, EYE_DOME); f.eye(40, 34, 0.055f, EYE_DOME); f.eye(46, 8, 0.05f, EYE_DOME);
        f.cone(f.hp(14, -38, -0.05f), f.hp(14, -38, -0.05f) + v3(-0.02f, -0.16f, 0.06f), 0.05f, 0.02f);   // fangs
        for (int i = 0; i < 4; i++) { float z0 = 0.5f - i * 0.28f; V3 a = { 0.25f, 0.7f, z0 }; f.tube(a, a + v3(0.45f, 0.55f, z0 * 0.4f), a + v3(0.8f, -0.68f, z0 * 0.9f), 0.06f, 0.035f, 0.04f); }
    });
    f.mouth(-22, 10, 4, 0.02f);
} },
{ "WADDLES", "DRESSED FOR DINNER", [](FB& f) {
    f.head({ 0, 0.88f, 0 }, { 0.58f, 0.85f, 0.55f }, 1, -0.25f);
    f.bumpN(f.hp(0, -15, -0.04f), { 0.4f, 0.55f, 0.07f }, f.hn(0, -15), 0.02f);   // belly plate
    V3 bk = f.hp(0, 30, -0.04f); f.cone(bk, bk + v3(0, -0.06f, 0.28f), 0.11f, 0.02f); f.groove(bk + v3(-0.11f, 0, 0.02f), bk + v3(0, -0.04f, 0.15f), bk + v3(0.11f, 0, 0.02f), 0.012f);
    f.tor({ 0, 1.2f, 0 }, { 0, 1, 0.05f }, 0.48f, 0.075f, 0.03f);   // scarf
    f.patOn(PAT_STRIPES, 0.06f, 0.01f, { 1, 0, 0.3f });
    f.ell({ 0.36f, 0.95f, 0.38f }, { 0.08f, 0.24f, 0.04f }, { 0, -25, 10 }, 0.03f);
    f.sym([&] { f.eye(25, 45, 0.08f, EYE_DOME); f.ell(f.hp(88, 0, -0.06f) + v3(0.05f, -0.12f, 0), { 0.09f, 0.42f, 0.2f }, { 0, 0, 22 }, 0.05f); f.foot(0.24f, 0.12f, 0.2f, 3, false); });
} },
{ "GLOWBY", "LIGHTS UP A ROOM. EATS IT.", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.7f, 0.58f, 0.64f });
    f.ell({ 0, 0.42f, 0.22f }, { 0.68f, 0.26f, 0.6f }, { 0, 0, 0 }, 0.06f);   // underbite jaw
    f.cut({ 0, 0.64f, 0.65f }, { 0.58f, 0.07f, 0.35f }, { 0, 0, 0 }, 0.03f);
    for (int i = 0; i < 6; i++) { float x = -0.48f + i * 0.192f, z = 0.22f + 0.6f * sqrtf(std::max(0.05f, 1 - (x / 0.68f) * (x / 0.68f))) - 0.06f; f.cone({ x, 0.6f, z }, { x * 1.05f, 0.82f, z + 0.03f }, 0.035f, 0.01f); }   // needle teeth
    f.fangs(10, 34, 7, 0.07f, { 0, -1, 0 }, -0.03f);
    V3 l = f.hp(0, 72, -0.05f); f.tube(l, l + v3(0, 0.6f, 0.1f), l + v3(0, 0.45f, 0.62f), 0.035f, 0.025f, 0.02f); f.ell(l + v3(0, 0.38f, 0.68f), v3(0.12f, 0.12f, 0.12f), { 0, 0, 0 }, 0.02f);   // lure
    f.sym([&] { f.eye(36, 36, 0.08f, EYE_DOME); f.ell(f.hp(95, -10, 0.0f) + v3(0.1f, 0, 0), { 0.22f, 0.04f, 0.14f }, { 0, 20, -30 }, 0.04f); f.ell({ 0.14f, 0.75f, -0.75f }, { 0.04f, 0.28f, 0.14f }, { -30, 20, -20 }, 0.04f); });
    f.pat(PAT_BUMPS, f.hp(0, 60), 0.8f, 0.12f, -0.01f);
} },
{ "DRAKO", "ONLY HOARDS SOCKS", [](FB& f) {
    f.ell({ 0, 0.42f, -0.12f }, { 0.36f, 0.4f, 0.34f }, { 0, 0, 0 }, 0.1f);   // body
    f.pat(PAT_STRIPES, { 0, 0.45f, 0.2f }, 0.3f, 0.08f, 0.012f, { 0, 1, 0 }); f.ops.back().mask = f.lastMesh;   // belly scutes
    f.head({ 0, 1.08f, 0.0f }, { 0.52f, 0.48f, 0.52f });
    f.ell({ 0, 0.95f, 0.5f }, { 0.32f, 0.24f, 0.36f }, { 0, 0, 0 }, 0.08f, 0.65f);   // snout
    f.nostrils({ 0, 1.13f, 0.78f }, 0.1f, 0.035f, norm(v3(0, 0.6f, 1)));
    f.pat(PAT_SHINGLE, f.hc, 0.8f, 0.15f, 0.012f, { 0, -0.3f, -1 });
    f.cut({ 0, 0.84f, 0.72f }, { 0.3f, 0.02f, 0.2f }, { 0, 0, 0 }, 0.01f);
    f.sym([&] {
        V3 b = f.hp(30, 55, -0.08f); f.tube(b, b + v3(0.1f, 0.2f, -0.25f), b + v3(0.2f, 0.15f, -0.6f), 0.11f, 0.015f, 0.04f);   // swept horns
        f.eye(32, 15, 0.1f, EYE_SLIT); f.fangs(-22, 3, 1, 0.06f, { 0, -1, 0 }, -0.02f);
        f.batWing({ 0.25f, 0.65f, -0.35f }, 0.75f);
        f.foot(0.24f, 0.05f, 0.17f, 3);
    });
    for (int i = 0; i < 4; i++) { V3 s = f.hp(180, 60 - i * 25.0f, -0.05f); f.cone(s, s + f.hn(180, 60 - i * 25.0f) * 0.16f, 0.06f, 0.02f); }
    V3 t = { 0, 0.18f, -0.4f }; f.tube(t, t + v3(0.15f, -0.1f, -0.45f), t + v3(0.6f, -0.08f, -0.45f), 0.14f, 0.04f, 0.06f); f.ell(t + v3(0.7f, -0.07f, -0.44f), { 0.12f, 0.03f, 0.1f }, { 0, 45, 0 }, 0.02f, 1, 0);   // tail
} },
{ "HOPS", "EARS ON, ALWAYS LISTENING", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.6f, 0.56f, 0.56f });
    V3 e = f.hp(22, 70, -0.08f); f.tube(e, e + v3(0.06f, 0.5f, -0.02f), e + v3(0.12f, 0.95f, -0.08f), 0.13f, 0.1f, 0.05f); f.groove(e + v3(0.02f, 0.2f, 0.11f), e + v3(0.06f, 0.55f, 0.1f), e + v3(0.1f, 0.85f, 0.02f), 0.035f);
    V3 g = f.hp(-22, 70, -0.08f); f.tube(g, g + v3(-0.05f, 0.5f, 0), g + v3(-0.42f, 0.55f, 0.15f), 0.13f, 0.1f, 0.05f);   // flopped ear
    f.ellN(f.hp(0, -4, -0.02f), { 0.07f, 0.05f, 0.05f }, f.hn(0, -4));
    f.sym([&] { f.eye(24, 20, 0.14f, EYE_BIG); f.ellN(f.hp(16, -14, -0.06f), { 0.14f, 0.12f, 0.1f }, f.hn(16, -14), 0.03f);
                for (int i = 0; i < 3; i++) f.groove(f.hp(26, -6 - i * 7.0f), f.hp(34, -6 - i * 8.0f, 0.01f), f.hp(42, -6 - i * 9.0f), 0.01f);
                f.box(f.hp(4, -24, -0.03f), { 0.055f, 0.08f, 0.03f }, { 0, 0, 0 }, 0.3f, 0, 0.01f);   // buck teeth
                f.foot(0.26f, 0.2f, 0.2f, 3); });
    f.ell({ 0, 0.55f, -0.55f }, v3(0.15f, 0.15f, 0.15f), { 0, 0, 0 }, 0.04f); f.patOn(PAT_BUMPS, 0.05f, -0.012f);
} },
{ "WHISK", "KNOCKS THINGS OFF TABLES", [](FB& f) {
    f.head({ 0, 0.98f, 0 }, { 0.66f, 0.56f, 0.56f }, 1, 0.1f);
    f.sym([&] {
        V3 b = f.hp(36, 50, -0.12f); f.cone(b, b + v3(0.12f, 0.42f, -0.02f), 0.22f, 0.04f);
        f.cutN(b + v3(0.06f, 0.18f, 0.12f), { 0.07f, 0.13f, 0.05f }, v3(0, 0.2f, 1), 0.02f);   // inside of the ear
        f.eye(26, 12, 0.13f, EYE_ALMOND);
        for (int i = 0; i < 3; i++) f.ridge(f.hp(22, -12 - i * 5.0f, 0.0f), f.hp(40, -12 - i * 7.0f, 0.02f), f.hp(55, -10 - i * 10.0f, 0.03f), 0.012f, 0.004f);   // whiskers
        f.hand({ 0.2f, 0.3f, 0.25f }, { 0.22f, 0.08f, 0.36f }, 0.06f);
    });
    f.ellN(f.hp(0, -6, -0.02f), { 0.07f, 0.05f, 0.04f }, f.hn(0, -6));
    f.arc(-14, -18, 0, -15, -3, 0.018f, true); f.arc(0, -15, 14, -18, 3, 0.018f, true);   // little w mouth
    for (int i = -1; i <= 1; i++) f.groove(f.hp(i * 10.0f, 55), f.hp(i * 10.0f, 46, 0.01f), f.hp(i * 7.0f, 38), 0.02f);   // tabby forehead
    f.ell({ 0, 0.3f, -0.05f }, { 0.36f, 0.34f, 0.32f }, { 0, 0, 0 }, 0.12f);
    f.tube({ 0.25f, 0.12f, -0.3f }, { 0.65f, 0.2f, -0.25f }, { 0.55f, 0.8f, -0.25f }, 0.07f, 0.06f, 0.04f);   // tail
} },
{ "MUTT", "GOOD BOY (ALLEGEDLY)", [](FB& f) {
    f.head({ 0, 1.02f, 0 }, { 0.58f, 0.56f, 0.54f });
    f.ell({ 0, 0.86f, 0.45f }, { 0.3f, 0.22f, 0.3f }, { 0, 0, 0 }, 0.08f);   // snout
    f.ell({ 0, 0.98f, 0.74f }, { 0.11f, 0.08f, 0.08f }, { 0, 0, 0 }, 0.02f);
    f.groove({ 0, 0.9f, 0.76f }, { 0, 0.82f, 0.75f }, { 0, 0.76f, 0.7f }, 0.015f);
    f.groove({ -0.22f, 0.79f, 0.6f }, { 0, 0.74f, 0.74f }, { 0.22f, 0.79f, 0.6f }, 0.02f);
    f.tongue({ 0.06f, 0.74f, 0.6f }, { 0.15f, -0.5f, 1 }, 0.42f, 0.11f, 1.4f);
    f.sym([&] {
        f.eye(24, 18, 0.13f, EYE_BIG); f.arc(12, 36, 36, 34, 4, 0.025f, false, 0.03f, 0.02f, 3);
        f.ell(f.hp(84, 25, -0.05f) + v3(0.1f, -0.25f, 0), { 0.12f, 0.36f, 0.22f }, { 0, 0, -12 }, 0.04f);   // floppy ears
        f.foot(0.26f, 0.1f, 0.18f);
    });
    f.ell({ 0, 0.38f, -0.05f }, { 0.36f, 0.34f, 0.3f }, { 0, 0, 0 }, 0.12f);
    f.tor({ 0, 0.62f, 0.02f }, { 0, 1, 0.15f }, 0.32f, 0.05f, 0.03f);   // collar
    f.cyl({ 0, 0.5f, 0.36f }, { 0.07f, 0.02f, 0.07f }, { 80, 0, 0 }, 0.4f);   // tag
    f.tube({ 0, 0.38f, -0.32f }, { 0.1f, 0.6f, -0.55f }, { 0.25f, 0.85f, -0.5f }, 0.07f, 0.04f, 0.04f);
} },
{ "KERNEL", "POPS UNDER PRESSURE", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.42f, 0.92f, 0.42f }, 1, -0.12f);
    f.patOn(PAT_GRID, 0.15f, 0.016f, { 0, 1, 0 }, 10);
    for (int i = 0; i < 3; i++) { float a = 40 + i * 140.0f; V3 d = v3(sinf(a * PI / 180), 0, cosf(a * PI / 180)); f.ell(d * 0.36f + v3(0, 0.5f, 0), { 0.3f, 0.62f, 0.05f }, { 18, a, 0 }, 0.05f, 1, -0.3f);
        f.patOn(PAT_STRIPES, 0.05f, 0.008f, { 1, 0, 0 }); f.ops.back().p.dir = norm(v3(cosf(a * PI / 180), 0, -sinf(a * PI / 180))); }   // husk
    for (int i = 0; i < 5; i++) { float a = i * 1.25f; V3 b = v3(sinf(a) * 0.05f, 1.88f, cosf(a) * 0.05f); f.tube(b, b + v3(sinf(a) * 0.1f, 0.18f, cosf(a) * 0.1f), b + v3(sinf(a) * 0.25f, 0.18f, cosf(a) * 0.25f), 0.025f, 0.01f, 0.01f); }   // silk
    f.sym([&] { f.eye(24, 22, 0.13f, EYE_BALL); f.foot(0.26f, 0.18f, 0.16f, 2); });
    f.mouthOpen(-2, 18, 6, 0.12f);
} },
{ "BERRY", "SWEET UNTIL PROVOKED", [](FB& f) {
    f.head({ 0, 0.85f, 0 }, { 0.64f, 0.75f, 0.6f }, 1, 0.38f);
    f.pat(PAT_BUMPS, f.hc, 1.4f, 0.15f, 0.012f);
    for (int i = 0; i < 6; i++) { float a = i * 60.0f + 15; V3 d = v3(sinf(a * PI / 180), 0, cosf(a * PI / 180)); f.ell(f.hc + d * 0.3f + v3(0, 0.66f, 0), { 0.12f, 0.03f, 0.26f }, { 15, a, 0 }, 0.04f, 1, 0); }   // leaves
    f.stick(f.hc + v3(0, 0.66f, 0), f.hc + v3(0.06f, 0.9f, -0.02f), 0.04f, 0.03f, 0.02f);
    f.sym([&] { f.eye(26, 20, 0.12f, EYE_DOME); f.bump(f.hp(40, -2, -0.06f), { 0.1f, 0.07f, 0.06f }); f.foot(0.22f, 0.08f, 0.15f, 2); });
    f.mouth(-14, 16, 8, 0.03f);
} },
{ "SPUD", "COUCH CERTIFIED", [](FB& f) {
    f.head({ 0, 0.88f, 0 }, { 0.6f, 0.72f, 0.52f });
    const float lm[][4] = { { 0.32f, 1.25f, -0.08f, 0.34f }, { -0.38f, 0.62f, 0.02f, 0.34f }, { 0.22f, 0.4f, 0.16f, 0.28f }, { -0.18f, 1.38f, 0.06f, 0.28f }, { 0.45f, 0.75f, -0.05f, 0.26f } };
    for (auto& l : lm) f.ell({ l[0], l[1], l[2] }, v3(l[3], l[3] * 0.9f, l[3] * 0.85f), { 0, 0, 0 }, 0.12f);
    f.pat(PAT_WRINKLE, f.hc, 1.4f, 0.25f, 0.012f);
    const float ey[][2] = { { 0.4f, 1.45f }, { -0.48f, 0.5f }, { 0.5f, 0.55f }, { -0.3f, 1.2f } };
    for (auto& e : ey) { V3 p = f.fp(e[0], e[1], 0.01f); f.cutN(p, v3(0.04f, 0.03f, 0.04f), f.fn(e[0], e[1]), 0.01f); }   // potato eyes
    { V3 p = f.fp(0.4f, 1.45f, 0); f.tube(p, p + v3(0.05f, 0.12f, 0.02f), p + v3(0.16f, 0.15f, 0.05f), 0.03f, 0.015f, 0.01f); }   // sprout
    f.fm = 1;
    f.sym([&] { f.eye(0.17f, 1.0f, 0.11f, EYE_SLEEPY); f.foot(0.24f, 0.12f, 0.16f, 2); });
    f.mouth(0.72f, 0.14f, -0.02f, 0.03f);
} },
{ "PATTY", "WELL DONE, THANKS", [](FB& f) {
    f.cyl({ 0, 0.2f, 0 }, { 0.72f, 0.15f, 0.7f }, { 0, 0, 0 }, 0.75f);   // bottom bun
    f.cyl({ 0, 0.44f, 0 }, { 0.78f, 0.12f, 0.76f }, { 0, 0, 0 }, 0.5f); f.patOn(PAT_WRINKLE, 0.08f, 0.02f);   // patty
    f.box({ 0, 0.58f, 0 }, { 0.62f, 0.03f, 0.62f }, { 0, 45, 0 }, 0.3f);   // cheese
    for (int i = 0; i < 10; i++) { float a = i * PI / 5 + 0.3f; V3 d = v3(sinf(a), 0, cosf(a)); f.ell(d * 0.72f + v3(0, 0.66f, 0), { 0.2f, 0.045f, 0.14f }, { (i & 1) ? 18.0f : -14.0f, a * 57.3f, 0 }, 0.03f); }   // lettuce
    f.head({ 0, 0.82f, 0 }, { 0.78f, 0.5f, 0.74f }, 1, 0, 0.04f);   // top bun
    for (int i = 0; i < 14; i++) { float a = i * 2.4f, e = 35 + (i % 4) * 13.0f; if (fabsf(remainderf(a * 57.3f, 360.0f)) < 45 && e < 60) continue; f.bumpN(f.hp(a * 57.3f, e, -0.005f), { 0.03f, 0.05f, 0.015f }, f.hn(a * 57.3f, e), 0.005f); }   // sesame
    f.sym([&] { f.eye(24, 30, 0.12f, EYE_DOME); f.foot(0.3f, 0.1f, 0.15f, 2, false); });
    f.mouth(10, 22, 8, 0.03f);
} },
{ "STEAMY", "SHORT AND STOUT", [](FB& f) {
    f.head({ 0, 0.68f, 0 }, { 0.72f, 0.58f, 0.62f });
    f.ell({ 0, 1.2f, 0 }, { 0.42f, 0.13f, 0.4f }, { 0, 0, 0 }, 0.06f);
    f.cyl({ 0, 1.3f, 0 }, { 0.4f, 0.05f, 0.38f }, { 0, 0, 0 }, 0.5f); f.ell({ 0, 1.42f, 0 }, v3(0.09f, 0.09f, 0.09f), { 0, 0, 0 }, 0.02f);
    V3 s = { 0.55f, 0.55f, 0.15f }; f.tube(s, s + v3(0.42f, 0.1f, 0.05f), s + v3(0.5f, 0.55f, 0.05f), 0.14f, 0.07f, 0.06f); f.cutN(s + v3(0.5f, 0.6f, 0.05f), v3(0.05f, 0.05f, 0.05f), { 0.2f, 1, 0 }, 0.01f);   // spout
    f.tor({ -0.74f, 0.75f, 0 }, { 0, 0, 1 }, 0.26f, 0.065f, 0.03f);   // handle
    f.tor({ 0, 0.12f, 0 }, { 0, 1, 0 }, 0.42f, 0.07f, 0.06f);   // foot ring
    f.ring({ 0, 0.95f, 0 }, { 0, 1, 0 }, 0.56f, 0.025f, false, 0.01f);
    f.sym([&] { f.eye(20, 12, 0.11f, EYE_HAPPY); f.bump(f.hp(34, -4, -0.06f), { 0.11f, 0.08f, 0.06f }); });
    f.mouthOpen(-12, 8, 6, 0.08f);
} },
{ "BRITE", "HAD AN IDEA ONCE", [](FB& f) {
    f.head({ 0, 1.28f, 0 }, { 0.58f, 0.58f, 0.56f });
    f.ell({ 0, 0.78f, 0 }, { 0.34f, 0.3f, 0.33f }, { 0, 0, 0 }, 0.12f, 1, 0.3f);
    f.cyl({ 0, 0.44f, 0 }, { 0.28f, 0.2f, 0.28f }, { 0, 0, 0 }, 0.2f);   // screw base
    for (int i = 0; i < 4; i++) f.ring({ 0, 0.32f + i * 0.08f, 0 }, norm(v3(0.08f, 1, 0)), 0.285f, 0.022f, true, 0.008f);
    f.cyl({ 0, 0.2f, 0 }, { 0.14f, 0.06f, 0.14f }, { 0, 0, 0 }, 0.4f);
    f.ridge(f.hp(-20, 40, -0.02f), f.hp(0, 52, 0.0f), f.hp(20, 40, -0.02f), 0.02f, 0.006f);   // filament
    f.sym([&] { f.eye(22, 8, 0.13f, EYE_BIG); f.foot(0.24f, 0.1f, 0.15f, 2); });
    f.hand({ 0.3f, 0.75f, 0.05f }, { 0.55f, 1.2f, 0.1f }, 0.05f); f.cone({ 0.56f, 1.25f, 0.1f }, { 0.58f, 1.45f, 0.1f }, 0.035f, 0.01f);   // finger up
    f.hand({ -0.3f, 0.75f, 0.05f }, { -0.5f, 0.5f, 0.15f }, 0.05f);
    f.mouthOpen(-22, 18, 7, 0.1f);
} },
{ "MAGMO", "BLOWS HIS TOP", [](FB& f) {
    f.head({ 0, 0.72f, 0 }, { 0.5f, 0.72f, 0.5f }, -0.2f, -0.58f);   // cone
    f.patOn(PAT_WRINKLE, 0.24f, 0.016f);
    f.cut(f.hc + v3(0, 0.76f, 0), { 0.28f, 0.14f, 0.28f }, { 0, 0, 0 }, 0.04f);   // crater
    const float lv[] = { 40, 150, -110, -40 };
    for (float a : lv) f.tube(f.hp(a, 72, -0.05f), f.hp(a + 8, 30, 0.02f), f.hp(a - 5, -20, 0.0f), 0.07f, 0.1f, 0.04f);   // lava runs
    f.ell(f.hc + v3(0, 0.95f, 0), v3(0.2f, 0.17f, 0.2f), { 0, 0, 0 }, 0.08f); f.ell(f.hc + v3(0.12f, 1.2f, 0), v3(0.15f, 0.13f, 0.15f), { 0, 0, 0 }, 0.08f);   // smoke
    f.sym([&] { f.eye(18, 15, 0.12f, EYE_ANGRY); f.foot(0.38f, 0.2f, 0.17f, 2, false); });
    f.mouthOpen(-18, 24, 9, 0.16f); f.fangs(-10, 18, 5, 0.05f, { 0, -1, 0 }, -0.02f);
} },
{ "SNOWBO", "CHILL GUY", [](FB& f) {
    f.ell({ 0, 0.44f, 0 }, v3(0.48f, 0.46f, 0.46f), { 0, 0, 0 }, 0.08f);
    f.ell({ 0, 1.0f, 0 }, v3(0.36f, 0.34f, 0.34f), { 0, 0, 0 }, 0.08f);
    f.head({ 0, 1.44f, 0 }, { 0.29f, 0.28f, 0.28f }, 1, 0, 0.06f);
    f.pat(PAT_BUMPS, { 0, 0.8f, 0 }, 1.3f, 0.12f, -0.006f);
    f.cyl(f.hc + v3(0.02f, 0.24f, 0), { 0.33f, 0.025f, 0.33f }, { 0, 0, 6 }, 0.6f); f.cyl(f.hc + v3(0.03f, 0.44f, 0), { 0.2f, 0.2f, 0.2f }, { 0, 0, 6 }, 0.15f);   // top hat
    V3 n = f.hp(0, -2, -0.03f); f.cone(n, n + v3(0.05f, -0.02f, 0.32f), 0.055f, 0.02f); for (int i = 1; i < 4; i++) f.ring(n + v3(0.012f * i, -0.005f * i, 0.07f * i), v3(0.15f, 0, 1), 0.055f * (1 - i * 0.22f), 0.008f);
    f.sym([&] { f.bumpN(f.hp(30, 20, -0.01f), v3(0.04f, 0.045f, 0.03f), f.hn(30, 20), 0.005f);
                V3 a = { 0.3f, 1.08f, 0 }, b = a + v3(0.38f, 0.22f, 0.05f); f.stick(a, b, 0.025f, 0.018f, 0.01f); f.stick(b - v3(0.1f, 0.06f, 0), b + v3(-0.02f, 0.12f, 0.02f), 0.015f, 0.01f, 0.01f); });   // twig arms
    for (int i = 0; i < 5; i++) { float y = -35 + i * 17.5f; f.bumpN(f.hp(y, -28 - 7 * cosf(y * PI / 90), -0.01f), v3(0.025f, 0.025f, 0.02f), f.hn(y, -28), 0.004f); }   // coal smile
    for (int i = 0; i < 3; i++) f.bump({ 0, 1.15f - i * 0.15f, 0.335f - fabsf(i - 1.0f) * 0.02f }, v3(0.04f, 0.04f, 0.03f), { 0, 0, 0 }, 0.005f);
    f.tor({ 0, 1.2f, 0 }, { 0, 1, 0.1f }, 0.25f, 0.06f, 0.03f); f.ell({ -0.18f, 1.0f, 0.26f }, { 0.07f, 0.2f, 0.035f }, { 0, -30, -10 }, 0.03f);   // scarf
} },
{ "BOLTZ", "IT'S ALIVE. BARELY.", [](FB& f) {
    f.box({ 0, 0.32f, 0 }, { 0.5f, 0.24f, 0.34f }, { 0, 0, 0 }, 0.45f);   // shoulders
    f.head({ 0, 1.05f, 0.02f }, { 0.5f, 0.66f, 0.46f }, 0.35f);
    f.box(f.hc + v3(0, 0.66f, -0.02f), { 0.53f, 0.08f, 0.49f }, { 0, 0, 0 }, 0.3f);   // flat top hair
    for (int i = 0; i < 6; i++) { float x = -0.42f + i * 0.168f; f.cone({ x, 1.66f, 0.44f }, { x, 1.52f - (i & 1) * 0.05f, 0.5f }, 0.07f, 0.02f); }   // fringe
    f.sym([&] { f.cyl({ 0.52f, 0.5f, 0 }, { 0.07f, 0.12f, 0.07f }, { 0, 0, 90 }, 0.25f); f.eye(22, 12, 0.11f, EYE_SLEEPY); f.foot(0.26f, 0.08f, 0.2f, 2, false); f.hand({ 0.48f, 0.35f, 0.05f }, { 0.58f, 0.05f, 0.18f }, 0.09f); });
    f.ridge(f.fp(-0.42f, 1.32f), f.fp(0, 1.32f, 0.03f), f.fp(0.42f, 1.32f), 0.06f, 0.03f);
    f.groove(f.hp(-45, 42), f.hp(-5, 52, 0.01f), f.hp(40, 44), 0.018f);
    for (int i = 0; i < 6; i++) { float y = -40 + i * 15.0f; f.ridge(f.hp(y, 42 + 3 * (i & 1) - 5), f.hp(y, 46, 0.01f), f.hp(y + 2, 51 + 2 * (i & 1)), 0.011f, 0.004f); }   // stitches
    f.mouth(-30, 20, -1, 0.025f); for (int i = 0; i < 4; i++) f.ridge(f.hp(-14 + i * 9.0f, -26), f.hp(-14 + i * 9.0f, -30, 0.01f), f.hp(-14 + i * 9.0f, -34), 0.01f, 0.004f);
} },
{ "HOWLER", "ONCE A MONTH, EVERY MONTH", [](FB& f) {
    f.head({ 0, 1.0f, 0 }, { 0.56f, 0.56f, 0.54f });
    V3 s = f.hp(0, -2, -0.15f); f.tube(s, s + v3(0, 0.2f, 0.32f), s + v3(0, 0.48f, 0.5f), 0.25f, 0.12f, 0.06f);   // muzzle pointed at the moon
    f.ell(s + v3(0, 0.55f, 0.56f), v3(0.09f, 0.08f, 0.08f), { 0, 0, 0 }, 0.02f);
    f.groove(s + v3(-0.2f, -0.05f, 0.12f), s + v3(0, 0.08f, 0.32f), s + v3(0.2f, -0.05f, 0.12f), 0.035f);   // open jaw line
    f.patOn(PAT_FUR, 0.07f, 0.015f, { 0, 1, 0 }, 8, 0);
    f.sym([&] {
        V3 e = f.hp(36, 58, -0.08f); f.cone(e, e + v3(0.08f, 0.42f, -0.06f), 0.16f, 0.04f);
        f.eye(28, 22, 0.11f, EYE_WINK); f.arc(14, 36, 40, 44, 0, 0.03f, false, 0.03f, 0.02f, 3);
        for (int i = 0; i < 3; i++) { V3 c = f.hp(70 + i * 12.0f, -30 - i * 12.0f, -0.06f); f.cone(c, c + f.hn(70 + i * 12.0f, -30 - i * 12.0f) * 0.2f + v3(0, -0.1f, 0), 0.09f, 0.03f); }   // cheek tufts
        f.foot(0.28f, 0.1f, 0.2f, 3);
    });
    f.ell({ 0, 0.38f, -0.05f }, { 0.34f, 0.32f, 0.3f }, { 0, 0, 0 }, 0.12f);
    f.tube({ 0, 0.3f, -0.3f }, { 0.2f, 0.1f, -0.7f }, { 0.5f, 0.25f, -0.75f }, 0.12f, 0.06f, 0.05f); f.patOn(PAT_FUR, 0.05f, 0.016f, { 1, 0, 0 });
} },
{ "BLASTO", "T-MINUS WHENEVER", [](FB& f) {
    f.head({ 0, 1.05f, 0 }, { 0.4f, 0.62f, 0.4f }, -0.4f);
    f.tube(f.hc + v3(0, 0.45f, 0), f.hc + v3(0, 0.72f, 0), f.hc + v3(0, 1.0f, 0), 0.38f, 0.02f, 0.04f);   // nose cone
    f.ring(f.hc + v3(0, 0.48f, 0), { 0, 1, 0 }, 0.4f, 0.02f, true);
    f.ring(f.hc + v3(0, -0.4f, 0), { 0, 1, 0 }, 0.4f, 0.02f, true);
    V3 pc = f.hp(0, 15), pn = f.hn(0, 15);
    f.cutN(pc, v3(0.24f, 0.24f, 0.12f), pn, 0.02f); f.ring(pc, pn, 0.25f, 0.035f, false, 0.01f);   // porthole
    f.fm = 1;
    f.sym([&] { f.bumpN(f.fp(0.08f, pc.y + 0.06f, -0.14f), v3(0.04f, 0.05f, 0.03f), pn, 0.005f); });
    f.groove(f.fp(-0.09f, pc.y - 0.05f, -0.11f), f.fp(0, pc.y - 0.09f, -0.112f), f.fp(0.09f, pc.y - 0.05f, -0.11f), 0.014f);
    for (int i = 0; i < 3; i++) { float a = 60 + i * 120.0f, ar = a * PI / 180; V3 d = v3(sinf(ar), 0, cosf(ar)); f.ell(d * 0.48f + v3(0, 0.62f, 0), { 0.04f, 0.36f, 0.22f }, { 0, a + 90, 0 }, 0.05f, 1, -0.55f); }   // fins
    for (int i = 0; i < 3; i++) { float a = i * 2.094f + 1.047f; f.ell(v3(sinf(a) * 0.15f, 0.26f, cosf(a) * 0.15f), { 0.1f, 0.2f, 0.1f }, { 0, 0, 0 }, 0.05f, 1, 0.8f); }   // exhaust flames
    for (int i = 0; i < 10; i++) { float a = i * PI / 5; f.bump(f.hc + v3(sinf(a) * 0.4f, -0.3f, cosf(a) * 0.4f), v3(0.025f, 0.025f, 0.025f), { 0, 0, 0 }, 0.005f); }
} },
{ "SAUCY", "COMES IN PEACE. MOSTLY.", [](FB& f) {
    f.ell({ 0, 0.68f, 0 }, { 1.0f, 0.18f, 0.95f }, { 0, 0, 0 }, 0.06f);   // saucer
    f.tor({ 0, 0.68f, 0 }, { 0, 1, 0 }, 0.92f, 0.07f, 0.04f);
    for (int i = 0; i < 12; i++) { float a = i * PI / 6; f.bump(v3(sinf(a) * 0.99f, 0.68f, cosf(a) * 0.94f), v3(0.05f, 0.05f, 0.05f), { 0, 0, 0 }, 0.01f); }
    f.ring({ 0, 0.78f, 0 }, { 0, 1, 0 }, 0.7f, 0.02f, true);
    f.head({ 0, 1.02f, 0 }, { 0.5f, 0.48f, 0.48f }, 1, 0.2f);   // the pilot is the dome
    f.sym([&] { f.eye(28, 18, 0.15f, EYE_ALMOND); V3 a = f.hp(30, 70, -0.03f); f.stick(a, a + v3(0.12f, 0.3f, 0), 0.025f, 0.02f, 0.02f); f.ell(a + v3(0.13f, 0.34f, 0), v3(0.05f, 0.05f, 0.05f), { 0, 0, 0 }, 0.02f); });
    f.mouth(-16, 9, 3, 0.02f);
    for (int i = 0; i < 3; i++) { float a = i * 2.094f + 0.5f; V3 d = v3(sinf(a), 0, cosf(a)); f.stick(d * 0.45f + v3(0, 0.55f, 0), d * 0.68f + v3(0, 0.08f, 0), 0.05f, 0.04f, 0.03f); f.cyl(d * 0.7f + v3(0, 0.04f, 0), { 0.1f, 0.03f, 0.1f }, { 0, 0, 0 }, 0.5f); }   // landing legs
} },
{ "GARGLE", "GUARDS THE GUTTER", [](FB& f) {
    f.box({ 0, 0.2f, 0 }, { 0.58f, 0.2f, 0.48f }, { 0, 0, 0 }, 0.15f);   // plinth
    f.patOn(PAT_BRICKS, 0.12f, 0.012f);
    f.ell({ 0, 0.72f, -0.05f }, { 0.44f, 0.38f, 0.38f }, { 20, 0, 0 }, 0.1f);   // hunched body
    f.head({ 0, 1.14f, 0.22f }, { 0.38f, 0.34f, 0.36f });
    f.pat(PAT_WRINKLE, { 0, 0.9f, 0 }, 1.0f, 0.12f, 0.014f);
    f.sym([&] {
        V3 b = f.hp(40, 50, -0.06f); f.tube(b, b + v3(0.1f, 0.15f, -0.18f), b + v3(0.08f, 0.32f, -0.4f), 0.08f, 0.01f, 0.03f);   // horns
        f.cone(f.hp(85, 20, -0.05f), f.hp(85, 20, -0.05f) + v3(0.22f, 0.12f, -0.08f), 0.08f, 0.02f);
        f.eye(22, 12, 0.08f, EYE_ANGRY);
        f.hand({ 0.32f, 0.78f, 0.15f }, { 0.36f, 0.43f, 0.42f }, 0.07f);   // gripping the edge
        f.batWing({ 0.22f, 1.0f, -0.32f }, 0.62f);
        f.ell({ 0.32f, 0.5f, 0.15f }, { 0.15f, 0.12f, 0.2f }, { 0, 0, 0 }, 0.06f);
    });
    f.mouthOpen(-30, 26, 10, 0.16f); f.fangs(-22, 20, 4, 0.05f, { 0, -1, 0 }, -0.02f);
    f.ridge(f.hp(-30, 22, 0.0f), f.hp(0, 18, 0.03f), f.hp(30, 22, 0.0f), 0.04f, 0.02f);
} },
};
static const int NFIG = (int)(sizeof FIGS / sizeof FIGS[0]);
static_assert(sizeof FIGS / sizeof FIGS[0] == 100, "there should be 100 figures");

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
    std::vector<int> remap(f.ops.size(), -1);
    for (size_t i = 0; i < f.ops.size(); i++) if (f.ops[i].p.type != PR_PAT) { remap[i] = (int)F.ops.size(); F.ops.push_back(f.ops[i]); }
    for (auto& o : f.ops) if (o.p.type == PR_PAT) { Op q = o; if (q.mask >= 0) q.mask = remap[q.mask]; F.pats.push_back(q); }
    F.pats.push_back(grain);

    // atlas: one region per mesh part, sized by its surface, shelf packed into TEXN x TEXN
    std::vector<int> parts; for (int i = 0; i < (int)F.ops.size(); i++) if (F.ops[i].mesh) parts.push_back(i);
    auto dims = [&](const Op& o, float sc, int& w, int& h) {
        float C, H; const Prim& P = o.p;
        if (P.type == PR_TOR) { C = 2 * PI * P.r.x; H = 2 * PI * P.r.y; }
        else if (P.type == PR_ELL) { C = 2 * PI * sqrtf((P.r.x * P.r.x + P.r.z * P.r.z) * 0.5f) * (1 + fabsf(P.taper) * 0.4f); H = PI * sqrtf((P.r.y * P.r.y + 0.25f * (P.r.x + P.r.z) * (P.r.x + P.r.z)) * 0.5f); }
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
        if (P.type == PR_TOR) { o.segU = std::max(12, std::min(20, (int)(10 + P.r.x * 14))); o.segV = 8; }
        else if (P.type == PR_ELL) { float ar = (P.r.x + P.r.z) * 0.5f; o.segU = std::max(8, std::min(16, (int)(6 + ar * 12))); o.segV = std::max(5, std::min(10, (int)(o.segU * 0.6f) + 1)); }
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
            float acc = 0;
            for (int ss = 0; ss < 4; ss++) {   // 2x2 supersampled, so fine detail averages instead of aliasing
            float u = (i + 0.25f + 0.5f * (ss & 1)) / o.tw, v = clampf((j + 0.25f + 0.5f * (ss >> 1)) / o.th, 0.002f, 0.998f);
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
            acc += clampf(t, 0, 1);
            }
            val[Y0 * TEXN + X0] = acc * 0.25f;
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
