// models.h - everything is built from smooth-shaded boxes, ellipsoids and spikes every frame.
// Ellipsoids get exact normals; boxes and spikes average their face normals per corner (like "shade smooth").
// Glow sprites (halos, trails, lasers, sparks, rings) are camera-facing quads: the camera never turns, so they lie in the xy plane.
#pragma once
#include "render.h"

// M_CAP0 / M_CAP1 sample matcap layer 0 (the crab's red) / layer 1 (the bullets' orange), tinted by the vertex colour
enum { M_LIT = 0, M_EMIT = 1, M_OCEAN = 2, M_CAP0 = 3, M_CAP1 = 4, M_SURF = 5, M_CAP2 = 6 };   // M_CAP2: matcap layer 2, gold (chests, coins)   // M_SURF: the water's surface seen from below
enum { G_SOFT = 0, G_BEAM = 1, G_RING = 2, G_BULLET = 3, G_SHAFT = 4, G_TRAIL = 5 };   // G_SHAFT: a god ray, bright at the top and fading down

struct Xf {
    vec3 o, X, Y, Z;
    vec3 operator()(vec3 p) const { return o + X * p.x + Y * p.y + Z * p.z; }
    vec3 dir(vec3 d) const { return X * d.x + Y * d.y + Z * d.z; }
};
static Xf xfAt(vec3 o, float s = 1) { Xf x; x.o = o; x.X = V(s, 0, 0); x.Y = V(0, s, 0); x.Z = V(0, 0, s); return x; }
static vec3 rotAxis(vec3 v, vec3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
static Xf xfRot(Xf x, vec3 localAxis, float a) { vec3 k = norm(x.dir(localAxis)); x.X = rotAxis(x.X, k, a); x.Y = rotAxis(x.Y, k, a); x.Z = rotAxis(x.Z, k, a); return x; }
static Xf xfMove(Xf x, vec3 local) { x.o = x(local); return x; }
static Xf xfLook(vec3 o, vec3 fwd, float s = 1) {   // local +z points along fwd
    Xf x; x.o = o; vec3 z = norm(fwd), up = fabsf(z.y) > .95f ? V(1, 0, 0) : V(0, 1, 0); vec3 xx = norm(cross(up, z)); vec3 y = cross(z, xx); x.X = xx * s; x.Y = y * s; x.Z = z * s; return x; }

static inline u8 c8(float v) { return (u8)(clampf(v, 0, 1) * 255 + .5f); }
static void tri(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 c, vec3 col, int m) {
    vec3 n = norm(cross(b - a, c - a)); Vtx v; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = 0; v.r = c8(col.x); v.g = c8(col.y); v.b = c8(col.z); v.m = (u8)m;
    v.x = a.x; v.y = a.y; v.z = a.z; o.push_back(v); v.x = b.x; v.y = b.y; v.z = b.z; o.push_back(v); v.x = c.x; v.y = c.y; v.z = c.z; o.push_back(v);
}
static void quad(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, int m) { tri(o, a, b, c, col, m); tri(o, a, c, d, col, m); }
static inline void setN(Vtx& v, vec3 n) { v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); }
static void vtxN(std::vector<Vtx>& o, vec3 p, vec3 n, vec3 col, int m) {
    Vtx v; v.x = p.x; v.y = p.y; v.z = p.z; setN(v, n); v.pad = 0; v.r = c8(col.x); v.g = c8(col.y); v.b = c8(col.z); v.m = (u8)m; o.push_back(v);
}
// shade smooth: every vertex from `s` on gets the angle-weighted average of the faces that share its position.
// Face normals are turned to point away from the middle of the piece, so the winding doesn't matter (pieces are convex).
static void smoothFrom(std::vector<Vtx>& o, size_t s) {
    size_t n = o.size() - s; if (n < 3) return; vec3 mid = V(0, 0, 0);
    for (size_t i = s; i < o.size(); i++) mid = mid + V(o[i].x, o[i].y, o[i].z); mid = mid * (1.0f / n);
    static std::vector<vec3> P, FN; static std::vector<float> AN; P.resize(n); FN.resize(n / 3); AN.resize(n);
    for (size_t i = 0; i < n; i++) P[i] = V(o[s + i].x, o[s + i].y, o[s + i].z);
    for (size_t t = 0; t < n / 3; t++) {
        vec3 a = P[t * 3], b = P[t * 3 + 1], c = P[t * 3 + 2], f = cross(b - a, c - a); float l = len(f);
        if (l < 1e-12f) { FN[t] = V(0, 0, 0); AN[t * 3] = AN[t * 3 + 1] = AN[t * 3 + 2] = 0; continue; }
        f = f * (1 / l); if (dot(f, (a + b + c) * (1.0f / 3) - mid) < 0) f = f * -1.0f; FN[t] = f;
        vec3 q[3] = { a, b, c };
        for (int k = 0; k < 3; k++) { vec3 e1 = q[(k + 1) % 3] - q[k], e2 = q[(k + 2) % 3] - q[k]; float d = len(e1) * len(e2); AN[t * 3 + k] = d > 1e-12f ? acosf(clampf(dot(e1, e2) / d, -1, 1)) : 0; }
    }
    for (size_t i = 0; i < n; i++) {
        vec3 acc = V(0, 0, 0); for (size_t j = 0; j < n; j++) if (P[j].x == P[i].x && P[j].y == P[i].y && P[j].z == P[i].z) acc = acc + FN[j / 3] * AN[j];
        float l = len(acc); if (l > 1e-8f) setN(o[s + i], acc * (1 / l));
    }
}
static void box(std::vector<Vtx>& o, const Xf& x, vec3 c, vec3 h, vec3 col, int m = M_LIT) {
    size_t s0 = o.size(); vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = x(V(c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)));
    quad(o, p[0], p[1], p[3], p[2], col, m); quad(o, p[4], p[5], p[7], p[6], col, m); quad(o, p[0], p[1], p[5], p[4], col, m);
    quad(o, p[2], p[3], p[7], p[6], col, m); quad(o, p[0], p[2], p[6], p[4], col, m); quad(o, p[1], p[3], p[7], p[5], col, m);
    smoothFrom(o, s0);
}
// a flat sheet at height y, cut into a grid that's finer near the eye, so per-vertex fog and light have vertices to work with
static void sheet(std::vector<Vtx>& o, float y, float z0, float z1, float xw, int m) {
    const int NZ = 28, NX = 24; float zs[NZ + 1], xs[NX + 1];
    for (int i = 0; i <= NZ; i++) { float t = i / (float)NZ; zs[i] = z1 - (z1 - z0) * t * t; }
    for (int i = 0; i <= NX; i++) { float s = i / (float)NX * 2 - 1; xs[i] = (s < 0 ? -1.0f : 1.0f) * s * s * xw; }
    for (int j = 0; j < NZ; j++) for (int i = 0; i < NX; i++)
        quad(o, V(xs[i], y, zs[j + 1]), V(xs[i + 1], y, zs[j + 1]), V(xs[i + 1], y, zs[j]), V(xs[i], y, zs[j]), V(0, 0, 0), m);
}
// a unit sphere, tessellated once, stamped out for every bullet
static void sphere(std::vector<Vtx>& o, vec3 c, float r, vec3 col, int m, float dissolve = 0) {   // dissolve 0 solid .. 1 gone (dithered away in the shader)
    size_t s0 = o.size();
    static std::vector<vec3> U; const int NU = 10, NV = 7;
    if (U.empty()) for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
        float t0 = PI * j / NV, t1 = PI * (j + 1) / NV, p0 = 2 * PI * i / NU, p1 = 2 * PI * (i + 1) / NU;
        auto P = [&](float t, float p) { return V(sinf(t) * cosf(p), cosf(t), sinf(t) * sinf(p)); };
        vec3 a = P(t0, p0), b = P(t0, p1), d = P(t1, p1), e = P(t1, p0);
        if (j == 0) { U.push_back(a); U.push_back(d); U.push_back(e); } else if (j == NV - 1) { U.push_back(a); U.push_back(b); U.push_back(d); }
        else { U.push_back(a); U.push_back(b); U.push_back(d); U.push_back(a); U.push_back(d); U.push_back(e); }
    }
    for (const vec3& u : U) vtxN(o, c + u * r, u, col, m);
    if (dissolve > 0) { i8 d = (i8)(clampf(dissolve, 0, 1) * 127); for (size_t i = s0; i < o.size(); i++) o[i].pad = d; }
}
// a box from a to b (local coords), w wide and h tall
static void limb(std::vector<Vtx>& o, const Xf& x, vec3 a, vec3 b, float w, float h, vec3 col, int m = M_LIT) {
    vec3 A = x(a), B = x(b); float sc = len(x.X); Xf l = xfLook((A + B) * .5f, B - A); box(o, l, V(0, 0, 0), V(w * sc, h * sc, len(B - A) * .5f), col, m);
}
// ellipsoid; the upper half gets col, the lower half col2. half: only the top dome
static void ellip(std::vector<Vtx>& o, const Xf& x, vec3 c, vec3 r, int nu, int nv, vec3 col, vec3 col2, int m = M_LIT, bool half = false) {
    int rows = half ? nv / 2 : nv;
    for (int j = 0; j < rows; j++) { float t0 = PI * j / nv, t1 = PI * (j + 1) / nv; vec3 cc = (j + .5f) < nv * .5f ? col : col2;
        for (int i = 0; i < nu; i++) { float p0 = 2 * PI * i / nu, p1 = 2 * PI * (i + 1) / nu;
            vec3 na, nb, nd, ne;
            auto P = [&](float t, float p, vec3& nn) { vec3 u = V(sinf(t) * cosf(p), cosf(t), sinf(t) * sinf(p)); nn = norm(x.dir(V(u.x / r.x, u.y / r.y, u.z / r.z))); return x(c + V(u.x * r.x, u.y * r.y, u.z * r.z)); };
            vec3 a = P(t0, p0, na), b = P(t0, p1, nb), d = P(t1, p1, nd), e = P(t1, p0, ne);
            if (j != nv - 1) { vtxN(o, a, na, cc, m); vtxN(o, d, nd, cc, m); vtxN(o, e, ne, cc, m); }
            if (j != 0) { vtxN(o, a, na, cc, m); vtxN(o, b, nb, cc, m); vtxN(o, d, nd, cc, m); } } }
}
// a cone from base b to tip t (local coords)
static void spike(std::vector<Vtx>& o, const Xf& x, vec3 b, vec3 t, float r, int n, vec3 col, int m = M_LIT, bool cap = true, bool smooth = true) {
    size_t s0 = o.size(); vec3 B = x(b), T = x(t); float sc = len(x.X); Xf l = xfLook(B, T - B); vec3 ring[12]; n = tmin(n, 12);
    for (int i = 0; i < n; i++) { float a = 2 * PI * i / n; ring[i] = l(V(cosf(a) * r * sc, sinf(a) * r * sc, 0)); }
    for (int i = 0; i < n; i++) { tri(o, ring[i], ring[(i + 1) % n], T, col, m); if (cap) tri(o, ring[i], ring[(i + 1) % n], B, col * .7f, m); }
    if (smooth) smoothFrom(o, s0);
}
// a two-ended diamond: base ring at the middle, tips at a and b, smoothed as one piece
static void diamond(std::vector<Vtx>& o, const Xf& x, vec3 a, vec3 b, float r, int n, vec3 col, int m = M_LIT) {
    size_t s0 = o.size(); vec3 A = x(a), Bt = x(b), M = (A + Bt) * .5f; float sc = len(x.X); Xf l = xfLook(M, A - M); vec3 ring[12]; n = tmin(n, 12);
    for (int i = 0; i < n; i++) { float an = 2 * PI * i / n; ring[i] = l(V(cosf(an) * r * sc, sinf(an) * r * sc, 0)); }
    for (int i = 0; i < n; i++) { tri(o, ring[i], ring[(i + 1) % n], A, col, m); tri(o, ring[i], ring[(i + 1) % n], Bt, col, m); }
    smoothFrom(o, s0);
}

// ---- glow sprites
static void gv(std::vector<Vtx>& o, vec3 p, float u, float v, int shape, vec3 col, float a) {
    Vtx t; t.x = p.x; t.y = p.y; t.z = p.z; t.nx = (i8)(u * 127); t.ny = (i8)(v * 127); t.nz = (i8)shape; t.pad = 0; t.r = c8(col.x); t.g = c8(col.y); t.b = c8(col.z); t.m = c8(a); o.push_back(t);
}
static void sprite(std::vector<Vtx>& o, vec3 p, float s, int shape, vec3 col, float a) {
    vec3 A = p + V(-s, -s, 0), B = p + V(s, -s, 0), Cc = p + V(s, s, 0), D = p + V(-s, s, 0);
    gv(o, A, -1, -1, shape, col, a); gv(o, B, 1, -1, shape, col, a); gv(o, Cc, 1, 1, shape, col, a); gv(o, A, -1, -1, shape, col, a); gv(o, Cc, 1, 1, shape, col, a); gv(o, D, -1, 1, shape, col, a);
}
static void beam(std::vector<Vtx>& o, vec3 a, vec3 b, float w, vec3 col, float al, vec3 cam, int shape = G_BEAM) {
    vec3 d = b - a; vec3 side = cross(d, (a + b) * .5f - cam); if (len(side) < 1e-5f) side = V(1, 0, 0); side = norm(side) * w;
    vec3 a0 = a - side, a1 = a + side, b0 = b - side, b1 = b + side;
    gv(o, a0, 0, -1, shape, col, al); gv(o, a1, 0, 1, shape, col, al); gv(o, b1, 1, 1, shape, col, al); gv(o, a0, 0, -1, shape, col, al); gv(o, b1, 1, 1, shape, col, al); gv(o, b0, 1, -1, shape, col, al);
}

// a tapered streak: w0 wide at a (the bullet), w1 wide at b (the tail). G_TRAIL paints it solid, fading toward b.
static void taper(std::vector<Vtx>& o, vec3 a, vec3 b, float w0, float w1, vec3 col, float al, vec3 cam) {
    vec3 d = b - a; vec3 side = cross(d, (a + b) * .5f - cam); if (len(side) < 1e-5f) side = V(1, 0, 0); side = norm(side);
    vec3 a0 = a - side * w0, a1 = a + side * w0, b0 = b - side * w1, b1 = b + side * w1;
    gv(o, a0, 0, -1, G_TRAIL, col, al); gv(o, a1, 0, 1, G_TRAIL, col, al); gv(o, b1, 1, 1, G_TRAIL, col, al); gv(o, a0, 0, -1, G_TRAIL, col, al); gv(o, b1, 1, 1, G_TRAIL, col, al); gv(o, b0, 1, -1, G_TRAIL, col, al);
}

// ---- the crab. local: +x right, +y up, -z forward (it flies away from the camera)
// clawL/R: 1 the moment that claw fires, falling to 0 (it punches forward and back). drag: how the legs trail, in crab space
// legMask: which of the six legs are still on (bit side*3+k, side 0 left); a lost one leaves a stump
struct CrabPose { float t, clawL, clawR, wing, legs; float hurt; vec3 drag = V(0, 0, 0); int legMask = 63; bool wings = false; };   // wings: only from the later stages on
// one crab leg on its own (hip at the origin, pointing out along +x), for the ones that fall off
static void drawLooseLeg(std::vector<Vtx>& o, const Xf& x) {
    limb(o, x, V(0, 0, 0), V(.44f, .12f, .05f), .045f, .045f, V(1, 1, 1), M_CAP0);
    limb(o, x, V(.44f, .12f, .05f), V(.62f, -.38f, .14f), .04f, .04f, V(.48f, .44f, .46f), M_CAP0);
}
static vec3 crabClawTip(int side) { float s = side ? 1.0f : -1.0f; return V(s * 1.16f, .16f, -2.05f); }
static void drawCrab(std::vector<Vtx>& o, std::vector<Vtx>& g, const Xf& x, const CrabPose& P, vec3 cam) {
    // the whole body is the red matcap; the vertex colour only darkens it. A hit flashes it white instead.
    float hf = P.hurt; int cm = hf > .5f ? M_EMIT : M_CAP0; auto H = [&](vec3 c) { return hf > .5f ? V(1, 1, 1) : c; };
    vec3 shell = H(V(.92f, .92f, .92f)), shellTop = H(V(1, 1, 1)), belly = H(V(1, .93f, .86f)), dark = H(V(.48f, .44f, .46f)), claw = H(V(1, 1, 1));
    ellip(o, x, V(0, 0, 0), V(.98f, .40f, .74f), 14, 8, shellTop, belly, cm);
    ellip(o, x, V(0, .20f, .08f), V(.62f, .22f, .46f), 12, 8, shell, shell, cm, true);   // the raised middle of the shell
    for (int s = -1; s <= 1; s += 2) {
        for (int k = 0; k < 3; k++) spike(o, x, V(s * (.70f + k * .08f), .06f, -.30f + k * .22f), V(s * (1.04f + k * .05f), .12f, -.42f + k * .25f), .07f, 6, dark, cm);   // little spines round the rim
        // eyestalks and eyes
        limb(o, x, V(s * .20f, .25f, -.52f), V(s * .25f, .62f, -.58f), .04f, .04f, shell, cm);
        ellip(o, x, V(s * .25f, .68f, -.60f), V(.10f, .10f, .10f), 6, 4, V(.04f, .03f, .05f), V(.04f, .03f, .05f));
        box(o, x, V(s * .25f + .03f, .73f, -.68f), V(.025f, .025f, .01f), V(1, 1, 1), M_EMIT);
        // arms and claws
        float open = s < 0 ? P.clawL : P.clawR;
        float punch = sinf(clampf(open, 0, 1) * PI);   // out and back over one shot: the claws pump in turn while you fire
        vec3 pc = V(-s * .06f, .02f, -.42f) * punch, pe = pc * .55f;   // the claw thrusts forward (a little inward), the elbow follows
        limb(o, x, V(s * .78f, .0f, -.32f), V(s * 1.24f, .06f, -.78f) + pe, .10f, .09f, claw, cm);
        limb(o, x, V(s * 1.24f, .06f, -.78f) + pe, V(s * 1.18f, .12f, -1.18f) + pc, .11f, .10f, claw, cm);
        ellip(o, x, V(s * 1.18f, .14f, -1.38f) + pc, V(.30f, .25f, .36f), 12, 8, claw, H(V(1, .9f, .82f)), cm);
        spike(o, x, V(s * 1.18f, .24f, -1.56f) + pc, V(s * 1.15f, .20f, -2.10f) + pc, .11f, 8, claw, cm);   // the fixed finger
        spike(o, x, V(s * 1.20f, .04f, -1.56f) + pc, V(s * 1.19f, .04f - open * .28f, -1.98f) + pc, .09f, 8, dark, cm);   // the moving one
        // three dangling legs a side, kicking, and streaming back against the way you move like they're dragged through water
        for (int k = 0; k < 3; k++) { float ph = P.t * 7 + k * 1.3f + (s > 0 ? 1.0f : 0.0f), sw = sinf(ph) * .10f * P.legs; float z = -.05f + k * .26f;
            float lag = 1 + k * .25f;   // the back legs trail the most
            if (!(P.legMask & (1 << ((s > 0 ? 3 : 0) + k)))) { ellip(o, x, V(s * .84f, -.10f, z), V(.07f, .06f, .07f), 6, 4, dark, dark, cm); continue; }   // lost: a stump
            vec3 hip = V(s * .78f, -.10f, z), knee = V(s * 1.22f, .02f + sw, z + .05f) + P.drag * (.45f * lag), foot = V(s * 1.40f, -.48f + sw * .6f, z + .14f) + P.drag * (1.0f * lag);
            limb(o, x, hip, knee, .045f, .045f, claw, cm); limb(o, x, knee, foot, .04f, .04f, dark, cm); }
        // wings: long thin glassy ovals that beat. Only in the later stages (goochie): the crab starts out without them
        if (P.wings) {
            Xf w = xfRot(xfMove(x, V(s * .25f, .34f, .12f)), V(0, 0, 1), s * (sinf(P.t * 26) * .55f + .25f) * P.wing + (1 - P.wing) * s * .1f);
            ellip(o, w, V(s * .80f, 0, .05f), V(.78f, .025f, .24f), 10, 4, V(.62f, .90f, 1.0f), V(.45f, .70f, .9f), M_EMIT);
            ellip(o, w, V(s * .62f, -.01f, .38f), V(.55f, .02f, .16f), 8, 4, V(.55f, .82f, .98f), V(.40f, .64f, .85f), M_EMIT);
        }
    }
    // a little jet of bubbles and fire out the back
    vec3 jet = x(V(0, -.02f, .74f)); float fl = .8f + .2f * sinf(P.t * 60);
    sprite(g, jet, .30f * fl, G_SOFT, V(1.0f, .45f, .15f), .35f); sprite(g, jet + x.dir(V(0, 0, .25f)), .16f, G_SOFT, V(1, .7f, .3f), .3f);
    (void)cam;
}

// ---- the enemies. local +z faces the camera (and you)
static void drawDart(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a gull-winged drone
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    vec3 body = H(V(.86f, .87f, .92f)), wing = H(V(.30f, .36f, .55f)), tip = H(V(.95f, .30f, .20f));
    diamond(o, x, V(0, 0, 1.2f), V(0, 0, -1.1f), .36f, 6, body);
    float flap = sinf(t * 9) * .18f;
    for (int s = -1; s <= 1; s += 2) {
        limb(o, x, V(s * .2f, 0, .1f), V(s * .85f, .30f + flap, -.15f), .06f, .32f, wing);
        limb(o, x, V(s * .85f, .30f + flap, -.15f), V(s * 1.65f, -.05f + flap * 2, -.55f), .05f, .26f, wing);
        spike(o, x, V(s * 1.6f, -.05f + flap * 2, -.5f), V(s * 1.9f, -.2f + flap * 2.4f, -.8f), .1f, 4, tip);
    }
    spike(o, x, V(0, .1f, -.6f), V(0, .65f, -1.1f), .14f, 4, wing);
    box(o, x, V(0, .12f, 1.05f), V(.16f, .06f, .05f), V(1, .15f, .1f), M_EMIT);
}
static void drawSpinner(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a spinning saw-disc with a violet eye
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    Xf x = xfRot(x0, V(0, 0, 1), t * 5);
    ellip(o, x, V(0, 0, 0), V(1.15f, 1.15f, .32f), 12, 6, H(V(.42f, .40f, .48f)), H(V(.30f, .28f, .36f)));
    for (int k = 0; k < 6; k++) { float a = k * PI / 3; vec3 d = V(cosf(a), sinf(a), 0), sd = V(-sinf(a), cosf(a), 0);
        spike(o, x, d * 1.0f, d * 1.75f + sd * .55f, .16f, 4, H(V(.85f, .85f, .92f))); }
    ellip(o, x0, V(0, 0, .25f), V(.48f, .48f, .2f), 10, 6, V(.85f, .35f, 1.0f), V(.6f, .2f, .9f), M_EMIT);
    ellip(o, x0, V(0, 0, .40f), V(.18f, .18f, .1f), 8, 4, V(.05f, 0, .08f), V(.05f, 0, .08f), M_EMIT);
}
static void drawJelly(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a jellyfish, dome tipped toward you
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    Xf x = xfRot(x0, V(1, 0, 0), .55f); float pulse = 1 + sinf(t * 4) * .08f;
    ellip(o, x, V(0, 0, 0), V(1.35f * pulse, 1.0f / pulse, 1.35f * pulse), 12, 8, H(V(.98f, .48f, .78f)), H(V(.80f, .30f, .62f)), M_LIT, true);
    ellip(o, x, V(0, .05f, 0), V(.55f, .45f, .55f), 8, 6, V(1.0f, .75f, .95f), V(1.0f, .6f, .9f), M_EMIT);
    for (int k = 0; k < 7; k++) { float a = k * 2 * PI / 7; vec3 base = V(cosf(a) * .9f, -.05f, sinf(a) * .9f); vec3 p = base;
        for (int s = 0; s < 3; s++) { float sw = sinf(t * 3 + k + s * .9f) * .25f; vec3 q = p + V(sw * cosf(a + 1.5f), -.6f, sw * sinf(a + 1.5f)); limb(o, x, p, q, .05f, .05f, H(V(.95f, .55f, .85f))); p = q; } }
}
static void drawLancer(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a needle fish, all point
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    vec3 y = H(V(1.0f, .82f, .18f)), d = H(V(.35f, .30f, .10f));
    Xf r = xfRot(x, V(0, 0, 1), t * 2);
    diamond(o, r, V(0, 0, 2.3f), V(0, 0, -1.7f), .32f, 5, y);
    for (int k = 0; k < 3; k++) { float a = k * 2 * PI / 3; vec3 d0 = V(cosf(a), sinf(a), 0); spike(o, r, d0 * .2f + V(0, 0, -.6f), d0 * .95f + V(0, 0, -1.5f), .12f, 3, d); }
    box(o, r, V(0, .22f, 1.0f), V(.07f, .07f, .07f), V(1, .2f, .1f), M_EMIT);
    (void)o;
}
static void drawHeavy(std::vector<Vtx>& o, const Xf& x, float t, float fl, float rage) {   // a great armoured pufferfish
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    float puff = 1 + sinf(t * 2.2f) * .04f;
    ellip(o, x, V(0, 0, 0), V(3.2f * puff, 2.7f * puff, 3.0f * puff), 16, 10, H(V(.88f, .52f, .20f)), H(V(.98f, .86f, .60f)));
    for (int i = 0; i < 36; i++) { float yy = 1 - (i + .5f) / 36 * 2, rr = sqrtf(1 - yy * yy), a = i * 2.39996f; vec3 d = V(cosf(a) * rr, yy, sinf(a) * rr); if (d.z > .7f) continue;
        spike(o, x, V(d.x * 3.0f, d.y * 2.5f, d.z * 2.8f) * puff, V(d.x * 4.2f, d.y * 3.6f, d.z * 3.9f) * puff, .22f, 4, H(V(.45f, .25f, .10f))); }
    for (int s = -1; s <= 1; s += 2) { float fw = sinf(t * 6 + s) * .3f; limb(o, x, V(s * 2.9f, -.4f, .2f), V(s * 4.3f, -.9f + fw, -.6f), .12f, .7f, H(V(.75f, .35f, .15f))); }
    vec3 eyeC = mix(V(1.0f, .85f, .2f), V(1.0f, .1f, .1f), rage);
    ellip(o, x, V(0, .55f, 2.55f), V(.95f, .80f, .45f), 12, 6, eyeC, eyeC, M_EMIT);
    ellip(o, x, V(0, .55f, 2.92f), V(.30f, .55f, .15f), 8, 6, V(.02f, .01f, .01f), V(.02f, .01f, .01f), M_EMIT);
    box(o, x, V(0, -1.0f, 2.75f), V(.9f, .14f, .1f), V(.15f, .03f, .02f));   // the mouth
}

// ---- scenery
static void drawStack(std::vector<Vtx>& o, vec3 base, float h, u32 seed) {   // a sea stack: rock piled up out of the water, grass on top
    vec3 rock = V(.46f, .38f, .34f), rock2 = V(.36f, .30f, .28f), grass = V(.30f, .52f, .26f); float y = base.y; int i = 0; float w = 6 + hashf(seed, 1, 3) * 5;
    while (y < base.y + h && i < 10) { float hh = 3.5f + hashf(seed, i, 7) * 4; float ww = w * (1 - .05f * i) * (.85f + hashf(seed, i, 9) * .3f); Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * 2, y + hh * .5f, base.z)), V(0, 1, 0), hashf(seed, i, 13) * 3);
        box(o, x, V(0, 0, 0), V(ww * .5f, hh * .5f, ww * .45f), (i & 1) ? rock : rock2); y += hh * .9f; i++; }
    Xf x = xfAt(V(base.x, y, base.z)); ellip(o, x, V(0, 0, 0), V(w * .5f, 1.4f, w * .45f), 8, 4, grass, grass, M_LIT, true);
}
// ---- level 1, the Coral Deep: rock piles grown over with coral, kelp swaying off them, glowing anemones
static void kelp(std::vector<Vtx>& o, vec3 root, float h, float t, u32 seed) {
    int n = 6; float seg = h / n; vec3 p = root; float ph = hashf(seed, 3, 1) * 6.28f;
    for (int i = 0; i < n; i++) { float k = (i + 1.0f) / n; vec3 q = root + V(sinf(t * 1.1f + ph + i * .7f) * 1.6f * k * k, seg * (i + 1), cosf(t * .8f + ph + i * .5f) * .9f * k * k);
        limb(o, xfAt(V(0, 0, 0)), p, q, .32f - .18f * k, .06f, mix(V(.20f, .42f, .16f), V(.42f, .62f, .20f), k)); p = q; }
}
static void coral(std::vector<Vtx>& o, vec3 at, float s, u32 seed) {
    static const vec3 COLS[4] = { { 1.0f, .42f, .55f }, { 1.0f, .62f, .25f }, { .72f, .45f, 1.0f }, { .95f, .85f, .40f } };
    vec3 c = COLS[seed % 4]; Xf x = xfAt(at, s);
    if (seed & 4) {   // brain coral
        ellip(o, x, V(0, 0, 0), V(1.4f, .9f, 1.3f), 10, 6, c, c * .7f, M_LIT, true);
    } else {   // branching coral
        for (int k = 0; k < 5; k++) { float a = k * 1.256f + hashf(seed, k, 2); vec3 tip = V(cosf(a) * .9f, 1.6f + hashf(seed, k, 4), sinf(a) * .9f);
            spike(o, x, V(0, 0, 0), tip, .18f, 5, c); ellip(o, x, tip, V(.2f, .2f, .2f), 6, 4, c * 1.1f, c, M_LIT); }
    }
}
// where drawReef's rock pile ends (the same walk up the stack)
static float reefTop(vec3 base, float h, u32 seed) {
    float y = base.y; int i = 0; while (y < base.y + h && i < 8) { y += (3 + hashf(seed, i, 7) * 3.5f) * .9f; i++; } return y;
}
// a treasure chest, front facing +z (the camera). lid 0 shut .. 1 thrown open. Gold parts use the gold matcap.
static void drawChest(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 at, float s, float lid, bool flash, float t, bool shut) {
    Xf x = xfAt(at, s); vec3 W = V(1, 1, 1);
    vec3 wood = V(.50f, .28f, .12f), wood2 = V(.40f, .21f, .09f); int wm = M_LIT, gm = M_CAP2;
    if (flash) { wood = wood2 = W; wm = M_EMIT; gm = M_EMIT; }
    box(o, x, V(0, .42f, 0), V(.9f, .42f, .58f), wood, wm);
    for (int k = -1; k <= 1; k += 2) box(o, x, V(k * .56f, .42f, 0), V(.09f, .44f, .61f), W, gm);   // straps
    box(o, x, V(0, .06f, 0), V(.93f, .07f, .61f), W, gm);   // base rim
    Xf lx = xfRot(xfMove(x, V(0, .84f, -.58f)), V(1, 0, 0), -lid * 1.95f);   // hinged along the back edge
    box(o, lx, V(0, .17f, .58f), V(.92f, .17f, .60f), wood2, wm);
    ellip(o, lx, V(0, .32f, .58f), V(.92f, .16f, .60f), 10, 4, wood2, wood2, wm, true);   // a rounded top
    for (int k = -1; k <= 1; k += 2) box(o, lx, V(k * .56f, .22f, .58f), V(.09f, .24f, .63f), W, gm);
    box(o, lx, V(0, .05f, 1.19f), V(.13f, .17f, .05f), W, gm);   // the lock plate
    if (lid > .05f) { sprite(g, x(V(0, .95f, 0)), 2.2f * s * lid, G_SOFT, V(1, .78f, .3f), .35f * lid); box(o, x, V(0, .78f, 0), V(.8f, .05f, .5f), V(1, .8f, .3f), M_EMIT); }   // glowing gold heaped inside
    if (shut) {   // a glint now and then, so it reads as something to shoot
        float ph = fmodf(t * .7f, 1.0f); if (ph < .18f) { float k = sinf(ph / .18f * PI); sprite(g, x(V(.5f - ph * 4, .95f, .62f)), .9f * k, G_SOFT, V(1, .95f, .7f), .9f * k); }
        sprite(g, x(V(0, .6f, 0)), 2.6f * s, G_SOFT, V(1, .75f, .3f), .10f + .05f * sinf(t * 3));
    }
}
// a gold coin spinning about the vertical: a flat lens with a raised rim, gold matcap
static void drawCoin(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 at, float r, float spin) {
    Xf x = xfRot(xfAt(at, r), V(0, 1, 0), spin); vec3 W = V(1, 1, 1);
    ellip(o, x, V(0, 0, 0), V(1, 1, .16f), 16, 8, W, W, M_CAP2);
    for (int k = 0; k < 16; k++) { float a = k * PI / 8; box(o, xfRot(xfMove(x, V(cosf(a) * .93f, sinf(a) * .93f, 0)), V(0, 0, 1), a), V(0, 0, 0), V(.09f, .2f, .2f), W, M_CAP2); }
    box(o, x, V(0, 0, 0), V(.16f, .5f, .2f), W, M_CAP2);   // a stamped bar on both faces
    sprite(g, at, r * 3.0f, G_SOFT, V(1, .8f, .3f), .22f);
}
static void drawReef(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 base, float h, u32 seed, float t, bool cap = true) {
    vec3 rock = V(.30f, .34f, .40f), rock2 = V(.24f, .28f, .34f); float y = base.y; int i = 0; float w = 6 + hashf(seed, 1, 3) * 5;
    while (y < base.y + h && i < 8) { float hh = 3 + hashf(seed, i, 7) * 3.5f; float ww = w * (1 - .07f * i) * (.85f + hashf(seed, i, 9) * .3f); Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * 2, y + hh * .5f, base.z)), V(0, 1, 0), hashf(seed, i, 13) * 3);
        box(o, x, V(0, 0, 0), V(ww * .5f, hh * .5f, ww * .45f), (i & 1) ? rock : rock2);
        if (hashf(seed, i, 17) < .6f) coral(o, x(V(ww * (hashf(seed, i, 19) - .5f) * .6f, hh * .5f, ww * (hashf(seed, i, 23) - .5f) * .5f)), .8f + hashf(seed, i, 29) * .7f, seed + i * 7);
        y += hh * .9f; i++; }
    if (cap) coral(o, V(base.x, y, base.z), 1.6f, seed + 99);
    int nk = 2 + (int)(hashf(seed, 5, 5) * 4);
    for (int k = 0; k < nk; k++) { float a = hashf(seed, k, 31) * 6.28f; kelp(o, V(base.x + cosf(a) * w * .6f, base.y, base.z + sinf(a) * w * .5f), tmin(h * (.8f + hashf(seed, k, 37) * .7f) + 6, 36.0f), t, seed + k); }
    (void)g;
}
static void drawAnemone(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 p, float t, u32 seed) {
    vec3 c = (seed & 1) ? V(.95f, .35f, .75f) : V(.35f, .85f, .95f); Xf x = xfAt(p);
    ellip(o, x, V(0, 0, 0), V(1.2f, 1.4f, 1.2f), 10, 6, c * .6f, c * .4f, M_LIT, true);
    for (int k = 0; k < 9; k++) { float a = k * .698f; vec3 r = V(cosf(a) * .8f, 1.2f, sinf(a) * .8f); vec3 q = r;
        for (int s = 0; s < 3; s++) { float sw = sinf(t * 2 + k + s * .8f + seed) * .35f; vec3 n = q + V(cosf(a) * .5f + sw, .9f, sinf(a) * .5f + sw * .5f); limb(o, x, q, n, .09f, .09f, c); q = n; }
        sprite(g, x(q), .45f, G_SOFT, c, .5f); }
    sprite(g, x(V(0, 2.2f, 0)), 2.6f, G_SOFT, c, .18f);
}
static void drawStack(std::vector<Vtx>& o, vec3 base, float h, u32 seed);
static void drawArch(std::vector<Vtx>& o, vec3 base, u32 seed, bool uw = false, float t = 0) {   // two stacks and a span of rock high over the lane
    static std::vector<Vtx> dummy;
    if (uw) { drawReef(o, dummy, base + V(-27, 0, 0), 30, seed, t); drawReef(o, dummy, base + V(27, 0, 0), 30, seed + 1, t); }
    else { drawStack(o, base + V(-27, 0, 0), 30, seed); drawStack(o, base + V(27, 0, 0), 30, seed + 1); }
    for (int k = 0; k < 5; k++) { float x = -26 + k * 13.0f; Xf xx = xfRot(xfAt(V(base.x + x, base.y + 30 + sinf(k * 1.3f) * 1.2f, base.z)), V(0, 0, 1), (hashf(seed, k, 5) - .5f) * .3f);
        box(o, xx, V(0, 0, 0), V(8, 2.6f + hashf(seed, k, 3), 4.5f), (k & 1) ? V(.40f, .33f, .30f) : V(.34f, .28f, .26f)); }
}
// ---- level 2, the Pillar Straits: stone columns standing in rows across the lane
// a flat-shaded upright prism (n sides), c the middle of its foot. Faceted on purpose: reads as cut stone.
static void prism(std::vector<Vtx>& o, vec3 c, float h, float r, int n, float rot, vec3 col, int m = M_LIT) {
    vec3 lo[12], hi[12]; n = tmin(n, 12);
    for (int i = 0; i < n; i++) { float a = rot + 2 * PI * i / n; lo[i] = c + V(cosf(a) * r, 0, sinf(a) * r); hi[i] = lo[i] + V(0, h, 0); }
    vec3 top = c + V(0, h, 0);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; quad(o, lo[i], hi[i], hi[j], lo[j], col * (.86f + .14f * hashf(i, n, 3)), m); tri(o, top, hi[j], hi[i], col * 1.08f, m); }
}
static const float PILLAR_TOP = 43;   // how far up a pillar goes: from the sea bed to the surface
// a pillar of the same rock as the Coral Deep's reefs: blue-grey blocks piled up and turned every which way, coral growing
// off the ledges and kelp swaying up its sides. Breakable ones are paler and split by glowing cracks (more as hpK falls).
// It dissolves once it has passed you, so it never fills the screen going past the camera.
static void drawPillar(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 base, float r, u32 seed, bool brk, float flash, float hpK, float t, vec3 cam) {
    size_t s0 = o.size(); vec3 W = V(1, 1, 1);
    vec3 c1 = brk ? V(.50f, .46f, .44f) : V(.30f, .34f, .40f), c2 = brk ? V(.42f, .38f, .37f) : V(.24f, .28f, .34f);
    int m = M_LIT; if (flash > 0) { c1 = c2 = W; m = M_EMIT; }
    float y = base.y; int i = 0;
    while (y < base.y + PILLAR_TOP && i < 14) {
        float hh = 3.0f + hashf(seed, i, 7) * 3.5f, ww = r * (1.5f + hashf(seed, i, 9) * .35f);
        Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * .3f, y + hh * .5f, base.z)), V(0, 1, 0), hashf(seed, i, 13) * 3);
        box(o, x, V(0, 0, 0), V(ww * .5f, hh * .5f, ww * .45f), (i & 1) ? c1 : c2, m);
        if (!brk && flash <= 0 && hashf(seed, i, 17) < .35f) coral(o, x(V(ww * (hashf(seed, i, 19) - .5f) * .5f, hh * .5f, ww * (hashf(seed, i, 23) - .5f) * .4f)), .45f + hashf(seed, i, 29) * .3f, seed + i * 7);
        y += hh * .9f; i++;
    }
    if (!brk) {
        coral(o, V(base.x, y, base.z), .9f, seed + 99);
        for (int k = 0; k < 2; k++) { float a = hashf(seed, k, 31) * 6.28f; kelp(o, V(base.x + cosf(a) * r * .8f, base.y, base.z - .4f - fabsf(sinf(a)) * r),12 + hashf(seed, k, 37) * 14, t, seed + k); }
    }
    float dz = clampf((base.z - .5f) / 3.5f, 0, 1); dz = dz * dz * (3 - 2 * dz);
    if (dz > 0) { i8 d = (i8)(dz * 127); for (size_t k = s0; k < o.size(); k++) o[k].pad = d; }
    if (!brk || dz >= 1) return;
    // the cracks: zigzags of hot light across the face toward you, around the height the crab flies at
    float pulse = .75f + .25f * sinf(t * 7 + seed % 13), al = (1 - dz) * pulse; vec3 hot = V(1, .52f, .16f);
    int nc = 4 + (int)((1 - hpK) * 4); float cw = .16f + len(base - cam) * .0025f;   // cracks keep a readable width far off
    for (int k = 0; k < nc; k++) {
        float x0 = (hashf(seed, k, 21) - .5f) * r * 1.1f, yA = -5.5f + hashf(seed, k, 23) * 4, yB = yA + 6 + hashf(seed, k, 25) * 6;
        vec3 p = V(base.x + x0, yA, base.z + r * .95f);
        for (int s = 0; s < 5; s++) { vec3 q = V(base.x + clampf(x0 + (hashf(seed, k * 8 + s, 27) - .5f) * r * .9f, -r * .8f, r * .8f), yA + (yB - yA) * (s + 1) / 5, base.z + r * .95f);
            beam(g, p, q, cw, hot, al, cam); p = q; }
    }
    for (int k = 0; k < 3; k++) sprite(g, V(base.x, -3.5f + k * 3.5f, base.z + r), r * 2.4f, G_SOFT, hot, .22f * al);
}
// a friendly jellyfish to collect: aqua bell, gold heart, a pulsing ring round it. Doesn't shoot. s: size
static void drawPickJelly(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 p, float t, float s, float ph) {
    Xf x = xfAt(p, s); float pulse = 1 + sinf(t * 4 + ph) * .1f;
    ellip(o, x, V(0, 0, 0), V(1.05f * pulse, .85f / pulse, 1.05f * pulse), 12, 8, V(.45f, .95f, 1.0f), V(.30f, .72f, .92f), M_LIT, true);
    ellip(o, x, V(0, .1f, 0), V(.42f, .36f, .42f), 8, 6, V(1.0f, .86f, .35f), V(1.0f, .75f, .25f), M_EMIT);
    for (int k = 0; k < 6; k++) { float a = k * 2 * PI / 6 + ph; vec3 q = V(cosf(a) * .7f, -.02f, sinf(a) * .7f);
        for (int sg = 0; sg < 3; sg++) { float sw = sinf(t * 3 + k + sg * .9f + ph) * .22f; vec3 n = q + V(sw * cosf(a + 1.5f), -.5f, sw * sinf(a + 1.5f)); limb(o, x, q, n, .05f, .05f, V(.55f, .95f, 1.0f)); q = n; } }
    sprite(g, p, s * 2.4f, G_SOFT, V(.35f, .9f, 1.0f), .32f);
    float rk = fmodf(t * .9f + ph, 1.0f); sprite(g, p, s * (1.2f + rk * 1.6f), G_RING, V(.5f, 1.0f, .95f), .7f * (1 - rk));
}

// ---- the loading box between levels: neon wireframes on a black, starry void
static void wireLine(std::vector<Vtx>& g, vec3 a, vec3 b, vec3 col, float al, vec3 cam) { float d = len((a + b) * .5f - cam); beam(g, a, b, .045f + d * .0016f, col, al, cam); }
// kind: 0 cube, 1 pyramid, 2 octahedron, 3 icosahedron, 4 a spiky puffdar, 5 a jellyfish
static void drawWire(std::vector<Vtx>& g, int kind, const Xf& x, vec3 col, float al, vec3 cam, float t) {
    auto L = [&](vec3 a, vec3 b) { wireLine(g, x(a), x(b), col, al, cam); };
    static vec3 ico[12]; static int ie[30][2]; static bool init = false;
    if (!init) { init = true; const float f = 1.618034f; int n = 0;
        for (int s1 = -1; s1 <= 1; s1 += 2) for (int s2 = -1; s2 <= 1; s2 += 2) { ico[n++] = V(0, (float)s1, s2 * f); ico[n++] = V((float)s1, s2 * f, 0); ico[n++] = V(s2 * f, 0, (float)s1); }
        for (int i = 0; i < 12; i++) ico[i] = ico[i] * (1 / len(ico[i]));
        int e = 0; for (int i = 0; i < 12; i++) for (int j = i + 1; j < 12; j++) if (len(ico[i] - ico[j]) < 1.1f && e < 30) { ie[e][0] = i; ie[e][1] = j; e++; } }
    switch (kind) {
    case 0: for (int i = 0; i < 8; i++) for (int b = 0; b < 3; b++) { int j = i ^ (1 << b); if (j < i) continue;
            L(V(i & 1 ? 1.f : -1.f, i & 2 ? 1.f : -1.f, i & 4 ? 1.f : -1.f), V(j & 1 ? 1.f : -1.f, j & 2 ? 1.f : -1.f, j & 4 ? 1.f : -1.f)); } break;
    case 1: { vec3 b[4] = { V(-1, -1, -1), V(1, -1, -1), V(1, -1, 1), V(-1, -1, 1) }, top = V(0, 1.2f, 0); for (int i = 0; i < 4; i++) { L(b[i], b[(i + 1) % 4]); L(b[i], top); } } break;
    case 2: { vec3 P[6] = { V(1, 0, 0), V(-1, 0, 0), V(0, 1.3f, 0), V(0, -1.3f, 0), V(0, 0, 1), V(0, 0, -1) };
        for (int i = 0; i < 6; i++) for (int j = i + 1; j < 6; j++) if (i / 2 != j / 2) L(P[i], P[j]); } break;
    case 3: case 4: for (int e = 0; e < 30; e++) L(ico[ie[e][0]], ico[ie[e][1]]);
        if (kind == 4) for (int i = 0; i < 12; i++) L(ico[i], ico[i] * (1.55f + .1f * sinf(t * 3 + i))); break;
    default: {   // a jelly: dome rings, ribs, wavy tentacles
        for (int r = 0; r < 3; r++) { float el = r * .45f, rr = cosf(el), yy = sinf(el) * .8f; for (int k = 0; k < 12; k++) { float a0 = k * PI / 6, a1 = (k + 1) * PI / 6; L(V(cosf(a0) * rr, yy, sinf(a0) * rr), V(cosf(a1) * rr, yy, sinf(a1) * rr)); } }
        for (int k = 0; k < 6; k++) { float a = k * PI / 3; vec3 p = V(cosf(a), 0, sinf(a));
            for (int s = 0; s < 3; s++) { float e1 = (s + 1) * .45f; vec3 q = V(cosf(a) * cosf(e1), sinf(e1) * .8f, sinf(a) * cosf(e1)); L(p, q); p = q; }
            p = V(cosf(a) * .8f, 0, sinf(a) * .8f); for (int s = 0; s < 4; s++) { vec3 q = p + V(sinf(t * 2.5f + k + s) * .15f, -.45f, 0); L(p, q); p = q; } }
    } break;
    }
}
static void drawBuoy(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 p, float t, u32 seed) {
    float bob = sinf(t * 2 + seed) * .25f; Xf x = xfRot(xfAt(p + V(0, bob, 0)), V(0, 0, 1), sinf(t * 1.3f + seed) * .12f);
    ellip(o, x, V(0, 0, 0), V(1.0f, .6f, 1.0f), 8, 4, V(.95f, .25f, .15f), V(.95f, .25f, .15f), M_LIT, true);
    box(o, x, V(0, 1.6f, 0), V(.22f, 1.2f, .22f), V(.95f, .92f, .88f)); box(o, x, V(0, 2.2f, 0), V(.26f, .3f, .26f), V(.95f, .25f, .15f));
    if (fmodf(t + seed * .37f, 1.6f) < .5f) sprite(g, x(V(0, 3.1f, 0)), 1.1f, G_SOFT, V(1.0f, .85f, .3f), .9f);
}
