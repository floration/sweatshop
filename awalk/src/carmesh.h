// carmesh.h - builds a car out of a BodySpec and a Shape. The body is a ten-point section (bonnet, fender crest, shoulder, waist
// crease, sculpted flank, rocker, floor) swept nose to tail; every corner of it, along and across, gets a fillet whose size is the
// car's own: a centimetre or so on the angular ones, so panels stay flat and creases stay crisp, or half a panel on the round ones.
// Windows, lamps, grilles, door lines, liveries and the wheel openings are signed-distance fields stored per vertex, which the
// pixel shader cuts out with clean edges.
#pragma once
#include "cars.h"
#include "ui.h"

struct Kit { int spoiler, aero, wide; bool police, stripe; Kit() : spoiler(0), aero(0), wide(0), police(false), stripe(false) {} };   // what the garage bolts on

struct MB {   // car mesh builder
    std::vector<CarVtx> v;
    static short sn(float x) { return (short)clampf(x * 32767, -32767, 32767); }
    static CarVtx mk(vec3 p, vec3 n, int m, const float* f = 0) { CarVtx c; c.x = p.x; c.y = p.y; c.z = p.z; n = norm(n); c.nx = sn(n.x); c.ny = sn(n.y); c.nz = sn(n.z); c.m = (short)m; for (int i = 0; i < 8; i++) c.f[i] = (short)(clampf(f ? f[i] : i == 5 ? 1.0f : -1.0f, -1, 1) * 32767); return c; }
    void tri(vec3 a, vec3 b, vec3 c, int m) { vec3 n = cross(b - a, c - a); v.push_back(mk(a, n, m)); v.push_back(mk(b, n, m)); v.push_back(mk(c, n, m)); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, int m) { tri(a, b, c, m); tri(a, c, d, m); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, int m) { vec3 p[6] = { a, b, c, a, c, d }; for (int i = 0; i < 6; i++) v.push_back(mk(p[i], n, m)); }
    // a box from its middle and half sizes, optionally tapered at +z and turned about x (pitch) or y
    void box(vec3 c, vec3 h, int m, float pitch = 0, float yaw = 0, float taper = 1) {
        vec3 p[8]; for (int i = 0; i < 8; i++) { float k = (i & 4) ? taper : 1; vec3 q = V((i & 1 ? 1 : -1) * h.x * k, (i & 2 ? 1 : -1) * h.y * k, (i & 4 ? 1 : -1) * h.z); q = V(q.x, q.y * cosf(pitch) - q.z * sinf(pitch), q.y * sinf(pitch) + q.z * cosf(pitch)); q = V(q.x * cosf(yaw) + q.z * sinf(yaw), q.y, -q.x * sinf(yaw) + q.z * cosf(yaw)); p[i] = c + q; }
        static const int F[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 } }; for (int f = 0; f < 6; f++) { vec3 a = p[F[f][0]], b = p[F[f][1]], d = p[F[f][2]], e = p[F[f][3]]; vec3 n = cross(b - a, d - a); if (dot(n, (a + d) * 0.5f - c) < 0) n = -n; quadN(a, b, d, e, n, m); } }
    void ell(vec3 c, vec3 r, int m, int nu = 14, int nv = 8) { auto P = [&](int i, int j) { float a = i * 2 * PI / nu, b = -PI / 2 + j * PI / nv; return V(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)); }; for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { vec3 q[4] = { P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1) }; int o[6] = { 0, 1, 2, 0, 2, 3 }; for (int k = 0; k < 6; k++) { vec3 u = q[o[k]]; v.push_back(mk(c + u * r, V(u.x / r.x, u.y / r.y, u.z / r.z), m)); } } }
    void tube(vec3 a, vec3 b, float ra, float rb, int m, int n = 12, bool cap = true) { vec3 d = norm(b - a), s = norm(cross(d, fabsf(d.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))), t = cross(s, d); for (int i = 0; i < n; i++) { float p = i * 2 * PI / n, q = (i + 1) * 2 * PI / n; vec3 u = s * cosf(p) + t * sinf(p), w = s * cosf(q) + t * sinf(q); vec3 pt[6] = { a + u * ra, a + w * ra, b + w * rb, a + u * ra, b + w * rb, b + u * rb }, nn[6] = { u, w, w, u, w, u }; for (int k = 0; k < 6; k++) v.push_back(mk(pt[k], nn[k], m)); if (cap) { tri(a, a + w * ra, a + u * ra, m); tri(b, b + u * rb, b + w * rb, m); } } }
};

static float sdPoly(float px, float py, const float (*p)[2], int n) {   // positive inside
    float d = 1e9f; bool in = false; for (int i = 0, j = n - 1; i < n; j = i++) { d = tmin(d, Font::segd(px, py, p[i][0], p[i][1], p[j][0], p[j][1])); if ((p[i][1] > py) != (p[j][1] > py) && px < (p[j][0] - p[i][0]) * (py - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]) in = !in; } return in ? d : -d;
}
static float sdBox(float x, float y, float cx, float cy, float hx, float hy) { return tmin(hx - fabsf(x - cx), hy - fabsf(y - cy)); }

// straight lines between knots, with each corner rounded off over h either side (the mean of the line over that window)
static float fillet(float d, float h, float y, float s1, float s2) { return y + (-s1 * (h - d) * (h - d) + s2 * (h + d) * (h + d)) / (4 * h); }
struct Crv {
    float x[14], y[14], h; int n; Crv() : h(0), n(0) {} void add(float a, float b) { if (n && a <= x[n - 1]) a = x[n - 1] + 0.002f; x[n] = a; y[n++] = b; }
    float win(int k) const { return k <= 0 || k >= n - 1 ? 0 : tmin(h, 0.5f * tmin(x[k] - x[k - 1], x[k + 1] - x[k])); }
    float at(float t) const { if (t <= x[0]) return y[0]; if (t >= x[n - 1]) return y[n - 1]; int i = 0; while (i < n - 2 && t > x[i + 1]) i++; int k = t - x[i] < x[i + 1] - t ? i : i + 1; float w = win(k), d = t - x[k]; if (fabsf(d) < w) return fillet(d, w, y[k], (y[k] - y[k - 1]) / (x[k] - x[k - 1]), (y[k + 1] - y[k]) / (x[k + 1] - x[k])); return lerpf(y[i], y[i + 1], (t - x[i]) / (x[i + 1] - x[i])); }
};
struct P2f { float x, y; };

struct BodyBuilder {
    BodySpec b; Shape sh; Kit kit; float hw, wideF; MB m; Crv topC, planC, crC, flC, cutC, roofC; float hU, rc, arR[2], inner, tDrop;
    enum { NP = 10 };
    float zt(float t) const { return b.L * (0.5f - t); } float tz(float z) const { return 0.5f - z / b.L; }
    float topY(float t) const { return topC.at(t); } float plan(float t) const { return planC.at(t); } float roofY(float t) const { return roofC.at(t); }
    float botY(float t) const { return b.clr + 0.05f * powf(clampf(1 - t / 0.10f, 0, 1), 2) + 0.15f * powf(clampf((t - 0.86f) / 0.14f, 0, 1), 1.5f); }

    void setup() {
        float R = sh.rnd; hU = 0; rc = lerpf(0.030f, 0.095f, R); topC = planC = crC = flC = cutC = roofC = Crv();      // no fillets: every corner is a hard edge
        for (int i = 0; i < 6; i++) topC.add(b.top[i][0], b.top[i][1]);
        planC.add(0, b.planN); planC.add(b.planNL * 0.5f, lerpf(b.planN, 1, 0.68f)); planC.add(b.planNL, 1); planC.add(1 - b.planTL, 1); planC.add(1 - b.planTL * 0.5f, lerpf(b.planT, 1, 0.68f)); planC.add(1, b.planT);
        float base[5][2] = { { b.cowl, topY(b.cowl) - 0.035f }, { b.roofF, b.H - 0.030f }, { b.roofP, b.H }, { b.roofR, b.roofRy }, { b.deck, topY(b.deck) - 0.035f } }; for (auto& q : base) roofC.add(q[0], q[1]);
        // the fenders stand proud of the bonnet by whatever the wheels under them need, and more if the car wants hips
        arR[0] = b.rf + 0.052f; arR[1] = b.rr + 0.052f; float bf = tmax(sh.crF, 2 * b.rf + 0.135f + 0.03f * R - topY(tz(b.zf))), br = tmax(sh.crR, 2 * b.rr + 0.135f + 0.03f * R - topY(tz(b.zr))); bf = tmax(bf, 0.0f); br = tmax(br, 0.0f);
        if (b.head == 6 || b.head == 0) crC.add(0, bf * 0.75f); else crC.add(tmax(0.012f, tz(b.zf + arR[0] + 0.34f)), 0); crC.add(tz(b.zf + 0.22f), bf); crC.add(tz(b.zf - 0.20f), bf); crC.add(tz(b.zf - 0.85f), 0); crC.add(tz(b.zr + 0.80f), 0); crC.add(tz(b.zr + 0.18f), br); crC.add(tz(b.zr - 0.24f), br); crC.add(0.995f, br * 0.45f);
        float fl = b.flare + wideF; for (int k = 0; k < 2; k++) { float z = k ? b.zr : b.zf, a = arR[k]; flC.add(tz(z + a + 0.10f), 0); flC.add(tz(z + a * 0.72f), fl); flC.add(tz(z - a * 0.72f), fl); flC.add(tz(z - a - 0.10f), 0); }
        float tA = tz(b.zf - arR[0] - 0.10f); tDrop = tz(b.zr + arR[1] + 0.085f); cutC.add(tA, 0); cutC.add(lerpf(tA, tDrop, 0.22f), 0.42f); cutC.add(tDrop, 1); cutC.add(tDrop + 0.011f, 0); inner = hw - b.tw - 0.13f;
        // the stations the low-poly shell is really built from: the car's own corners, and nothing between them
        CS.clear(); CS.push_back(0); CS.push_back(1); auto st = [&](float t, float gap) { if (t <= 0.004f || t >= 0.996f) return; for (float q : CS) if (fabsf(q - t) < gap) return; CS.push_back(t); }; if (sh.cut > 0) { st(tDrop, 0.002f); st(tDrop + 0.011f, 0.002f); }
        for (int i = 0; i < topC.n; i++) st(topC.x[i], 0.016f); st(b.cowl, 0.020f); st(b.deck, 0.020f); for (int i = 0; i < flC.n; i++) st(flC.x[i], 0.026f); for (int i = 0; i < crC.n; i++) st(crC.x[i], 0.036f); for (int i = 0; i < planC.n; i++) st(planC.x[i], 0.036f); std::sort(CS.begin(), CS.end());
        CX.clear(); CX.push_back(-2); CX.push_back(-1); CX.insert(CX.end(), CS.begin(), CS.end()); CX.push_back(2); CX.push_back(3);
        CT.clear(); float ct[7] = { b.cowl, (b.cowl + b.roofF) * 0.5f, b.roofF, b.roofP, b.roofR, (b.roofR + b.deck) * 0.5f, b.deck }; for (float t : ct) if (CT.empty() || t > CT.back() + 0.004f) CT.push_back(t); CT.back() = b.deck; }
    std::vector<float> CS, CX, CT;
    static int cell(const std::vector<float>& a, float x) { int i = 0, n = (int)a.size(); while (i < n - 2 && x >= a[i + 1]) i++; return i; }
    void lowSect(float t, P2f* P, float& yb, float& ys, float& w) const { int i = cell(CS, t); P2f A[NP], B[NP]; float a[3], c[3], k = clampf((t - CS[i]) / (CS[i + 1] - CS[i]), 0, 1); sect(CS[i], A, a[0], a[1], a[2]); sect(CS[i + 1], B, c[0], c[1], c[2]); for (int j = 0; j < NP; j++) P[j] = { lerpf(A[j].x, B[j].x, k), lerpf(A[j].y, B[j].y, k) }; yb = lerpf(a[0], c[0], k); ys = lerpf(a[1], c[1], k); w = lerpf(a[2], c[2], k); }
    // a point on the flat-faced shell, and which way its face looks
    static vec3 patch(vec3 a, vec3 b2, vec3 c, vec3 d, float x, float y) { return mix(mix(a, b2, x), mix(d, c, x), y); }
    vec3 low(float s, float u) const { int i = cell(CX, s), j = tmin((int)u, NP - 2); return patch(body(CX[i], (float)j), body(CX[i + 1], (float)j), body(CX[i + 1], j + 1.0f), body(CX[i], j + 1.0f), clampf((s - CX[i]) / (CX[i + 1] - CX[i]), 0, 1), u - j); }
    vec3 lowN(float s, float u) const { int i = cell(CX, s), j = tmin((int)u, NP - 2); vec3 n = cross(body(CX[i], j + 1.0f) - body(CX[i + 1], (float)j), body(CX[i + 1], j + 1.0f) - body(CX[i], (float)j)); return len(n) < 1e-9f ? bodyN(s, u) : norm(n); }
    vec3 lowCab(float t, float u) const { int i = cell(CT, t), j = tmin((int)u, 2); return patch(cabin(CT[i], (float)j), cabin(CT[i + 1], (float)j), cabin(CT[i + 1], j + 1.0f), cabin(CT[i], j + 1.0f), clampf((t - CT[i]) / (CT[i + 1] - CT[i]), 0, 1), u - j); }
    vec3 lowCabN(float t, float u) const { int i = cell(CT, t), j = tmin((int)u, 2); vec3 n = cross(cabin(CT[i], j + 1.0f) - cabin(CT[i + 1], (float)j), cabin(CT[i + 1], j + 1.0f) - cabin(CT[i], (float)j)); return len(n) < 1e-9f ? cabinN(t, u) : norm(n); }
    static void snap(std::vector<float>& a, const std::vector<float>& to) { for (float x : to) { size_t k = 0; for (size_t i = 1; i < a.size(); i++) if (fabsf(a[i] - x) < fabsf(a[k] - x)) k = i; a[k] = x; } }
    void sect(float t, P2f* P, float& yb, float& ys, float& w) const {
        w = hw * plan(t); float yc = topY(t); yb = botY(t); ys = yc + crC.at(t); float fl = flC.at(t), ch = lerpf(sh.chF, sh.chR, t), cu = sh.cut * cutC.at(t), dm = sh.dome * smooth(0.02f, 0.10f, t) * smooth(b.cowl + 0.07f, b.cowl - 0.02f, t), h = ys - yb;
        P[0] = { 0, yc + dm }; P[1] = { 0.38f * w, yc + dm * 0.9f }; P[2] = { 0.51f * w, yc }; P[3] = { 0.80f * w + fl * 0.5f, ys }; P[4] = { 0.945f * w + fl * 0.9f, ys - 0.040f }; P[5] = { w + fl, yb + h * ch }; P[6] = { w * (0.982f - cu) + fl * 0.95f, yb + h * ch * 0.56f }; P[7] = { w * 0.985f + fl * 0.95f, yb + h * 0.16f }; P[8] = { w * 0.93f + fl * 0.7f, yb }; P[9] = { 0, yb }; }
    static P2f filt(const P2f* P, int n, float u, float h) {   // the same fillet round the section, whose corners sit at u = 0, 1, 2...
        u = clampf(u, 0, n - 1.0f); int k = (int)(u + 0.5f); float d = u - k; if (k < n - 1 && fabsf(d) < h) { P2f c = P[k], a = k ? P[k - 1] : P2f{ -P[1].x, P[1].y }, e = P[k + 1]; return { fillet(d, h, c.x, c.x - a.x, e.x - c.x), fillet(d, h, c.y, c.y - a.y, e.y - c.y) }; }
        int i = tmin((int)u, n - 2); float f = u - i; return { lerpf(P[i].x, P[i + 1].x, f), lerpf(P[i].y, P[i + 1].y, f) }; }
    float endShift(bool front, float t, float x, float y, float ym) const { float ax = fabsf(x) / hw; if (front) return -smooth(0.11f, 0, t) * (sh.sweep * ax * ax + sh.vee * ax) - b.lean * (y - ym) * 1.4f * clampf(1 - t / 0.16f, 0, 1); return smooth(0.89f, 1, t) * ((sh.sweep * ax * ax + sh.vee * ax) * 0.45f - 0.16f * (y - ym)); }
    // s runs 0..1 along the car; below 0 and above 1 it carries on round the end fillet (1 long) and in to the middle of the face
    vec3 body(float s, float u) const {
        float t = clampf(s, 0, 1), c = s < 0 ? -s : s > 1 ? s - 1 : 0, yb, ys, w; P2f P[NP]; sect(t, P, yb, ys, w); P2f p = filt(P, NP, u, hU); float ym = (yb + ys) * 0.5f, dz = 0;
        if (c > 0) { float a = tmin(c, 1.0f) * PI / 2, in = rc * (1 - cosf(a)), q = c > 1 ? tmax(2 - c, 0.0f) : 1; p.x *= (1 - in / w) * q; p.y = ym + (p.y - ym) * (1 - in / ((ys - yb) * 0.5f)) * q; dz = rc * sinf(a); }
        float z = zt(t) + (s < 0 ? dz : -dz); if (t < 0.17f) z += endShift(true, t, p.x, p.y, ym); if (t > 0.88f) z += endShift(false, t, p.x, p.y, ym); return V(p.x, p.y, z); }
    vec3 bodyN(float s, float u) const { bool cap = s < 0 || s > 1; float ds = cap ? 0.02f : 0.0012f, du = 0.012f; float u0 = tmax(u - du, 0.0f), u1 = tmin(u + du, NP - 1.0f), s0 = tmax(s - ds, -1.985f), s1 = tmin(s + ds, 2.985f); float uu = u, ss = clampf(s, -1.985f, 2.985f); vec3 n = cross(body(ss, u1) - body(ss, u0), body(s1, uu) - body(s0, uu)); if (len(n) < 1e-10f) return V(0, s < 0 || s > 1 ? 0.0f : 1.0f, s < 0 ? 1.0f : s > 1 ? -1.0f : 0.0f); return norm(n); }
    float endZ(bool front, float x, float y) const { float t = front ? 0.0f : 1.0f, ym = (botY(t) + topY(t)) * 0.5f; return (front ? zt(0) + rc : zt(1) - rc) + endShift(front, t, x, y, ym); }
    float sideX(float t, float y) const { P2f P[NP]; float a, c, w; lowSect(t, P, a, c, w); float lo = 3.6f, hi = 8; for (int i = 0; i < 16; i++) { float md = (lo + hi) / 2; if (filt(P, NP, md, hU).y > y) lo = md; else hi = md; } return filt(P, NP, lo, hU).x; }
    float topAt(float t, float x) const { P2f P[NP]; float a, c, w; lowSect(t, P, a, c, w); float lo = 0, hi = 4.5f; for (int i = 0; i < 14; i++) { float md = (lo + hi) / 2; if (filt(P, NP, md, hU).x < x) lo = md; else hi = md; } return filt(P, NP, lo, hU).y; }

    float headSd(float x, float y, float& core) const {   // x is |x| / half width, y in metres; distances come out roughly in metres
        float X = x * hw, hy = b.hy, k = hw; core = -1; switch (b.head) {
        case 0: { float a = 0.082f - len2d(X - 0.80f * k, y - hy), c = 0.072f - len2d(X - 0.58f * k, y - hy); core = tmax(a, c) - 0.022f; return tmax(a, c); }
        case 1: { float a = sdBox(X, y, 0.72f * k, hy, 0.19f * k, 0.062f); core = tmax(sdBox(X, y, 0.80f * k, hy, 0.07f * k, 0.042f), sdBox(X, y, 0.62f * k, hy, 0.07f * k, 0.042f)); return a; }
        case 2: { float p[5][2] = { { .46f * k, hy - .055f }, { .84f * k, hy - .035f }, { .97f * k, hy + .075f }, { .80f * k, hy + .065f }, { .56f * k, hy + .015f } }; core = 0.042f - len2d(X - 0.74f * k, y - hy - 0.005f); return sdPoly(X, y, p, 5); }
        case 3: { float p[4][2] = { { .42f * k, hy - .045f }, { .93f * k, hy + .035f }, { .98f * k, hy + .105f }, { .50f * k, hy + .005f } }; float q[4][2] = { { .44f * k, hy - .040f }, { .93f * k, hy + .040f }, { .935f * k, hy + .058f }, { .45f * k, hy - .020f } }; core = sdPoly(X, y, q, 4); return sdPoly(X, y, p, 4); }
        case 4: { float a = sdBox(X, y, 0, hy, 0.86f * k, 0.017f), c = sdBox(X, y, 0.72f * k, hy - 0.052f, 0.13f * k, 0.020f); core = tmax(a, c) - 0.004f; return tmax(a, c); }
        case 5: { float d = -1; for (int i = 0; i < 3; i++) { float cx = (0.56f + i * 0.15f) * k, sl = (y - hy) * 0.9f; d = tmax(d, sdBox(X - sl, y, cx, hy + i * 0.018f, 0.045f * k, 0.042f)); } core = d - 0.012f; return d; }
        default: { float dx = (X - 0.76f * k) / 0.80f, dy = y - hy; float a = 0.098f - len2d(dx, dy); core = 0.040f - len2d(dx, dy); return a; } } }
    float tailSd(float x, float y, float& core) const {
        float X = x * hw, ty = b.ty, k = hw; core = -1; switch (b.tail) {
        case 0: { float d = -1; for (int i = 0; i < 3; i++) d = tmax(d, sdBox(X, y, (0.50f + i * 0.165f) * k, ty, 0.062f * k, 0.062f)); core = d - 0.018f; return d; }
        case 1: { float a = sdBox(X, y, 0.70f * k, ty, 0.21f * k, 0.060f); core = sdBox(X, y, 0.78f * k, ty, 0.11f * k, 0.042f); return a; }
        case 2: { float a = 0.076f - len2d(X - 0.78f * k, y - ty), c = 0.064f - len2d(X - 0.55f * k, y - ty); core = tmax(tmin(a - 0.012f, len2d(X - 0.78f * k, y - ty) - 0.034f), tmin(c - 0.012f, len2d(X - 0.55f * k, y - ty) - 0.028f)); return tmax(a, c); }
        case 3: { float p[4][2] = { { .46f * k, ty - .020f }, { .93f * k, ty - .045f }, { .96f * k, ty + .055f }, { .52f * k, ty + .020f } }; core = sdPoly(X, y, p, 4) - 0.014f; return sdPoly(X, y, p, 4); }
        case 4: { float a = sdBox(X, y, 0, ty, 0.90f * k, 0.026f); core = a - 0.010f; return a; }
        default: { float d = -1; float cx = 0.70f * k; float ax = X - cx, ay = y - ty; d = tmax(d, 0.020f - Font::segd(ax, ay, 0, 0, -0.16f, 0.0f)); d = tmax(d, 0.020f - Font::segd(ax, ay, 0, 0, 0.12f, 0.055f)); d = tmax(d, 0.020f - Font::segd(ax, ay, 0, 0, 0.12f, -0.055f)); core = d - 0.007f; return d; } } }
    float grilleSd(float x, float y) const {
        float X = x * hw, k = hw, yb = botY(0.02f) + 0.03f, yn = b.hy; switch (b.grille) {
        case 0: return tmax(sdBox(X, y, 0, yn, 0.44f * k, 0.075f), sdBox(X, y, 0, yb + 0.09f, 0.62f * k, 0.040f));
        case 1: { float p[4][2] = { { -.10f, yb }, { .60f * k, yb }, { .52f * k, yb + .17f }, { -.10f, yb + .17f } }; return tmax(tmax(sdPoly(X, y, p, 4), sdBox(X, y, 0, yn + 0.01f, 0.36f * k, 0.040f)), sdBox(X, y, 0.80f * k, yb + 0.07f, 0.10f * k, 0.045f)); }
        case 2: { float p[5][2] = { { -.10f, yb }, { .40f * k, yb }, { .46f * k, yb + .16f }, { .34f * k, yb + .29f }, { -.10f, yb + .32f } }; return tmax(sdPoly(X, y, p, 5), sdBox(X, y, 0.76f * k, yb + 0.06f, 0.11f * k, 0.045f)); }
        case 3: { float p[4][2] = { { .44f * k, yb }, { .92f * k, yb + .02f }, { .88f * k, yb + .16f }, { .52f * k, yb + .13f } }; float q[4][2] = { { -.10f, yb }, { .36f * k, yb }, { .30f * k, yb + .085f }, { -.10f, yb + .085f } }; return tmax(sdPoly(X, y, p, 4), sdPoly(X, y, q, 4)); }
        default: return tmax(sdBox(X, y, 0, yb + 0.045f, 0.55f * k, 0.028f), sdBox(X, y, 0.80f * k, yb + 0.10f, 0.055f * k, 0.060f)); } }
    float doorF, doorR;   // t of the door's front and back edges
    void bodyFields(vec3 p, vec3 n, float t, float u, float* f) const {
        for (int i = 0; i < 8; i++) f[i] = -1; float ax = fabsf(p.x) / hw, core, yb, ys, w; P2f P[NP]; lowSect(t, P, yb, ys, w);
        if (t < 0.2f) { float lim = ((b.head == 6 || b.head == 0 ? 0.10f : 0.125f) - t) * b.L; f[1] = tmin(headSd(ax, p.y, core), lim); f[6] = tmin(core, lim); f[2] = tmin(grilleSd(ax, p.y), (0.030f - t) * b.L); }
        if (t > 0.9f) { float lim = (t - 0.955f) * b.L; f[1] = tmin(tailSd(ax, p.y, core), lim); f[6] = tmin(core, lim); f[2] = tmax(tmin(tmin(yb + 0.13f - p.y, 0.80f * hw - fabsf(p.x)), (t - 0.93f) * b.L), tmin(sdBox(p.x, p.y, 0, b.ty - 0.17f, 0.25f, 0.055f), lim)); if (sh.tailBlack) { float q[4][2] = { { -.10f, b.ty - .13f }, { .70f * hw, b.ty - .13f }, { .93f * hw, b.ty + .045f }, { -.10f, b.ty + .045f } }; f[2] = tmax(f[2], tmin(sdPoly(fabsf(p.x), p.y, q, 4), (t - 0.975f) * b.L)); } }
        f[2] = tmax(f[2], tmin(yb + 0.050f - p.y, 0.5f)); if (sh.trim == 1) f[2] = tmax(f[2], tmin(lerpf(yb, ys, 0.33f) - p.y, 0.5f));                    // black sills, or a whole black lower half
        float zA = zt(doorF), zB = zt(doorR); { float pd[4][2] = { { zA, yb + 0.09f }, { zA + 0.03f, ys + 0.05f }, { zB + 0.02f, ys + 0.05f }, { zB, yb + 0.09f } }; f[3] = fabsf(p.x) > hw * 0.55f ? sdPoly(p.z, p.y, pd, 4) : -1; }
        if (fabsf(p.x) > hw * 0.55f && u > 3.3f) { f[3] = tmax(f[3], tmax((0.062f - t) * b.L, (t - 0.940f) * b.L)); }     // where the bumpers join
        if (fabsf(p.x) > hw * 0.6f) { if (b.mid && b.vents) { float zd = zt(tDrop + 0.0055f), y0 = P[7].y + 0.02f, y1 = P[5].y - 0.012f, k = (p.y - y0) / tmax(y1 - y0, 0.01f); f[2] = tmax(f[2], tmin(tmin(p.y - y0, y1 - p.y), tmin(p.z - (zd - 0.034f), zd + 0.05f + 0.13f * k - p.z))); }
            else if (b.vents) { float zv = zA + 0.10f, h0 = yb + 0.20f, h1 = ys - 0.17f; float pv[4][2] = { { zv, h0 }, { zv - 0.04f, h1 }, { zv - 0.17f, h1 - 0.02f }, { zv - 0.13f, h0 + 0.05f } }; f[2] = tmax(f[2], sdPoly(p.z, p.y, pv, 4)); } }
        if (n.y > 0.2f && t < b.cowl + 0.03f && t > 0.02f) { float hx = 0.665f * w; f[7] = tmin(hx - fabsf(p.x), tmin((t - 0.045f) * b.L, (b.cowl - 0.012f - t) * b.L)); if (kit.aero >= 2 || b.grille == 3) { float x0 = fabsf(p.x), z0 = zt(b.cowl * 0.66f), q[4][2] = { { .20f * hw, z0 - .13f }, { .44f * hw, z0 - .17f }, { .40f * hw, z0 + .10f }, { .22f * hw, z0 + .16f } }; f[2] = tmax(f[2], sdPoly(x0, p.z, q, 4)); } }
        if (n.y > 0.2f && t > b.deck && t < 0.99f && !b.mid) f[7] = tmin(0.72f * hw - fabsf(p.x), tmin((t - b.deck - 0.01f) * b.L, (0.985f - t) * b.L));
        if (kit.police) f[4] = tmin(tmin(zt(doorF - 0.035f) - p.z, p.z - zt(doorR + 0.05f)), tmin(fabsf(p.x) - hw * 0.5f, 0.3f));
        f[5] = 1; if (u > 3.05f) for (int k = 0; k < 2; k++) { float d = len2d(p.z - (k ? b.zr : b.zf), p.y - (k ? b.rr : b.rf)) - arR[k]; f[5] = tmin(f[5], tmax(d, inner + 0.04f - fabsf(p.x))); }
    }
    // ---- cabin: a flat-ish roof, straight pillars, and the glass between them. u: 0 middle of the roof, 2 its edge, 3 the waist
    void cabSect(float t, P2f* Q) const { float y0 = topY(t) - 0.035f, yr = tmax(roofY(t), y0 + 0.0005f), Hc = b.H - y0, k = clampf((yr - y0) / Hc, 0, 1), wb = hw * plan(t) * b.gb * (1 - 0.10f * smooth(b.roofR, b.deck, t)), wr = wb * (1 - b.tum * k); Q[0] = { 0, yr }; Q[1] = { 0.55f * wr, yr - 0.008f * k }; Q[2] = { wr * 0.985f, yr - lerpf(0.045f, 0.095f, sh.rnd) * k }; Q[3] = { wb, y0 }; }
    vec3 cabin(float t, float u) const { P2f Q[4]; cabSect(t, Q); P2f p = filt(Q, 4, u, tmin(hU * 1.6f, 0.47f)); float xr = p.x / hw, k = lerpf(0.45f, 1.25f, sh.rnd); return V(p.x, p.y, zt(t) - 0.17f * k * xr * xr * smooth(b.roofF + 0.06f, b.cowl, t) + 0.10f * k * xr * xr * smooth(b.roofR - 0.04f, b.deck, t)); }
    vec3 cabinN(float t, float u) const { float e = 0.0015f, a = 0.02f; float t0 = clampf(t - e, b.cowl + 0.0005f, b.deck), t1 = clampf(t + e, b.cowl, b.deck - 0.0005f), u0 = tmax(u - a, 0.0f), u1 = tmin(u + a, 3.0f), tt = clampf(t, b.cowl + 0.002f, b.deck - 0.002f); vec3 n = cross(cabin(tt, u1) - cabin(tt, u0), cabin(t1, u) - cabin(t0, u)); return len(n) < 1e-11f ? V(0, 1, 0) : norm(n); }
    void cabinFields(vec3 p, float t, float u, float* f) const {
        for (int i = 0; i < 8; i++) f[i] = -1; f[5] = 1; P2f Q[4]; cabSect(t, Q); P2f q = { fabsf(p.x), p.y }; float a = len2d(q.x - Q[2].x, q.y - Q[2].y) * (u < 2 ? 1 : -1), belt = topAt(t, Q[3].x);
        float shield = tmin(a - 0.028f, tmin((t - b.cowl) * b.L - 0.05f, (b.roofF - t) * b.L - 0.015f)), back = tmin(a - 0.055f, tmin((t - b.roofR) * b.L - 0.030f, (b.deck - (b.mid ? 0.07f : 0.014f) - t) * b.L));
        float cz = lerpf(b.roofR, b.deck, b.mid ? 0.22f : 0.52f), dy = p.y - belt, side = tmin(tmin(-a - 0.022f, dy - 0.026f), tmin((t - b.cowl - 0.030f) * b.L, (cz - t) * b.L - dy * 0.55f)); side = tmin(side, fabsf((t - b.bp) * b.L - 0.10f * dy) - 0.030f);
        f[0] = tmax(tmax(shield, back), side); if (b.blackRoof || kit.aero >= 3) f[2] = tmax(f[2], tmin(a + 0.012f, 0.3f)); if (kit.police) f[4] = tmin(a + 0.05f, 0.3f); }

    void grid(int nu, int nv, const std::vector<vec3>& P, const std::vector<vec3>& N, const std::vector<float>& F, const std::vector<vec3>& FN, int mat) {   // and its mirror image. FN: one normal for each little cell, the same all over a face
        for (int s = 0; s < 2; s++) for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { int q[4] = { i * (nv + 1) + j, (i + 1) * (nv + 1) + j, (i + 1) * (nv + 1) + j + 1, i * (nv + 1) + j + 1 }; static const int o[6] = { 0, 1, 2, 0, 2, 3 }; vec3 a = P[q[0]], b2 = P[q[1]], c = P[q[2]], d = P[q[3]]; if (len(cross(c - a, d - b2)) < 1e-9f) continue;
            if (F[q[0] * 8 + 5] < -0.012f && F[q[1] * 8 + 5] < -0.012f && F[q[2] * 8 + 5] < -0.012f && F[q[3] * 8 + 5] < -0.012f) continue;   // wholly inside a wheel opening
            for (int k = 0; k < 6; k++) { int w = q[o[k]]; vec3 p = P[w], n = norm(FN[(size_t)i * nv + j] * 0.80f + N[w] * 0.20f); if (s) { p.x = -p.x; n.x = -n.x; } m.v.push_back(MB::mk(p, n, mat, &F[w * 8])); } } }
    void letters(const char* s, float zc, float yb, float size, int mat) {   // stroke lettering that follows the body side
        float u = size / 10; for (int sd = 0; sd < 2; sd++) { float wd = 0; for (const char* c = s; *c; c++) for (int g = 0; g < NGLYPH; g++) if (GLYPHS[g].c == *c) wd += (GLYPHS[g].w + 1.8f) * u; float x = -wd / 2;
            for (const char* c = s; *c; c++) for (int g = 0; g < NGLYPH; g++) if (GLYPHS[g].c == *c) { const char* q = GLYPHS[g].s; std::vector<Font::P2> pt; auto flush = [&](bool cl) { if (cl && pt.size()) pt.push_back(pt[0]); for (size_t i = 0; i + 1 < pt.size(); i++) { Font::P2 a = pt[i], e = pt[i + 1]; float dx = e.x - a.x, dy = e.y - a.y, l = len2d(dx, dy); dx /= l; dy /= l; a.x -= dx * 0.8f; a.y -= dy * 0.8f; e.x += dx * 0.8f; e.y += dy * 0.8f; int ns = 3; for (int k = 0; k < ns; k++) { auto at = [&](float r, float sgn) { float gx = lerpf(a.x, e.x, r) - dy * sgn * 0.85f, gy = lerpf(a.y, e.y, r) + dx * sgn * 0.85f; float along = x + (gx + gy * 0.2f) * u, z = zc + (sd ? -along : along), y = yb + gy * u; float t = 0.5f - z / b.L; vec3 r3 = V(sideX(t, y) + 0.008f, y, z); if (sd) r3.x = -r3.x; return r3; };
                    vec3 A = at(k / (float)ns, -1), B = at((k + 1) / (float)ns, -1), C = at((k + 1) / (float)ns, 1), D = at(k / (float)ns, 1); m.quadN(A, B, C, D, V(sd ? -1 : 1, 0.1f, 0), mat); } } pt.clear(); };
                bool cl = false; for (;; q++) { if (!*q || *q == ';') { flush(cl); cl = false; if (!*q) break; } else if (*q == ' ') continue; else if (*q == 'c') cl = true; else { auto hx = [](char k) { return k <= '9' ? k - '0' : k - 'A' + 10; }; Font::P2 a = { (float)hx(q[0]), (float)hx(q[1]) }; pt.push_back(a); q++; } }
                x += (GLYPHS[g].w + 1.8f) * u; } } }
    void lip(bool front, float xm, float y0, float y1, float back, float out, int mat) {   // a bar or blade that follows the nose or tail round
        const int N = 8; float s = front ? 1.0f : -1.0f, ym = (y0 + y1) * 0.5f; auto Z = [&](float x, float o) { return endZ(front, x, ym) + s * o; }; for (int i = 0; i < N; i++) { float a = lerpf(-xm, xm, i / (float)N), c = lerpf(-xm, xm, (i + 1) / (float)N); float za = Z(a, out), zc = Z(c, out), ya = Z(a, -back), yc = Z(c, -back); vec3 n = norm(V((za - zc) / (c - a) * s, 0, 1) * s); m.quadN(V(a, y0, za), V(c, y0, zc), V(c, y1, zc), V(a, y1, za), n, mat); m.quadN(V(a, y1, za), V(c, y1, zc), V(c, y1, yc), V(a, y1, ya), V(0, 1, 0), mat); m.quadN(V(a, y0, za), V(c, y0, zc), V(c, y0, yc), V(a, y0, ya), V(0, -1, 0), mat); }
        for (int e = -1; e <= 1; e += 2) { float x = xm * e; m.quadN(V(x, y0, Z(x, out)), V(x, y1, Z(x, out)), V(x, y1, Z(x, -back)), V(x, y0, Z(x, -back)), V((float)e, 0, 0), mat); } }
    void arch(int k) {   // the inside of a wheel opening, and the lip round its edge
        float zw = k ? b.zr : b.zf, r = k ? b.rr : b.rf, R = arR[k]; const int N = 15; vec3 pi[2], po[2], pl[2], pm[2]; for (int i = 0; i <= N; i++) { float a = lerpf(-0.34f, PI + 0.34f, i / (float)N), ca = cosf(a), sa = sinf(a); auto side = [&](float q) { float z = zw + ca * q, y = r + sa * q; return V(sideX(tz(z), y), y, z); }; vec3 e = side(R), g = side(R + 0.030f); pi[1] = V(inner, tmin(e.y, topAt(tz(e.z), inner) - 0.025f), e.z); po[1] = V(e.x + 0.013f, e.y, e.z); pl[1] = V(g.x + 0.013f, g.y, g.z); pm[1] = V(g.x - 0.004f, g.y, g.z); if (i) for (int s = 0; s < 2; s++) { auto M = [&](vec3 p) { return s ? V(-p.x, p.y, p.z) : p; }; m.quadN(M(pi[0]), M(pi[1]), M(po[1]), M(po[0]), M(V(0, -sa, -ca)), 10); m.quadN(M(pi[0]), M(pi[1]), M(V(inner, r, zw)), M(V(inner, r, zw)), M(V(1, 0, 0)), 10); int mt = sh.trim == 1 ? 4 : 8; m.quadN(M(po[0]), M(po[1]), M(pl[1]), M(pl[0]), M(V(1, sa * 0.15f, ca * 0.15f)), mt); m.quadN(M(pl[0]), M(pl[1]), M(pm[1]), M(pm[0]), M(V(0.2f, sa, ca)), mt); } pi[0] = pi[1]; po[0] = po[1]; pl[0] = pl[1]; pm[0] = pm[1]; } }

    const char* name = 0;   // written on the tail
    vec3 onGlass(float t, float x) const { float x1 = lowCab(t, 1).x; vec3 p = lowCab(t, fabsf(x) < x1 ? fabsf(x) / x1 : 1); if (x < 0) p.x = -p.x; else if (fabsf(x) < x1) p.x = x; if (x < 0 && fabsf(x) < x1) p.x = x; return p + V(0, .012f, .010f); }
    // wipers, aerial, badges, marker lamps, tow eyes
    void trimmings(bool traffic, int kind) {
        float ts = b.cowl + 0.012f, te = lerpf(b.cowl, b.roofF, 0.20f), xw = hw * b.gb * 0.80f; for (int i = 0; i < 2; i++) { float x0 = i ? .06f * xw : -.82f * xw, x1 = i ? .84f * xw : -.10f * xw; vec3 a = onGlass(ts, x0), c = onGlass(te, x1), d = onGlass(lerpf(ts, te, .45f), lerpf(x0, x1, .45f)); m.tube(a, d, .009f, .008f, 4, 4, false); vec3 dir = norm(c - d); m.tube(d - dir * .16f + V(0, .006f, 0), c, .006f, .005f, 4, 4, false); m.tube(a - V(0, .01f, 0), a + V(0, .014f, 0), .016f, .012f, 4, 6); }
        if (sh.trim == 2 || traffic) { if (kind != 5) { float t = b.cowl - 0.03f; vec3 a = V(-hw * .74f, topAt(t, hw * .74f) - .01f, zt(t)); m.tube(a, a + V(-.03f, .72f, -.20f), .005f, .003f, 3, 4, false); m.tube(a, a + V(0, .02f, 0), .016f, .012f, 4, 6); } }
        else { float t = b.roofR - 0.015f; if (!kit.police && !b.mid) m.box(V(0, roofY(t) + .022f, zt(t)), V(.016f, .032f, .075f), 4, -.12f, 0, .45f); }
        if (kit.police) for (int s = -1; s <= 1; s += 2) { float t = b.roofR - 0.01f; vec3 a = V(s * .28f, roofY(t) - .03f, zt(t)); m.tube(a, a + V(0, .42f, -.05f), .006f, .003f, 4, 4, false); }
        if (kind != 5 || !traffic) { float yf = b.hy + (b.head == 4 ? .075f : .030f), zf = endZ(true, 0, yf) + .003f; if (!kit.police) { m.tube(V(0, yf, zf - .02f), V(0, yf, zf + .006f), .036f, .032f, 3, 10); m.box(V(0, yf, zf + .007f), V(.018f, .006f, .002f), 4); } float yr = b.ty - .078f, zr = endZ(false, 0, yr) - .003f; m.tube(V(0, yr, zr + .02f), V(0, yr, zr - .006f), .030f, .027f, 3, 10); if (name) tailText(name, hw * b.planT * .56f, b.ty - (sh.tailBlack ? .185f : .150f), .044f); }
        for (int s = -1; s <= 1; s += 2) { float t = tz(b.zf + arR[0] + .10f), y = lerpf(botY(t), topY(t), .50f); if (t > .04f && !(traffic && kind == 5)) m.box(V(s * (sideX(t, y) + .002f), y, zt(t)), V(.006f, .014f, .045f), 11); }
        if (!traffic && sh.trim != 2) for (int s = -1; s <= 1; s += 2) { float t = tz(b.zr - arR[1] - .06f), y = botY(1) + .16f; (void)t; float x = s * hw * b.planT * .82f; m.box(V(x, y, endZ(false, x, y) - .004f), V(.055f, .012f, .006f), 11); } }
    void tailText(const char* s, float xc, float y, float size, int mat = 3, float room = .62f, float off = .010f) { surfText(s, xc, size, mat, room, [&](float X, float g) { float Y = y + g; return V(X, Y, endZ(false, X, Y) - off); }, V(0, .1f, -1)); }
    // seen from behind, so it reads the right way up from the camera that follows the car
    void roofText(const char* s, float z, float size) { surfText(s, 0, size, b.blackRoof || kit.aero >= 3 ? 12 : 4, 1, [&](float X, float g) { float Z = z + g, t = tz(Z); P2f Q[4]; cabSect(t, Q); float e = clampf(fabsf(X) / tmax(Q[1].x, .1f), 0, 1); return V(X, lerpf(Q[0].y, Q[1].y, e) + .012f, Z); }, V(0, 1, 0)); }
    template <class At> void surfText(const char* s, float xc, float size, int mat, float room, At on, vec3 nrm) {
        float k = size / 10, w = 0; for (const char* c = s; *c; c++) { bool f = false; for (int g = 0; g < NGLYPH; g++) if (GLYPHS[g].c == *c) { w += (GLYPHS[g].w + 1.8f) * k; f = true; } if (!f) w += 4 * k; } if (w > hw * room) { k *= hw * room / w; w = hw * room; } float x = xc - w / 2;
        for (const char* c = s; *c; c++) { const GlyphDef* gd = 0; for (int g = 0; g < NGLYPH; g++) if (GLYPHS[g].c == *c) gd = &GLYPHS[g]; if (!gd) { x += 4 * k; continue; } float P[24][2]; int np = 0; bool cl = false; auto hx = [](char q) { return (float)(q <= '9' ? q - '0' : q - 'A' + 10); };
            for (const char* q = gd->s;; q++) { if (!*q || *q == ';') { if (cl && np) { P[np][0] = P[0][0]; P[np][1] = P[0][1]; np++; } for (int i = 0; i + 1 < np; i++) { float ax = P[i][0], ay = P[i][1], bx = P[i + 1][0], by = P[i + 1][1], dx = bx - ax, dy = by - ay, l = len2d(dx, dy) / .8f; dx /= l; dy /= l; auto at = [&](float gx, float gy) { return on(x + gx * k, gy * k); }; m.quadN(at(ax - dx + dy, ay - dy - dx), at(bx + dx + dy, by + dy - dx), at(bx + dx - dy, by + dy + dx), at(ax - dx - dy, ay - dy + dx), nrm, mat); } np = 0; cl = false; if (!*q) break; } else if (*q == 'c') cl = true; else if (*q != ' ' && np < 22) { P[np][0] = hx(q[0]); P[np][1] = hx(q[1]); np++; q++; } }
            x += (gd->w + 1.8f) * k; } }

    static void tidy(std::vector<float>& a, float gap) { std::sort(a.begin(), a.end()); std::vector<float> o; for (float x : a) if (o.empty() || x - o.back() > gap) o.push_back(x); o.back() = a.back(); a.swap(o); }
    void build(const BodySpec& spec, const Shape& shape, const Kit& k, bool traffic, int trafficKind, bool fine = false) {
        b = spec; sh = shape; kit = k; hw = b.W / 2; wideF = kit.wide * 0.022f; m.v.clear(); setup();
        doorF = b.cowl + 0.030f; doorR = b.bp + 0.012f; float fw = 0.5f - (b.zf - b.rf - 0.09f) / b.L, rw = 0.5f - (b.zr + b.rr + 0.12f) / b.L; doorF = tmax(doorF, fw); doorR = tmin(doorR, rw);
        // where to put the vertices: evenly, plus on every crease and closely round the wheel openings
        const int LV = traffic ? 2 : fine ? 0 : 1; std::vector<float> S, U; int NU = LV == 2 ? 50 : LV ? 66 : 120;   // yours, everybody else's, traffic
        for (int i = 0; i <= NU; i++) S.push_back(i / (float)NU); if (sh.rnd < 0.6f) { const Crv* cs[4] = { &topC, &planC, &crC, &cutC }; for (const Crv* c : cs) for (int i = 1; i + 1 < c->n; i++) { float w = c->win(i); if (c->x[i] > 0.004f && c->x[i] < 0.996f) { S.push_back(c->x[i] - w); S.push_back(c->x[i]); S.push_back(c->x[i] + w); } } } S.push_back(tDrop); S.push_back(tDrop + 0.011f);
        for (int e = 0; e < 2; e++) { float st = LV == 2 ? 0.055f : LV ? 0.042f : 0.028f; for (float d = -arR[e] - 0.04f; d < arR[e] + 0.04f; d += st) S.push_back(tz((e ? b.zr : b.zf) + d)); } tidy(S, LV ? 0.0032f : 0.0013f); while (S.size() && S[0] < 0) S.erase(S.begin()); S[0] = 0; S.back() = 1;
        { std::vector<float> c; int nr = LV == 2 ? 11 : LV ? 16 : 26, nf = LV ? 3 : 5; for (int i = 0; i < nr; i++) c.push_back(2 - i / (float)nr); for (int i = 0; i < nf; i++) c.push_back(1 - i / (float)nf); std::vector<float> a; for (float x : c) a.push_back(-x); a.insert(a.end(), S.begin(), S.end()); for (int i = (int)c.size() - 1; i >= 0; i--) a.push_back(1 + c[i]); S.swap(a); }
        static const int ED[3][9] = { { 5, 2, 10, 3, 9, 7, 5, 2, 3 }, { 3, 1, 7, 2, 6, 4, 3, 1, 1 }, { 2, 1, 5, 2, 5, 4, 3, 1, 1 } }; for (int e = 0; e < 9; e++) for (int i = 0; i < ED[LV][e]; i++) U.push_back(e + i / (float)ED[LV][e]); U.push_back(9); if (hU < 0.3f) for (int e = 1; e < 9; e++) { U.push_back(e - hU); U.push_back(e + hU); if (!LV) { U.push_back(e - hU * 0.35f); U.push_back(e + hU * 0.35f); } } tidy(U, 0.008f); snap(S, CX); auto mids = [](const std::vector<float>& a, size_t i) { return (a[i] + a[i + 1]) * 0.5f; };
        std::vector<vec3> P, N, FN; std::vector<float> F; float f[8]; for (size_t i = 0; i + 1 < S.size(); i++) for (size_t j = 0; j + 1 < U.size(); j++) FN.push_back(lowN(mids(S, i), mids(U, j)));
        for (float s : S) for (float u : U) { vec3 p = low(s, u), n = bodyN(s, u); bodyFields(p, n, clampf(s, 0, 1), u, f); P.push_back(p); N.push_back(n); F.insert(F.end(), f, f + 8); } grid((int)S.size() - 1, (int)U.size() - 1, P, N, F, FN, 0);
        P.clear(); N.clear(); F.clear(); std::vector<float> C, W; int CU = LV ? 34 : 72; for (int i = 0; i <= CU; i++) C.push_back(lerpf(b.cowl, b.deck, i / (float)CU)); for (int i = 1; i < 4; i++) { float w = roofC.win(i); C.push_back(roofC.x[i] - w); C.push_back(roofC.x[i]); C.push_back(roofC.x[i] + w); } tidy(C, 0.0013f); int cd = LV ? 5 : 10; for (int i = 0; i <= cd * 3; i++) W.push_back(i / (float)cd); { float w = tmin(hU * 1.6f, 0.47f); W.push_back(2 - w); W.push_back(2 - w * 0.35f); W.push_back(2 + w * 0.35f); W.push_back(2 + w); } tidy(W, 0.008f); snap(C, CT); snap(W, { 0, 1, 2, 3 }); FN.clear(); for (size_t i = 0; i + 1 < C.size(); i++) for (size_t j = 0; j + 1 < W.size(); j++) FN.push_back(lowCabN(mids(C, i), mids(W, j)));
        for (float t : C) for (float u : W) { vec3 p = lowCab(t, u), n = cabinN(t, u); cabinFields(p, t, u, f); P.push_back(p); N.push_back(n); F.insert(F.end(), f, f + 8); } grid((int)C.size() - 1, (int)W.size() - 1, P, N, F, FN, 0);
        arch(0); arch(1);
        // mirrors, door handles, number plate, bumpers
        for (int s = -1; s <= 1; s += 2) { float t = b.cowl + 0.075f, y = topAt(t, hw * 0.8f) + 0.075f; vec3 q = cabin(t, 2.75f); vec3 c = V(s * (q.x + 0.16f), y + 0.02f, q.z + 0.02f); int mt = traffic ? 4 : 8; m.box(c, V(0.098f, 0.052f, 0.060f), mt, 0, 0, 0.62f); m.box(V(s * (q.x + 0.05f), y - 0.012f, q.z + 0.01f), V(0.075f, 0.010f, 0.030f), 4); m.box(c + V(0, 0, -0.0605f), V(0.080f, 0.040f, 0.003f), 7); float td = doorR - 0.034f, yh = lerpf(botY(td), topY(td), lerpf(sh.chF, sh.chR, td)) + 0.055f; if (!b.mid) m.box(V(s * (sideX(td, yh) + 0.006f), yh, zt(td)), V(0.010f, 0.012f, 0.070f), sh.trim == 2 ? 3 : 4); }
        if (!(traffic && trafficKind == 5)) { float y = b.ty - 0.17f; m.box(V(0, y, endZ(false, 0, y) - 0.006f), V(0.165f, 0.048f, 0.006f), 14); for (size_t i = m.v.size() - 36; i < m.v.size(); i++) { m.v[i].f[0] = MB::sn(m.v[i].x / 0.165f); m.v[i].f[1] = MB::sn((m.v[i].y - y) / 0.048f); } }
        if (sh.trim == 1) { float y = botY(0) + 0.17f, y2 = botY(1) + 0.18f; lip(true, hw * b.planN * 0.97f, y - 0.055f, y + 0.055f, 0.10f, 0.045f, 4); lip(false, hw * b.planT * 0.97f, y2 - 0.055f, y2 + 0.055f, 0.10f, 0.045f, 4); }
        if (sh.trim == 2) { float y = b.hy - 0.165f, y2 = b.ty - 0.30f; lip(true, hw * b.planN * 0.99f, y - 0.035f, y + 0.035f, 0.10f, 0.055f, 3); lip(false, hw * b.planT * 0.99f, y2 - 0.035f, y2 + 0.035f, 0.10f, 0.055f, 3); }
        for (int i = 0; i < sh.louvers; i++) { float t = lerpf(b.roofR + 0.035f, b.deck - 0.10f, i / tmax(1.0f, sh.louvers - 1.0f)); P2f Q[4]; cabSect(t, Q); float sl = (roofY(t + 0.02f) - roofY(t - 0.02f)) / (0.04f * b.L); m.box(V(0, roofY(t) + 0.022f, zt(t)), V(Q[2].x * 0.86f, 0.007f, 0.085f), 4, sl * 0.4f); }
        for (int i = 0; i < b.exhaust; i++) { float x = b.exhaust == 4 ? (i - 1.5f) * 0.13f : hw * (b.exhaust == 1 ? -0.45f : i ? 0.55f : -0.55f), y = botY(1) + 0.075f, z = endZ(false, x, y); m.tube(V(x, y, z + 0.18f), V(x, y, z - 0.035f), 0.048f, 0.048f, 3, 8, false); m.tube(V(x, y, z - 0.02f), V(x, y, z - 0.021f), 0.046f, 0.0f, 10, 8, false); }
        if (b.scoop) { float t = b.cowl * 0.60f, y = topY(t) + sh.dome; m.box(V(0, y + 0.024f, zt(t)), V(0.23f, 0.036f, 0.34f), 8, 0.03f, 0, 0.92f); m.box(V(0, y + 0.034f, zt(t) + 0.343f), V(0.19f, 0.020f, 0.004f), 10); }
        if (traffic && trafficKind == 3) { float z0 = zt(b.deck + 0.02f), z1 = zt(0.975f), y = topY(0.8f); m.box(V(0, y + 0.004f, (z0 + z1) / 2), V(hw * 0.76f, 0.008f, (z0 - z1) / 2), 10); }
        if (traffic && trafficKind == 5) { m.box(V(0, 1.98f, -1.15f), V(1.16f, 1.12f, 2.40f), 12); m.box(V(0, 0.78f, -1.15f), V(1.0f, 0.08f, 2.40f), 4); }
        if (!traffic) {
            float zt0 = -b.L / 2, yd = topY(0.965f), xs = hw * plan(0.96f); int sp = kit.spoiler;
            if (sp == 1) m.box(V(0, yd + 0.028f, zt0 + 0.12f), V(xs * 0.80f, 0.010f, 0.085f), 8, -0.25f);
            if (sp == 2) { m.box(V(0, yd + 0.055f, zt0 + 0.13f), V(xs * 0.84f, 0.014f, 0.16f), 8, -0.38f); m.box(V(0, yd + 0.03f, zt0 + 0.12f), V(xs * 0.80f, 0.035f, 0.08f), 4); }
            if (sp >= 3) { float h = sp == 3 ? 0.21f : 0.30f, c = sp == 3 ? 0.13f : 0.17f, zz = zt0 + 0.10f, sx = sp == 3 ? xs * 0.92f : xs * 0.98f; m.box(V(0, yd + h, zz), V(sx, 0.012f, c), sp == 3 ? 8 : 4, -0.16f); if (sp == 4) m.box(V(0, yd + h + 0.055f, zz - c - 0.03f), V(sx, 0.008f, 0.05f), 4, -0.5f); for (int s = -1; s <= 1; s += 2) { m.box(V(s * sx, yd + h - 0.02f, zz), V(0.008f, 0.075f, c + 0.02f), 4); m.box(V(s * xs * 0.5f, yd + h * 0.5f, zz + 0.02f), V(0.012f, h * 0.52f, 0.06f), 4, 0.15f); } }
            if (kit.aero >= 1) { lip(true, hw * b.planN * 0.98f, b.clr + 0.035f, b.clr + 0.052f, 0.20f, 0.075f, 4); for (int s = -1; s <= 1; s += 2) { m.box(V(s * (hw - 0.01f), b.clr + 0.03f, (b.zf + b.zr) / 2), V(0.05f, 0.012f, (b.zf - b.zr) / 2 - b.rf - 0.10f), 4); if (kit.aero >= 2) m.box(V(s * hw * b.planN * 0.97f, b.clr + 0.10f, endZ(true, hw * b.planN * 0.97f, 0.2f) - 0.05f), V(0.006f, 0.065f, 0.11f), 4, 0, -s * 0.25f); } }
            if (kit.aero >= 2) for (int i = -3; i <= 3; i++) m.box(V(i * hw * 0.20f, botY(1) - 0.015f, zt0 + 0.10f), V(0.007f, 0.070f, 0.17f), 4, -0.12f);
        }
        trimmings(traffic, trafficKind);
        if (kit.police) {
            float t = (b.roofF + b.roofP) / 2 + 0.02f, y = roofY(t); float w = hw * b.gb * (1 - b.tum) * 0.86f; m.box(V(0, y + 0.022f, zt(t)), V(w, 0.016f, 0.11f), 4); for (int i = 0; i < 6; i++) { float x = (i - 2.5f) / 3.0f * w; m.box(V(x, y + 0.062f, zt(t)), V(w / 6 * 0.93f, 0.028f, 0.10f), x < 0 ? 5 : 6); }
            float zn = endZ(true, 0, b.hy); m.box(V(0, b.hy - 0.03f, zn + 0.09f), V(0.34f, 0.022f, 0.022f), 4); m.box(V(0, b.hy - 0.22f, zn + 0.09f), V(0.34f, 0.022f, 0.022f), 4); for (int s = -1; s <= 1; s += 2) { m.box(V(s * 0.26f, b.hy - 0.13f, zn + 0.07f), V(0.024f, 0.17f, 0.030f), 4); m.box(V(s * 0.12f, b.hy - 0.03f, zn + 0.125f), V(0.075f, 0.020f, 0.010f), s < 0 ? 5 : 6); }
            float td = (doorF + doorR) / 2, yb = lerpf(botY(td), topY(td), 0.42f); letters("POLICE", zt(td), yb, 0.155f, 4);
            // a unit number big enough to read from the air on the roof, the same on the rear wings, and POLICE across the tail
            char un[4]; snprintf(un, sizeof un, "%02d", 5 + (int)(b.L * 100 + b.H * 1000 + b.W * 10) % 90); float tr = lerpf(b.roofP, b.roofR, 0.30f); roofText(un, zt(tr) - 0.17f, 0.36f); { float tq = tz(b.zr - b.rr - 0.30f); if (tq < 0.965f) letters(un, zt(tmin(tq, 0.95f)), lerpf(botY(tq), topY(tq), 0.55f), 0.15f, 12); }
            float yt = lerpf(b.ty + 0.05f, topY(0.995f), 0.42f) - 0.045f, ts = 0.105f; if (b.tail == 4) { yt = b.ty + 0.042f; ts = clampf((topY(0.995f) - yt) * 0.85f, 0.055f, 0.105f); } tailText("POLICE", 0, yt, ts, 12, 1.25f, 0.024f);
        }
    }
};

// a wheel of radius 1 and width 1, axle along x, the face you see at +x. Six rim designs, one with aero covers
static std::vector<CarVtx> buildWheel(int style) {
    MB m; const int N = 18; float pr[9][2] = { { -.50f, .62f }, { -.50f, .90f }, { -.44f, .97f }, { -.30f, 1.0f }, { .30f, 1.0f }, { .44f, .97f }, { .50f, .90f }, { .50f, .74f }, { .44f, .70f } };
    auto lathe = [&](const float (*p)[2], int n, int mat) { for (int k = 0; k + 1 < n; k++) for (int i = 0; i < N; i++) { float a = i * 2 * PI / N, b = (i + 1) * 2 * PI / N; float nx = -(p[k + 1][1] - p[k][1]), nr = p[k + 1][0] - p[k][0]; auto P = [&](int j, float t) { return V(p[j][0], cosf(t) * p[j][1], sinf(t) * p[j][1]); }; auto Q = [&](float t) { return V(nx, cosf(t) * nr, sinf(t) * nr); }; vec3 a0 = P(k, a), a1 = P(k + 1, a), b0 = P(k, b), b1 = P(k + 1, b); vec3 pp[6] = { a0, a1, b1, a0, b1, b0 }; float tt[6] = { a, a, b, a, b, b }; for (int q = 0; q < 6; q++) m.v.push_back(MB::mk(pp[q], Q(tt[q]), mat)); } };
    lathe(pr, 9, 1); float lip[4][2] = { { .44f, .72f }, { .47f, .70f }, { .45f, .66f }, { .28f, .64f } }; lathe(lip, 4, 2); float bar[2][2] = { { .28f, .64f }, { -.40f, .62f } }; lathe(bar, 2, 10); float disc[2][2] = { { -.05f, .50f }, { -.05f, .10f } }; lathe(disc, 2, 9); float back[2][2] = { { -.40f, .62f }, { -.40f, .0f } }; lathe(back, 2, 10);
    auto spoke = [&](float a, float w0, float w1, float x0, float x1, float twist, int mat) { auto R = [&](float r, float s, float x) { float t = a + twist * r; return V(x, cosf(t) * r - sinf(t) * s, sinf(t) * r + cosf(t) * s); }; vec3 i0 = R(.10f, -w0, x0), i1 = R(.10f, w0, x0), o0 = R(.665f, -w1, x1), o1 = R(.665f, w1, x1); vec3 mi0 = R(.38f, -(w0 + w1) * .5f, (x0 + x1) * .5f - .03f), mi1 = R(.38f, (w0 + w1) * .5f, (x0 + x1) * .5f - .03f); vec3 d = V(-.10f, 0, 0);
        m.quadN(i0, i1, mi1, mi0, V(1, 0, 0), mat); m.quadN(mi0, mi1, o1, o0, V(1, 0, 0), mat); m.quad(i0, mi0, mi0 + d, i0 + d, mat); m.quad(mi0, o0, o0 + d, mi0 + d, mat); m.quad(i1, i1 + d, mi1 + d, mi1, mat); m.quad(mi1, mi1 + d, o1 + d, o1, mat); };
    int n = 5; switch (style) {
    case 0: n = 8; for (int i = 0; i < n; i++) spoke(i * 2 * PI / n, .055f, .075f, .30f, .36f, 0, 2); break;
    case 1: for (int i = 0; i < 5; i++) spoke(i * 2 * PI / 5, .10f, .15f, .32f, .40f, 0, 2); break;
    case 2: for (int i = 0; i < 5; i++) { spoke(i * 2 * PI / 5, .11f, .10f, .30f, .40f, 0, 2); spoke(i * 2 * PI / 5 + .16f, .02f, .06f, .29f, .40f, 0, 2); spoke(i * 2 * PI / 5 - .16f, .02f, .06f, .29f, .40f, 0, 2); } break;
    case 3: for (int i = 0; i < 6; i++) { spoke(i * 2 * PI / 6 + .10f, .030f, .032f, .26f, .40f, 0.12f, 2); spoke(i * 2 * PI / 6 - .10f, .030f, .032f, .26f, .40f, -0.12f, 2); } break;
    case 4: for (int i = 0; i < 10; i++) spoke(i * 2 * PI / 10, .028f, .034f, .22f, .42f, 0, 2); break;
    case 5: for (int i = 0; i < 5; i++) { spoke(i * 2 * PI / 5 + .24f, .035f, .040f, .22f, .43f, -0.42f, 2); spoke(i * 2 * PI / 5 - .24f, .035f, .040f, .22f, .43f, 0.42f, 2); } break;
    default: for (int i = 0; i < 7; i++) { spoke(i * 2 * PI / 7, .045f, .20f, .30f, .41f, 0.55f, 2); spoke(i * 2 * PI / 7 + .30f, .020f, .035f, .29f, .425f, 0.55f, 4); } break; }
    m.tube(V(.20f, 0, 0), V(.33f, 0, 0), .12f, .10f, 2, 8); m.tube(V(.33f, 0, 0), V(.345f, 0, 0), .055f, .05f, 4, 6); return m.v;
}
static std::vector<CarVtx> buildCaliper() { MB m; m.box(V(0.02f, 0.10f, -0.42f), V(0.13f, 0.20f, 0.075f), 11, 0.2f); return m.v; }

// the police helicopter: body and rotor
static std::vector<CarVtx> buildHeli() { MB m; m.ell(V(0, 1.4f, 0.6f), V(0.95f, 1.0f, 1.9f), 0, 12, 7); m.ell(V(0, 1.62f, 1.35f), V(0.80f, 0.74f, 1.30f), 7, 10, 7); m.tube(V(0, 1.8f, -0.8f), V(0, 2.05f, -5.0f), 0.42f, 0.13f, 8, 7); m.box(V(0, 2.55f, -5.0f), V(0.05f, 0.75f, 0.32f), 8, 0.25f); m.box(V(0, 2.0f, -4.5f), V(0.85f, 0.04f, 0.20f), 8); m.tube(V(0, 2.3f, 0.4f), V(0, 2.85f, 0.4f), 0.16f, 0.09f, 4, 10); m.box(V(0, 2.28f, -0.1f), V(0.42f, 0.22f, 0.9f), 8);
    for (int s = -1; s <= 1; s += 2) { m.tube(V(s * 0.95f, 0.05f, 2.0f), V(s * 0.95f, 0.05f, -1.2f), 0.05f, 0.05f, 4, 8); m.tube(V(s * 0.95f, 0.05f, 1.3f), V(s * 0.45f, 0.75f, 1.0f), 0.04f, 0.04f, 4, 6); m.tube(V(s * 0.95f, 0.05f, -0.4f), V(s * 0.45f, 0.75f, -0.2f), 0.04f, 0.04f, 4, 6); m.box(V(s * 0.35f, 0.42f, 1.2f), V(0.10f, 0.06f, 0.10f), s < 0 ? 5 : 6); }
    for (auto& v : m.v) if (v.m == 0) v.m = 8; return m.v; }
static std::vector<CarVtx> buildRotor() { MB m; for (int i = 0; i < 4; i++) { float a = i * PI / 2; m.box(V(sinf(a) * 2.5f, 0, cosf(a) * 2.5f), V(0.13f, 0.018f, 2.4f), 4, 0, a); } return m.v; }
// the loose things on the hard shoulder, in the order of ToyKind. Origin on the ground
static std::vector<CarVtx> buildToy(int k) {
    MB m; switch (k) {
    case 0: m.box(V(0, .025f, 0), V(.21f, .025f, .21f), 4); m.tube(V(0, .05f, 0), V(0, .30f, 0), .155f, .107f, 11, 10, false); m.tube(V(0, .30f, 0), V(0, .46f, 0), .109f, .078f, 12, 10, false); m.tube(V(0, .46f, 0), V(0, .72f, 0), .076f, .028f, 11, 10); break;
    case 1: for (int i = 0; i < 5; i++) m.tube(V(0, .06f + i * .19f, 0), V(0, .06f + (i + 1) * .19f, 0), .29f, .29f, i & 1 ? 12 : 11, 12, i == 4); m.tube(V(0, 0, 0), V(0, .08f, 0), .37f, .35f, 4, 12); m.tube(V(0, .52f, 0), V(0, .56f, 0), .31f, .31f, 4, 12); m.box(V(0, 1.10f, 0), V(.10f, .09f, .04f), 4); m.box(V(0, 1.10f, 0), V(.075f, .065f, .05f), 11); break;
    case 2: m.tube(V(0, 0, 0), V(0, .82f, 0), .25f, .31f, 8, 12); for (int i = 0; i < 3; i++) m.tube(V(0, .12f + i * .27f, 0), V(0, .16f + i * .27f, 0), .285f + i * .018f, .290f + i * .018f, 3, 12); m.tube(V(0, .82f, 0), V(0, .90f, 0), .34f, .30f, 4, 12); m.ell(V(0, .90f, 0), V(.28f, .12f, .28f), 4, 10, 6); break;
    case 3: for (int i = 0; i < 4; i++) { float x = i == 3 ? .05f : 0, y = .11f + i * .205f; m.tube(V(x, y - .095f, 0), V(x, y - .05f, 0), .30f, .335f, 4, 14); m.tube(V(x, y - .05f, 0), V(x, y + .05f, 0), .335f, .335f, 4, 14, false); m.tube(V(x, y + .05f, 0), V(x, y + .095f, 0), .335f, .30f, 4, 14); m.tube(V(x, y + .096f, 0), V(x, y + .097f, 0), .19f, .01f, 10, 12, false); } break;
    case 4: m.box(V(0, .36f, 0), V(.33f, .33f, .33f), 8); for (int a = -1; a <= 1; a += 2) for (int c = -1; c <= 1; c += 2) { m.box(V(a * .33f, .36f, c * .33f), V(.045f, .365f, .045f), 8); m.box(V(0, .36f + a * .33f, c * .345f), V(.33f, .045f, .03f), 8); m.box(V(c * .345f, .36f + a * .33f, 0), V(.03f, .045f, .33f), 8); } for (int c = -1; c <= 1; c += 2) for (int q = -1; q <= 1; q++) m.box(V(q * .20f, .36f, c * .333f), V(.006f, .30f, .003f), 10); break;
    default: { u32 s = 91; for (int i = 0; i < 46; i++) { auto P = [&]() { float a = rnd01(s) * 2 * PI, z = rnd01(s) * 2 - 1, q = sqrtf(1 - z * z), d = rndr(s, .75f, 1.0f); return V(cosf(a) * q, z, sinf(a) * q) * d; }; vec3 a = P(), b = P(); b = norm(mix(a, b, .55f)) * rndr(s, .7f, 1.05f); m.tube(a, b, .022f, .012f, 8, 3, false); if (i % 3 == 0) m.tube(a, a * .1f, .025f, .02f, 8, 3, false); } break; } }
    return m.v; }

// what comes off in a crash, each about its own middle: a bumper, a door, a hood folded in the middle, a torn strip of bodywork
enum { NDEBRIS = 4 };
static std::vector<CarVtx> buildDebris(int k) {
    MB m; auto sheet = [&](vec3 a, vec3 b, vec3 c, vec3 d, float t) { vec3 n = norm(cross(b - a, d - a)) * t; m.quad(a, b, c, d, 8); m.quad(a - n, d - n, c - n, b - n, 4); m.quad(a, a - n, b - n, b, 4); m.quad(b, b - n, c - n, c, 4); m.quad(c, c - n, d - n, d, 4); m.quad(d, d - n, a - n, a, 4); };
    if (k == 0) { sheet(V(-.82f, -.10f, .16f), V(-.45f, -.12f, 0), V(-.45f, .13f, -.02f), V(-.84f, .12f, .14f), .03f); sheet(V(-.45f, -.12f, 0), V(.38f, -.10f, -.05f), V(.40f, .14f, -.03f), V(-.45f, .13f, -.02f), .03f); sheet(V(.38f, -.10f, -.05f), V(.80f, -.02f, .20f), V(.78f, .15f, .17f), V(.40f, .14f, -.03f), .03f); m.box(V(-.05f, -.05f, -.07f), V(.30f, .045f, .012f), 10); }
    else if (k == 1) { sheet(V(-.52f, 0, -.26f), V(.50f, .04f, -.28f), V(.52f, 0, .10f), V(-.50f, .05f, .12f), .035f); sheet(V(-.50f, .05f, .12f), V(.52f, 0, .10f), V(.44f, -.05f, .30f), V(-.46f, -.03f, .32f), .035f); for (int s = -1; s <= 1; s += 2) m.box(V(s * .42f, -.05f, .46f), V(.022f, .02f, .17f), 4); m.box(V(0, -.06f, .63f), V(.42f, .02f, .02f), 4); m.box(V(.30f, .05f, -.02f), V(.07f, .012f, .012f), 4); }
    else if (k == 2) { sheet(V(-.62f, 0, -.48f), V(.60f, -.02f, -.46f), V(.63f, .20f, .02f), V(-.60f, .26f, .04f), .02f); sheet(V(-.60f, .26f, .04f), V(.63f, .20f, .02f), V(.58f, .02f, .50f), V(-.61f, .06f, .46f), .02f); }
    else sheet(V(-.24f, 0, -.09f), V(.20f, .05f, -.12f), V(.26f, .0f, .08f), V(-.16f, .07f, .11f), .015f);
    return m.v; }

// a spike strip across one lane, and a roadblock barrier
static std::vector<CarVtx> buildSpikes() { MB m; m.box(V(0, 0.03f, 0), V(3.0f, 0.025f, 0.20f), 4); for (int i = -14; i <= 14; i++) for (int j = -1; j <= 1; j++) { vec3 c = V(i * 0.205f + j * 0.05f, 0.05f, j * 0.12f); m.tube(c, c + V(0, 0.13f, 0), 0.026f, 0.0f, 3, 4, false); } for (int s = -1; s <= 1; s += 2) m.box(V(s * 2.9f, 0.07f, 0), V(0.12f, 0.05f, 0.22f), 5); return m.v; }
// red and white plastic blocks hooked together, a lamp at each end
static std::vector<CarVtx> buildBarrier() { MB m; for (int i = 0; i < 3; i++) { float x = (i - 1) * 1.02f; int c = i == 1 ? 12 : 8; m.box(V(x, 0.13f, 0), V(0.49f, 0.13f, 0.30f), c); m.box(V(x, 0.40f, 0), V(0.49f, 0.15f, 0.19f), c); m.box(V(x, 0.74f, 0), V(0.49f, 0.20f, 0.12f), c); m.box(V(x, 0.70f, 0), V(0.30f, 0.07f, 0.125f), 20 - c); } for (int s = -1; s <= 1; s += 2) { m.box(V(s * 1.30f, 0.97f, 0), V(0.03f, 0.05f, 0.03f), 4); m.box(V(s * 1.30f, 1.07f, 0), V(0.08f, 0.08f, 0.06f), s < 0 ? 5 : 6); } return m.v; }
