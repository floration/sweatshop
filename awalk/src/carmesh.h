// carmesh.h - lofts a car body out of a BodySpec. The lower shell and the cabin are swept superellipse sections; windows,
// lamps, grilles, door lines and liveries are not geometry but signed-distance fields stored per vertex, which the pixel
// shader cuts out with clean edges.
#pragma once
#include "cars.h"
#include "ui.h"

struct Kit { int spoiler, aero, wide; bool police, stripe; Kit() : spoiler(0), aero(0), wide(0), police(false), stripe(false) {} };   // what the garage bolts on

struct MB {   // car mesh builder
    std::vector<CarVtx> v;
    static i8 s8(float x) { return (i8)clampf(x * 127, -127, 127); }
    static CarVtx mk(vec3 p, vec3 n, int m, const float* f = 0) { CarVtx c; c.x = p.x; c.y = p.y; c.z = p.z; n = norm(n); c.nx = s8(n.x); c.ny = s8(n.y); c.nz = s8(n.z); c.m = (i8)m; for (int i = 0; i < 8; i++) c.f[i] = (short)(clampf(f ? f[i] : -1.0f, -1, 1) * 32767); return c; }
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

static float pchip(const float (*p)[2], int n, float t) {   // monotone cubic through n points
    if (t <= p[0][0]) return p[0][1]; if (t >= p[n - 1][0]) return p[n - 1][1]; int i = 0; while (i < n - 2 && t > p[i + 1][0]) i++;
    auto sec = [&](int k) { return (p[k + 1][1] - p[k][1]) / (p[k + 1][0] - p[k][0]); }; auto slope = [&](int k) { if (k == 0) return sec(0); if (k == n - 1) return sec(n - 2); float a = sec(k - 1), b = sec(k); return a * b <= 0 ? 0.0f : 2 * a * b / (a + b); };
    float h = p[i + 1][0] - p[i][0], x = (t - p[i][0]) / h, a = slope(i) * h, b = slope(i + 1) * h, x2 = x * x, x3 = x2 * x; return (2 * x3 - 3 * x2 + 1) * p[i][1] + (x3 - 2 * x2 + x) * a + (-2 * x3 + 3 * x2) * p[i + 1][1] + (x3 - x2) * b;
}
static float sdPoly(float px, float py, const float (*p)[2], int n) {   // positive inside
    float d = 1e9f; bool in = false; for (int i = 0, j = n - 1; i < n; j = i++) { d = tmin(d, Font::segd(px, py, p[i][0], p[i][1], p[j][0], p[j][1])); if ((p[i][1] > py) != (p[j][1] > py) && px < (p[j][0] - p[i][0]) * (py - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]) in = !in; } return in ? d : -d;
}
static float sdBox(float x, float y, float cx, float cy, float hx, float hy) { return tmin(hx - fabsf(x - cx), hy - fabsf(y - cy)); }

struct BodyBuilder {
    BodySpec b; Kit kit; float hw, wideF; MB m;
    float zt(float t) const { return b.L * (0.5f - t); }
    float topY(float t) const { return pchip(b.top, 6, t); }
    float botY(float t) const { return b.clr + 0.05f * powf(clampf(1 - t / 0.10f, 0, 1), 2) + 0.15f * powf(clampf((t - 0.86f) / 0.14f, 0, 1), 1.5f); }
    float plan(float t) const {
        float k = 1; float a = clampf(1 - t / b.planNL, 0, 1); k -= (1 - b.planN) * powf(a, 1.7f); a = clampf((t - 1 + b.planTL) / b.planTL, 0, 1); k -= (1 - b.planT) * powf(a, 1.7f);
        a = clampf(1 - t / 0.030f, 0, 1); k -= 0.13f * a * a; a = clampf(1 - (1 - t) / 0.022f, 0, 1); k -= 0.09f * a * a; return k; }
    vec3 lower(float t, float th) const {
        float z = zt(t), w = hw * plan(t), yt = topY(t), yb = botY(t), ym = lerpf(yb, yt, 0.50f), c = tmax(cosf(th), 0.0f), s = sinf(th), e = 2 / b.n; float x = w * powf(c, e);
        float ea = clampf(1 - t / 0.03f, 0, 1); yt -= 0.05f * ea * ea; ea = clampf(1 - (1 - t) / 0.022f, 0, 1); yt -= 0.03f * ea * ea;
        float y = s > 0 ? ym + (yt - ym) * powf(s, e) : ym - (ym - yb) * powf(-s, 2 / 3.6f);
        float up = clampf((y - ym) / (yt - ym), 0, 1); x *= 1 - 0.055f * up * up; x *= 1 - 0.045f * clampf((ym - y) / (ym - yb), 0, 1);
        float gf = expf(-powf((z - b.zf) / 0.46f, 2)), gr = expf(-powf((z - b.zr) / 0.50f, 2)); float xr = w > 0 ? x / w : 0; float sh = expf(-powf((xr - 0.76f) / 0.19f, 2)) * (s > 0 ? 1 : 0); y += (b.fb * gf + b.rb * gr) * sh;
        float side = smooth(0.70f, 0.98f, xr); x += (b.flare + wideF) * (gf + gr) * side; float wy = fabsf(y - lerpf(yb, yt, 0.36f)); x -= 0.030f * side * expf(-wy * wy * 90) * smooth(0.0f, 0.35f, 1 - gf - gr) * smooth(0.05f, 0.2f, t) * smooth(0.98f, 0.85f, t);
        z += b.lean * (y - ym) * -1.4f * clampf(1 - t / 0.16f, 0, 1);
        return V(x, y, z); }
    float archTh(float t) const {   // the lowest section angle that clears the wheel arch at this station
        float z = zt(t), need = -1; for (int k = 0; k < 2; k++) { float zw = k ? b.zr : b.zf, r = (k ? b.rr : b.rf), R = r + 0.055f, d = z - zw; if (fabsf(d) < R) need = tmax(need, r + sqrtf(R * R - d * d)); }
        if (need < 0) return -PI / 2; float lo = -PI / 2, hi = PI / 2; for (int i = 0; i < 18; i++) { float md = (lo + hi) / 2; if (lower(t, md).y < need) lo = md; else hi = md; } return hi; }
    vec3 lowerN(float t, float th) const { float e = 0.004f, a = 0.02f; float t0 = clampf(t - e, 0, 1), t1 = clampf(t + e, 0, 1), h0 = tmax(th - a, -PI / 2), h1 = tmin(th + a, PI / 2); vec3 n = cross(lower(t, h1) - lower(t, h0), lower(t1, th) - lower(t0, th)); if (len(n) < 1e-9f) return V(0, th > 0 ? 1 : -1, 0); n = norm(n); vec3 p = lower(t, th); vec3 o = V(p.x, p.y - lerpf(botY(t), topY(t), 0.5f), 0); return dot(n, o) < 0 ? -n : n; }
    float sideX(float t, float y) const { float lo = -PI / 2, hi = PI / 2; for (int i = 0; i < 18; i++) { float md = (lo + hi) / 2; if (lower(t, md).y < y) lo = md; else hi = md; } return lower(t, lo).x; }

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
    void lowerFields(vec3 p, vec3 n, float t, float* f) const {
        for (int i = 0; i < 8; i++) f[i] = -1; float ax = fabsf(p.x) / hw, core;
        if (t < 0.2f) { float lim = ((b.head == 6 || b.head == 0 ? 0.13f : 0.155f) - t) * b.L; f[1] = tmin(headSd(ax, p.y, core), lim); f[6] = tmin(core, lim); f[2] = tmin(grilleSd(ax, p.y), (0.045f - t) * b.L); }
        if (t > 0.9f) { float lim = (t - 0.955f) * b.L; f[1] = tmin(tailSd(ax, p.y, core), lim); f[6] = tmin(core, lim); float yb = botY(0.99f); f[2] = tmax(tmin(tmin(yb + 0.13f - p.y, 0.80f * hw - fabsf(p.x)), (t - 0.93f) * b.L), tmin(sdBox(p.x, p.y, 0, b.ty - 0.17f, 0.25f, 0.055f), lim)); }
        float side = smooth(0.35f, 0.75f, fabsf(n.x)); float ytop = topY(t), ybot = botY(t);
        f[2] = tmax(f[2], tmin(ybot + 0.055f - p.y, 0.5f));                                                      // black sills
        float zA = zt(doorF), zB = zt(doorR); if (side > 0.01f || p.y > ytop - 0.12f) { float pd[4][2] = { { zA, ybot + 0.09f }, { zA + 0.03f, ytop + 0.05f }, { zB + 0.02f, ytop + 0.05f }, { zB, ybot + 0.09f } }; float d = sdPoly(p.z, p.y, pd, 4); f[3] = fabsf(p.x) > hw * 0.55f ? d : -1; }
        if (b.vents) { float zv = b.mid ? zB - 0.03f : zA + 0.10f; float h0 = ybot + 0.17f, h1 = ytop - (b.mid ? 0.05f : 0.20f); float pv[4][2] = { { zv, h0 }, { zv - 0.04f, h1 }, { zv - (b.mid ? 0.34f : 0.15f), h1 - 0.02f }, { zv - (b.mid ? 0.22f : 0.15f), h0 + 0.05f } }; if (fabsf(p.x) > hw * 0.6f) f[2] = tmax(f[2], tmin(sdPoly(p.z, p.y, pv, 4), 0.2f)); }
        if (p.y > ytop - 0.2f && t < b.cowl + 0.03f && t > 0.03f) { float hx = 0.70f * hw * plan(t); f[7] = tmin(hx - fabsf(p.x), tmin((t - 0.055f) * b.L, (b.cowl - 0.012f - t) * b.L)); if (kit.aero >= 2 || b.grille == 3) f[2] = tmax(f[2], tmin(sdBox(fabsf(p.x), p.z, 0.36f * hw, zt(b.cowl * 0.62f), 0.13f * hw, 0.16f), n.y - 0.5f)); }
        if (p.y > ytop - 0.2f && t > b.deck && t < 0.97f && !b.mid) f[7] = tmin(0.72f * hw - fabsf(p.x), tmin((t - b.deck - 0.01f) * b.L, (0.975f - t) * b.L));
        f[5] = kit.stripe ? 0.10f - fabsf(fabsf(p.x) - 0.17f) : -1;
        if (kit.police) f[4] = tmin(tmin(zt(doorF - 0.035f) - p.z, p.z - zt(doorR + 0.05f)), tmin(fabsf(p.x) - hw * 0.5f, 0.3f));
    }
    // ---- cabin
    float roofPts[5][2]; float roofY(float t) const { return pchip(roofPts, 5, t); }
    vec3 cabin(float t, float th) const {
        float y0 = topY(t) - 0.035f, h = tmax(roofY(t) - y0, 0.0f), wb = hw * plan(t) * b.gb * (1 - 0.10f * smooth(b.roofR, b.deck, t)), c = tmax(cosf(th), 0.0f), s = tmax(sinf(th), 0.0f), e = 2 / b.ng; float yy = powf(s, e) * h, x = wb * powf(c, e); x *= 1 - b.tum * yy / (b.H - y0);
        float z = zt(t), xr = x / wb; z -= 0.17f * xr * xr * smooth(b.roofF + 0.06f, b.cowl, t); z += 0.10f * xr * xr * smooth(b.roofR - 0.04f, b.deck, t); return V(x, y0 + yy, z); }
    vec3 cabinN(float t, float th) const { float e = 0.004f, a = 0.03f, t0 = clampf(t - e, b.cowl, b.deck), t1 = clampf(t + e, b.cowl, b.deck), h0 = tmax(th - a, 0.0f), h1 = tmin(th + a, PI / 2); vec3 n = cross(cabin(t, h1) - cabin(t, h0), cabin(t1, th) - cabin(t0, th)); if (len(n) < 1e-10f) return V(0, 1, 0); n = norm(n); return n.y * 0.6f + n.x < 0 ? -n : n; }
    void cabinFields(vec3 p, float t, float th, float* f) const {
        for (int i = 0; i < 8; i++) f[i] = -1; float y0 = topY(t) - 0.035f, h = roofY(t) - y0, hg = tmax(h, 0.05f); float d = th * 180 / PI;
        float shield = tmin((d - 57) / 57 * hg, tmin((t - b.cowl) * b.L * 1.2f - 0.015f, (b.roofF - 0.012f - t) * b.L * 1.2f)); shield = tmin(shield, 0.0f + (d - 57) * 0.012f);
        float back = tmin((d - 57) * 0.012f, tmin((t - b.roofR - 0.015f) * b.L, (b.deck - (b.mid ? 0.06f : 0.012f) - t) * b.L));
        float cz = lerpf(b.roofR, b.deck, b.mid ? 0.20f : 0.50f); float sl = (p.y - y0) * 0.55f; float side = tmin(tmin((47 - d) * 0.014f, p.y - topY(t) - 0.030f), tmin((t - b.cowl - 0.045f) * b.L, (cz - t) * b.L - sl)); float bp = fabsf((t - b.bp) * b.L - 0.10f * (p.y - y0)) - 0.030f; side = tmin(side, bp);
        f[0] = tmax(tmax(shield, back), side); f[3] = -1;
        if (b.blackRoof || kit.aero >= 3) f[2] = tmax(f[2], tmin((d - 45) * 0.012f, 0.3f)); if (kit.police) f[4] = tmin((d - 40) * 0.012f, 0.3f); f[5] = kit.stripe ? 0.10f - fabsf(fabsf(p.x) - 0.17f) : -1; }

    void grid(int nu, int nv, const std::vector<vec3>& P, const std::vector<vec3>& N, const std::vector<float>& F, int mat) {   // and its mirror image
        for (int s = 0; s < 2; s++) for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { int q[4] = { i * (nv + 1) + j, (i + 1) * (nv + 1) + j, (i + 1) * (nv + 1) + j + 1, i * (nv + 1) + j + 1 }; static const int o[6] = { 0, 1, 2, 0, 2, 3 }; vec3 a = P[q[0]], b2 = P[q[1]], c = P[q[2]], d = P[q[3]]; if (len(cross(c - a, d - b2)) < 1e-9f) continue;
            for (int k = 0; k < 6; k++) { int w = q[o[k]]; vec3 p = P[w], n = N[w]; if (s) { p.x = -p.x; n.x = -n.x; } m.v.push_back(MB::mk(p, n, mat, &F[w * 8])); } } }
    void letters(const char* s, float zc, float yb, float size, int mat) {   // stroke lettering that follows the body side
        float u = size / 10; for (int sd = 0; sd < 2; sd++) { float wd = 0; for (const char* c = s; *c; c++) for (int g = 0; g < NGLYPH; g++) if (GLYPHS[g].c == *c) wd += (GLYPHS[g].w + 1.8f) * u; float x = -wd / 2;
            for (const char* c = s; *c; c++) for (int g = 0; g < NGLYPH; g++) if (GLYPHS[g].c == *c) { const char* q = GLYPHS[g].s; std::vector<Font::P2> pt; auto flush = [&](bool cl) { if (cl && pt.size()) pt.push_back(pt[0]); for (size_t i = 0; i + 1 < pt.size(); i++) { Font::P2 a = pt[i], e = pt[i + 1]; float dx = e.x - a.x, dy = e.y - a.y, l = len2d(dx, dy); dx /= l; dy /= l; a.x -= dx * 0.8f; a.y -= dy * 0.8f; e.x += dx * 0.8f; e.y += dy * 0.8f; int ns = 3; for (int k = 0; k < ns; k++) { auto at = [&](float r, float sgn) { float gx = lerpf(a.x, e.x, r) - dy * sgn * 0.85f, gy = lerpf(a.y, e.y, r) + dx * sgn * 0.85f; float along = x + (gx + gy * 0.2f) * u, z = zc + (sd ? -along : along), y = yb + gy * u; float t = 0.5f - z / b.L; vec3 r3 = V(sideX(t, y) + 0.006f, y, z); if (sd) r3.x = -r3.x; return r3; };
                    vec3 A = at(k / (float)ns, -1), B = at((k + 1) / (float)ns, -1), C = at((k + 1) / (float)ns, 1), D = at(k / (float)ns, 1); m.quadN(A, B, C, D, V(sd ? -1 : 1, 0.1f, 0), mat); } } pt.clear(); };
                bool cl = false; for (;; q++) { if (!*q || *q == ';') { flush(cl); cl = false; if (!*q) break; } else if (*q == ' ') continue; else if (*q == 'c') cl = true; else { auto hx = [](char k) { return k <= '9' ? k - '0' : k - 'A' + 10; }; Font::P2 a = { (float)hx(q[0]), (float)hx(q[1]) }; pt.push_back(a); q++; } }
                x += (GLYPHS[g].w + 1.8f) * u; } } }

    void build(const BodySpec& spec, const Kit& k, bool traffic, int trafficKind) {
        b = spec; kit = k; hw = b.W / 2; wideF = kit.wide * 0.022f; m.v.clear(); float rp[5][2] = { { b.cowl, topY(b.cowl) - 0.035f }, { b.roofF, b.H - 0.035f }, { b.roofP, b.H }, { b.roofR, b.roofRy }, { b.deck, topY(b.deck) - 0.035f } }; memcpy(roofPts, rp, sizeof rp);
        doorF = b.cowl + 0.030f; doorR = b.bp + 0.012f; float fw = 0.5f - (b.zf - b.rf - 0.09f) / b.L, rw = 0.5f - (b.zr + b.rr + 0.09f) / b.L; doorF = tmax(doorF, fw); doorR = tmin(doorR, rw);
        const int NU = traffic ? 90 : 150, NV = traffic ? 26 : 44; std::vector<vec3> P, N; std::vector<float> F; float f[8];
        std::vector<float> T(NU + 1); for (int i = 0; i <= NU; i++) { float u = i / (float)NU; T[i] = u - 0.72f * sinf(2 * PI * u) / (2 * PI); }
        for (int i = 0; i <= NU; i++) { float t = T[i], ar = archTh(t); for (int j = 0; j <= NV; j++) { float th = PI / 2 - PI * j / NV; th = tmax(th, ar); vec3 p = lower(t, th), n = lowerN(t, th); lowerFields(p, n, t, f); P.push_back(p); N.push_back(n); F.insert(F.end(), f, f + 8); } }
        grid(NU, NV, P, N, F, 0);
        for (int e = 0; e < 2; e++) { const int NR = 10; P.clear(); N.clear(); F.clear(); float t = e ? 1.0f : 0.0f, ym = lerpf(botY(t), topY(t), 0.5f); for (int r = 0; r <= NR; r++) for (int j = 0; j <= NV; j++) { float q = 1 - r / (float)NR, th = PI / 2 - PI * j / NV; vec3 p = lower(t, th), n = lowerN(t, th); p = V(p.x * q, lerpf(ym, p.y, q), lerpf(zt(t), p.z, q) + (e ? -1 : 1) * 0.03f * (1 - q * q)); n = norm(mix(n, V(0, 0, e ? -1.0f : 1.0f), clampf(r * 0.35f, 0, 1))); lowerFields(p, n, t, f); P.push_back(p); N.push_back(n); F.insert(F.end(), f, f + 8); } grid(NR, NV, P, N, F, 0); }
        const int CU = traffic ? 48 : 90, CV = traffic ? 16 : 30; P.clear(); N.clear(); F.clear();
        for (int i = 0; i <= CU; i++) { float t = lerpf(b.cowl, b.deck, i / (float)CU); for (int j = 0; j <= CV; j++) { float th = PI / 2 * (1 - j / (float)CV); vec3 p = cabin(t, th), n = cabinN(t, th); cabinFields(p, t, th, f); P.push_back(p); N.push_back(n); F.insert(F.end(), f, f + 8); } }
        grid(CU, CV, P, N, F, 0);
        // the dark liner you see through the arches, and the floor
        { float x = hw - b.tw - 0.10f, y0 = b.clr + 0.03f; m.box(V(0, y0 + 0.13f, 0), V(x, 0.13f, b.L * 0.44f), 10); m.box(V(0, y0 + 0.20f, 0), V(hw * 0.90f, 0.17f, (b.zf - b.rf - (b.zr + b.rr)) * 0.5f - 0.10f), 10); for (int i = 0; i < 2; i++) { float z = i ? b.zr : b.zf, r = i ? b.rr : b.rf; m.box(V(0, r + 0.22f, z), V(x + 0.05f, 0.16f, r), 10); } }
        // door mirrors
        for (int s = -1; s <= 1; s += 2) { float t = b.cowl + 0.075f, y = topY(t) + 0.055f; vec3 q = cabin(t, 0.2f); vec3 c = V(s * (q.x + 0.15f), y + 0.02f, q.z + 0.02f); m.ell(c, V(0.095f, 0.058f, 0.060f), traffic ? 4 : 8, 12, 7); m.box(V(s * (q.x + 0.05f), y - 0.01f, q.z), V(0.07f, 0.012f, 0.025f), 4); m.box(c + V(0, 0, -0.058f), V(0.075f, 0.042f, 0.006f), 7); }
        for (int i = 0; i < b.exhaust; i++) { float x = b.exhaust == 1 ? -0.45f : b.exhaust == 2 ? (i ? 0.55f : -0.55f) : (i < 2 ? -0.16f + i * 0.0f : 0.16f) * (i % 2 ? 1.6f : 1.0f); if (b.exhaust == 4) x = (i - 1.5f) * 0.13f; float y = botY(1) + 0.075f, z = -b.L / 2; m.tube(V(x * (b.exhaust == 4 ? 1 : hw), y, z + 0.18f), V(x * (b.exhaust == 4 ? 1 : hw), y, z - 0.035f), 0.048f, 0.048f, 3, 14, false); m.tube(V(x * (b.exhaust == 4 ? 1 : hw), y, z - 0.02f), V(x * (b.exhaust == 4 ? 1 : hw), y, z - 0.021f), 0.046f, 0.0f, 10, 14, false); }
        if (b.scoop) { float t = b.cowl * 0.60f; m.box(V(0, topY(t) + 0.028f, zt(t)), V(0.24f, 0.040f, 0.32f), 8, 0.03f); m.box(V(0, topY(t) + 0.038f, zt(t) + 0.325f), V(0.20f, 0.022f, 0.004f), 10); }
        if (traffic && trafficKind == 3) { float z0 = zt(b.deck + 0.02f), z1 = zt(0.975f), y = topY(0.8f); m.box(V(0, y + 0.004f, (z0 + z1) / 2), V(hw * 0.80f, 0.006f, (z0 - z1) / 2), 10); }
        if (traffic && trafficKind == 5) { m.box(V(0, 1.98f, -1.15f), V(1.16f, 1.12f, 2.40f), 12); m.box(V(0, 0.78f, -1.15f), V(1.0f, 0.08f, 2.40f), 4); }
        if (!traffic) {
            float zt0 = -b.L / 2, yd = topY(0.965f), xs = hw * plan(0.96f); int sp = kit.spoiler;
            if (sp == 1) m.box(V(0, yd + 0.028f, zt0 + 0.12f), V(xs * 0.80f, 0.010f, 0.085f), 8, -0.25f);
            if (sp == 2) { m.box(V(0, yd + 0.055f, zt0 + 0.13f), V(xs * 0.84f, 0.014f, 0.16f), 8, -0.38f); m.box(V(0, yd + 0.03f, zt0 + 0.12f), V(xs * 0.80f, 0.035f, 0.08f), 4); }
            if (sp >= 3) { float h = sp == 3 ? 0.21f : 0.30f, c = sp == 3 ? 0.13f : 0.17f, zz = zt0 + 0.10f, sx = sp == 3 ? xs * 0.92f : xs * 0.98f; m.box(V(0, yd + h, zz), V(sx, 0.012f, c), sp == 3 ? 8 : 4, -0.16f); if (sp == 4) m.box(V(0, yd + h + 0.055f, zz - c - 0.03f), V(sx, 0.008f, 0.05f), 4, -0.5f); for (int s = -1; s <= 1; s += 2) { m.box(V(s * sx, yd + h - 0.02f, zz), V(0.008f, 0.075f, c + 0.02f), 4); m.box(V(s * xs * 0.5f, yd + h * 0.5f, zz + 0.02f), V(0.012f, h * 0.52f, 0.06f), 4, 0.15f); } }
            if (kit.aero >= 1) { for (int i = 0; i < 9; i++) { float a = (i - 4) / 4.0f, x = a * hw * 0.80f, t = 0.004f + 0.028f * a * a; m.box(V(x, b.clr + 0.030f, zt(t) + 0.03f), V(hw * 0.105f, 0.009f, 0.11f), 4); } for (int s = -1; s <= 1; s += 2) m.box(V(s * (hw - 0.01f), b.clr + 0.03f, (b.zf + b.zr) / 2), V(0.05f, 0.012f, (b.zf - b.zr) / 2 - b.rf - 0.10f), 4); }
            if (kit.aero >= 2) for (int i = -3; i <= 3; i++) m.box(V(i * hw * 0.20f, botY(1) - 0.015f, zt0 + 0.13f), V(0.007f, 0.070f, 0.17f), 4, -0.12f);
        }
        if (kit.police) {
            float t = (b.roofF + b.roofP) / 2 + 0.02f, y = roofY(t); float w = hw * b.gb * (1 - b.tum) * 0.86f; m.box(V(0, y + 0.022f, zt(t)), V(w, 0.016f, 0.11f), 4); for (int i = 0; i < 6; i++) { float x = (i - 2.5f) / 3.0f * w; m.box(V(x, y + 0.062f, zt(t)), V(w / 6 * 0.93f, 0.028f, 0.10f), x < 0 ? 5 : 6); }
            float zn = b.L / 2; m.box(V(0, b.hy - 0.03f, zn + 0.10f), V(0.34f, 0.022f, 0.022f), 4); m.box(V(0, b.hy - 0.22f, zn + 0.10f), V(0.34f, 0.022f, 0.022f), 4); for (int s = -1; s <= 1; s += 2) { m.box(V(s * 0.26f, b.hy - 0.13f, zn + 0.09f), V(0.024f, 0.17f, 0.030f), 4); m.box(V(s * 0.12f, b.hy - 0.03f, zn + 0.135f), V(0.075f, 0.020f, 0.010f), s < 0 ? 5 : 6); }
            float td = (doorF + doorR) / 2, yb = lerpf(botY(td), topY(td), 0.42f); letters("POLICE", zt(td), yb, 0.155f, 4);
        }
    }
};

// a wheel of radius 1 and width 1, axle along x, the face you see at +x. Six rim designs, one with aero covers
static std::vector<CarVtx> buildWheel(int style) {
    MB m; const int N = 36; float pr[9][2] = { { -.50f, .62f }, { -.50f, .90f }, { -.44f, .97f }, { -.30f, 1.0f }, { .30f, 1.0f }, { .44f, .97f }, { .50f, .90f }, { .50f, .74f }, { .44f, .70f } };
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
    m.tube(V(.20f, 0, 0), V(.33f, 0, 0), .12f, .10f, 2, 16); m.tube(V(.33f, 0, 0), V(.345f, 0, 0), .055f, .05f, 4, 12); return m.v;
}
static std::vector<CarVtx> buildCaliper() { MB m; m.box(V(0.02f, 0.10f, -0.42f), V(0.13f, 0.20f, 0.075f), 11, 0.2f); return m.v; }

// the police helicopter: body and rotor
static std::vector<CarVtx> buildHeli() { MB m; m.ell(V(0, 1.4f, 0.6f), V(0.95f, 1.0f, 1.9f), 0, 22, 14); m.ell(V(0, 1.62f, 1.35f), V(0.80f, 0.74f, 1.30f), 7, 20, 12); m.tube(V(0, 1.8f, -0.8f), V(0, 2.05f, -5.0f), 0.42f, 0.13f, 8, 14); m.box(V(0, 2.55f, -5.0f), V(0.05f, 0.75f, 0.32f), 8, 0.25f); m.box(V(0, 2.0f, -4.5f), V(0.85f, 0.04f, 0.20f), 8); m.tube(V(0, 2.3f, 0.4f), V(0, 2.85f, 0.4f), 0.16f, 0.09f, 4, 10); m.box(V(0, 2.28f, -0.1f), V(0.42f, 0.22f, 0.9f), 8);
    for (int s = -1; s <= 1; s += 2) { m.tube(V(s * 0.95f, 0.05f, 2.0f), V(s * 0.95f, 0.05f, -1.2f), 0.05f, 0.05f, 4, 8); m.tube(V(s * 0.95f, 0.05f, 1.3f), V(s * 0.45f, 0.75f, 1.0f), 0.04f, 0.04f, 4, 6); m.tube(V(s * 0.95f, 0.05f, -0.4f), V(s * 0.45f, 0.75f, -0.2f), 0.04f, 0.04f, 4, 6); m.box(V(s * 0.35f, 0.42f, 1.2f), V(0.10f, 0.06f, 0.10f), s < 0 ? 5 : 6); }
    for (auto& v : m.v) if (v.m == 0) v.m = 8; return m.v; }
static std::vector<CarVtx> buildRotor() { MB m; for (int i = 0; i < 4; i++) { float a = i * PI / 2; m.box(V(sinf(a) * 2.5f, 0, cosf(a) * 2.5f), V(0.13f, 0.018f, 2.4f), 4, 0, a); } return m.v; }
// a spike strip across one lane, and a roadblock barrier
static std::vector<CarVtx> buildSpikes() { MB m; m.box(V(0, 0.03f, 0), V(3.0f, 0.025f, 0.20f), 4); for (int i = -14; i <= 14; i++) for (int j = -1; j <= 1; j++) { vec3 c = V(i * 0.205f + j * 0.05f, 0.05f, j * 0.12f); m.tube(c, c + V(0, 0.13f, 0), 0.026f, 0.0f, 3, 4, false); } for (int s = -1; s <= 1; s += 2) m.box(V(s * 2.9f, 0.07f, 0), V(0.12f, 0.05f, 0.22f), 5); return m.v; }
static std::vector<CarVtx> buildBarrier() { MB m; for (int i = 0; i < 6; i++) m.box(V((i - 2.5f) * 0.4f, 0.80f, 0), V(0.20f, 0.11f, 0.03f), i % 2 ? 12 : 11); for (int s = -1; s <= 1; s += 2) { m.box(V(s * 0.95f, 0.45f, 0), V(0.04f, 0.45f, 0.04f), 4); m.box(V(s * 0.95f, 0.05f, 0), V(0.05f, 0.05f, 0.35f), 4); } m.box(V(-0.95f, 0.98f, 0), V(0.07f, 0.07f, 0.07f), 5); m.box(V(0.95f, 0.98f, 0), V(0.07f, 0.07f, 0.07f), 6); return m.v; }
